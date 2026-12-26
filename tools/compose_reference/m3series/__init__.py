# SPDX-License-Identifier: BSD-3-Clause
"""Compares the motion of a Qt Quick scene with the original's, from two series of pictures.

Both sides play one scene with a stopped clock in fixed steps and write a picture per step. Four
modules that are handed every path they read or write, and know of the repository only where
m3compare lies (below):

- series: a directory of pictures with its series.json, and the track files.
- measure: where each part is in each picture, found by the part's marker color.
- compare: two tracks against each other: absolute, the normalized course, jumps.
- sheet: a few frames of both sides and their difference in one picture.

The PNG codec and the picture difference are those of the still-picture comparison,
tools/compare/m3compare: importing this package appends tools/compare, found relative to this
file, to sys.path, so that m3compare can be imported.

Python 3 standard library only.
"""

import os
import sys

# tools/compare, where m3compare lives. Appended, so that nothing of the caller's is shadowed.
_SHARED = os.path.join(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))),
                       "compare")
if _SHARED not in sys.path:
    sys.path.append(_SHARED)
