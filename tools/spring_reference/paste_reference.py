#!/usr/bin/env python3
# SPDX-License-Identifier: BSD-3-Clause
"""Puts the output of the spring reference into the test that compares with it.

    paste_reference.py

Reads build/spring_reference.txt beside this file, which a run of
test/spring_reference_test.dart writes (see README.md), and replaces the lines between
each pair of marker lines "spring_reference: <table> begin" and "spring_reference: <table>
end" of tests/auto/spring/tst_springsimulation.cpp with the table of that name. Nothing else
of the test is touched.
"""

import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
REFERENCE = HERE / "build" / "spring_reference.txt"
TEST = HERE.parents[1] / "tests" / "auto" / "spring" / "tst_springsimulation.cpp"

TABLES = ("cases", "samples", "discriminants")


def main():
    if not REFERENCE.is_file():
        print(f"error: no {REFERENCE}: run the tool first (README.md)", file=sys.stderr)
        return 2
    reference = REFERENCE.read_text(encoding="utf-8").splitlines()
    test = TEST.read_text(encoding="utf-8").splitlines()
    for table in TABLES:
        begin = f"        // spring_reference: {table} begin"
        end = f"        // spring_reference: {table} end"
        for lines, name in ((reference, REFERENCE.name), (test, TEST.name)):
            if lines.count(begin) != 1 or lines.count(end) != 1:
                print(f"error: {name} does not have the marker lines of {table} once each",
                      file=sys.stderr)
                return 2
        rows = reference[reference.index(begin) + 1:reference.index(end)]
        test[test.index(begin) + 1:test.index(end)] = rows
        print(f"{table}: {len(rows)} lines")
    TEST.write_text("\n".join(test) + "\n", encoding="utf-8")
    return 0


if __name__ == "__main__":
    sys.exit(main())
