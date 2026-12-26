# 0033. A part from Compose is compared with the running original, step by step

Status: accepted (2026-12-26)

Adds to [0032](0032-material-3-expressive-as-a-second-level.md), in its point "Checks".
Everything else of 0032 stays in force.

## Context

0032 takes the parts of Material 3 Expressive that the source does not have from Material's
library for Jetpack Compose, and says of their checks: such a part "has no image of an original
that this project can make" and is checked against the values of its origin, by measuring the
items and their pixels, motion in stepped time.

That checks that the port does what was read from the origin. It does not check the reading.
Which spring moves which property, from where to where, what starts it and what happens when
it is given another end on its way: a wrong reading of these passes every test against the
read values, and shows only in use, or never.

The original can be run without a device. Compose Material 3 at the pinned version runs on
the JVM under Robolectric, with the test clock stopped and moved frame by frame, and draws
with Android's own graphics library. The capture program of the image comparison
(`tools/compare/capture`) already moves its scenes with a stopped clock.

The options were:

- Keep 0032's checks as they are. Then the motion of every part from Compose rests on one
  reading of its source.
- Compare recordings in real time. They depend on the machine and its load and are never
  the same twice.
- Play the same scene on both sides with a stopped clock in equal steps, and compare what
  the pictures show.

## Decision

A part ported from Compose is compared with the running original, as stop motion.

- **Both sides play one scene in fixed steps.** `tools/compose_reference` plays a scene of
  Compose Material 3 at the version pinned in `cmake/SourcePin.cmake`; the capture program
  plays the scene of the same name with the style. Each writes one picture per step of 8 ms
  of animation time, at device pixel ratio 3
  ([0013](0013-comparison-at-pixel-ratio-3.md)).
- **What is compared is measured from the pictures**, the same way on both sides: a scene
  paints each part it follows in a marker color, and where that part is and how large it is
  in every picture is the track of the part. Neither side reports numbers of its own.
- **Three comparisons per part and quantity:** the values themselves, in logical pixels;
  the course from the first to the last value as a share of the range, for a quantity whose
  end values deliberately differ; and the change from one step to the next, where a jump of
  the port that the original does not have is reported with its frame.
- **The original's latency is not reproduced.** Its harness needs a few frames after the
  trigger before the motion begins; the port starts at the trigger. The comparison sets the
  two series on their first motion, and a port that starts later than the original by more
  than a limit is a deviation.
- **A deliberate difference is written down**, in an `expectations.json` beside the
  original's track: the part and quantity, how it is compared instead, and the reason. The
  report prints the reasons. A difference the README lists under its known differences from
  the original is entered there and nowhere silently.
- **Checked in are the tracks, not the pictures.** `tools/compose_reference/reference` holds
  what was measured from the original, a few kilobytes per scene, with the versions it was
  measured at. Pictures of either side are made where the tool runs.
- **The tests against the read values stay.** They say where a value comes from, with file
  and line; the comparison says whether the whole behaves as the original does.
- **A part from Compose gets its scenes with the part**, as a ported component gets its
  scenes in `tools/golden` and `tools/compare`: the trigger that starts its motion, in both
  motion schemes.

## Consequences

- 0032's sentence that such a part has no image of an original holds no longer. It still
  has no reference image of a state at rest: looks at rest stay those of the source, and the
  comparison is of motion.
- The tool needs a JDK and the Android SDK, and downloads Compose, Robolectric and an image
  of Android when it first runs. Nothing of that is needed to build or test the library, and
  no test of `ctest` depends on it.
- Robolectric draws with Android's graphics library, not on a device. Position, size and
  shape are compared; text and shadows are not what the tracks follow.
- Compose places its parts on whole device pixels and the port does not. Every limit is
  widened by one device pixel of the original.
- What a stopped clock cannot show stays outside: a jump that happens only in a real window
  in real time, or only after a certain way through an app.
- Moving the pin of Compose is one change with the tracks: they are measured again, and a
  track that changed is a finding to read before it is accepted.
- The Gradle wrapper that starts the tool is another project's code in the tool's folder
  and has its section in `THIRD_PARTY_NOTICES.md`.
