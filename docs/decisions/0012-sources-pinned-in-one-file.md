# 0012. The sources are pinned in one file; checks against the source are optional tests

Status: accepted (2026-12-11)

## Context

The port follows several sources at fixed versions: the package `material_ui`, the
Flutter framework, Skia at the revision the framework's engine is built with, the color
library and the icon font. Versions that are repeated in documents and scripts drift
apart.

Some values can be checked against the source by a program: the token singletons and the
table of icon names. Such a check needs the source on the machine, which the build does
not need and does not fetch.

## Decision

- `cmake/SourcePin.cmake` is the one place where versions, revisions, addresses and
  checksums are written down. Documents and tools refer to it. The headers of ported
  files name the version too, because a file has to say by itself where it comes from.
- The build verifies what it can without the source: the checksum of the icon font.
- A check against the source is a CTest entry that is always there. It runs when the
  build was configured with `MATERIAL3_SOURCE_DIR`, the directory of an unpacked
  `material_ui` at the pinned version, and is reported as skipped otherwise:
  `icons/table` and `tokens/source`. The scripts refuse a source of another version.

## Consequences

- A build without the source is complete and its tests pass; the two checks say that
  they did not run.
- Moving a pin is one change: this file, every value and reference that moved, the
  generated table and the reference data.
- No path of a machine is written into the repository: the directory is a cache variable
  with an empty default.
