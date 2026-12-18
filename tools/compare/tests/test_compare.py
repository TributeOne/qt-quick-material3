# SPDX-License-Identifier: BSD-3-Clause
"""End to end tests of compare.py on a tiny reference tree and candidate tree, without Qt."""

import contextlib
import io
import json
import os
import stat
import subprocess
import sys
import tempfile
import unittest

import compare
from m3compare.png import Image, read_png, write_png
from m3compare.pixels import DIFF_COLOR

WHITE = (255, 255, 255, 255)
BLACK = (0, 0, 0, 255)
BLUE = (30, 60, 200, 255)
GREEN = (30, 160, 60, 255)
GREY = (90, 90, 90, 255)
HERE = os.path.dirname(os.path.abspath(__file__))


def picture(container=BLUE, glyph=(26, 34), ink=BLACK, corner=None):
    """80 x 40 device pixels: a container, a glyph bar in the label's box, maybe a corner block."""
    image = Image.filled(80, 40, WHITE)

    def fill(x0, y0, x1, y1, color):
        for y in range(y0, y1):
            for x in range(x0, x1):
                image.put(x, y, color)

    fill(8, 8, 72, 32, container)
    if glyph:
        fill(glyph[0], 14, glyph[1], 26, ink)
    if corner:
        fill(0, 0, 8, 8, corner)
    return image


def measures(scene, state="enabled", platform="macos", theme="light", container_x=4.0,
             label_x=10.0, label=True):
    parts = {"container": {"kind": "surface", "rect": [container_x, 4.0, 32.0, 12.0]}}
    if label:
        parts["label"] = {"kind": "text", "rect": [label_x, 6.0, 20.0, 8.0], "baseline": 12.0}
    return {"schema": 1, "scene": scene, "state": state, "platform": platform, "theme": theme,
            "font": "roboto", "size": [40, 20], "dpr": 2, "parts": parts}


class Tree:
    """A reference tree and an out tree in a temporary directory."""

    def __init__(self, root):
        self.root = root
        self.reference = os.path.join(root, "reference")
        self.out = os.path.join(root, "out")
        self.scenes = []
        self.statuses = {}  # (platform, theme) -> list of capture entries
        os.makedirs(self.reference)
        os.makedirs(self.out)

    def add(self, scene, candidate=None, status="captured", message=None, tolerance=None,
            states=("enabled",), themes=("light",), reference=None, mention=True,
            candidate_measures=None, platform="macos"):
        """One scene. `candidate` and `reference` are pictures; `candidate_measures` are keyword
        arguments for measures() of the candidate."""
        entry = {"id": scene, "size": [40, 20], "states": list(states), "platforms": [platform],
                 "themes": list(themes)}
        if tolerance is not None:
            entry["tolerance"] = tolerance
        self.scenes.append(entry)
        for state in states:
            for theme in themes:
                name = f"{scene}.{state}.{platform}.{theme}"
                base = os.path.join(self.reference, *name.split("/"))
                os.makedirs(os.path.dirname(base), exist_ok=True)
                write_png(base + ".png", reference or picture())
                with open(base + ".json", "w", encoding="utf-8") as handle:
                    json.dump(dict(measures(scene, state, platform, theme), source={"x": 1}),
                              handle)
                if mention:
                    capture = {"scene": scene, "state": state, "status": status}
                    if message:
                        capture["message"] = message
                    self.statuses.setdefault((platform, theme), []).append(capture)
                if status == "captured" and mention:
                    folder = os.path.join(self.out, *name.split("/"))
                    os.makedirs(folder)
                    write_png(os.path.join(folder, "qt.png"), candidate or picture())
                    with open(os.path.join(folder, "qt.json"), "w", encoding="utf-8") as handle:
                        json.dump(measures(scene, state, platform, theme,
                                           **(candidate_measures or {})), handle)

    def write(self):
        with open(os.path.join(self.reference, "index.json"), "w", encoding="utf-8") as handle:
            json.dump({"schema": 1, "dpr": 2, "font": "roboto", "source": {"x": 1},
                       "scenes": self.scenes}, handle)
        for (platform, theme), captures in self.statuses.items():
            path = os.path.join(self.out, f"captures.{platform}.{theme}.json")
            with open(path, "w", encoding="utf-8") as handle:
                json.dump({"schema": 1, "platform": platform, "theme": theme,
                           "captures": captures}, handle)

    def folder(self, scene, state="enabled", theme="light", platform="macos"):
        return os.path.join(self.out, *f"{scene}.{state}.{platform}.{theme}".split("/"))

    def report(self, scene, state="enabled", theme="light", platform="macos"):
        with open(os.path.join(self.folder(scene, state, theme, platform), "report.json"),
                  encoding="utf-8") as handle:
            return json.load(handle)

    def summary(self):
        with open(os.path.join(self.out, "report.json"), encoding="utf-8") as handle:
            return json.load(handle)

    def run(self, *arguments):
        """Runs compare.main on this tree; returns (exit code, console text)."""
        self.write()
        stdout, stderr = io.StringIO(), io.StringIO()
        if "--scenes" not in arguments:
            # never the repository's own scenes: a run with --capture lists every Qt scene that
            # index.json lacks
            arguments = ("--scenes", os.path.join(self.root, "scenes"), *arguments)
        with contextlib.redirect_stdout(stdout), contextlib.redirect_stderr(stderr):
            code = compare.main(["--reference", self.reference, "--out", self.out, *arguments])
        return code, stdout.getvalue() + stderr.getvalue()


