#!/usr/bin/env python3
# SPDX-License-Identifier: BSD-3-Clause
"""Checks that THIRD_PARTY_NOTICES.md lists every file that says it is derived.

A file taken from another project says so in its head: a line of copyright and the name of
THIRD_PARTY_NOTICES.md. That document has to name it by its path from the root of the repo,
and a file with the copyright of The Flutter Authors in one of the sections on Flutter's
libraries. What it names below src, tests, tools and examples has to be there.

    check_notices.py              checks the repo this script lies in
    check_notices.py --self-test  checks the check, on a small tree with mistakes
"""

import pathlib
import re
import sys
import tempfile

NOTICES = "THIRD_PARTY_NOTICES.md"
PLACES = ("src", "tests", "tools", "examples")
KINDS = {".cpp", ".dart", ".frag", ".h", ".js", ".kt", ".py", ".qml", ".vert"}
# A script that writes such a head into another file has it further down
HEAD_LINES = 40
COPYRIGHT = re.compile(r"Copyright \d{4}")
# The project most files come from. A file of several origins is easily listed under the other
# one alone, so its sections are asked for.
FLUTTER = "The Flutter Authors"
FLUTTER_SECTION = "## Flutter ("


def derived_files(root):
    """The path and the head of each file whose head says that it is derived."""
    for place in PLACES:
        for file in sorted((root / place).rglob("*")):
            parts = file.relative_to(root).parts
            if file.suffix not in KINDS or any(part.startswith((".", "build")) for part in parts):
                continue
            if not file.is_file():
                continue
            with file.open(encoding="utf-8", errors="replace") as lines:
                head = "".join(line for _, line in zip(range(HEAD_LINES), lines))
            if NOTICES in head and COPYRIGHT.search(head):
                yield "/".join(parts), head


def named_in(text):
    """What a text names in backticks."""
    return set(re.findall(r"`([^`\s]+)`", text))


def mistakes(root):
    """What is wrong between the document and the files, one line each."""
    text = (root / NOTICES).read_text(encoding="utf-8")
    named = named_in(text)
    sections = re.split(r"^(?=## )", text, flags=re.MULTILINE)
    flutter = named_in("".join(part for part in sections if part.startswith(FLUTTER_SECTION)))
    for path, head in derived_files(root):
        if path not in named:
            yield f"{path}: its head names {NOTICES}, which does not list it"
        # a line may break anywhere in the name
        elif FLUTTER in re.sub(r"\s+(?://|#|\*)?\s*", " ", head) and path not in flutter:
            yield f"{path}: derived from Flutter, but not listed in a section of it"
    for path in sorted(named):
        place, _, rest = path.partition("/")
        # Skia's own sources lie below src/core
        if place not in PLACES or not rest or path.startswith("src/core/"):
            continue
        if not any(root.glob(path)):
            yield f"{path}: listed in {NOTICES}, but not there"


def self_test():
    """Whether the mistakes of a small tree are found, and nothing else."""
    head = f"// Copyright 2013 Somebody. See {NOTICES}.\n"
    flutter = f"// Copyright 2013 The Flutter\n// Authors. See {NOTICES}.\n"
    files = {
        "src/listed.h": head,
        "src/ported.h": flutter,
        "src/elsewhere.h": flutter,
        "src/forgotten.h": head,
        "src/own.h": "// SPDX-License-Identifier: BSD-3-Clause\n",
        "src/build-macos/copy.h": head,
        "tools/writes_heads.py": "#\n" * HEAD_LINES + head,
        NOTICES: f"{FLUTTER_SECTION}one)\n\n- `src/ported.h`\n\n## Other\n\n"
                 "- `src/listed.h`, `src/elsewhere.h`, `src/gone.h`, `src/list*.h`,\n"
                 "  `src/core/SkStroke.cpp`, `LICENSE`\n",
    }
    with tempfile.TemporaryDirectory() as name:
        root = pathlib.Path(name)
        for path, text in files.items():
            (root / path).parent.mkdir(parents=True, exist_ok=True)
            (root / path).write_text(text, encoding="utf-8")
        found = [line.partition(":")[0] for line in mistakes(root)]
    if found != ["src/elsewhere.h", "src/forgotten.h", "src/gone.h"]:
        print(f"self-test: found {found}")
        return 1
    return 0


def main():
    if sys.argv[1:] == ["--self-test"]:
        return self_test()
    if sys.argv[1:]:
        print(__doc__)
        return 2
    found = list(mistakes(pathlib.Path(__file__).resolve().parents[2]))
    print("\n".join(found) if found else f"{NOTICES} lists every derived file")
    return 1 if found else 0


if __name__ == "__main__":
    sys.exit(main())
