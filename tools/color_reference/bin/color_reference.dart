// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the role mapping of ColorScheme.fromSeed and the
// choice of the scheme class in _buildDynamicScheme (color_scheme.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. All changes are part of this project (BSD-3-Clause, see LICENSE).

// Prints, as CSV on standard output, the color schemes that ColorScheme.fromSeed of the
// source gives for a list of seed colors: every variant, light and dark, four contrast
// levels, every role. The output is the reference the C++ implementation is tested
// against (tests/auto/color/data/seed_schemes.csv); see README.md.
//
// ColorScheme itself needs the Flutter framework, so this program repeats the two places
// of the source that matter, on the color package alone, which runs with plain Dart.

import 'package:material_color_utilities/material_color_utilities.dart';

const List<int> seeds = <int>[
  0xFF6750A4, // the primary color of the baseline scheme
  0xFF4285F4, // a blue
  0xFFEB0057, // a red
  0xFF00AB46, // a green
  0xFF000000, // black
  0xFFFFFFFF, // white
  0xFF8B4513, // a brown
];

const List<double> contrastLevels = <double>[0.0, 0.5, 1.0, -1.0];

// The enumerators of DynamicSchemeVariant, in its order (color_scheme.dart:30-63)
const List<String> variants = <String>[
  'tonalSpot',
  'fidelity',
  'monochrome',
  'neutral',
  'vibrant',
  'expressive',
  'content',
  'rainbow',
  'fruitSalad',
];

// _buildDynamicScheme (color_scheme.dart:2007-2067)
DynamicScheme buildDynamicScheme(bool isDark, int seed, String variant, double contrastLevel) {
  final Hct sourceColor = Hct.fromInt(seed);
  return switch (variant) {
    'tonalSpot' => SchemeTonalSpot(
        sourceColorHct: sourceColor, isDark: isDark, contrastLevel: contrastLevel),
    'fidelity' => SchemeFidelity(
        sourceColorHct: sourceColor, isDark: isDark, contrastLevel: contrastLevel),
    'content' => SchemeContent(
        sourceColorHct: sourceColor, isDark: isDark, contrastLevel: contrastLevel),
    'monochrome' => SchemeMonochrome(
        sourceColorHct: sourceColor, isDark: isDark, contrastLevel: contrastLevel),
    'neutral' => SchemeNeutral(
        sourceColorHct: sourceColor, isDark: isDark, contrastLevel: contrastLevel),
    'vibrant' => SchemeVibrant(
        sourceColorHct: sourceColor, isDark: isDark, contrastLevel: contrastLevel),
    'expressive' => SchemeExpressive(
        sourceColorHct: sourceColor, isDark: isDark, contrastLevel: contrastLevel),
    'rainbow' => SchemeRainbow(
        sourceColorHct: sourceColor, isDark: isDark, contrastLevel: contrastLevel),
    'fruitSalad' => SchemeFruitSalad(
        sourceColorHct: sourceColor, isDark: isDark, contrastLevel: contrastLevel),
    _ => throw ArgumentError.value(variant, 'variant'),
  };
}

