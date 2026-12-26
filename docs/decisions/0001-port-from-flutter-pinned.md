# 0001. Port from Flutter's Material library, at a pinned version

Status: accepted (2026-12-11); superseded for Material 3 Expressive by
[0032](0032-material-3-expressive-as-a-second-level.md)

## Context

Qt Quick Controls ships a Material style that follows Material 2. An app that wants
Material 3 has two ways to get there: implement the Material 3 specification, or port an
implementation that exists.

The specification describes components in prose, pictures and tokens. Much of what makes
a component look right is not in it: how states blend, how a shadow is painted, what
happens between two measures, how text is placed. Two careful readers produce two
different results, and there is nothing to measure either against.

Flutter's Material library is a complete Material 3 implementation by the authors of the
specification, under the BSD 3-Clause License. Every value is in its source, and the
original can be run to produce images.

## Decision

The project is a port of Flutter's Material library, not a design after the
specification.

- The source is the package `material_ui`; values that live below it (animation curves,
  the painting of shadows, the fonts of each platform) come from the Flutter framework.
  Both are pinned: the versions are written down in `cmake/SourcePin.cmake`, at the time of
  this record `material_ui` 1.13.0 and the framework 3.47.9.
- Every ported value carries its source as a comment: file and line at the pinned version.
- The port is checked against images of the original: the same component in the same
  state, rendered by the original and by this project, compared with numbers.
- Material 3 as that library implements it. Material 3 Expressive is not part of it.

## Consequences

- A question about a look is answered by reading the source at the pinned version, not by
  the specification and not by taste.
- Ported files keep a header naming Flutter, the package, the version, the copyright line
  and the license. `THIRD_PARTY_NOTICES.md` carries the license text.
- Moving to a newer version is deliberate work: the pin, every value that changed and the
  reference images move together.
- Where Qt and the original differ in principle (text shaping, the scene graph), the
  difference is measured and written down instead of hidden.
