// A Material surface with the medium shape at each M3 elevation level, 0 to 5.
//
// material_ui 1.13.0 has no public constants for the levels. The six
// elevations are the steps of the package's own level table,
// _surfaceTintElevationOpacities in lib/src/elevation_overlay.dart:163-170
// ("Elevation level 0" to "Elevation level 5": 0, 1, 3, 6, 8, 12). The
// component defaults under lib/src/generated/ use the lower four:
//
//   level 0   0    app_bar_defaults_m3.g.dart:13, chip_defaults_m3.g.dart:13
//   level 1   1    card_defaults_m3.g.dart:12, bottom_sheet_defaults_m3.g.dart:13
//   level 2   3    navigation_bar_defaults_m3.g.dart:14, bottom_app_bar_defaults_m3.g.dart:13
//   level 3   6    dialog_defaults_m3.g.dart:14, fab_defaults_m3.g.dart:13
//   level 4   8    fab_defaults_m3.g.dart:15 (hover)
//   level 5   12   only in the level table
//
// The medium shape (12) is the one of card_defaults_m3.g.dart:28.
//
// One scene per level, `level_0` to `level_5`, each a single surface of
// 64 x 48 at [32, 32] in a scene of 128 x 112: the surface and 32 px around
// it, room for the largest shadow (level 5: 12 px down and 16 px of blur).
// Two states:
//   - `plain`: the Material as the package builds it by default: the surface
//     color, the scheme's shadow color and no surface tint (surfaceTintColor
//     is null);
//   - `tinted`: the scheme's surfaceTint is passed, which makes the package
//     blend it in by level (ElevationOverlay.applySurfaceTint).
//
// Shadows blur differently across renderers; the tolerances that follow from
// that are set per scene once both sides are measured at the pixel ratio 3.

import 'package:material_ui/material_ui.dart';

import '../scene.dart';

/// The elevation of each level.
const List<double> _levels = <double>[0, 1, 3, 6, 8, 12];

Scene _levelScene(int index) {
  return Scene(
    id: 'elevation/level_$index',
    size: const Size(128, 112),
    states: const <String>['plain', 'tinted'],
    platforms: const <String>['macos'],
    parts: <Part>[Part.surface('surface')],
    builder: (SceneContext context) => Material(
      key: partKey('surface'),
      elevation: _levels[index],
      surfaceTintColor: context.state == 'tinted'
          ? context.colors.surfaceTint
          : null,
      shape: const RoundedRectangleBorder(
        borderRadius: BorderRadius.all(Radius.circular(12)),
      ),
      child: const SizedBox(width: 64, height: 48),
    ),
  );
}

final List<Scene> elevationScenes = <Scene>[
  for (int index = 0; index < _levels.length; index++) _levelScene(index),
];
