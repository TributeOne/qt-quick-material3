# SPDX-License-Identifier: BSD-3-Clause
"""Series of pictures and track files: the two things a comparison is made from.

A series is one directory per scene and motion scheme, written by the original's side and by
the Qt side alike:

  series.json
      {"scene": "switch/on", "motionScheme": "expressive", "source": "compose",
       "stepMs": 8, "frames": 80, "dpr": 3, "size": [120, 80],
       "parts": {"thumb": {"color": "#FF00FF"}, "track": {"color": "#00FFFF"}}}
  frame_0000.png, frame_0001.png, ...   one picture per step, size * dpr device pixels each

"stepMs" is the animation time between two frames, "frames" the number of pictures (frame 0 is
the state before the trigger), "size" is in logical pixels. A part is found in a picture by its
marker color, a pure color that nothing else in the scene has (measure.py). Other keys (the
original's "versions") are not looked at, and are kept. Two of them say how the scene was
played, and a track carries them to the Qt side, whose capture program reads them:

  "gesture": {"points": [[0, 120, 200], [16, 120, 184], ...]}
      the way of one finger, each point [ms, x, y]: milliseconds of the gesture's own time
      from the touch-down on, the place in logical pixels of the scene. The finger is put
      down at the first point and moved through the others before frame 0, and lifting it
      at the last point is the trigger. At least two points inside the scene, the first
      at 0 ms, each later than the one before it by whole milliseconds.
  "still": true
      the scene is expected to stand still after its trigger (compare.py); true or false.

A track is what was measured in a series: for every part its centre x and y and its width and
height over the frames, in logical pixels, null where the part is not in a frame. A track file
carries every header field of series.json unchanged, and the four lists inside each part:

  {"scene": "switch/on", "motionScheme": "expressive", "source": "compose",
   "stepMs": 8, "frames": 80, "dpr": 3, "size": [120, 80],
   "parts": {"thumb": {"color": "#FF00FF",
                       "x": [...], "y": [...], "width": [...], "height": [...]}},
   "versions": {...}}

So a track describes its scene by itself, and it replaces the pictures of the original, which
are not kept. Numbers are rounded to 0.01.

Usage:
  from m3series.series import load_series, load_track, write_track
  series = load_series("out/switch/on.expressive")     # Series; the frame files exist
  picture = series.read_frame(12)                      # m3compare.png.Image of the right size
  write_track("track.json", track)
  track = load_track("track.json")                     # Track

Everything that does not fit raises ValueError with the file and the field.
"""

import json
import math
import os
import re
from dataclasses import dataclass, field

from m3compare.png import read_png

QUANTITIES = ("x", "y", "width", "height")
HEADER_FILE = "series.json"
PRECISION = 2  # decimal places of the numbers of a track
_COLOR = re.compile(r"#[0-9A-Fa-f]{6}")
_FRAME = re.compile(r"frame_(\d{4})\.png")
_KNOWN = ("scene", "motionScheme", "source", "stepMs", "frames", "dpr", "size", "parts")


def frame_name(index):
    """The file name of frame `index`."""
    return f"frame_{index:04d}.png"


@dataclass(frozen=True)
class Series:
    """The header of a series and where its pictures are."""

    directory: str
    scene: str
    motion_scheme: str
    source: str
    step_ms: float
    frames: int
    dpr: float
    size: tuple  # (width, height) in logical pixels
    parts: dict  # name -> (r, g, b), the marker color; in the file's order
    extra: dict = field(default_factory=dict)  # the header's other fields, as they are

    @property
    def device_size(self):
        """(width, height) of every picture in device pixels."""
        return (round(self.size[0] * self.dpr), round(self.size[1] * self.dpr))

    def frame_path(self, index):
        return os.path.join(self.directory, frame_name(index))

    def read_frame(self, index):
        """The picture of frame `index`; ValueError when it has not the size of the header."""
        path = self.frame_path(index)
        try:
            image = read_png(path)
        except OSError as error:
            raise ValueError(f"{path}: {error.strerror or error}") from None
        if (image.width, image.height) != self.device_size:
            raise ValueError(
                f"{path}: the picture is {image.width} x {image.height}, expected "
                f"{self.device_size[0]} x {self.device_size[1]} (size * dpr of {HEADER_FILE})")
        return image


