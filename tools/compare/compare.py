#!/usr/bin/env python3
# SPDX-License-Identifier: BSD-3-Clause
"""Compares the Qt Quick captures of the scenes with their reference pictures.

Usage:
  python3 tools/compare/compare.py [--capture PROGRAM] [--reference DIR] [--scenes DIR]
                                   [--font-dir DIR] [--out DIR] [--only GLOB]
                                   [--measures-only] [--strict]

  --capture PROGRAM  run the capture program first, once per platform and theme that occurs in
                     the selected scenes:
                       PROGRAM --index REFERENCE/index.json --scenes DIR --out DIR
                               --target-platform P --theme T --font FONT --font-dir DIR
                               [--only GLOB] [--measures-only -platform offscreen]
                     (FONT is the "font" of index.json, the one the reference was made with;
                     -platform offscreen is Qt's own option: measures need no window.)
                     Without it, what is already in --out is compared.
                     The program takes its pictures at the "dpr" of index.json and scales
                     itself for the display; nothing is set for it here, and a
                     QT_SCALE_FACTOR of the caller's is passed on unchanged.
                     When the program ends with exit code 2, the screen's device pixel ratio
                     is wrong: the run stops there with exit code 1, compares nothing and
                     removes the summary of an earlier run.
  --reference DIR    the reference tree (default tools/golden/reference)
  --scenes DIR       the Qt scenes, handed to the capture program (default tools/compare/scenes)
  --font-dir DIR     the fonts, handed to the capture program (default tools/golden/fonts)
  --out DIR          the captures and the reports (default tools/compare/out)
  --only GLOB        only the scenes whose id matches, for example 'elevation/*'
  --measures-only    compare the measure files only, read and write no pictures
  --strict           a capture that is not implemented fails the run

Inputs:
  REFERENCE/index.json
      {"schema": 1, "dpr": 3, "font": "roboto", "source": {...},
       "scenes": [{"id": "component/scene", "size": [w, h], "states": [...], "platforms": [...],
                   "themes": [...], "tolerance": {...}, "notes": "..."}]}
      Every scene is expected in each of its states, platforms and themes.
  REFERENCE/<id>.<state>.<platform>.<theme>.png and .json
      the reference picture and its measure file (m3compare/measures.py describes the format).
  OUT/<id>.<state>.<platform>.<theme>/qt.png and qt.json
      the candidate, written by the capture program.
  OUT/captures.<platform>.<theme>.json
      the capture program's result list:
      {"schema": 1, "platform": "macos", "theme": "light",
       "captures": [{"scene": "component/scene", "state": "enabled",
                     "status": "captured" | "not-implemented" | "failed" | "skipped",
                     "message": "..."}]}
      With --capture the file of an earlier run is removed before the program starts.

What is compared, per capture with the status "captured":
  - Measures: identity and the rectangles of the parts, with tolerances
    (m3compare.measures.compare_measures).
  - Pixels, unless --measures-only: everything outside the text and icon rectangles of both the
    reference and the candidate (m3compare.pixels.compare_pixels).
  - Coverage, unless --measures-only: each text and icon part that both sides have, through mean
    color and ink ratio, each picture with its own rectangle (m3compare.pixels.compare_coverage).

Verdicts:
  passed           everything is inside the limits
  deviation        a measure, the pixels or a coverage is outside its limits
  not-implemented  the capture program has no such scene yet; fails only with --strict
  failed           the capture program reported a failure or skipped the capture (a scene that
                   needs the clipboard where the program cannot put it back), did not mention
                   the capture at all ("no result"), or files are missing or unreadable; with
                   --capture also a Qt scene in --scenes that index.json does not list ("no
                   reference"), so that a scene without its original is never left out unseen

Tolerance overrides: a scene's "tolerance" in index.json replaces defaults for that scene:
  rect, baseline, text_width_min, text_width_ratio      measures, logical pixels
  channel, neighborhood, max_ratio                      pixels (channel also sets the coverage's)
  mean_color, ink_ratio                                 coverage
  reason                                                required, a non-empty text
  for example {"max_ratio": 0.05, "reason": "shadow blur differs between renderers"}
An override without a reason, an unknown key or a value that is no number is an error for the
whole run, also when the scene is not selected.

Output:
  One line per capture: id, state, platform, theme, verdict and the number that is worst against
  its limit (or the message); then the totals.
  OUT/<id>.<state>.<platform>.<theme>/report.json   everything measured for that capture
  OUT/<id>.<state>.<platform>.<theme>/diff.png      reference in grey, different pixels in red,
                                                    masked rectangles tinted blue
  OUT/report.md, OUT/report.json                    the summary of the run

Exit code 0 only when nothing failed: no deviation, no failed capture, no capture program that
ended with an exit code, and with --strict nothing that is not implemented. 1 otherwise, 2 for
wrong arguments, a broken index.json or a capture program that cannot be started.
"""

