# 0011. One QML module, its content contributed by parts

Status: accepted (2026-12-11)

## Context

A Qt Quick Controls style is one QML module whose control files lie side by side in one
directory, and `qt_add_qml_module` wants the module's files in one call. A single list of
all sources in one CMake file is the place where every change of every contributor meets:
several people adding components at the same time would edit the same lines.

## Decision

- `Material3` stays one module and one static library with one plugin.
- Its content comes from parts: a directory `src/material3/<part>/` with a `part.cmake`
  that calls `material3_add_part()` once and names the part's own files.
- `src/material3/CMakeLists.txt` finds the parts by their directories and collects what
  they name. Nobody edits its lists.
- Tests follow the same layout and are found by their files (`tests/auto/<part>/`), as
  are the gallery's pages.

## Consequences

- Adding a component is adding files in a directory of one's own.
- File names are unique in the whole module, across parts; the build stops when two
  parts bring the same name.
- What a part needs of the module's target (libraries, shaders, object libraries) is an
  argument of `material3_add_part()`, which is extended when a part needs something new.