class TreeTest(unittest.TestCase):
    def setUp(self):
        self.dir = tempfile.TemporaryDirectory()
        self.addCleanup(self.dir.cleanup)
        self.tree = Tree(self.dir.name)

    def line(self, text, scene):
        lines = [line for line in text.splitlines() if line.startswith(scene + " ")]
        self.assertEqual(len(lines), 1, text)
        return lines[0]


class DefaultsTest(unittest.TestCase):
    def test_defaults_are_relative_to_the_repository_root(self):
        root = os.path.dirname(os.path.dirname(os.path.dirname(HERE)))
        options = compare.parse_arguments([])
        self.assertEqual(options.reference, os.path.join(root, "tools", "golden", "reference"))
        self.assertEqual(options.scenes, os.path.join(root, "tools", "compare", "scenes"))
        self.assertEqual(options.font_dir, os.path.join(root, "tools", "golden", "fonts"))
        self.assertEqual(options.out, os.path.join(root, "tools", "compare", "out"))
        self.assertIsNone(options.capture)
        self.assertIsNone(options.only)
        self.assertFalse(options.measures_only)
        self.assertFalse(options.strict)

    def test_the_manual_names_every_option(self):
        for option in ("--capture", "--reference", "--scenes", "--font-dir", "--out", "--only",
                       "--measures-only", "--strict"):
            self.assertIn(option, compare.__doc__)