import argparse
import dataclasses
import fnmatch
import json
import math
import os
import subprocess
import sys
from typing import Optional

from m3compare.measures import MeasureTolerances, compare_measures, load_measures
from m3compare.pixels import (
    CoverageTolerances, PixelTolerances, compare_coverage, compare_pixels, device_rect)
from m3compare.png import read_png, write_png

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
VERDICTS = ("passed", "deviation", "not-implemented", "failed")
MASKED_KINDS = ("text", "icon")
NO_RESULT = "no result from the capture program"
CAPTURE_WRONG_SCREEN = 2  # the capture program's exit code for a wrong device pixel ratio

_GROUPS = (("measures", MeasureTolerances), ("pixels", PixelTolerances),
           ("coverage", CoverageTolerances))
# override key -> the groups whose field of that name it sets
OVERRIDE_KEYS = {}
for _group, _class in _GROUPS:
    for _field in dataclasses.fields(_class):
        OVERRIDE_KEYS.setdefault(_field.name, []).append(_group)
_WHOLE_KEYS = ("channel", "neighborhood")


class UsageError(Exception):
    """Ends the run with exit code 2."""


@dataclasses.dataclass(frozen=True)
class Tolerances:
    measures: MeasureTolerances = MeasureTolerances()
    pixels: PixelTolerances = PixelTolerances()
    coverage: CoverageTolerances = CoverageTolerances()
    overrides: dict = dataclasses.field(default_factory=dict)  # as written in index.json
    reason: Optional[str] = None

    def as_json(self):
        return {"measures": dataclasses.asdict(self.measures),
                "pixels": dataclasses.asdict(self.pixels),
                "coverage": dataclasses.asdict(self.coverage),
                "overrides": dict(self.overrides), "reason": self.reason}


@dataclasses.dataclass(frozen=True)
class Scene:
    id: str
    states: tuple
    platforms: tuple
    themes: tuple
    tolerances: Tolerances


def parse_tolerance(data, where):
    """The Tolerances for a scene's "tolerance" object; ValueError names `where` and the key."""
    if data is None:
        return Tolerances()
    if not isinstance(data, dict):
        raise ValueError(f"{where}: tolerance: expected an object, got {data!r}")
    reason = data.get("reason")
    if not isinstance(reason, str) or not reason.strip():
        raise ValueError(f"{where}: tolerance: an override needs a non-empty reason")
    groups = {name: {} for name, _ in _GROUPS}
    overrides = {}
    for key, value in data.items():
        if key == "reason":
            continue
        if key not in OVERRIDE_KEYS:
            raise ValueError(f"{where}: tolerance: unknown key {key!r} "
                             f"(known: {', '.join(sorted(OVERRIDE_KEYS))}, reason)")
        if (isinstance(value, bool) or not isinstance(value, (int, float))
                or not math.isfinite(value) or value < 0):
            raise ValueError(
                f"{where}: tolerance: {key}: expected a number of at least 0, got {value!r}")
        if key in _WHOLE_KEYS and value != int(value):
            raise ValueError(f"{where}: tolerance: {key}: expected a whole number, got {value!r}")
        if key in _WHOLE_KEYS:
            value = int(value)
        overrides[key] = value
        for group in OVERRIDE_KEYS[key]:
            groups[group][key] = value
    return Tolerances(dataclasses.replace(MeasureTolerances(), **groups["measures"]),
                      dataclasses.replace(PixelTolerances(), **groups["pixels"]),
                      dataclasses.replace(CoverageTolerances(), **groups["coverage"]),
                      overrides, reason.strip())


def _names(scene, key, where):
    value = scene.get(key)
    if (not isinstance(value, list) or not value
            or not all(isinstance(name, str) and name for name in value)):
        raise ValueError(f"{where}: {key}: expected a list of names, got {value!r}")
    return tuple(value)