// The roles ColorScheme.fromSeed fills and the dynamic color each one comes from, in the
// order of the source (color_scheme.dart:355-432). The last three are deprecated there.
final Map<String, DynamicColor> roles = <String, DynamicColor>{
  'primary': MaterialDynamicColors.primary, // :355
  'onPrimary': MaterialDynamicColors.onPrimary, // :356
  'primaryContainer': MaterialDynamicColors.primaryContainer, // :358
  'onPrimaryContainer': MaterialDynamicColors.onPrimaryContainer, // :360
  'primaryFixed': MaterialDynamicColors.primaryFixed, // :361
  'primaryFixedDim': MaterialDynamicColors.primaryFixedDim, // :363
  'onPrimaryFixed': MaterialDynamicColors.onPrimaryFixed, // :364
  'onPrimaryFixedVariant': MaterialDynamicColors.onPrimaryFixedVariant, // :367
  'secondary': MaterialDynamicColors.secondary, // :368
  'onSecondary': MaterialDynamicColors.onSecondary, // :369
  'secondaryContainer': MaterialDynamicColors.secondaryContainer, // :371
  'onSecondaryContainer': MaterialDynamicColors.onSecondaryContainer, // :373
  'secondaryFixed': MaterialDynamicColors.secondaryFixed, // :374
  'secondaryFixedDim': MaterialDynamicColors.secondaryFixedDim, // :376
  'onSecondaryFixed': MaterialDynamicColors.onSecondaryFixed, // :378
  'onSecondaryFixedVariant': MaterialDynamicColors.onSecondaryFixedVariant, // :381
  'tertiary': MaterialDynamicColors.tertiary, // :382
  'onTertiary': MaterialDynamicColors.onTertiary, // :383
  'tertiaryContainer': MaterialDynamicColors.tertiaryContainer, // :385
  'onTertiaryContainer': MaterialDynamicColors.onTertiaryContainer, // :387
  'tertiaryFixed': MaterialDynamicColors.tertiaryFixed, // :388
  'tertiaryFixedDim': MaterialDynamicColors.tertiaryFixedDim, // :390
  'onTertiaryFixed': MaterialDynamicColors.onTertiaryFixed, // :392
  'onTertiaryFixedVariant': MaterialDynamicColors.onTertiaryFixedVariant, // :395
  'error': MaterialDynamicColors.error, // :396
  'onError': MaterialDynamicColors.onError, // :397
  'errorContainer': MaterialDynamicColors.errorContainer, // :398
  'onErrorContainer': MaterialDynamicColors.onErrorContainer, // :400
  'outline': MaterialDynamicColors.outline, // :401
  'outlineVariant': MaterialDynamicColors.outlineVariant, // :402
  'surface': MaterialDynamicColors.surface, // :403
  'surfaceDim': MaterialDynamicColors.surfaceDim, // :404
  'surfaceBright': MaterialDynamicColors.surfaceBright, // :405
  'surfaceContainerLowest': MaterialDynamicColors.surfaceContainerLowest, // :408
  'surfaceContainerLow': MaterialDynamicColors.surfaceContainerLow, // :410
  'surfaceContainer': MaterialDynamicColors.surfaceContainer, // :412
  'surfaceContainerHigh': MaterialDynamicColors.surfaceContainerHigh, // :414
  'surfaceContainerHighest': MaterialDynamicColors.surfaceContainerHighest, // :417
  'onSurface': MaterialDynamicColors.onSurface, // :418
  'onSurfaceVariant': MaterialDynamicColors.onSurfaceVariant, // :420
  'inverseSurface': MaterialDynamicColors.inverseSurface, // :421
  'onInverseSurface': MaterialDynamicColors.inverseOnSurface, // :423
  'inversePrimary': MaterialDynamicColors.inversePrimary, // :424
  'shadow': MaterialDynamicColors.shadow, // :425
  'scrim': MaterialDynamicColors.scrim, // :426
  'surfaceTint': MaterialDynamicColors.primary, // :427
  'background': MaterialDynamicColors.background, // :430
  'onBackground': MaterialDynamicColors.onBackground, // :431
  'surfaceVariant': MaterialDynamicColors.surfaceVariant, // :432
};

String hex(int argb) => argb.toRadixString(16).padLeft(8, '0').toUpperCase();

void main() {
  print(<String>['seed', 'brightness', 'contrastLevel', 'variant', ...roles.keys].join(','));
  for (final int seed in seeds) {
    for (final bool isDark in <bool>[false, true]) {
      for (final double contrastLevel in contrastLevels) {
        for (final String variant in variants) {
          final DynamicScheme scheme = buildDynamicScheme(isDark, seed, variant, contrastLevel);
          print(<String>[
            hex(seed),
            isDark ? 'dark' : 'light',
            contrastLevel.toStringAsFixed(1),
            variant,
            for (final DynamicColor color in roles.values) hex(color.getArgb(scheme)),
          ].join(','));
        }
      }
    }
  }
}
