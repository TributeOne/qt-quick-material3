// LoadingIndicator, the loading indicator of Material 3 Expressive, as an app
// gets it without arguments, and LoadingIndicator.contained. The widget has
// one set of defaults, whatever the variant of the theme
// (lib/src/loading_indicator.dart:513-515).
//
// The indicator is 48 by 48 (generated/loading_indicator_defaults_m3e.g.dart:
// 20). Nothing of the shape has a box of its own; the parts are:
//   - `indicator`: the active indicator, the square in the middle that the
//     shape is drawn in, 38 of the 48 of the shorter side
//     (generated/loading_indicator_defaults_m3e.g.dart:24,
//     loading_indicator.dart:587-592), computed from the box of the painter.
//     The shape itself is smaller: the shapes are scaled so that each stays
//     in that square however it is turned (loading_indicator.dart:477-498).
//   - `container`: the box of the contained indicator's decoration, a
//     StadiumBorder in primaryContainer, a circle at this size
//     (loading_indicator.dart:528-536).
//
// Determinate (loading_indicator.dart:313-326): the circle at 0, on its way
// to the soft burst, which it is at 1, turned by half a turn against the
// clock over the range.
//
// Indeterminate (loading_indicator.dart:330-347): a morph to the next shape
// every 650 ms (line 33) by a spring of the mass 1, the stiffness 200 and the
// damping ratio 0.6 (lines 46-52), with a quarter turn for each morph, and
// one turn in 4666 ms besides (line 37). Time points: 100 ms (on the way from
// the soft burst to the cookie of nine sides), 325 ms (beyond the cookie,
// where the spring carries it), 650 ms (the cookie, at the start of the
// second morph), 1000 ms (near the pentagon) and 3000 ms (in the fifth
// morph, from the sunny to the cookie of four sides).

import 'dart:math' as math;

import 'package:flutter_test/flutter_test.dart';
import 'package:material_ui/material_ui.dart';

import '../scene.dart';

final Finder _paint = inside(find.byKey(targetKey), find.byType(CustomPaint));

// generated/loading_indicator_defaults_m3e.g.dart:24, which is private
const double _activeIndicatorScale = 38.0 / 48.0;

// The square of the active indicator in the box of the painter
// (loading_indicator.dart:587, 592)
Rect? _activeIndicator(Rect box, Element element, RenderBox scene) {
  final double side = math.min(box.width, box.height) * _activeIndicatorScale;
  return Rect.fromCenter(center: box.center, width: side, height: side);
}

List<Part> _parts({required bool contained}) => <Part>[
  if (contained)
    Part.surface(
      'container',
      inside(find.byKey(targetKey), find.byType(DecoratedBox)),
    ),
  Part.surface('indicator', _paint, _activeIndicator),
];

Scene _indicator(
  String name, {
  double? value,
  bool contained = false,
  List<String> states = const <String>['enabled'],
  List<String> themes = const <String>['light'],
}) {
  return Scene(
    id: 'loading_indicator/$name',
    size: const Size(96, 96),
    states: states,
    themes: themes,
    platforms: const <String>['macos'],
    notes: const <String>[identicalOnEveryPlatform],
    parts: _parts(contained: contained),
    builder: (SceneContext context) => contained
        ? LoadingIndicator.contained(key: targetKey, value: value)
        : LoadingIndicator(key: targetKey, value: value),
  );
}

final List<Scene> loadingIndicatorScenes = <Scene>[
  _indicator('determinate_0', value: 0),
  _indicator(
    'determinate_50',
    value: 0.5,
    themes: const <String>['light', 'dark'],
  ),
  _indicator('determinate_100', value: 1),
  _indicator(
    'contained_determinate_50',
    value: 0.5,
    contained: true,
    themes: const <String>['light', 'dark'],
  ),
  _indicator(
    'indeterminate',
    states: const <String>[
      'indeterminate-0100',
      'indeterminate-0325',
      'indeterminate-0650',
      'indeterminate-1000',
      'indeterminate-3000',
    ],
  ),
  _indicator(
    'contained_indeterminate',
    contained: true,
    states: const <String>['indeterminate-0325'],
  ),
];