def load_index(path):
    """Reads index.json; returns (header, scenes). ValueError names the file and the field."""
    try:
        with open(path, "r", encoding="utf-8") as handle:
            data = json.load(handle)
    except OSError as error:
        raise ValueError(f"{path}: {error.strerror or error}") from None
    except ValueError as error:
        raise ValueError(f"{path}: no valid JSON: {error}") from None
    if not isinstance(data, dict):
        raise ValueError(f"{path}: expected an object at the top level")
    if data.get("schema") != 1:
        raise ValueError(f"{path}: schema: expected 1, got {data.get('schema')!r}")
    if not isinstance(data.get("scenes"), list):
        raise ValueError(f"{path}: scenes: expected a list")
    scenes = []
    seen = set()
    for position, scene in enumerate(data["scenes"]):
        if not isinstance(scene, dict) or not isinstance(scene.get("id"), str) or not scene["id"]:
            raise ValueError(f"{path}: scenes[{position}]: id: expected a non-empty text")
        where = f"{path}: scene {scene['id']}"
        if scene["id"] in seen:
            raise ValueError(f"{where}: id occurs twice")
        seen.add(scene["id"])
        scenes.append(Scene(scene["id"], _names(scene, "states", where),
                            _names(scene, "platforms", where), _names(scene, "themes", where),
                            parse_tolerance(scene.get("tolerance"), where)))
    header = {key: data.get(key) for key in ("dpr", "font", "source")}
    return header, scenes


def read_captures(path, platform, theme):
    """Reads the capture program's result list: {(scene, state): (status, message)}.

    The shape is the one in the module docstring; this function is the only place that knows it.
    Raises FileNotFoundError when there is no such file, ValueError when it does not fit.
    """
    with open(path, "r", encoding="utf-8") as handle:
        try:
            data = json.load(handle)
        except ValueError as error:
            raise ValueError(f"{path}: no valid JSON: {error}") from None
    if not isinstance(data, dict) or data.get("schema") != 1:
        raise ValueError(f"{path}: schema: expected 1")
    for key, expected in (("platform", platform), ("theme", theme)):
        if data.get(key) != expected:
            raise ValueError(f"{path}: {key}: expected {expected!r}, got {data.get(key)!r}")
    if not isinstance(data.get("captures"), list):
        raise ValueError(f"{path}: captures: expected a list")
    captures = {}
    for position, capture in enumerate(data["captures"]):
        if (not isinstance(capture, dict) or not isinstance(capture.get("scene"), str)
                or not isinstance(capture.get("state"), str)
                or not isinstance(capture.get("status"), str)):
            raise ValueError(
                f"{path}: captures[{position}]: expected scene, state and status as texts")
        message = capture.get("message")
        captures[(capture["scene"], capture["state"])] = (
            capture["status"], message if isinstance(message, str) else "")
    return captures


def capture_name(scene, state, platform, theme):
    """The name of a capture below the reference tree and below the out directory."""
    return f"{scene}.{state}.{platform}.{theme}"


def _below(directory, name):
    return os.path.join(directory, *name.split("/"))


def _severity(value, limit):
    if limit > 0:
        return value / limit
    return math.inf if value > 0 else 0.0


def _measure_findings(results):
    findings = []  # (how far against the limit, text)
    for result in results:
        if result.status == "identity":
            findings.append((math.inf, result.message))
        elif result.status in ("missing", "kind"):
            findings.append((math.inf, f"{result.name}: {result.message}"))
        elif result.status in ("ok", "deviation"):
            findings.append((
                _severity(result.deviation, result.limit),
                f"{result.name}.{result.field} off by {result.deviation:.2f} lp "
                f"(limit {result.limit:.2f})"))
    return findings


def _coverage_json(stats):
    return {"pixels": stats.pixels, "mean_color": list(stats.mean_color),
            "ink_ratio": stats.ink_ratio,
            "background": list(stats.background) if stats.background is not None else None}