@dataclass
class Track:
    """What was measured in a series, with the series' header."""

    scene: str
    motion_scheme: str
    source: str
    step_ms: float
    frames: int
    dpr: float
    size: tuple  # (width, height) in logical pixels
    colors: dict  # part name -> (r, g, b), the marker color
    parts: dict  # part name -> {"x": [...], "y": [...], "width": [...], "height": [...]}
    extra: dict = field(default_factory=dict)  # the header's other fields, as they are
    # part name -> the frames in which nothing of the part is more than one step of a channel
    # from the ground (measure.FAINT); parts without such a frame are not in it. Only what is
    # measured from pictures has it: it is not in a track file
    faint: dict = field(default_factory=dict)


def _number(value):
    return (isinstance(value, (int, float)) and not isinstance(value, bool)
            and math.isfinite(value))


def _read_json(path):
    try:
        with open(path, "r", encoding="utf-8") as handle:
            data = json.load(handle)
    except OSError as error:
        raise ValueError(f"{path}: {error.strerror or error}") from None
    except ValueError as error:
        raise ValueError(f"{path}: no valid JSON: {error}") from None
    if not isinstance(data, dict):
        raise ValueError(f"{path}: expected an object at the top level")
    return data


def parse_color(text, where):
    """(r, g, b) of "#RRGGBB"; ValueError names `where`."""
    if not isinstance(text, str) or not _COLOR.fullmatch(text):
        raise ValueError(f"{where}: expected a color as #RRGGBB, got {text!r}")
    return tuple(int(text[offset:offset + 2], 16) for offset in (1, 3, 5))


def format_color(color):
    """"#RRGGBB" of (r, g, b)."""
    return "#%02X%02X%02X" % tuple(color)


def _header(data, path):
    """The header fields both files share, checked: a dict of the fields of Series and Track."""

    def fail(name, expected):
        if name not in data:
            raise ValueError(f"{path}: {name}: missing")
        raise ValueError(f"{path}: {name}: expected {expected}, got {data[name]!r}")

    header = {}
    for key, name in (("scene", "scene"), ("motionScheme", "motion_scheme"),
                      ("source", "source")):
        if not isinstance(data.get(key), str) or not data[key]:
            fail(key, "a non-empty text")
        header[name] = data[key]
    for key, name in (("stepMs", "step_ms"), ("dpr", "dpr")):
        if not _number(data.get(key)) or data[key] <= 0:
            fail(key, "a positive number")
        header[name] = data[key]
    frames = data.get("frames")
    if isinstance(frames, bool) or not isinstance(frames, int) or frames < 1:
        fail("frames", "a whole number of at least 1")
    header["frames"] = frames
    size = data.get("size")
    if (not isinstance(size, list) or len(size) != 2
            or not all(_number(value) and value > 0 for value in size)):
        fail("size", "[width, height] as positive numbers")
    header["size"] = tuple(size)
    parts = data.get("parts")
    if not isinstance(parts, dict) or not parts:
        fail("parts", "an object with at least one part")
    colors = {}
    for name, part in parts.items():
        if not isinstance(part, dict):
            raise ValueError(f"{path}: parts.{name}: expected an object, got {part!r}")
        if "color" not in part:
            raise ValueError(f"{path}: parts.{name}.color: missing")
        colors[name] = parse_color(part["color"], f"{path}: parts.{name}.color")
    if "still" in data and not isinstance(data["still"], bool):
        fail("still", "true or false")
    if "gesture" in data and not _is_gesture(data["gesture"], header["size"]):
        fail("gesture", "{\"points\": [[ms, x, y], ...]} with at least two points inside the "
                        "scene, the first at 0 ms, each later than the one before it by whole "
                        "milliseconds")
    header["extra"] = {key: value for key, value in data.items() if key not in _KNOWN}
    return header, colors