class VerdictTest(TreeTest):
    def test_passing_capture(self):
        self.tree.add("ok/plain")
        code, text = self.tree.run()
        self.assertEqual(code, 0, text)
        line = self.line(text, "ok/plain")
        for word in ("enabled", "macos", "light", "passed"):
            self.assertIn(word, line)
        report = self.tree.report("ok/plain")
        self.assertEqual(report["schema"], 1)
        self.assertEqual(report["verdict"], "passed")
        self.assertEqual(
            {key: report[key] for key in ("scene", "state", "platform", "theme", "font", "size",
                                          "dpr")},
            {"scene": "ok/plain", "state": "enabled", "platform": "macos", "theme": "light",
             "font": "roboto", "size": [40, 20], "dpr": 2})
        self.assertEqual(report["measures"]["parts"]["container"],
                         {"status": "ok", "passed": True, "field": "x", "deviation": 0.0,
                          "limit": 0.5, "message": ""})
        self.assertEqual(report["measures"]["identity"], [])
        self.assertTrue(report["measures"]["passed"])
        self.assertEqual(report["pixels"],
                         {"passed": True, "counted": 3200 - 640, "different": 0, "ratio": 0.0,
                          "limit": 0.005, "max_delta": 0, "mean_delta": 0.0, "message": ""})
        label = report["coverage"]["label"]
        self.assertTrue(label["passed"])
        self.assertEqual(label["ink_ratio_delta"], 0.0)
        self.assertEqual(label["reference"]["pixels"], 640)
        self.assertEqual(label["reference"]["ink_ratio"], 96 / 640)
        self.assertEqual(label["reference"]["background"], list(BLUE))
        self.assertEqual(report["tolerances"]["pixels"],
                         {"channel": 8, "neighborhood": 1, "max_ratio": 0.005})
        self.assertEqual(report["tolerances"]["measures"]["rect"], 0.5)
        self.assertEqual(report["tolerances"]["coverage"]["ink_ratio"], 0.08)
        self.assertEqual(report["tolerances"]["overrides"], {})
        self.assertIsNone(report["tolerances"]["reason"])
        diff = read_png(os.path.join(self.tree.folder("ok/plain"), "diff.png"))
        self.assertEqual((diff.width, diff.height), (80, 40))

    def test_rect_deviation(self):
        self.tree.add("dev/rect", candidate_measures={"container_x": 6.0})
        code, text = self.tree.run()
        self.assertEqual(code, 1, text)
        line = self.line(text, "dev/rect")
        self.assertIn("deviation", line)
        self.assertIn("container.x", line)
        self.assertIn("2.00", line)
        report = self.tree.report("dev/rect")
        self.assertEqual(report["verdict"], "deviation")
        self.assertEqual(report["measures"]["parts"]["container"]["status"], "deviation")
        self.assertEqual(report["measures"]["parts"]["container"]["deviation"], 2.0)
        self.assertFalse(report["measures"]["passed"])
        self.assertTrue(report["pixels"]["passed"])

    def test_pixel_deviation(self):
        self.tree.add("dev/pixels", candidate=picture(container=GREEN))
        code, text = self.tree.run()
        self.assertEqual(code, 1, text)
        line = self.line(text, "dev/pixels")
        self.assertIn("deviation", line)
        self.assertIn("pixels", line)
        report = self.tree.report("dev/pixels")
        self.assertEqual(report["verdict"], "deviation")
        self.assertTrue(report["measures"]["passed"])
        self.assertEqual(report["pixels"]["different"], 64 * 24 - 640)
        self.assertEqual(report["pixels"]["ratio"], (64 * 24 - 640) / 2560)
        self.assertFalse(report["pixels"]["passed"])
        diff = read_png(os.path.join(self.tree.folder("dev/pixels"), "diff.png"))
        self.assertEqual(diff.pixel(10, 10), DIFF_COLOR)
        self.assertNotEqual(diff.pixel(2, 2), DIFF_COLOR)
        self.assertNotEqual(diff.pixel(30, 20), DIFF_COLOR)  # masked

    def test_text_difference_inside_the_masks_passes(self):
        # another rasterization of the glyph, and the candidate's box 0.4 lp further right
        self.tree.add("text/masked", candidate=picture(glyph=(27, 36), ink=(20, 20, 20, 255)),
                      candidate_measures={"label_x": 10.4})
        code, text = self.tree.run()
        self.assertEqual(code, 0, text)
        report = self.tree.report("text/masked")
        self.assertEqual(report["verdict"], "passed")
        self.assertEqual(report["pixels"]["different"], 0)
        # masked: the reference's box 20..60 and the candidate's 20..61, rows 12..28
        self.assertEqual(report["pixels"]["counted"], 3200 - 41 * 16)
        label = report["coverage"]["label"]
        self.assertTrue(label["passed"])
        self.assertEqual(label["reference"]["pixels"], 640)
        self.assertEqual(label["candidate"]["pixels"], 41 * 16)  # its own rect
        self.assertGreater(label["ink_ratio_delta"], 0.0)

    def test_coverage_failure(self):
        self.tree.add("text/coverage", candidate=picture(glyph=None))
        code, text = self.tree.run()
        self.assertEqual(code, 1, text)
        line = self.line(text, "text/coverage")
        self.assertIn("deviation", line)
        self.assertIn("label", line)
        report = self.tree.report("text/coverage")
        self.assertEqual(report["verdict"], "deviation")
        self.assertTrue(report["pixels"]["passed"])
        self.assertTrue(report["measures"]["passed"])
        self.assertFalse(report["coverage"]["label"]["passed"])
        self.assertEqual(report["coverage"]["label"]["ink_ratio_delta"], 96 / 640)

    def test_missing_part_and_picture_of_another_size(self):
        self.tree.add("dev/part", candidate_measures={"label": False})
        self.tree.add("dev/size", candidate=Image.filled(80, 44, WHITE))
        code, text = self.tree.run()
        self.assertEqual(code, 1)
        self.assertIn("label", self.line(text, "dev/part"))
        self.assertEqual(self.tree.report("dev/part")["measures"]["parts"]["label"]["status"],
                         "missing")
        self.assertNotIn("label", self.tree.report("dev/part")["coverage"])
        self.assertIn("80 x 44", self.line(text, "dev/size"))
        self.assertFalse(os.path.exists(os.path.join(self.tree.folder("dev/size"), "diff.png")))

    def test_measures_only(self):
        self.tree.add("dev/pixels", candidate=picture(container=GREEN))
        self.tree.add("dev/rect", candidate_measures={"container_x": 6.0})
        code, text = self.tree.run("--measures-only")
        self.assertEqual(code, 1)
        self.assertIn("passed", self.line(text, "dev/pixels"))
        self.assertIn("deviation", self.line(text, "dev/rect"))
        report = self.tree.report("dev/pixels")
        self.assertIsNone(report["pixels"])
        self.assertEqual(report["coverage"], {})
        self.assertFalse(os.path.exists(os.path.join(self.tree.folder("dev/pixels"), "diff.png")))
        self.assertTrue(self.tree.summary()["measures_only"])

    def test_measures_only_needs_no_pictures(self):
        self.tree.add("ok/plain")
        os.remove(os.path.join(self.tree.folder("ok/plain"), "qt.png"))
        code, text = self.tree.run("--measures-only")
        self.assertEqual(code, 0, text)