def compare_capture(reference_base, folder, tolerances, measures_only):
    """Compares one capture; writes report.json and diff.png into `folder`.

    `reference_base` is the reference's path without .png or .json. Returns (verdict, worst):
    "passed" or "deviation", and the text of the finding that is worst against its limit.
    Raises OSError or ValueError when a file is missing or unreadable.
    """
    reference = load_measures(reference_base + ".json")
    candidate = load_measures(os.path.join(folder, "qt.json"))
    results = compare_measures(reference, candidate, tolerances.measures)
    findings = _measure_findings(results)
    passed = all(result.passed for result in results)
    measures = {
        "passed": passed,
        "identity": [{"field": result.field, "message": result.message}
                     for result in results if result.status == "identity"],
        "parts": {result.name: {"status": result.status, "passed": result.passed,
                                "field": result.field, "deviation": result.deviation,
                                "limit": result.limit, "message": result.message}
                  for result in results if result.status != "identity"}}

    pixels = None
    coverage = {}
    if not measures_only:
        reference_picture = read_png(reference_base + ".png")
        candidate_picture = read_png(os.path.join(folder, "qt.png"))
        masks = [device_rect(part.rect, side.dpr)
                 for side in (reference, candidate)
                 for part in side.parts.values() if part.kind in MASKED_KINDS]
        result = compare_pixels(reference_picture, candidate_picture, masks, tolerances.pixels)
        limit = tolerances.pixels.max_ratio
        pixels = {"passed": result.passed, "counted": result.counted,
                  "different": result.different, "ratio": result.ratio, "limit": limit,
                  "max_delta": result.max_delta, "mean_delta": result.mean_delta,
                  "message": result.message}
        passed = passed and result.passed
        if result.message:
            findings.append((math.inf, f"pixels: {result.message}"))
        else:
            findings.append((_severity(result.ratio, limit),
                             f"pixels {result.ratio:.4f} different (limit {limit:g})"))
        diff_path = os.path.join(folder, "diff.png")
        if result.diff is not None:
            write_png(diff_path, result.diff)
        elif os.path.exists(diff_path):
            os.remove(diff_path)  # of an earlier run; it would show another comparison

        for name, part in reference.parts.items():
            other = candidate.parts.get(name)
            if part.kind not in MASKED_KINDS or other is None or other.kind != part.kind:
                continue
            covered = compare_coverage(
                name, reference_picture, candidate_picture,
                device_rect(part.rect, reference.dpr), device_rect(other.rect, candidate.dpr),
                tolerances.coverage)
            coverage[name] = {"passed": covered.passed,
                              "mean_color_delta": covered.mean_color_delta,
                              "ink_ratio_delta": covered.ink_ratio_delta,
                              "reference": _coverage_json(covered.reference),
                              "candidate": _coverage_json(covered.candidate),
                              "message": covered.message}
            passed = passed and covered.passed
            if covered.reference.pixels == 0 or covered.candidate.pixels == 0:
                findings.append((math.inf, f"{name}: {covered.message}"))
                continue
            findings.append((
                _severity(covered.mean_color_delta, tolerances.coverage.mean_color),
                f"{name} mean color off by {covered.mean_color_delta:.1f} "
                f"(limit {tolerances.coverage.mean_color:g})"))
            findings.append((
                _severity(covered.ink_ratio_delta, tolerances.coverage.ink_ratio),
                f"{name} ink ratio off by {covered.ink_ratio_delta:.3f} "
                f"(limit {tolerances.coverage.ink_ratio:g})"))

    verdict = "passed" if passed else "deviation"
    worst = max(findings, key=lambda finding: finding[0])[1] if findings else ""
    report = {"schema": 1, "scene": reference.scene, "state": reference.state,
              "platform": reference.platform, "theme": reference.theme, "font": reference.font,
              "size": list(reference.size), "dpr": reference.dpr, "verdict": verdict,
              "worst": worst, "measures": measures, "pixels": pixels, "coverage": coverage,
              "tolerances": tolerances.as_json()}
    with open(os.path.join(folder, "report.json"), "w", encoding="utf-8") as handle:
        json.dump(report, handle, indent=2)
        handle.write("\n")
    return verdict, worst


def run_capture(options, index_path, font, platform, theme):
    """Runs the capture program for one platform and theme; returns its exit code."""
    stale = os.path.join(options.out, f"captures.{platform}.{theme}.json")
    if os.path.exists(stale):
        os.remove(stale)
    command = [options.capture, "--index", index_path, "--scenes", options.scenes,
               "--out", options.out, "--target-platform", platform, "--theme", theme]
    if font:
        command += ["--font", font]  # the font the reference was rendered with
    command += ["--font-dir", options.font_dir]
    if options.only:
        command += ["--only", options.only]
    if options.measures_only:
        # Qt's own option (one dash): measures need no window
        command += ["--measures-only", "-platform", "offscreen"]
    sys.stdout.flush()
    try:
        return subprocess.run(command, check=False).returncode
    except OSError as error:
        raise UsageError(f"cannot start the capture program {options.capture}: "
                         f"{error.strerror or error}") from None


def _cell(text):
    return str(text).replace("|", "\\|").replace("\n", " ")


