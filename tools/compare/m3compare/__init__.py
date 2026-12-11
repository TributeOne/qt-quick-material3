# SPDX-License-Identifier: BSD-3-Clause
"""Compares a Qt Quick scene with its reference picture.

Three modules without any assumption about where files live:

- png: a minimal PNG codec (8-bit RGB and RGBA) over zlib.
- measures: the measure files (rectangles of a scene's parts) and their comparison.
- pixels: pixel comparison outside masked rectangles, coverage statistics inside them.

Python 3 standard library only.
"""
