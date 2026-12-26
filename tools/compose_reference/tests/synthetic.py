# SPDX-License-Identifier: BSD-3-Clause
"""Synthetic picture series for the tests: rectangles in marker colors along known curves."""

import json
import math
import os

import m3series  # noqa: F401  (makes m3compare importable)
from m3compare.png import Image, write_png

WHITE = (255, 255, 255)
MAGENTA = (255, 0, 255)
CYAN = (0, 255, 255)
SIZE = (40, 20)  # logical pixels
DPR = 3
STEP_MS = 8


def picture(width, height, shapes, background=WHITE):
    """An Image of width x height device pixels with rectangles painted in order.

    A shape is (rgb, x0, y0, x1, y1) in device pixels, fractions allowed: an edge inside a pixel
    covers that share of it, as a renderer's antialiasing does.
    """
    image = Image.filled(width, height, tuple(background) + (255,))
    for color, x0, y0, x1, y1 in shapes:
        for y in range(max(0, math.floor(y0)), min(height, math.ceil(y1))):
            in_y = min(y + 1, y1) - max(y, y0)
            for x in range(max(0, math.floor(x0)), min(width, math.ceil(x1))):
                cover = in_y * (min(x + 1, x1) - max(x, x0))
                below = image.pixel(x, y)
                image.put(x, y, tuple(round(cover * color[c] + (1 - cover) * below[c])
                                      for c in range(3)) + (255,))
    return image


def box_shape(color, box, dpr=DPR):
    """The shape of picture() for (centre x, centre y, width, height) in logical pixels."""
    x, y, width, height = box
    return (color, (x - width / 2) * dpr, (y - height / 2) * dpr,
            (x + width / 2) * dpr, (y + height / 2) * dpr)


def write_series(directory, boxes, colors=None, source="qt", size=SIZE, dpr=DPR,
                 step_ms=STEP_MS, background=WHITE, scene="switch/on", scheme="expressive"):
    """Writes series.json and the frames; returns the directory.

    `boxes` has one dict per frame: part name -> (centre x, centre y, width, height) in logical
    pixels, or None for a part that is not in that frame. Parts are painted in the order of
    `colors` (part name -> rgb; default one part "thumb" in magenta).
    """
    colors = colors or {"thumb": MAGENTA}
    os.makedirs(directory, exist_ok=True)
    header = {"scene": scene, "motionScheme": scheme, "source": source, "stepMs": step_ms,
              "frames": len(boxes), "dpr": dpr, "size": list(size),
              "parts": {name: {"color": "#%02X%02X%02X" % tuple(color)}
                        for name, color in colors.items()}}
    with open(os.path.join(directory, "series.json"), "w", encoding="utf-8") as handle:
        json.dump(header, handle, indent=2)
    for index, frame in enumerate(boxes):
        shapes = [box_shape(color, frame[name], dpr) for name, color in colors.items()
                  if frame.get(name) is not None]
        write_png(os.path.join(directory, f"frame_{index:04d}.png"),
                  picture(round(size[0] * dpr), round(size[1] * dpr), shapes, background))
    return directory


def ease(t):
    """A course from 0 to 1 that starts at once and settles smoothly."""
    return 1 - (1 - t) ** 3


def smooth(t):
    """A course from 0 to 1 that starts slowly: its first step is a fraction of a pixel."""
    return t * t * (3 - 2 * t)


def overshoot(t):
    """A spring-like course from 0 to 1 that swings past 1 on its way."""
    return 1 - math.exp(-6 * t) * math.cos(12 * t)


def course(curve, frames, start, travel, lead_in=0):
    """`frames` values: `lead_in` + 1 times `start`, then start + travel * curve(t) up to t = 1.

    The motion always has the same pace: frame lead_in + k is at t = k / 20, held at 1 after it.
    """
    return [start + travel * curve(min(1.0, max(0, index - lead_in) / 20))
            for index in range(frames)]


def thumb_boxes(xs, y=10.0, width=8.0, height=8.0):
    """One frame dict per x: the part "thumb" at that centre."""
    return [{"thumb": None if x is None else (x, y, width, height)} for x in xs]
