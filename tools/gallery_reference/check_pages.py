#!/usr/bin/env python3
# SPDX-License-Identifier: BSD-3-Clause
"""Checks that the counter gallery has the pages of the gallery, in the same order.

    check_pages.py [--strict]

Needs nothing from outside the repository. The gallery's pages are the files
examples/gallery/pages/<Name>Page.qml, sorted, the title of each the name with a space
before each further capital letter, as examples/gallery/CMakeLists.txt derives them.
The counter gallery's list is lib/pages.dart beside this script: an entry
GalleryPage('<Title>', ...) is a page with its counterpart lib/pages/<name>_page.dart
(the name in snake case), GalleryPage.pending('<Title>') a page without one yet, and
GalleryPage.absent('<Title>') the page of a component that the original does not have
(docs/decisions/0025): of such a page only the title and the place are compared, for good,
and it fails when lib/pages/<name>_page.dart exists for it or when the comment at the top of
its QML page does not name docs/decisions/0025.

It fails when the titles or their order differ, when the file of a page that is neither
pending nor absent is missing, or when such a page's fixed texts differ from the QML page's. The
fixed texts are the texts that lie on the page as they are written in its source, in
their order: in QML each PageText whose text is a string literal (qsTr("...") or
"..."), and each section heading with one; in Dart each PageText('...') and
SectionTitle('...') with a string literal. A text with a value filled in
(qsTr("Clicks: %1").arg(...), 'Clicks: $clicks') or bound to something else is not
fixed and not compared.

A QML page that uses the gallery's heading type (examples/gallery/SectionTitle.qml) or
declares an inline component Heading or SectionTitle (component Heading: PageText
{ ... }) marks its section headings with it. On such a page the
headings and the other texts are two kinds: a QML heading has to be a Dart
SectionTitle, a QML PageText a Dart PageText, and both kinds together keep their order.
On the other pages the headings are PageTexts in QML, so there the kinds are not
told apart: a Dart SectionTitle or PageText stands for a QML PageText.

--strict also fails while a page is pending; an absent page never fails it. See README.md.
"""

import argparse
import difflib
import pathlib
import re
import sys

HERE = pathlib.Path(__file__).resolve().parent
ROOT = HERE.parent.parent
QML_GALLERY = ROOT / "examples" / "gallery"
QML_PAGES = QML_GALLERY / "pages"
DART_LIST = HERE / "lib" / "pages.dart"
DART_PAGES = HERE / "lib" / "pages"

# examples/gallery/CMakeLists.txt: string(REGEX REPLACE "([a-z0-9])([A-Z])" "\\1 \\2" ...)
CAPITAL = re.compile(r"([a-z0-9])([A-Z])")
# A string literal: in QML double-quoted, in Dart single- or double-quoted on one line
QML_STRING = r'"(?:[^"\\]|\\.)*"'
DART_STRING = r"""('(?:[^'\\\n]|\\.)*'|"(?:[^"\\\n]|\\.)*")"""
DART_ENTRY = re.compile(r"\bGalleryPage(?:\.(pending|absent))?\(\s*" + DART_STRING)
DART_TEXT = re.compile(r"\b(PageText|SectionTitle)\(\s*" + DART_STRING + r"\s*[,)]")
# The names of the types that mark a QML page's section headings: a file of the gallery
# (examples/gallery/<name>.qml) or an inline component of the page
QML_HEADINGS = ("Heading", "SectionTitle")
QML_COMPONENT = re.compile(r"^\s*component\s+(\w+)\s*:")
QML_TEXT = re.compile(
    r"^\s*text:\s*(?:qsTr\(\s*(" + QML_STRING + r")\s*\)|(" + QML_STRING + r"))\s*;?\s*$"
)


def unquote(literal):
    return re.sub(r"\\(.)", r"\1", literal[1:-1])


def qml_pages():
    """The (type, title) of every page, in the gallery's order."""
    pages = []
    for path in sorted(QML_PAGES.glob("*Page.qml"), key=lambda p: p.name):
        page_type = path.stem
        title = CAPITAL.sub(r"\1 \2", re.sub(r"Page$", "", page_type))
        pages.append((page_type, title))
    return pages


def dart_pages():
    """The (title, kind) of every entry of lib/pages.dart, in its order.

    The kind is "pending", "absent" or None for a page with its counterpart.
    """
    source = DART_LIST.read_text(encoding="utf-8")
    entries = []
    for match in DART_ENTRY.finditer(source):
        literal = match.group(2)
        if "$" in literal.replace("\\$", ""):
            raise SystemExit(f"{DART_LIST}: a title with a value filled in: {literal}")
        entries.append((unquote(literal), match.group(1)))
    return entries


def qml_header(path):
    """The comment at the top of a QML page: its lines that begin with //, up to the first
    line that is neither such a comment, a pragma, an import nor empty."""
    header = []
    for line in path.read_text(encoding="utf-8").splitlines():
        stripped = line.strip()
        if stripped.startswith("//"):
            header.append(stripped)
        elif stripped and not stripped.startswith(("pragma ", "import ")):
            break
    return "\n".join(header)


