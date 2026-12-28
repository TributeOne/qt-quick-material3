# 0034. A button's shape does not step at the end of an interrupted way

Status: accepted (2026-12-28)

An exception from [0001](0001-port-from-flutter-pinned.md) and
[0032](0032-material-3-expressive-as-a-second-level.md) for one rule. Both stay in force for
everything else.

## Context

A button of Material 3 Expressive goes from one shape to the next over 200 ms. When it is
interrupted between a stadium and a rounded rectangle and sent to a rounded rectangle of
another radius, the framework keeps the radius it began with until the last moment
(`painting/stadium_border.dart:357-362`) and then shows the new one: the corners step by 4 in
the default and the medium size.

That is no rare case. A tap is shorter than 200 ms, so every tap that makes a round button
square is one: a button for play and pause, a round toggle button that is selected.

The options were to keep the step, since the port shows what the original shows, or to smooth
it.

## Decision

- On the way from what lies between a stadium and a rounded rectangle to a rounded rectangle of
  another radius, the drawn corner goes in a straight line, by the curve's value, from where it
  is to the new radius (`ButtonShape::lerp`, `src/material3/buttons/buttonshapemotion.cpp`).
- The radius alone going along by the curve's value was not enough: with it the corner can run
  past its end and come back, by up to 0.33 pixels in the default size and 0.25 in the medium
  one, depending on where the way was interrupted.
- Everything else of the way is the original's: its 200 ms, its curve, both ends, and every
  other rule. To the same radius the numbers stay the original's too.
- This is no licence to improve the source. Another deliberate difference needs its own reason
  and its own record.

## Consequences

- The tables of `tools/shape_reference` stay the original's. The test
  `buttons/buttonshapemotion` names the three cases in which the port differs and compares them
  with the straight line instead.
- No reference picture shows such a way: the scenes press a button at rest.
- When a later framework smooths the step itself, its rule replaces this one.