class StatusTest(TreeTest):
    def test_capture_the_program_did_not_mention_fails(self):
        self.tree.add("ok/plain")
        self.tree.add("gone/missing", mention=False)
        code, text = self.tree.run()
        self.assertEqual(code, 1)
        line = self.line(text, "gone/missing")
        self.assertIn("failed", line)
        self.assertIn("no result", line)
        self.assertIn("passed", self.line(text, "ok/plain"))

    def test_no_captures_file_at_all_fails(self):
        self.tree.add("gone/missing", mention=False)
        code, text = self.tree.run()
        self.assertEqual(code, 1)
        self.assertIn("no result", self.line(text, "gone/missing"))

    def test_captured_without_its_files_fails(self):
        self.tree.add("gone/files")
        os.remove(os.path.join(self.tree.folder("gone/files"), "qt.json"))
        code, text = self.tree.run()
        self.assertEqual(code, 1)
        line = self.line(text, "gone/files")
        self.assertIn("failed", line)
        self.assertIn("qt.json", line)

    def test_broken_candidate_measures_fail(self):
        self.tree.add("gone/broken")
        with open(os.path.join(self.tree.folder("gone/broken"), "qt.json"), "w") as handle:
            handle.write('{"schema": 1}')
        code, text = self.tree.run()
        self.assertEqual(code, 1)
        self.assertIn("failed", self.line(text, "gone/broken"))

    def test_failed_capture_fails_with_its_message(self):
        self.tree.add("bad/crash", status="failed", message="QML component is not ready")
        code, text = self.tree.run()
        self.assertEqual(code, 1)
        line = self.line(text, "bad/crash")
        self.assertIn("failed", line)
        self.assertIn("QML component is not ready", line)

    def test_unknown_status_fails(self):
        self.tree.add("bad/status", status="postponed")
        code, text = self.tree.run()
        self.assertEqual(code, 1)
        self.assertIn("postponed", self.line(text, "bad/status"))

    def test_skipped_fails_with_its_reason(self):
        # a scene that needs the clipboard, which the capture program could not put back
        self.tree.add("ok/plain")
        self.tree.add("text/clipboard", status="skipped", message="the clipboard is left alone")
        code, text = self.tree.run()
        self.assertEqual(code, 1)
        line = self.line(text, "text/clipboard")
        self.assertIn("failed", line)
        self.assertIn("skipped: the clipboard is left alone", line)

    def test_not_implemented_is_listed_and_does_not_fail(self):
        self.tree.add("ok/plain")
        self.tree.add("todo/later", status="not-implemented")
        code, text = self.tree.run()
        self.assertEqual(code, 0, text)
        self.assertIn("not-implemented", self.line(text, "todo/later"))
        summary = self.tree.summary()
        self.assertTrue(summary["passed"])
        self.assertEqual(summary["totals"],
                         {"passed": 1, "deviation": 0, "not-implemented": 1, "failed": 0})

    def test_not_implemented_fails_with_strict(self):
        self.tree.add("ok/plain")
        self.tree.add("todo/later", status="not-implemented")
        code, text = self.tree.run("--strict")
        self.assertEqual(code, 1)
        self.assertIn("not-implemented", self.line(text, "todo/later"))
        self.assertFalse(self.tree.summary()["passed"])
        self.assertTrue(self.tree.summary()["strict"])

    def test_every_platform_name_is_taken_as_it_is(self):
        # nothing enumerates the platforms: ios, macos, android, linux or a later one
        for platform in ("ios", "macos", "android", "linux"):
            self.tree.add(f"ok/{platform}", platform=platform)
        self.tree.add("dev/linux", platform="linux", candidate_measures={"container_x": 6.0})
        code, text = self.tree.run()
        self.assertEqual(code, 1, text)
        for platform in ("ios", "macos", "android", "linux"):
            line = self.line(text, f"ok/{platform}")
            self.assertIn(f" {platform} light  passed", line)
            report = self.tree.report(f"ok/{platform}", platform=platform)
            self.assertEqual((report["platform"], report["verdict"]), (platform, "passed"))
        self.assertIn(" linux light  deviation", self.line(text, "dev/linux"))
        self.assertEqual(self.tree.summary()["totals"],
                         {"passed": 4, "deviation": 1, "not-implemented": 0, "failed": 0})

    def test_linux_platform_does_not_pass_as_another_one(self):
        self.tree.add("ok/plain", platform="linux")
        self.tree.write()
        path = os.path.join(self.tree.folder("ok/plain", platform="linux"), "qt.json")
        with open(path, encoding="utf-8") as handle:
            data = json.load(handle)
        data["platform"] = "macos"
        with open(path, "w", encoding="utf-8") as handle:
            json.dump(data, handle)
        code, text = self.tree.run()
        self.assertEqual(code, 1)
        self.assertIn("platform", self.line(text, "ok/plain"))

    def test_missing_reference_file_fails(self):
        self.tree.add("ok/plain")
        os.remove(os.path.join(self.tree.reference, "ok", "plain.enabled.macos.light.png"))
        code, text = self.tree.run()
        self.assertEqual(code, 1)
        self.assertIn("failed", self.line(text, "ok/plain"))

    def test_states_and_themes_are_all_expected(self):
        self.tree.add("ink/well", states=("enabled", "pressed-0050"), themes=("light", "dark"))
        code, text = self.tree.run()
        self.assertEqual(code, 0, text)
        lines = [line for line in text.splitlines() if line.startswith("ink/well ")]
        self.assertEqual(len(lines), 4)
        self.assertEqual(self.tree.summary()["totals"]["passed"], 4)
        self.assertEqual(self.tree.report("ink/well", "pressed-0050", "dark")["theme"], "dark")
        # without the dark results, those two fail
        os.remove(os.path.join(self.tree.out, "captures.macos.dark.json"))
        del self.tree.statuses[("macos", "dark")]
        code, text = self.tree.run()
        self.assertEqual(code, 1)
        self.assertEqual(self.tree.summary()["totals"]["failed"], 2)

    def test_captures_file_for_another_theme_is_refused(self):
        self.tree.add("ok/plain")
        self.tree.write()
        path = os.path.join(self.tree.out, "captures.macos.light.json")
        with open(path, encoding="utf-8") as handle:
            data = json.load(handle)
        data["theme"] = "dark"
        self.tree.statuses.clear()
        with open(path, "w", encoding="utf-8") as handle:
            json.dump(data, handle)
        code, text = self.tree.run()
        self.assertEqual(code, 1)
        self.assertIn("failed", self.line(text, "ok/plain"))
        self.assertIn("theme", self.line(text, "ok/plain"))


