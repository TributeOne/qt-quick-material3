// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): what ColorScheme.fromImageProvider does with an
// image before it has a seed color (color_scheme.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. All changes are part of this project (BSD-3-Clause, see LICENSE).

// Prints, as CSV on standard output, what ColorScheme.fromImageProvider of the source finds
// in a list of generated images: the starting clusters, the colors with their populations and
// the seed color. The output is the reference the C++ implementation is tested against
// (tests/auto/color/data/image_seeds.csv); see README.md. With the argument "random" it prints
// numbers of dart:math's Random instead (tests/auto/color/data/dart_random.csv).
//
// The images are made of whole numbers only, by the functions below. The test
// (tests/auto/color/tst_imageseedcolor.cpp) has the same functions in C++.

import 'dart:math' show Random, max;
import 'dart:typed_data' show Float32List;

import 'package:material_color_utilities/material_color_utilities.dart';

// A generator of its own for the noise, so that the images do not depend on a library
class Noise {
  int _state;

  Noise(this._state);

  // 0 to 255
  int next() {
    _state = (_state * 1103515245 + 12345) & 0x7fffffff;
    return (_state >> 16) & 0xff;
  }
}

int argb(int a, int r, int g, int b) => (a << 24) | (r << 16) | (g << 8) | b;
int rgb(int r, int g, int b) => argb(255, r, g, b);

// The pixels of an image as AARRGGBB with premultiplied alpha, row by row
List<int> pixelsOf(String pattern, int width, int height) {
  final noise = Noise(42);
  final pixels = <int>[];
  for (var y = 0; y < height; y++) {
    for (var x = 0; x < width; x++) {
      // the place in the image from 0 to 255
      final int u = x * 255 ~/ max(1, width - 1);
      final int v = y * 255 ~/ max(1, height - 1);
      pixels.add(switch (pattern) {
        'gradient' => rgb(u, v, 255 - u),
        'narrowGradient' => rgb(120 + u ~/ 8, 60 + v ~/ 8, 90 + (u + v) ~/ 32),
        'oneColor' => rgb(0xB3, 0x26, 0x1E),
        'oneGrey' => rgb(0x80, 0x80, 0x80),
        'twoColors' => x * 3 < width ? rgb(0x00, 0x6A, 0x6A) : rgb(0xF2, 0xB8, 0xB5),
        // eight colors in stripes of the same width: a tie of the populations
        'stripes' => const <int>[
            0xFFFF0000,
            0xFF00FF00,
            0xFF0000FF,
            0xFFFFFF00,
            0xFF00FFFF,
            0xFFFF00FF,
            0xFF804000,
            0xFF004080,
          ][x * 8 ~/ width],
        // 100 colors that lie close together: the first quantizer finds fewer of them, and
        // the second one takes more by chance
        'closeColors' => rgb(100 + (x * 10 ~/ width), 40 + (y * 10 ~/ height), 160),
        // 100 colors, some rare: more of the later ones
        'unevenColors' => () {
            final int i = (x * y) % 100;
            return rgb(20 + i * 2, 200 - i, (i * 37) % 256);
          }(),
        'noise' => rgb(noise.next(), noise.next(), noise.next()),
        'darkNoise' => rgb(noise.next() ~/ 8, noise.next() ~/ 10, noise.next() ~/ 6),
        'greyRamp' => rgb(u, u, u),
        'greyNoise' => () {
            final int grey = noise.next();
            return rgb(grey, grey, grey);
          }(),
        // a picture with a small area of color in much grey
        'accent' => x * 12 < width && y * 6 < height
            ? rgb(0xE0, 0x40 + noise.next() ~/ 16, 0x20)
            : () {
                final int grey = 40 + noise.next() ~/ 2;
                return rgb(grey, grey, grey);
              }(),
        // areas with noise over them, as a photograph has
        'areas' => () {
            final int area = (x * 3 ~/ width) + 3 * (y * 3 ~/ height);
            final int n = noise.next() ~/ 12;
            return rgb(30 + area * 22 + n, 180 - area * 15 + n, 60 + (area * 71) % 160 + n);
          }(),
        // half of the pixels not opaque: the first quantizer leaves them out
        'halfTransparent' => () {
            final int a = x.isEven ? 255 : 128;
            return argb(a, noise.next() * a ~/ 255, 60 * a ~/ 255, v * a ~/ 255);
          }(),
        'translucent' => argb(100, u * 100 ~/ 255, 20, v * 100 ~/ 255),
        'transparent' => 0,
        _ => throw ArgumentError.value(pattern, 'pattern'),
      });
    }
  }
  return pixels;
}

// The pixels of the image that _imageProviderToScaled draws (color_scheme.dart:1940-1976):
// at most 112 in each direction, scaled with FilterQuality.none (sourceIndex()).
double single(double value) => (Float32List(1)..[0] = value)[0];

