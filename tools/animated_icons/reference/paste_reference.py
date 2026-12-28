#!/usr/bin/env python3
# SPDX-License-Identifier: BSD-3-Clause
"""Puts the output of the animated icons' reference into the test that compares with it.

    paste_reference.py

Reads build/animated_icon_reference.txt beside this file, which a run of
test/animated_icon_reference_test.dart writes (see ../README.md), and replaces the lines
between its two marker lines in tests/auto/animatedicon/tst_animatediconframe.cpp. Nothing
else of the test is touched.
"""

import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
REFERENCE = HERE / "build" / "animated_icon_reference.txt"
TEST = HERE.parents[2] / "tests" / "auto" / "animatedicon" / "tst_animatediconframe.cpp"
BEGIN = "        // animated_icon_reference: paths begin"
END = "        // animated_icon_reference: paths end"


def main():
    if not REFERENCE.is_file():
        print(f"error: no {REFERENCE}: run the tool first (../README.md)", file=sys.stderr)
        return 2
    reference = REFERENCE.read_text(encoding="utf-8").splitlines()
    test = TEST.read_text(encoding="utf-8").splitlines()
    for lines, where in ((reference, REFERENCE.name), (test, TEST.name)):
        if lines.count(BEGIN) != 1 or lines.count(END) != 1:
            print(f"error: {where} does not have the marker lines once each", file=sys.stderr)
            return 2
    rows = reference[reference.index(BEGIN) + 1:reference.index(END)]
    test[test.index(BEGIN) + 1:test.index(END)] = rows
    TEST.write_text("\n".join(test) + "\n", encoding="utf-8")
    print(f"{len(rows)} lines into {TEST.name}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
