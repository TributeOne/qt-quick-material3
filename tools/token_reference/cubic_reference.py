#!/usr/bin/env python3
# SPDX-License-Identifier: BSD-3-Clause
"""Prints the expected values of tests/auto/motion/tst_easings.cpp (transformReference).

    cubic_reference.py <material_ui directory>

For every curve of the source's class Easing and a fixed list of t, the value of the
curve at t, computed with the algorithm of the framework's Cubic.transform
(flutter: animation/curves.dart:92-96 and 396-427): a bisection over the curve's parameter
that stops as soon as x is closer to t than 0.001, and returns y there. This is a second
implementation, written from that description and independent of the C++ one in
src/material3/motion/easings.cpp, so the test compares two implementations.

The output is the body of the table in the test: paste it between the two marker lines.
"""

import sys
from pathlib import Path

from check_tokens import parse_motion

ERROR_BOUND = 0.001  # flutter: animation/curves.dart:396

SAMPLES = [0.0, 0.001, 0.1, 0.2, 0.25, 0.3, 0.4, 0.5, 0.6, 0.7, 0.75, 0.8, 0.9, 0.999, 1.0]


def bezier(first, second, m):
    """A cubic Bezier coordinate from 0 to 1 with the control values first and second."""
    return 3 * first * (1 - m) * (1 - m) * m + 3 * second * (1 - m) * m * m + m * m * m


def transform(a, b, c, d, t):
    if t <= 0.0:
        return 0.0
    if t >= 1.0:
        return 1.0
    low, high = 0.0, 1.0
    while True:
        middle = (low + high) / 2
        x = bezier(a, c, middle)
        if abs(t - x) < ERROR_BOUND:
            return bezier(b, d, middle)
        if x < t:
            low = middle
        else:
            high = middle


def main():
    if len(sys.argv) != 2:
        print(__doc__, file=sys.stderr)
        return 2
    _, curves = parse_motion(Path(sys.argv[1]))
    for name, (a, b, c, d) in curves.items():
        for t in SAMPLES:
            print(f"    {{ \"{name}\", {t!r}, {transform(a, b, c, d, t)!r} }},")
    return 0


if __name__ == "__main__":
    sys.exit(main())