class SelectionAndSummaryTest(TreeTest):
    def test_only_selects_scenes_by_glob(self):
        self.tree.add("ok/plain")
        self.tree.add("dev/rect", candidate_measures={"container_x": 6.0})
        code, text = self.tree.run("--only", "ok/*")
        self.assertEqual(code, 0, text)
        self.assertNotIn("dev/rect", text)
        self.assertEqual(len(self.tree.summary()["captures"]), 1)
        self.assertEqual(self.tree.summary()["only"], "ok/*")

    def test_only_without_a_match_is_an_error(self):
        self.tree.add("ok/plain")
        code, text = self.tree.run("--only", "nothing/*")
        self.assertEqual(code, 2)
        self.assertIn("nothing/*", text)

    def test_summary_files(self):
        self.tree.add("ok/plain")
        self.tree.add("dev/rect", candidate_measures={"container_x": 6.0})
        self.tree.add("todo/later", status="not-implemented")
        self.tree.add("gone/missing", mention=False)
        code, text = self.tree.run()
        self.assertEqual(code, 1)
        self.assertIn("1 passed, 1 deviation, 1 not-implemented, 1 failed", text)
        summary = self.tree.summary()
        self.assertEqual(summary["schema"], 1)
        self.assertFalse(summary["passed"])
        self.assertEqual(summary["totals"],
                         {"passed": 1, "deviation": 1, "not-implemented": 1, "failed": 1})
        self.assertEqual(summary["reference"], {"dpr": 2, "font": "roboto", "source": {"x": 1}})
        self.assertEqual([entry["scene"] for entry in summary["captures"]],
                         ["ok/plain", "dev/rect", "todo/later", "gone/missing"])
        rect = summary["captures"][1]
        self.assertEqual(
            {key: rect[key] for key in ("state", "platform", "theme", "verdict", "report")},
            {"state": "enabled", "platform": "macos", "theme": "light", "verdict": "deviation",
             "report": "dev/rect.enabled.macos.light/report.json"})
        self.assertIn("container.x", rect["worst"])
        self.assertIsNone(summary["captures"][3]["report"])
        with open(os.path.join(self.tree.out, "report.md"), encoding="utf-8") as handle:
            markdown = handle.read()
        self.assertIn("1 passed, 1 deviation, 1 not-implemented, 1 failed", markdown)
        for scene in ("ok/plain", "dev/rect", "todo/later", "gone/missing"):
            self.assertIn(scene, markdown)
        self.assertIn("container.x", markdown)

    def test_broken_index_is_an_error(self):
        self.tree.write()
        with open(os.path.join(self.tree.reference, "index.json"), "w") as handle:
            handle.write('{"schema": 2, "scenes": []}')
        stderr = io.StringIO()
        with contextlib.redirect_stderr(stderr), contextlib.redirect_stdout(io.StringIO()):
            code = compare.main(["--reference", self.tree.reference, "--out", self.tree.out])
        self.assertEqual(code, 2)
        self.assertIn("schema", stderr.getvalue())

    def test_runs_as_a_program(self):
        self.tree.add("ok/plain")
        self.tree.write()
        script = os.path.join(os.path.dirname(HERE), "compare.py")
        command = [sys.executable, "-B", script, "--reference", self.tree.reference,
                   "--out", self.tree.out]
        done = subprocess.run(command, capture_output=True, text=True)
        self.assertEqual(done.returncode, 0, done.stdout + done.stderr)
        self.assertIn("ok/plain", done.stdout)
        self.tree.add("dev/rect", candidate_measures={"container_x": 6.0})
        self.tree.write()
        self.assertEqual(subprocess.run(command, capture_output=True, text=True).returncode, 1)