def write_summary(options, header, entries, runs, passed):
    """Writes report.json and report.md into the out directory; returns the totals line."""
    totals = {verdict: sum(1 for entry in entries if entry["verdict"] == verdict)
              for verdict in VERDICTS}
    totals_line = ", ".join(f"{totals[verdict]} {verdict}" for verdict in VERDICTS)
    summary = {"schema": 1, "passed": passed, "strict": options.strict,
               "measures_only": options.measures_only, "only": options.only,
               "reference": header, "totals": totals, "capture_runs": runs, "captures": entries}
    with open(os.path.join(options.out, "report.json"), "w", encoding="utf-8") as handle:
        json.dump(summary, handle, indent=2)
        handle.write("\n")

    lines = ["# Comparison with the reference", "",
             f"Result: {'passed' if passed else 'FAILED'}", "", f"Totals: {totals_line}", ""]
    notes = [name for name, on in (("--measures-only", options.measures_only),
                                   ("--strict", options.strict)) if on]
    if options.only:
        notes.append(f"--only {options.only}")
    if notes:
        lines += [f"Options: {', '.join(notes)}", ""]
    for run in runs:
        if run["exit_code"] != 0:
            lines += [f"The capture program ended with exit code {run['exit_code']} for "
                      f"{run['platform']} {run['theme']}.", ""]
    lines += ["| Scene | State | Platform | Theme | Verdict | Worst number or message "
              "| Tolerance override |", "|---|---|---|---|---|---|---|"]
    for entry in entries:
        override = ""
        if entry["overrides"]:
            values = ", ".join(f"{key} {value:g}" for key, value in entry["overrides"].items())
            override = f"{values}: {entry['reason']}"
        lines.append("| " + " | ".join(_cell(text) for text in (
            entry["scene"], entry["state"], entry["platform"], entry["theme"], entry["verdict"],
            entry["worst"], override)) + " |")
    with open(os.path.join(options.out, "report.md"), "w", encoding="utf-8") as handle:
        handle.write("\n".join(lines) + "\n")
    return totals_line


def parse_arguments(arguments=None):
    parser = argparse.ArgumentParser(
        description="Compares the Qt Quick captures of the scenes with their reference pictures.",
        epilog="The module docstring of compare.py is the manual.")
    parser.add_argument("--capture", metavar="PROGRAM",
                        help="run this capture program first, once per platform and theme")
    parser.add_argument("--reference", metavar="DIR",
                        default=os.path.join(ROOT, "tools", "golden", "reference"),
                        help="the reference tree (default: tools/golden/reference)")
    parser.add_argument("--scenes", metavar="DIR",
                        default=os.path.join(ROOT, "tools", "compare", "scenes"),
                        help="the Qt scenes (default: tools/compare/scenes)")
    parser.add_argument("--font-dir", metavar="DIR",
                        default=os.path.join(ROOT, "tools", "golden", "fonts"),
                        help="the fonts (default: tools/golden/fonts)")
    parser.add_argument("--out", metavar="DIR",
                        default=os.path.join(ROOT, "tools", "compare", "out"),
                        help="the captures and the reports (default: tools/compare/out)")
    parser.add_argument("--only", metavar="GLOB", help="only the scenes whose id matches")
    parser.add_argument("--measures-only", action="store_true",
                        help="compare the measure files only")
    parser.add_argument("--strict", action="store_true",
                        help="a capture that is not implemented fails the run")
    return parser.parse_args(arguments)


def scenes_without_reference(scenes_dir, known):
    """The ids of the Qt scenes in `scenes_dir` that are not in `known`, sorted.

    A scene is a file <component>/<name>.qml whose name starts with a lower-case letter; files
    with an upper-case first letter are shared types of the scenes (HandlesScene.qml)."""
    found = []
    if not os.path.isdir(scenes_dir):
        return found
    for component in sorted(os.listdir(scenes_dir)):
        folder = os.path.join(scenes_dir, component)
        if not os.path.isdir(folder):
            continue
        for name in sorted(os.listdir(folder)):
            if name.endswith(".qml") and name[:1].islower():
                scene_id = f"{component}/{name[:-len('.qml')]}"
                if scene_id not in known:
                    found.append(scene_id)
    return found


