#!/usr/bin/env python3
# SPDX-License-Identifier: BSD-3-Clause
"""Checks that the table of Material 3 Expressive names every part of the module.

    check_coverage.py [--self-test]

Needs nothing from outside the repository. The parts are the directories below
src/material3/. The table is the one in the section "Material 3 Expressive coverage" of
docs/expressive.md: a row is a line whose first cell is one part's name in backticks and whose
second cell is its status, `ported`, `no difference` or `open` (docs/decisions/0032: every
component has both levels, and none is left without an answer). The parts that are no
components stand in the same section, in the paragraph that begins with "Not components:",
each name in backticks.

It fails when a directory below src/material3/ is neither in the table nor in that
paragraph, when either names a directory that does not exist, when a part stands in both
or twice, or when a status is none of the three.

--self-test checks the check: in copies of that file in a temporary directory it removes
a row, adds a row of a part that does not exist and writes a status that is none, and
fails unless each is found and named, and unless the file as it is passes.
"""

import argparse
import pathlib
import re
import sys
import tempfile

HERE = pathlib.Path(__file__).resolve().parent
ROOT = HERE.parent.parent
DOCUMENT = ROOT / "docs" / "expressive.md"
PARTS = ROOT / "src" / "material3"

HEADING = "Material 3 Expressive coverage"
LIST_START = "Not components:"
STATUSES = ("ported", "no difference", "open")

SECTION_START = re.compile(r"^(#{1,6})\s+" + re.escape(HEADING) + r"\s*$")
ANY_HEADING = re.compile(r"^(#{1,6})\s")
# A row of the table: | `part` | status | ...
ROW = re.compile(r"^\|\s*`([^`|]+)`\s*\|([^|]*)\|")
NAME = re.compile(r"`([^`]+)`")


def part_names(parts_dir):
    """The names of the directories below src/material3/, sorted."""
    return sorted(
        path.name for path in parts_dir.iterdir() if path.is_dir() and not path.name.startswith(".")
    )


def section_lines(text):
    """The lines of the section, without its heading, or None when there is no such section.

    The section ends before the next heading of its level or above; a fenced block is not
    looked into for headings.
    """
    lines = text.splitlines()
    fenced = False
    start = None
    level = 0
    for index, line in enumerate(lines):
        if line.lstrip().startswith("```"):
            fenced = not fenced
            continue
        if fenced:
            continue
        if start is None:
            match = SECTION_START.match(line)
            if match:
                start = index + 1
                level = len(match.group(1))
            continue
        match = ANY_HEADING.match(line)
        if match and len(match.group(1)) <= level:
            return lines[start:index]
    return None if start is None else lines[start:]


def parse(lines):
    """The rows of the table as (part, status), and the names of the parts that are no
    components, both in the order they are written in."""
    rows = []
    others = []
    in_list = False
    for line in lines:
        match = ROW.match(line)
        if match:
            rows.append((match.group(1).strip(), match.group(2).strip().strip("`")))
            in_list = False
            continue
        if line.startswith(LIST_START):
            in_list = True
            line = line[len(LIST_START) :]
        elif not line.strip():
            in_list = False
        if in_list:
            others.extend(NAME.findall(line))
    return rows, others


def check(text, parts):
    """The failures as texts; none when the section answers for every part."""
    lines = section_lines(text)
    if lines is None:
        return [f'docs/expressive.md has no section "{HEADING}"']
    rows, others = parse(lines)
    failures = []

    listed = [part for part, _ in rows]
    for part in sorted(set(listed)):
        if listed.count(part) > 1:
            failures.append(f"`{part}` has {listed.count(part)} rows in the table: one part, one row")
    for part in sorted(set(others)):
        if others.count(part) > 1:
            failures.append(f'`{part}` stands {others.count(part)} times under "{LIST_START}"')
        if part in listed:
            failures.append(
                f'`{part}` is in the table and under "{LIST_START}": a part is one or the other'
            )

    for part in parts:
        if part not in listed and part not in others:
            failures.append(
                f"src/material3/{part}: neither in the table nor under"
                f' "{LIST_START}". Add its row with its status, or name it there'
            )
    for part in listed:
        if part not in parts:
            failures.append(
                f"the table names `{part}`, but there is no directory src/material3/{part}"
            )
    for part in others:
        if part not in parts:
            failures.append(
                f'"{LIST_START}" names `{part}`, but there is no directory src/material3/{part}'
            )

    for part, status in rows:
        if status not in STATUSES:
            failures.append(
                f"`{part}` has the status \"{status}\": it is one of "
                + ", ".join(f'"{word}"' for word in STATUSES)
            )
    return failures


def run(document, parts_dir):
    failures = check(document.read_text(encoding="utf-8"), part_names(parts_dir))
    if failures:
        print("\n".join(failures))
        print(f"\ncheck_coverage.py: {len(failures)} difference(s)")
        return 1
    rows, others = parse(section_lines(document.read_text(encoding="utf-8")))
    counts = ", ".join(
        f"{sum(1 for _, status in rows if status == word)} {word}" for word in STATUSES
    )
    print(f"check_coverage.py: {len(rows)} components ({counts}), {len(others)} parts that are none")
    return 0


def self_test():
    """Plants the three mistakes in copies of the file and expects each to be found."""
    text = DOCUMENT.read_text(encoding="utf-8")
    parts = part_names(PARTS)
    problems = []

    failures = check(text, parts)
    if failures:
        problems.append("docs/expressive.md as it is does not pass:\n  " + "\n  ".join(failures))
    lines = section_lines(text)
    rows, _ = parse(lines) if lines is not None else ([], [])
    if not rows:
        print("\n".join(problems + ["the table has no row to plant a mistake in"]))
        print("\ncheck_coverage.py --self-test: failed")
        return 1

    victim, victim_status = rows[0]
    victim_line = next(
        line for line in text.splitlines() if (m := ROW.match(line)) and m.group(1).strip() == victim
    )
    ghost = "nosuchpart"
    cases = {
        # a part whose row is gone has to be named with its directory
        "a missing row": (
            text.replace(victim_line + "\n", "", 1),
            f"src/material3/{victim}: neither",
        ),
        # a row of a part that does not exist
        "a stale row": (
            text.replace(victim_line + "\n", victim_line + f"\n| `{ghost}` | open | | |\n", 1),
            f"the table names `{ghost}`",
        ),
        # a status that is none of the three
        "a bad status": (
            text.replace(
                victim_line,
                victim_line.replace(f"| {victim_status} |", "| done |", 1),
                1,
            ),
            f'`{victim}` has the status "done"',
        ),
    }
    with tempfile.TemporaryDirectory() as directory:
        for name, (planted, expected) in cases.items():
            copy = pathlib.Path(directory) / (name.replace(" ", "_") + ".md")
            copy.write_text(planted, encoding="utf-8")
            if planted == text:
                problems.append(f"{name}: could not be planted")
                continue
            found = check(copy.read_text(encoding="utf-8"), parts)
            if not any(expected in failure for failure in found):
                problems.append(
                    f"{name}: expected a failure with '{expected}', got: {found or 'none'}"
                )
            else:
                print(f"{name}: found")

    if problems:
        print("\n".join(problems))
        print("\ncheck_coverage.py --self-test: failed")
        return 1
    print("check_coverage.py --self-test: the three planted mistakes are found")
    return 0


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument(
        "--self-test", action="store_true", help="plant mistakes in copies and expect failures"
    )
    args = parser.parse_args()
    return self_test() if args.self_test else run(DOCUMENT, PARTS)


if __name__ == "__main__":
    sys.exit(main())
