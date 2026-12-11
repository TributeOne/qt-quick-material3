// LinearProgressIndicator and CircularProgressIndicator as an app gets them
// without arguments. Both default to the 2023 look: `year2023` falls back to
// true (lib/src/progress_indicator.dart:609 and 1162), so there is no track
// gap and no stop indicator, the linear track is a plain bar and the
// circular indicator has no track.
//
// Nothing of an indicator has a box of its own; the parts are computed from
// the values of the package's painter:
//   - linear `track`: the whole bar. `indicator`: the bar from 0 to the
//     value, or, indeterminate, the first of the two moving lines;
//     `indicator_2` is the second line. A line that is not painted at a time
//     point is left out.
//   - circular `indicator`: the bounding square of the full circle, stroke
//     included (the 36 px box plus half the 4 px stroke on each side).
//     `track` is listed only where a track is painted, which is never the
//     case with the defaults.
//
// Indeterminate, linear (progress_indicator.dart): one cycle is 1800 ms
// (_kIndeterminateLinearDuration, line 25), repeated. On the cycle's 0..1
// time, as fractions of the width, in milliseconds of the cycle:
//   line 1 head  Interval(0, 750)      Cubic(0.2, 0.0, 0.8, 1.0)   lines 191-195
//   line 1 tail  Interval(333, 1083)   Cubic(0.4, 0.0, 1.0, 1.0)   lines 196-200
//   line 2 head  Interval(1000, 1567)  Cubic(0.0, 0.0, 0.65, 1.0)  lines 201-205
//   line 2 tail  Interval(1267, 1800)  Cubic(0.10, 0.0, 0.45, 1.0) lines 206-210
// Time points: 300, 700, 1200 and 1500 ms.
//
// Indeterminate, circular: the controller runs 1333 * 2222 ms (line 28) and
// repeats. The arc's head and tail each run a 1333 ms cycle (head in its
// first half, tail in its second, both Curves.fastOutSlowIn, lines
// 1092-1097) and the whole arc rotates once per 2222 ms (lines 1099-1101).
// Time points: 200, 500, 800 and 1100 ms, spread over one arc cycle.

import 'package:flutter_test/flutter_test.dart';
import 'package:material_ui/material_ui.dart';

import '../scene.dart';

final Finder _paint = inside(find.byKey(targetKey), find.byType(CustomPaint));

// The package's painters are private classes with public fields.
dynamic _painter(Element element) => (element.widget as CustomPaint).painter;

// The curves of the two lines, copied from progress_indicator.dart:191-210.
const int _cycle = 1800;
const Curve _line1Head = Interval(
  0.0,
  750.0 / _cycle,
  curve: Cubic(0.2, 0.0, 0.8, 1.0),
);
const Curve _line1Tail = Interval(
  333.0 / _cycle,
  (333.0 + 750.0) / _cycle,
  curve: Cubic(0.4, 0.0, 1.0, 1.0),
);
const Curve _line2Head = Interval(
  1000.0 / _cycle,
  (1000.0 + 567.0) / _cycle,
  curve: Cubic(0.0, 0.0, 0.65, 1.0),
);
const Curve _line2Tail = Interval(
  1267.0 / _cycle,
  (1267.0 + 533.0) / _cycle,
  curve: Cubic(0.10, 0.0, 0.45, 1.0),
);

Rect? _span(Rect bar, double start, double end) {
  if (end - start <= 0) {
    return null;
  }
  return Rect.fromLTRB(
    bar.left + start * bar.width,
    bar.top,
    bar.left + end * bar.width,
    bar.bottom,
  );
}

RectAdjust _linearLine(Curve head, Curve tail, {required bool first}) {
  return (Rect bar, Element element, RenderBox scene) {
    final dynamic painter = _painter(element);
    // ignore: avoid_dynamic_calls
    final value = painter.value as double?;
    if (value != null) {
      return first ? _span(bar, 0, value.clamp(0.0, 1.0)) : null;
    }
    // ignore: avoid_dynamic_calls
    final time = painter.animationValue as double;
    return _span(bar, tail.transform(time), head.transform(time));
  };
}

List<Part> _linearParts() => <Part>[
  Part.surface('track', _paint),
  Part.surface(
    'indicator',
    _paint,
    _linearLine(_line1Head, _line1Tail, first: true),
  ),
  Part.surface(
    'indicator_2',
    _paint,
    _linearLine(_line2Head, _line2Tail, first: false),
  ),
];

Rect _circle(Rect box, Element element) {
  final dynamic painter = _painter(element);
  // ignore: avoid_dynamic_calls
  final strokeWidth = painter.strokeWidth as double;
  // ignore: avoid_dynamic_calls
  final strokeAlign = painter.strokeAlign as double;
  // The arc's rect as the painter lays it out, plus half the stroke.
  final double strokeOffset = strokeWidth / 2 * -strokeAlign;
  return box.deflate(strokeOffset).inflate(strokeWidth / 2);
}

List<Part> _circularParts() => <Part>[
  Part.surface('track', _paint, (Rect box, Element element, RenderBox scene) {
    // ignore: avoid_dynamic_calls
    return _painter(element).trackColor == null ? null : _circle(box, element);
  }),
  Part.surface(
    'indicator',
    _paint,
    (Rect box, Element element, RenderBox scene) => _circle(box, element),
  ),
];

Scene _linear(
  String name, {
  double? value,
  List<String> states = const <String>['enabled'],
  List<String> themes = const <String>['light'],
}) {
  return Scene(
    id: 'linear_progress/$name',
    size: const Size(240, 48),
    states: states,
    themes: themes,
    platforms: const <String>['macos'],
    notes: const <String>[identicalOnEveryPlatform],
    parts: _linearParts(),
    builder: (SceneContext context) => SizedBox(
      width: 200,
      child: LinearProgressIndicator(key: targetKey, value: value),
    ),
  );
}

Scene _circular(
  String name, {
  double? value,
  List<String> states = const <String>['enabled'],
  List<String> themes = const <String>['light'],
}) {
  return Scene(
    id: 'circular_progress/$name',
    size: const Size(96, 96),
    states: states,
    themes: themes,
    platforms: const <String>['macos'],
    notes: const <String>[identicalOnEveryPlatform],
    parts: _circularParts(),
    builder: (SceneContext context) =>
        CircularProgressIndicator(key: targetKey, value: value),
  );
}

final List<Scene> progressScenes = <Scene>[
  _linear('determinate_25', value: 0.25),
  _linear(
    'determinate_50',
    value: 0.5,
    themes: const <String>['light', 'dark'],
  ),
  _linear('determinate_100', value: 1),
  _linear(
    'indeterminate',
    states: const <String>[
      'indeterminate-0300',
      'indeterminate-0700',
      'indeterminate-1200',
      'indeterminate-1500',
    ],
  ),
  _circular('determinate_25', value: 0.25),
  _circular(
    'determinate_50',
    value: 0.5,
    themes: const <String>['light', 'dark'],
  ),
  _circular('determinate_100', value: 1),
  _circular(
    'indeterminate',
    states: const <String>[
      'indeterminate-0200',
      'indeterminate-0500',
      'indeterminate-0800',
      'indeterminate-1100',
    ],
  ),
];