def run(options):
    index_path = os.path.join(options.reference, "index.json")
    try:
        header, scenes = load_index(index_path)
    except ValueError as error:
        raise UsageError(str(error)) from None
    # With a capture, the Qt scenes are the ones meant to be compared: one without an entry in
    # index.json would otherwise never be named
    unreferenced = (scenes_without_reference(options.scenes, {scene.id for scene in scenes})
                    if options.capture else [])
    if options.only:
        scenes = [scene for scene in scenes if fnmatch.fnmatchcase(scene.id, options.only)]
        unreferenced = [scene_id for scene_id in unreferenced
                        if fnmatch.fnmatchcase(scene_id, options.only)]
    if not scenes and not unreferenced:
        raise UsageError(f"no scene in {index_path} matches {options.only or '*'}")
    pairs = []  # (platform, theme), in the order of their first occurrence
    for scene in scenes:
        for platform in scene.platforms:
            for theme in scene.themes:
                if (platform, theme) not in pairs:
                    pairs.append((platform, theme))
    os.makedirs(options.out, exist_ok=True)

    runs = []
    if options.capture:
        for platform, theme in pairs:
            code = run_capture(options, index_path, header.get("font"), platform, theme)
            if code == CAPTURE_WRONG_SCREEN:
                # Nothing it could capture would be comparable, so no capture is reported and
                # the summary of an earlier run does not stay as if it were this one's.
                for name in ("report.json", "report.md"):
                    if os.path.exists(os.path.join(options.out, name)):
                        os.remove(os.path.join(options.out, name))
                print(f"compare.py: the capture program stopped with exit code {code} for "
                      f"{platform} {theme}: the screen's device pixel ratio is wrong (see its "
                      "message above); nothing was compared", file=sys.stderr)
                return 1
            runs.append({"platform": platform, "theme": theme, "exit_code": code})

    statuses = {}  # (platform, theme) -> {(scene, state): (status, message)} or an error text
    for platform, theme in pairs:
        name = f"captures.{platform}.{theme}.json"
        try:
            statuses[(platform, theme)] = read_captures(
                os.path.join(options.out, name), platform, theme)
        except FileNotFoundError:
            statuses[(platform, theme)] = f"{NO_RESULT} (no {name})"
        except (OSError, ValueError) as error:
            statuses[(platform, theme)] = str(error)

    entries = []
    for scene in scenes:
        for state in scene.states:
            for platform in scene.platforms:
                for theme in scene.themes:
                    name = capture_name(scene.id, state, platform, theme)
                    known = statuses[(platform, theme)]
                    if isinstance(known, str):
                        status, message = "failed", known
                    else:
                        status, message = known.get((scene.id, state), ("failed", NO_RESULT))
                    report = None
                    if status == "captured":
                        try:
                            verdict, worst = compare_capture(
                                _below(options.reference, name), _below(options.out, name),
                                scene.tolerances, options.measures_only)
                            report = f"{name}/report.json"
                        except (OSError, ValueError) as error:
                            verdict, worst = "failed", str(error)
                    elif status == "not-implemented":
                        verdict, worst = "not-implemented", message
                    elif status == "failed":
                        verdict, worst = "failed", message or "the capture program reported a failure"
                    elif status == "skipped":
                        verdict, worst = "failed", f"skipped: {message}"
                    else:
                        verdict, worst = "failed", f"unknown status {status!r} in the result list"
                    entries.append({"scene": scene.id, "state": state, "platform": platform,
                                    "theme": theme, "verdict": verdict, "worst": worst,
                                    "report": report,
                                    "overrides": dict(scene.tolerances.overrides),
                                    "reason": scene.tolerances.reason})
                    print(f"{scene.id} {state} {platform} {theme}  {verdict}  {worst}".rstrip())

    for scene_id in unreferenced:
        worst = "no reference: the Qt scene has no entry in index.json"
        entries.append({"scene": scene_id, "state": "-", "platform": "-", "theme": "-",
                        "verdict": "failed", "worst": worst, "report": None,
                        "overrides": {}, "reason": None})
        print(f"{scene_id} - - -  failed  {worst}")

    failing = {"deviation", "failed"} | ({"not-implemented"} if options.strict else set())
    passed = (not any(entry["verdict"] in failing for entry in entries)
              and all(run["exit_code"] == 0 for run in runs))
    totals_line = write_summary(options, header, entries, runs, passed)
    print()
    for run in runs:
        if run["exit_code"] != 0:
            print(f"the capture program ended with exit code {run['exit_code']} "
                  f"for {run['platform']} {run['theme']}")
    print(totals_line)
    print(f"{'passed' if passed else 'FAILED'}; summary in "
          f"{os.path.join(options.out, 'report.md')}")
    return 0 if passed else 1


def main(arguments=None):
    options = parse_arguments(arguments)
    try:
        return run(options)
    except UsageError as error:
        print(f"compare.py: error: {error}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    sys.exit(main())
