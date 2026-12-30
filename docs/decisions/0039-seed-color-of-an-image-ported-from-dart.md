# 0039. The seed color of an image is ported from Dart

Status: accepted (2026-12-30)

## Context

The source makes a color scheme from an image (`ColorScheme.fromImageProvider`): it scales the
image down, finds 128 colors in it, scores them and computes the scheme from the best one. The
colors and the score come from the same package `material_color_utilities` that computes a scheme
from a seed, and [decision 0006](0006-colors-and-color-utilities.md) says for that: Google's C++
as a copy, not a port from Dart.

For this part the premise of 0006 does not hold. At the pinned commit the C++ quantizers are
ports of the Java ones and compute other colors than the Dart package at the version the source
depends on:

- The first quantizer (`wu.cc`) cuts the fraction off the mean of a box; Dart rounds it. It also
  counts pixels that are not opaque, which Dart leaves out.
- The second one (`wsmeans.cc`) has 10 rounds, a random first assignment and a smallest movement;
  Dart has 5 rounds and an assignment by the index, and where the first quantizer found fewer
  colors than asked for it takes more from the image with Dart's random numbers.
- The score (`score.cc`) computes the same, but takes the colors in a sorted `std::map`; Dart
  takes them in the order in which they were found, which decides between equal scores.
- The hue and the chroma that the score reads (`cam.cc`) come out up to 0.007 degrees and
  0.00003 apart, since the C++ begins with written-out constants that Dart computes. 174 of all
  16.7 million colors have another whole degree by that, and the score counts by those.

## Decision

- The two quantizers and the score are ported from the Dart package
  (`src/material3/color/colorquantizer.cpp`, `colorscore.cpp`), with the numbers of Dart's
  `Random` for the seed the package uses, and with the hue and the chroma for the score.
- L\*a\*b\*, in which the second quantizer measures, is the copy of 0006: for every color it gives
  the same number as Dart, bit by bit. Nothing is added to `third_party/`.
- `ImageSeed` ends at the seed and does not make a scheme: `Theme.colorSchemeSeed` and
  `Theme.colorSchemeVariant` do that for every seed.
- It reads local files and resources and never a network: which covers an app fetches, and when,
  is the app's affair.

## Consequences

- The seed is the source's, exactly, for the same pixels. The test `color/imageseedcolor` holds
  that step by step, with the data that `tools/color_reference` makes with the Dart package.
- A large image is scaled as the source's software renderer does it. The ones for graphics cards
  take another pixel here and there, so an app on a phone can have another seed for some images
  in the source itself.
- The pixels of a file are Qt's decoder's. For a JPEG file they can differ by a little from those
  of the source's decoder, and the seed with them.
- Moving the pin of the Dart package means comparing these files with it too.
