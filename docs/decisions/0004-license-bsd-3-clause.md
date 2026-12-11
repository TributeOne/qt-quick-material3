# 0004. License: BSD 3-Clause, with third-party parts under their own terms

Status: accepted (2026-12-11), partly superseded by 0014 (icon font)

## Context

The library should be usable by as many Qt apps as possible, open or closed. Its source,
Flutter's Material library, is under the BSD 3-Clause License. Things it needs come from
elsewhere:

- the library that computes a color scheme from a seed color, material-color-utilities,
  which is under the Apache License 2.0;
- the Material Icons font, which the Flutter SDK distributes with a license text of its
  own ([decision 0005](0005-material-icons-font.md));
- constants and calculations of Skia, which is under a BSD 3-Clause license.

## Decision

- The project's own code and everything ported from Flutter is BSD 3-Clause.
- Third-party parts keep their terms. They are kept apart in the repository, each with
  its license text, and are listed in `THIRD_PARTY_NOTICES.md` by whoever brings them in.
- `THIRD_PARTY_NOTICES.md` states for each part what is known about it and where that can
  be checked, and nothing beyond that.
- The README says in plain words what the license is, which parts differ, and what an app
  that ships the library reproduces.

## Consequences

- An app that ships the library reproduces `LICENSE`, `THIRD_PARTY_NOTICES.md` and the
  license texts that file points to.
- A change to a file of the color library is marked in that file.
- Qt itself remains under its own licenses; this choice does not change an app's
  obligations towards Qt.