class OverrideTest(TreeTest):
    def corner(self, tolerance=None):
        # 64 pixels of 2560 differ: 0.025, above the default 0.005
        self.tree.add("elevation/levels", candidate=picture(corner=GREY), tolerance=tolerance)

    def test_without_override_the_scene_deviates(self):
        self.corner()
        code, _ = self.tree.run()
        self.assertEqual(code, 1)
        self.assertEqual(self.tree.report("elevation/levels")["pixels"]["ratio"], 0.025)

    def test_override_with_reason_is_used_and_reported(self):
        self.corner({"max_ratio": 0.05, "reason": "shadow blur differs between renderers"})
        code, text = self.tree.run()
        self.assertEqual(code, 0, text)
        report = self.tree.report("elevation/levels")
        self.assertEqual(report["verdict"], "passed")
        self.assertEqual(report["pixels"]["limit"], 0.05)
        self.assertEqual(report["tolerances"]["pixels"]["max_ratio"], 0.05)
        self.assertEqual(report["tolerances"]["overrides"], {"max_ratio": 0.05})
        self.assertEqual(report["tolerances"]["reason"], "shadow blur differs between renderers")
        with open(os.path.join(self.tree.out, "report.md"), encoding="utf-8") as handle:
            self.assertIn("shadow blur differs between renderers", handle.read())

    def test_override_of_measures_and_coverage(self):
        self.tree.add("dev/rect", candidate_measures={"container_x": 6.0},
                      tolerance={"rect": 2.5, "reason": "known offset"})
        self.tree.add("text/coverage", candidate=picture(glyph=None),
                      tolerance={"ink_ratio": 0.2, "mean_color": 60, "reason": "no glyph yet"})
        code, text = self.tree.run()
        self.assertEqual(code, 0, text)
        self.assertEqual(self.tree.report("dev/rect")["measures"]["parts"]["container"]["limit"],
                         2.5)
        self.assertEqual(self.tree.report("text/coverage")["tolerances"]["coverage"],
                         {"channel": 8, "mean_color": 60, "ink_ratio": 0.2})

    def test_channel_override_applies_to_pixels_and_coverage(self):
        self.tree.add("ok/plain", tolerance={"channel": 12, "neighborhood": 0, "reason": "test"})
        code, text = self.tree.run()
        self.assertEqual(code, 0, text)
        tolerances = self.tree.report("ok/plain")["tolerances"]
        self.assertEqual(tolerances["pixels"]["channel"], 12)
        self.assertEqual(tolerances["pixels"]["neighborhood"], 0)
        self.assertEqual(tolerances["coverage"]["channel"], 12)

    def assert_refused(self, tolerance, *words):
        self.corner(tolerance)
        self.tree.add("ok/plain")
        code, text = self.tree.run()
        self.assertEqual(code, 2, text)
        self.assertIn("elevation/levels", text)
        for word in words:
            self.assertIn(word, text)
        self.assertFalse(os.path.exists(os.path.join(self.tree.out, "report.json")))

    def test_override_without_reason_is_an_error(self):
        self.assert_refused({"max_ratio": 0.05}, "reason")

    def test_override_with_empty_reason_is_an_error(self):
        self.assert_refused({"max_ratio": 0.05, "reason": "  "}, "reason")

    def test_unknown_override_key_is_an_error(self):
        self.assert_refused({"max_ration": 0.05, "reason": "typo"}, "max_ration")

    def test_override_value_must_be_a_number(self):
        self.assert_refused({"max_ratio": "0.05", "reason": "text"}, "max_ratio")
        self.tree = Tree(tempfile.mkdtemp(dir=self.dir.name))
        self.assert_refused({"neighborhood": 1.5, "reason": "fraction"}, "neighborhood")
        self.tree = Tree(tempfile.mkdtemp(dir=self.dir.name))
        self.assert_refused({"rect": -1, "reason": "negative"}, "rect")

    def test_refused_even_when_the_scene_is_not_selected(self):
        self.corner({"max_ratio": 0.05})
        self.tree.add("ok/plain")
        code, _ = self.tree.run("--only", "ok/*")
        self.assertEqual(code, 2)


