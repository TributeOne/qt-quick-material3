#!/usr/bin/env python3
# SPDX-License-Identifier: BSD-3-Clause
"""Puts the output of the polygon reference into the tests that compare with it.

    paste_reference.py

Reads build/polygon_reference.txt beside this file, which a run of
test/polygon_reference_test.dart writes (see README.md), and replaces the lines between
each pair of marker lines "polygon_reference: <table> begin" and "polygon_reference: <table>
end" of the test that has the table with the table of that name. Nothing else of the tests
is touched.
"""

import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
REFERENCE = HERE / "build" / "polygon_reference.txt"
TESTS = HERE.parents[1] / "tests" / "auto"

# the test of each table
TABLES = {
    "shapes": "polygon/tst_roundedpolygon.cpp",
    "shapecubics": "polygon/tst_roundedpolygon.cpp",
    "featurecubics": "polygon/tst_roundedpolygon.cpp",
    "normalized": "polygon/tst_roundedpolygon.cpp",
    "morphs": "polygon/tst_morph.cpp",
    "morphcubics": "polygon/tst_morph.cpp",
    "poses": "loadingindicator/tst_loadingindicatormotion.cpp",
}


def main():
    if not REFERENCE.is_file():
        print(f"error: no {REFERENCE}: run the tool first (README.md)", file=sys.stderr)
        return 2
    reference = REFERENCE.read_text(encoding="utf-8").splitlines()
    tests = {}
    for table, name in TABLES.items():
        path = TESTS / name
        if name not in tests:
            if not path.is_file():
                print(f"error: no {path}", file=sys.stderr)
                return 2
            tests[name] = path.read_text(encoding="utf-8").splitlines()
        test = tests[name]
        begin = f"        // polygon_reference: {table} begin"
        end = f"        // polygon_reference: {table} end"
        for lines, where in ((reference, REFERENCE.name), (test, name)):
            if lines.count(begin) != 1 or lines.count(end) != 1:
                print(f"error: {where} does not have the marker lines of {table} once each",
                      file=sys.stderr)
                return 2
        rows = reference[reference.index(begin) + 1:reference.index(end)]
        test[test.index(begin) + 1:test.index(end)] = rows
        print(f"{table}: {len(rows)} lines into {name}")
    for name, test in tests.items():
        (TESTS / name).write_text("\n".join(test) + "\n", encoding="utf-8")
    return 0


if __name__ == "__main__":
    sys.exit(main())