def snake_case(page_type):
    return re.sub(r"(?<!^)(?=[A-Z])", "_", page_type).lower()


def qml_fixed_texts(path):
    """The fixed texts of a QML page, in order, each as (kind, text).

    The kind is "heading" for an element of a heading type (QML_HEADINGS) the page
    uses, from the gallery's files or declared inline, else "text"; on a page without one
    every kind is "text".
    """
    source = path.read_text(encoding="utf-8")
    lines = source.splitlines()
    declared = {
        match.group(1)
        for match in map(QML_COMPONENT.match, lines)
        if match and match.group(1) in QML_HEADINGS
    }
    declared |= {
        name
        for name in QML_HEADINGS
        if (QML_GALLERY / f"{name}.qml").is_file() and re.search(rf"\b{name}\s*\{{", source)
    }
    element = re.compile(r"\b(" + "|".join(("PageText", *sorted(declared))) + r")\s*\{")
    texts = []
    for start, line in enumerate(lines):
        # A component's declaration is no element on the page
        if QML_COMPONENT.match(line):
            continue
        found = element.search(line)
        if not found:
            continue
        kind = "heading" if found.group(1) in declared else "text"
        # The element's own properties: the lines at depth 1 of its braces (the files
        # are formatted by qmlformat, one property per line)
        depth = line.count("{") - line.count("}")
        for inner in lines[start + 1 :]:
            if depth <= 0:
                break
            if depth == 1:
                match = QML_TEXT.match(inner)
                if match:
                    texts.append((kind, unquote(match.group(1) or match.group(2))))
                    break
            depth += inner.count("{") - inner.count("}")
    return texts, bool(declared)


def dart_fixed_texts(path, with_kinds):
    """The fixed texts of a Dart page, in order, each as (kind, text).

    SectionTitle is a "heading" and PageText a "text" when with_kinds, else both are
    "text".
    """
    texts = []
    for match in DART_TEXT.finditer(path.read_text(encoding="utf-8")):
        literal = match.group(2)
        if "$" in literal.replace("\\$", ""):
            continue
        kind = "heading" if with_kinds and match.group(1) == "SectionTitle" else "text"
        texts.append((kind, unquote(literal)))
    return texts


def tagged(texts):
    return [f"{kind}: {text}" for kind, text in texts]


def diff(a, b, a_name, b_name):
    return "\n".join(difflib.unified_diff(a, b, a_name, b_name, lineterm=""))


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--strict", action="store_true", help="also fail while a page is pending")
    args = parser.parse_args()

    failures = []
    qml = qml_pages()
    dart = dart_pages()
    qml_titles = [title for _, title in qml]
    dart_titles = [title for title, _ in dart]
    if qml_titles != dart_titles:
        failures.append(
            "The page lists differ (titles and order):\n"
            + diff(
                qml_titles,
                dart_titles,
                str(QML_PAGES.relative_to(ROOT)),
                str(DART_LIST.relative_to(ROOT)),
            )
        )

    kinds = dict(dart)
    mirrored = 0
    for page_type, title in qml:
        if title not in kinds:
            continue
        if kinds[title] == "absent":
            dart_file = DART_PAGES / f"{snake_case(page_type)}.dart"
            if dart_file.is_file():
                failures.append(
                    f"{title}: absent, but {dart_file.relative_to(ROOT)} exists: a page with a"
                    " counterpart is GalleryPage('<Title>', ...)"
                )
            if "docs/decisions/0025" not in qml_header(QML_PAGES / f"{page_type}.qml"):
                failures.append(
                    f"{title}: absent, but the comment at the top of its QML page does not name"
                    " docs/decisions/0025, the origin of a component the original does not have"
                )
            continue
        if kinds[title] == "pending":
            if args.strict:
                failures.append(f"{title}: pending, no counterpart yet")
            continue
        mirrored += 1
        dart_file = DART_PAGES / f"{snake_case(page_type)}.dart"
        qml_file = QML_PAGES / f"{page_type}.qml"
        if not dart_file.is_file():
            failures.append(f"{title}: {dart_file.relative_to(ROOT)} is missing")
            continue
        qml_texts, with_kinds = qml_fixed_texts(qml_file)
        dart_texts = dart_fixed_texts(dart_file, with_kinds)
        if qml_texts != dart_texts:
            failures.append(
                f"{title}: the fixed texts differ:\n"
                + diff(
                    tagged(qml_texts),
                    tagged(dart_texts),
                    str(qml_file.relative_to(ROOT)),
                    str(dart_file.relative_to(ROOT)),
                )
            )

    count_pending = sum(1 for _, kind in dart if kind == "pending")
    count_absent = sum(1 for _, kind in dart if kind == "absent")
    if failures:
        print("\n\n".join(failures))
        print(f"\ncheck_pages.py: {len(failures)} difference(s)")
        return 1
    print(
        f"check_pages.py: {len(qml)} pages in sync, {mirrored} mirrored, {count_pending} pending,"
        f" {count_absent} not in the original"
    )
    return 0


if __name__ == "__main__":
    sys.exit(main())