def _is_gesture(gesture, size):
    """Whether the value is the "gesture" of a header, as the capture program reads one."""
    points = gesture.get("points") if isinstance(gesture, dict) else None
    if not isinstance(points, list) or len(points) < 2:
        return False
    before = None
    for point in points:
        if (not isinstance(point, list) or len(point) != 3
                or not all(_number(value) for value in point)):
            return False
        time, x, y = point
        if time != int(time) or (time != 0 if before is None else time <= before):
            return False
        if not (0 <= x < size[0] and 0 <= y < size[1]):
            return False
        before = time
    return True


def load_series(directory):
    """Reads series.json of `directory` and checks that exactly its frames are there."""
    path = os.path.join(directory, HEADER_FILE)
    header, colors = _header(_read_json(path), path)
    frames = header["frames"]
    for index in range(frames):
        if not os.path.isfile(os.path.join(directory, frame_name(index))):
            raise ValueError(f"{directory}: {frame_name(index)} is missing "
                             f"({HEADER_FILE} has frames: {frames})")
    for name in sorted(os.listdir(directory)):
        match = _FRAME.fullmatch(name)
        if match and int(match.group(1)) >= frames:
            raise ValueError(f"{directory}: {name} is beyond the frames of {HEADER_FILE} "
                             f"(frames: {frames})")
    return Series(directory=str(directory), parts=colors, **header)


def load_track(path):
    """Reads and checks a track file."""
    data = _read_json(path)
    header, colors = _header(data, path)
    frames = header["frames"]
    parts = {}
    for name in colors:
        part = data["parts"][name]
        lists = {}
        for quantity in QUANTITIES:
            where = f"{path}: parts.{name}.{quantity}"
            values = part.get(quantity)
            if quantity not in part:
                raise ValueError(f"{where}: missing")
            if not isinstance(values, list) or not all(
                    value is None or _number(value) for value in values):
                raise ValueError(f"{where}: expected a list of numbers and nulls")
            if len(values) != frames:
                raise ValueError(f"{where}: expected {frames} values, got {len(values)}")
            lists[quantity] = [None if value is None else float(value) for value in values]
        for index in range(frames):
            absent = [lists[quantity][index] is None for quantity in QUANTITIES]
            if any(absent) and not all(absent):
                raise ValueError(f"{path}: parts.{name}: frame {index}: x, y, width and height "
                                 "are either all numbers or all null")
        parts[name] = lists
    return Track(colors=colors, parts=parts, **header)


def _rounded(values):
    return [None if value is None else round(value, PRECISION) for value in values]


def write_track(path, track):
    """Writes the track file: the header of series.json, then each part's lists, one per line."""
    header = {"scene": track.scene, "motionScheme": track.motion_scheme, "source": track.source,
              "stepMs": track.step_ms, "frames": track.frames, "dpr": track.dpr,
              "size": list(track.size)}
    lines = [f"  {json.dumps(key)}: {json.dumps(value)}," for key, value in header.items()]
    lines.append('  "parts": {')
    names = list(track.parts)
    for name in names:
        lines.append(f"    {json.dumps(name)}: {{")
        lines.append(f'      "color": {json.dumps(format_color(track.colors[name]))},')
        for quantity in QUANTITIES:
            end = "" if quantity == QUANTITIES[-1] else ","
            values = json.dumps(_rounded(track.parts[name][quantity]))
            lines.append(f"      {json.dumps(quantity)}: {values}{end}")
        lines.append("    }" + ("" if name == names[-1] else ","))
    lines.append("  }" + ("," if track.extra else ""))
    extra = [f"  {json.dumps(key)}: {json.dumps(value)}" for key, value in track.extra.items()]
    if extra:
        lines.append(",\n".join(extra))
    with open(path, "w", encoding="utf-8") as handle:
        handle.write("{\n" + "\n".join(lines) + "\n}\n")
