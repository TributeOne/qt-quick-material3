# SPDX-License-Identifier: BSD-3-Clause
"""Measure files: the rectangles of a scene's parts, and their comparison.

A measure file (schema 1) is written next to each picture, by the reference side and by the Qt
side alike:

  {"schema": 1, "scene": "filled_button/label", "state": "enabled", "platform": "macos",
   "theme": "light", "font": "roboto", "size": [240, 120], "dpr": 3,
   "parts": {"container": {"kind": "surface", "rect": [x, y, w, h]},
             "label": {"kind": "text", "rect": [x, y, w, h], "baseline": y},
             "icon": {"kind": "icon", "rect": [x, y, w, h]}}}

Rects are logical pixels relative to the scene's top left corner. "kind" is surface, text or
icon. "baseline" is allowed for text only and optional. "font" is roboto or system and counts
as roboto when absent. Unknown keys are ignored, so a file may carry more (for example "source").

Usage:
  from m3compare.measures import load_measures, compare_measures
  results = compare_measures(load_measures("ref.json"), load_measures("qt.json"))
  ok = all(result.passed for result in results)

compare_measures returns one PartResult per identity field that differs (scene, state, platform,
theme, font, size, dpr), one per part of the reference, and one per part only the candidate has.
The comparison is inside the limits only when every result has passed.
"""

import json
import math
from dataclasses import dataclass
from typing import NamedTuple, Optional

SCHEMA = 1
KINDS = ("surface", "text", "icon")
FONTS = ("roboto", "system")
DEFAULT_FONT = "roboto"
IDENTITY_FIELDS = ("scene", "state", "platform", "theme", "font", "size", "dpr")
# Slack for the float noise of sums such as 96.0 + 0.5; far below anything a renderer reports.
_EPSILON = 1e-9


class Rect(NamedTuple):
    """Logical pixels relative to the scene's top left corner."""

    x: float
    y: float
    w: float
    h: float


@dataclass(frozen=True)
class Part:
    name: str
    kind: str
    rect: Rect
    baseline: Optional[float] = None  # text only: y of the baseline, like rect.y


@dataclass(frozen=True)
class Measures:
    scene: str
    state: str
    platform: str
    theme: str
    font: str
    size: tuple  # (width, height) in logical pixels
    dpr: float
    parts: dict  # name -> Part, in the file's order


@dataclass(frozen=True)
class MeasureTolerances:
    """Limits in logical pixels; a deviation equal to its limit is inside."""

    rect: float = 0.5  # x, y, w, h of surfaces and icons; x, y, h of text
    baseline: float = 0.5
    text_width_min: float = 1.0  # text width: max(text_width_min,
    text_width_ratio: float = 0.02  # text_width_ratio * reference width)


@dataclass(frozen=True)
class PartResult:
    """The outcome for one part, or for one identity field (then name is "").

    status: "ok" or "deviation" (compared; field, deviation and limit are those of the field
    that is worst against its limit, that is the one with the largest deviation / limit),
    "missing" (not in the candidate), "kind" (kinds differ), "identity" (field names the identity
    field that differs), "extra" (only in the candidate; passes).
    """

    name: str
    passed: bool
    status: str
    field: Optional[str] = None
    deviation: Optional[float] = None
    limit: Optional[float] = None
    message: str = ""


def _number(value):
    return (isinstance(value, (int, float)) and not isinstance(value, bool)
            and math.isfinite(value))


def _fail(source, field, problem):
    raise ValueError(f"{source}: {field}: {problem}")


def _text(data, field, source):
    if field not in data:
        _fail(source, field, "missing")
    value = data[field]
    if not isinstance(value, str) or not value:
        _fail(source, field, f"expected a non-empty string, got {value!r}")
    return value


def _part(name, data, source):
    field = f"parts.{name}"
    if not isinstance(data, dict):
        _fail(source, field, f"expected an object, got {data!r}")
    kind = data.get("kind")
    if kind not in KINDS:
        _fail(source, f"{field}.kind", f"expected one of {', '.join(KINDS)}, got {kind!r}")
    rect = data.get("rect")
    if not isinstance(rect, list) or len(rect) != 4 or not all(_number(v) for v in rect):
        _fail(source, f"{field}.rect", f"expected [x, y, w, h] as numbers, got {rect!r}")
    if rect[2] < 0 or rect[3] < 0:
        _fail(source, f"{field}.rect", f"negative width or height in {rect!r}")
    baseline = data.get("baseline")
    if baseline is not None:
        if kind != "text":
            _fail(source, f"{field}.baseline", f"only text has a baseline, this is {kind}")
        if not _number(baseline):
            _fail(source, f"{field}.baseline", f"expected a number, got {baseline!r}")
        baseline = float(baseline)
    return Part(name, kind, Rect(*(float(v) for v in rect)), baseline)