FAKE_CAPTURE = r'''#!{python}
"""Stands in for the capture program: copies the reference as a perfect candidate."""
import fnmatch, json, os, shutil, sys

arguments = sys.argv[1:]
with open({log!r}, "a", encoding="utf-8") as handle:
    handle.write(json.dumps(arguments) + "\n")
if {silent!r}:
    sys.exit({code!r})
values = {{}}
for position, word in enumerate(arguments):
    if word in ("--index", "--scenes", "--out", "--target-platform", "--theme", "--only",
                "--font-dir"):
        values[word] = arguments[position + 1]
with open(values["--index"], encoding="utf-8") as handle:
    index = json.load(handle)
platform, theme = values["--target-platform"], values["--theme"]
captures = []
for scene in index["scenes"]:
    if platform not in scene["platforms"] or theme not in scene["themes"]:
        continue
    if not fnmatch.fnmatchcase(scene["id"], values.get("--only", "*")):
        continue
    for state in scene["states"]:
        if scene["id"] in {todo!r}:
            captures.append({{"scene": scene["id"], "state": state, "status": "not-implemented"}})
            continue
        name = f"{{scene['id']}}.{{state}}.{{platform}}.{{theme}}"
        source = os.path.join(os.path.dirname(values["--index"]), name)
        folder = os.path.join(values["--out"], name)
        os.makedirs(folder, exist_ok=True)
        shutil.copyfile(source + ".json", os.path.join(folder, "qt.json"))
        if "--measures-only" not in arguments:
            shutil.copyfile(source + ".png", os.path.join(folder, "qt.png"))
        captures.append({{"scene": scene["id"], "state": state, "status": "captured"}})
with open(os.path.join(values["--out"], f"captures.{{platform}}.{{theme}}.json"), "w",
          encoding="utf-8") as handle:
    json.dump({{"schema": 1, "platform": platform, "theme": theme, "captures": captures}}, handle)
sys.exit({code!r})
'''