// The pixel of the image that Flutter's software renderer takes for a scaled one: the one at its
// center, computed with single precision, and between two of them the one before. This gives what
// `flutter test` (3.47.9) draws in both directions of 1609 sizes; Impeller, which draws with the
// graphics card, takes the one or the other where a center is between two.
int sourceIndex(int index, int size, double paintSize) {
  final double step = single(1 / single(single(paintSize) / size));
  return single((index + 0.5) * step).ceil() - 1;
}

(int, int, List<int>) scaled(List<int> pixels, int width, int height) {
  const maxDimension = 112.0;
  double paintWidth = width.toDouble();
  double paintHeight = height.toDouble();
  if (width > maxDimension || height > maxDimension) {
    paintWidth = (width > height) ? maxDimension : (maxDimension / height) * width;
    paintHeight = (height > width) ? maxDimension : (maxDimension / width) * height;
  }
  final int scaledWidth = paintWidth.toInt();
  final int scaledHeight = paintHeight.toInt();
  final result = <int>[];
  for (var y = 0; y < scaledHeight; y++) {
    final int sourceY = sourceIndex(y, height, paintHeight);
    for (var x = 0; x < scaledWidth; x++) {
      final int sourceX = sourceIndex(x, width, paintWidth);
      result.add(pixels[sourceY * width + sourceX]);
    }
  }
  return (scaledWidth, scaledHeight, result);
}

// Swaps red and blue: a pixel as the source reads it out of the image's bytes, which lie as
// R, G, B, A (toByteData, color_scheme.dart:1929), and the way back (_getArgbFromAbgr,
// color_scheme.dart:1997-2005)
int swapped(int color) => (color & 0xFF00FF00) | ((color & 0xFF) << 16) | ((color >> 16) & 0xFF);

String hex(int argb) => argb.toRadixString(16).padLeft(8, '0').toUpperCase();

const int colorCount = 128; // color_scheme.dart:1933

const List<(String, int, int)> images = <(String, int, int)>[
  ('gradient', 112, 112),
  ('gradient', 64, 48),
  ('gradient', 300, 200),
  ('gradient', 90, 200),
  ('gradient', 113, 113),
  ('narrowGradient', 112, 112),
  ('narrowGradient', 224, 224),
  ('oneColor', 1, 1),
  ('oneColor', 640, 427),
  ('oneGrey', 50, 50),
  ('twoColors', 2, 1),
  ('twoColors', 500, 250),
  ('stripes', 112, 112),
  ('stripes', 33, 7),
  ('closeColors', 112, 112),
  ('closeColors', 300, 300),
  ('closeColors', 20, 30),
  ('unevenColors', 112, 112),
  ('unevenColors', 250, 131),
  ('noise', 112, 112),
  ('noise', 31, 17),
  ('noise', 12, 10),
  ('noise', 200, 113),
  ('darkNoise', 112, 112),
  ('darkNoise', 80, 111),
  ('greyRamp', 112, 112),
  ('greyNoise', 111, 60),
  ('accent', 112, 112),
  ('accent', 600, 600),
  ('areas', 112, 112),
  ('areas', 640, 640),
  ('areas', 1000, 9),
  ('halfTransparent', 112, 112),
  ('halfTransparent', 40, 40),
  ('translucent', 60, 60),
  ('transparent', 16, 16),
];

Future<void> printImages() async {
  print('pattern,width,height,scaledWidth,scaledHeight,startingClusters,colors,seed');
  for (final (String pattern, int width, int height) in images) {
    final (int scaledWidth, int scaledHeight, List<int> pixels) = scaled(
      pixelsOf(pattern, width, height),
      width,
      height,
    );
    final List<int> read = pixels.map(swapped).toList();
    // what QuantizerCelebi hands from its first quantizer to the second one
    final QuantizerResult starting = await QuantizerWu().quantize(read, colorCount);
    final QuantizerResult result = await QuantizerCelebi().quantize(read, colorCount);
    // color_scheme.dart:1824-1829
    final Map<int, int> colorToCount = result.colorToCount.map(
      (int key, int value) => MapEntry<int, int>(swapped(key), value),
    );
    final int seed = Score.score(colorToCount, desired: 1).first;
    print(
      <String>[
        pattern,
        '$width',
        '$height',
        '$scaledWidth',
        '$scaledHeight',
        starting.colorToCount.keys.map(hex).join(' '),
        colorToCount.entries.map((entry) => '${hex(entry.key)}:${entry.value}').join(' '),
        hex(seed),
      ].join(','),
    );
  }
}

// The seed is the one of the quantizer (quantizer_wsmeans.dart:86 in the package). The bounds:
// 1 and a power of two, for which it has a way of its own, the largest number of pixels, and
// one so large that numbers are thrown away and drawn again.
void printRandom() {
  print('max,numbers');
  for (final int bound in const <int>[1, 7, 100, 128, 12544, 3000000000]) {
    final random = Random(0x42688);
    print('$bound,${List<int>.generate(40, (_) => random.nextInt(bound)).join(' ')}');
  }
}

Future<void> main(List<String> arguments) async {
  if (arguments.length == 1 && arguments.first == 'random') {
    printRandom();
  } else {
    await printImages();
  }
}