def parse_measures(data, source="<measures>"):
    """Validates the decoded JSON of a measure file; `source` names it in error messages."""
    if not isinstance(data, dict):
        _fail(source, "top level", f"expected an object, got {type(data).__name__}")
    if "schema" not in data:
        _fail(source, "schema", "missing")
    if data["schema"] != SCHEMA or isinstance(data["schema"], bool):
        _fail(source, "schema", f"expected {SCHEMA}, got {data['schema']!r}")
    texts = {field: _text(data, field, source)
             for field in ("scene", "state", "platform", "theme")}
    font = data.get("font", DEFAULT_FONT)
    if font not in FONTS:
        _fail(source, "font", f"expected one of {', '.join(FONTS)}, got {font!r}")
    if "size" not in data:
        _fail(source, "size", "missing")
    size = data["size"]
    if (not isinstance(size, list) or len(size) != 2
            or not all(_number(v) and v > 0 for v in size)):
        _fail(source, "size", f"expected [width, height] as positive numbers, got {size!r}")
    if "dpr" not in data:
        _fail(source, "dpr", "missing")
    dpr = data["dpr"]
    if not _number(dpr) or dpr <= 0:
        _fail(source, "dpr", f"expected a positive number, got {dpr!r}")
    if "parts" not in data:
        _fail(source, "parts", "missing")
    if not isinstance(data["parts"], dict):
        _fail(source, "parts", f"expected an object, got {data['parts']!r}")
    parts = {name: _part(name, part, source) for name, part in data["parts"].items()}
    return Measures(font=font, size=tuple(size), dpr=dpr, parts=parts, **texts)


def load_measures(path):
    """Reads and validates a measure file; ValueError names the file and the field."""
    with open(path, "r", encoding="utf-8") as handle:
        try:
            data = json.load(handle)
        except ValueError as error:
            raise ValueError(f"{path}: no valid JSON: {error}") from None
    return parse_measures(data, source=str(path))


def _compare_part(reference, candidate, tolerances):
    checks = []  # (field, deviation, limit)
    for field in ("x", "y", "w", "h"):
        limit = tolerances.rect
        if field == "w" and reference.kind == "text":
            limit = max(tolerances.text_width_min,
                        tolerances.text_width_ratio * reference.rect.w)
        deviation = abs(getattr(candidate.rect, field) - getattr(reference.rect, field))
        checks.append((field, deviation, limit))
    message = ""
    if reference.baseline is not None and candidate.baseline is not None:
        checks.append(("baseline", abs(candidate.baseline - reference.baseline),
                       tolerances.baseline))
    elif reference.baseline is not None or candidate.baseline is not None:
        side = "candidate" if reference.baseline is not None else "reference"
        message = f"baseline not compared, the {side} has none"
    passed = all(deviation <= limit + _EPSILON for _, deviation, limit in checks)

    def severity(check):
        _, deviation, limit = check
        if limit > 0:
            return deviation / limit
        return math.inf if deviation > 0 else 0.0

    field, deviation, limit = max(checks, key=severity)
    if not passed:
        message = f"{field} off by {deviation:.3f}, limit {limit:.3f}"
    return PartResult(reference.name, passed, "ok" if passed else "deviation", field,
                      deviation, limit, message)


def compare_measures(reference, candidate, tolerances=None):
    """Compares the candidate's measures with the reference's; returns a list of PartResult.

    - Each identity field (scene, state, platform, theme, font, size, dpr) that differs gives
      one failed result with an empty name and status "identity". The parts are compared anyway.
    - Each part of the reference gives one result, in the reference's order: "missing" when the
      candidate lacks it, "kind" when the kinds differ, otherwise "ok" or "deviation" from the
      tolerances. Surfaces and icons: x, y, w, h within `rect`. Text: x, y, h within `rect`, the
      width within max(text_width_min, text_width_ratio * reference width), the baseline within
      `baseline` when both sides have one (when only one side has it, it is not compared and the
      result's message says so).
    - Each part only the candidate has gives one passed result with status "extra".
    """
    tolerances = tolerances or MeasureTolerances()
    results = []
    for field in IDENTITY_FIELDS:
        ours, theirs = getattr(reference, field), getattr(candidate, field)
        if ours != theirs:
            results.append(PartResult(
                "", False, "identity", field,
                message=f"{field}: reference {ours!r}, candidate {theirs!r}"))
    for name, part in reference.parts.items():
        other = candidate.parts.get(name)
        if other is None:
            results.append(PartResult(name, False, "missing",
                                      message="part is missing in the candidate"))
        elif other.kind != part.kind:
            results.append(PartResult(
                name, False, "kind", "kind",
                message=f"kind: reference {part.kind}, candidate {other.kind}"))
        else:
            results.append(_compare_part(part, other, tolerances))
    for name in candidate.parts:
        if name not in reference.parts:
            results.append(PartResult(name, True, "extra",
                                      message="part exists only in the candidate"))
    return results