class CaptureTest(TreeTest):
    def setUp(self):
        super().setUp()
        self.log = os.path.join(self.dir.name, "calls.log")
        # the reference only; the fake program makes the candidates
        self.tree.add("ok/plain", mention=False)
        self.tree.add("ink/well", mention=False, states=("enabled", "pressed-0050"),
                      themes=("light", "dark"))
        self.tree.add("todo/later", mention=False, themes=("dark",))

    def program(self, code=0, silent=False, todo=("todo/later",)):
        path = os.path.join(self.dir.name, "fake_capture")
        with open(path, "w", encoding="utf-8") as handle:
            handle.write(FAKE_CAPTURE.format(python=sys.executable, log=self.log, code=code,
                                             silent=silent, todo=tuple(todo)))
        os.chmod(path, os.stat(path).st_mode | stat.S_IXUSR)
        return path

    def calls(self):
        with open(self.log, encoding="utf-8") as handle:
            return [json.loads(line) for line in handle]

    def test_runs_the_program_once_per_platform_and_theme(self):
        scenes = os.path.join(self.dir.name, "scenes")
        fonts = os.path.join(self.dir.name, "fonts")
        code, text = self.tree.run("--capture", self.program(), "--scenes", scenes,
                                   "--font-dir", fonts)
        self.assertEqual(code, 0, text)
        index = os.path.join(self.tree.reference, "index.json")
        self.assertEqual(self.calls(), [
            ["--index", index, "--scenes", scenes, "--out", self.tree.out,
             "--target-platform", "macos", "--theme", theme, "--font", "roboto",
             "--font-dir", fonts]
            for theme in ("light", "dark")])
        summary = self.tree.summary()
        self.assertEqual(summary["totals"],
                         {"passed": 5, "deviation": 0, "not-implemented": 1, "failed": 0})
        self.assertEqual(summary["capture_runs"],
                         [{"platform": "macos", "theme": "light", "exit_code": 0},
                          {"platform": "macos", "theme": "dark", "exit_code": 0}])
        self.assertEqual(self.tree.report("ink/well", "pressed-0050", "dark")["verdict"], "passed")

    def test_linux_scene_is_captured_with_its_target_platform(self):
        self.tree.add("ok/linux", mention=False, platform="linux")
        code, text = self.tree.run("--capture", self.program(), "--only", "ok/linux")
        self.assertEqual(code, 0, text)
        calls = self.calls()
        self.assertEqual(len(calls), 1)
        self.assertEqual(calls[0][calls[0].index("--target-platform") + 1], "linux")
        self.assertEqual(self.tree.report("ok/linux", platform="linux")["platform"], "linux")
        self.assertTrue(os.path.exists(os.path.join(self.tree.out, "captures.linux.light.json")))

    def test_passes_only_and_measures_only_on(self):
        code, text = self.tree.run("--capture", self.program(), "--only", "ok/*",
                                   "--measures-only")
        self.assertEqual(code, 0, text)
        calls = self.calls()
        self.assertEqual(len(calls), 1)  # ok/plain has the light theme only
        self.assertEqual(calls[0][calls[0].index("--theme") + 1], "light")
        self.assertEqual(calls[0][calls[0].index("--only") + 1], "ok/*")
        # with Qt's own option (one dash), so that no window is needed
        self.assertEqual(calls[0][-3:], ["--measures-only", "-platform", "offscreen"])
        self.assertEqual(self.tree.summary()["totals"]["passed"], 1)

    def test_no_offscreen_platform_when_pictures_are_captured(self):
        code, text = self.tree.run("--capture", self.program())
        self.assertEqual(code, 0, text)
        for call in self.calls():
            self.assertNotIn("-platform", call)
            self.assertNotIn("--platform", call)

    def test_exit_code_2_of_the_program_stops_the_run(self):
        # the screen's device pixel ratio is wrong: no capture is reported at all
        code, _ = self.tree.run("--capture", self.program())
        self.assertEqual(code, 0)
        os.remove(self.log)
        code, text = self.tree.run("--capture", self.program(code=2, silent=True))
        self.assertEqual(code, 1)
        self.assertIn("device pixel ratio", text)
        self.assertEqual(len(self.calls()), 1)  # the dark theme is not even tried
        self.assertEqual([line for line in text.splitlines() if line.startswith("ok/plain ")], [])
        # the summary of the earlier run must not stand as this run's
        self.assertFalse(os.path.exists(os.path.join(self.tree.out, "report.json")))
        self.assertFalse(os.path.exists(os.path.join(self.tree.out, "report.md")))

    def test_strict_fails_on_not_implemented(self):
        code, _ = self.tree.run("--capture", self.program(), "--strict")
        self.assertEqual(code, 1)

    def test_exit_code_of_the_program_fails_the_run(self):
        code, text = self.tree.run("--capture", self.program(code=3))
        self.assertEqual(code, 1)
        self.assertIn("exit code 3", text)
        summary = self.tree.summary()
        self.assertFalse(summary["passed"])
        self.assertEqual(summary["totals"]["failed"], 0)  # the captures themselves were fine
        self.assertEqual(summary["capture_runs"][0]["exit_code"], 3)

    def test_results_of_an_earlier_run_are_not_reused(self):
        code, _ = self.tree.run("--capture", self.program())
        self.assertEqual(code, 0)
        code, text = self.tree.run("--capture", self.program(silent=True))
        self.assertEqual(code, 1)
        self.assertIn("no result", self.line(text, "ok/plain"))
        self.assertEqual(self.tree.summary()["totals"]["failed"], 6)

    def scene_files(self, *names):
        folder = os.path.join(self.dir.name, "qt_scenes")
        for name in names:
            path = os.path.join(folder, *name.split("/"))
            os.makedirs(os.path.dirname(path), exist_ok=True)
            with open(path, "w", encoding="utf-8") as handle:
                handle.write("import QtQuick\nItem {}\n")
        return folder

    def test_qt_scene_without_reference_fails(self):
        scenes = self.scene_files("ok/plain.qml", "ink/well.qml", "todo/later.qml",
                                  "ok/SharedType.qml", "new/no_original.qml")
        code, text = self.tree.run("--capture", self.program(), "--scenes", scenes)
        self.assertEqual(code, 1, text)
        line = self.line(text, "new/no_original")
        self.assertIn("failed", line)
        self.assertIn("no reference", line)
        self.assertNotIn("ok/SharedType", text)
        self.assertIn("passed", self.line(text, "ok/plain"))
        self.assertEqual(self.tree.summary()["totals"]["failed"], 1)

    def test_qt_scene_without_reference_follows_only(self):
        scenes = self.scene_files("ok/plain.qml", "new/no_original.qml")
        code, text = self.tree.run("--capture", self.program(), "--scenes", scenes,
                                   "--only", "ok/*")
        self.assertEqual(code, 0, text)
        self.assertNotIn("new/no_original", text)
        code, text = self.tree.run("--capture", self.program(), "--scenes", scenes,
                                   "--only", "new/*")
        self.assertEqual(code, 1, text)
        self.assertIn("no reference", self.line(text, "new/no_original"))

    def test_program_that_cannot_be_started_is_an_error(self):
        code, text = self.tree.run("--capture", os.path.join(self.dir.name, "no_such_program"))
        self.assertEqual(code, 2)
        self.assertIn("no_such_program", text)


if __name__ == "__main__":
    unittest.main()
