// SPDX-License-Identifier: BSD-3-Clause
// Writes what the original gives for its shapes, for morphs between them and for its loading
// indicator: the Material library's RoundedPolygon and Morph (shapes/), its MaterialShapes
// (material_shapes.dart) and its LoadingIndicator (loading_indicator.dart). Nothing of the
// original is repeated here but the eleven lines of LoadingIndicator._rotate, which is
// private: the program calls the original and writes down what it answers. The output,
// build/polygon_reference.txt, is the reference the C++ port is tested against
// (tests/auto/polygon/, tests/auto/loadingindicator/); see README.md.
//
// A test file because the shapes and the widget need the engine's dart:ui, which plain Dart
// does not have: it is run by `flutter test`.

// The library of the shapes marks most of what is read here as internal.
// ignore_for_file: invalid_use_of_internal_member, implementation_imports

import 'dart:io';
import 'dart:math' as math;

import 'package:flutter_test/flutter_test.dart';
import 'package:material_ui/material_ui.dart';
import 'package:material_ui/src/shapes/cubic.dart';
import 'package:material_ui/src/shapes/features.dart';
import 'package:material_ui/src/shapes/morph.dart';
import 'package:material_ui/src/shapes/rounded_polygon.dart';

// LoadingIndicator._rotate (loading_indicator.dart:273-283), which the widget keeps to
// itself: the circle its determinate form begins with is turned by it
// (loading_indicator.dart:267). The table of the poses below is the widget's own.
RoundedPolygon rotate(RoundedPolygon polygon, double angle) {
  final Offset center = polygon.calculateBounds().center;
  final double cos = math.cos(angle);
  final double sin = math.sin(angle);

  return polygon.transformed((double x, double y) {
    final double dx = x - center.dx;
    final double dy = y - center.dy;
    return (center.dx + dx * cos - dy * sin, center.dy + dx * sin + dy * cos);
  });
}

// The shapes of MaterialShapes in the order of MaterialShapes.all, under their names
final Map<String, RoundedPolygon> catalog = <String, RoundedPolygon>{
  'circle': MaterialShapes.circle,
  'square': MaterialShapes.square,
  'slanted': MaterialShapes.slanted,
  'arch': MaterialShapes.arch,
  'semiCircle': MaterialShapes.semiCircle,
  'oval': MaterialShapes.oval,
  'pill': MaterialShapes.pill,
  'triangle': MaterialShapes.triangle,
  'arrow': MaterialShapes.arrow,
  'fan': MaterialShapes.fan,
  'diamond': MaterialShapes.diamond,
  'clamShell': MaterialShapes.clamShell,
  'pentagon': MaterialShapes.pentagon,
  'gem': MaterialShapes.gem,
  'sunny': MaterialShapes.sunny,
  'verySunny': MaterialShapes.verySunny,
  'cookie4Sided': MaterialShapes.cookie4Sided,
  'cookie6Sided': MaterialShapes.cookie6Sided,
  'cookie7Sided': MaterialShapes.cookie7Sided,
  'cookie9Sided': MaterialShapes.cookie9Sided,
  'cookie12Sided': MaterialShapes.cookie12Sided,
  'clover4Leaf': MaterialShapes.clover4Leaf,
  'clover8Leaf': MaterialShapes.clover8Leaf,
  'burst': MaterialShapes.burst,
  'softBurst': MaterialShapes.softBurst,
  'boom': MaterialShapes.boom,
  'softBoom': MaterialShapes.softBoom,
  'flower': MaterialShapes.flower,
  'puffy': MaterialShapes.puffy,
  'puffyDiamond': MaterialShapes.puffyDiamond,
  'ghostish': MaterialShapes.ghostish,
  'pixelCircle': MaterialShapes.pixelCircle,
  'pixelTriangle': MaterialShapes.pixelTriangle,
  'bun': MaterialShapes.bun,
  'heart': MaterialShapes.heart,
};

// Shapes that are not in the catalog, one for every way of making one that the catalog does
// not go or goes with other arguments. The test in C++ makes each of them again under its
// name.
final Map<String, RoundedPolygon> extras = <String, RoundedPolygon>{
  'x polygon5': RoundedPolygon(5),
  'x polygon6 rounded': RoundedPolygon(
    6,
    radius: 2,
    center: const Offset(1, -1),
    rounding: const CornerRounding(radius: 0.4, smoothing: 0.5),
  ),
  'x circle default': RoundedPolygon.circle(),
  // too little room on the short sides for the rounding and its smoothing
  'x rectangle smooth': RoundedPolygon.rectangle(
    width: 4,
    rounding: const CornerRounding(radius: 1.5, smoothing: 1),
  ),
  'x star inner': RoundedPolygon.star(
    numVerticesPerRadius: 5,
    radius: 2,
    innerRadius: 0.9,
    rounding: const CornerRounding(radius: 0.3),
    innerRounding: const CornerRounding(radius: 0.2, smoothing: 0.3),
  ),
  'x pill': RoundedPolygon.pill(),
  'x pill smooth': RoundedPolygon.pill(
    width: 1,
    height: 3,
    smoothing: 0.6,
    center: const Offset(2, 2),
  ),
  'x pillStar': RoundedPolygon.pillStar(),
  'x pillStar tall': RoundedPolygon.pillStar(
    width: 1,
    height: 2.5,
    numVerticesPerRadius: 6,
    innerRadiusRatio: 0.7,
    rounding: const CornerRounding(radius: 0.1),
    innerRounding: const CornerRounding(radius: 0.05, smoothing: 0.5),
    vertexSpacing: 0.2,
    startLocation: 0.3,
    center: const Offset(-1, 0.5),
  ),
  // the first shape of the determinate loading indicator (loading_indicator.dart:267)
  'x rotated circle': rotate(MaterialShapes.circle, 2 * math.pi / 20),
  // every shape of the catalog but the circle and the square is normalized; these are not
  'x pentagon not normalized': RoundedPolygon(
    5,
    radius: 3,
    center: const Offset(4, 5),
    rounding: const CornerRounding(radius: 0.5),
  ),
};

RoundedPolygon shapeNamed(String name) => catalog[name] ?? extras[name]!;

// A morph: its two shapes by their names, each normalized first or not
// (loading_indicator.dart:462-464 normalizes the shapes of an indicator)
class MorphCase {
  const MorphCase(this.name, this.start, this.end, {this.normalized = false});

  final String name;
  final String start;
  final String end;
  final bool normalized;

  Morph morph() {
    final RoundedPolygon a = shapeNamed(start);
    final RoundedPolygon b = shapeNamed(end);
    return normalized ? Morph(a.normalized(), b.normalized()) : Morph(a, b);
  }
}

const List<MorphCase> morphCases = <MorphCase>[
  // the seven of the indeterminate indicator (loading_indicator.dart:244-254, 461-469)
  MorphCase('indeterminate 0', 'softBurst', 'cookie9Sided', normalized: true),
  MorphCase('indeterminate 1', 'cookie9Sided', 'pentagon', normalized: true),
  MorphCase('indeterminate 2', 'pentagon', 'pill', normalized: true),
  MorphCase('indeterminate 3', 'pill', 'sunny', normalized: true),
  MorphCase('indeterminate 4', 'sunny', 'cookie4Sided', normalized: true),
  MorphCase('indeterminate 5', 'cookie4Sided', 'oval', normalized: true),
  MorphCase('indeterminate 6', 'oval', 'softBurst', normalized: true),
  // the one of the determinate indicator (loading_indicator.dart:262-270)
  MorphCase('determinate 0', 'x rotated circle', 'softBurst', normalized: true),
  // others, as they are
  MorphCase('circle to square', 'circle', 'square'),
  MorphCase('heart to bun', 'heart', 'bun'),
  MorphCase('pixels', 'pixelCircle', 'pixelTriangle'),
  MorphCase('arrow to ghostish', 'arrow', 'ghostish'),
  MorphCase('triangle to clover', 'triangle', 'clover8Leaf'),
  MorphCase('slanted to puffy', 'slanted', 'puffy'),
  MorphCase('pill star to star', 'x pillStar', 'x star inner'),
  MorphCase(
    'pentagon far to gem',
    'x pentagon not normalized',
    'gem',
    normalized: true,
  ),
  MorphCase('same', 'flower', 'flower'),
  // Pairs whose corners have the very same distance more than once: the order in which the
  // original's sort leaves equal entries decides which corners are mapped. A sort that
  // keeps equal entries in their order maps other corners in each of these.
  MorphCase('bun to triangle', 'bun', 'triangle'),
  MorphCase('puffy to triangle', 'puffy', 'triangle'),
  MorphCase('triangle to puffy', 'triangle', 'puffy'),
  MorphCase('clover to puffy diamond', 'clover8Leaf', 'puffyDiamond'),
  MorphCase('pixel circle to sunny', 'pixelCircle', 'sunny'),
];

// Where a morph is asked: its ends, on its way, and beyond its end, where the spring of the
// indicator carries it (loading_indicator.dart:41-42)
const List<double> morphProgresses = <double>[0.0, 0.25, 0.5, 1.0, 1.0625];

// A row of a table in C++, broken where a line of the test would pass 100 columns
String row(List<Object> fields) {
  const indent = '        ';
  final lines = <String>[];
  var line = '$indent{';
  for (var i = 0; i < fields.length; ++i) {
    final String field = '${fields[i]}${i + 1 < fields.length ? ',' : ' },'}';
    if (line.length + 1 + field.length > 100) {
      lines.add(line);
      line = '$indent ';
    }
    line = '$line $field';
  }
  lines.add(line);
  return lines.join('\n');
}

List<Object> cubicFields(CubicBezier c) => <Object>[
  c.anchor0X,
  c.anchor0Y,
  c.control0X,
  c.control0Y,
  c.control1X,
  c.control1Y,
  c.anchor1X,
  c.anchor1Y,
];

List<Object> rectFields(Rect r) => <Object>[r.left, r.top, r.right, r.bottom];

// The features of a shape as letters: E an edge, C a convex corner, c a concave one
String featureLetters(RoundedPolygon polygon) {
  final letters = StringBuffer();
  for (final PolygonFeature feature in polygon.features) {
    letters.write(
      feature.isEdge
          ? 'E'
          : feature.isConvexCorner
          ? 'C'
          : 'c',
    );
  }
  return letters.toString();
}

// What the painter of a loading indicator asks of the canvas
// (loading_indicator.dart:594-601), and nothing else of a canvas
class RecordingCanvas implements Canvas {
  final List<(double, double)> translations = <(double, double)>[];
  double? rotation;
  double? scaling;
  Path? path;
  Color? color;

  @override
  void save() {}

  @override
  void restore() {}

  @override
  void translate(double dx, double dy) => translations.add((dx, dy));

  @override
  void rotate(double radians) => rotation = radians;

  @override
  void scale(double sx, [double? sy]) {
    expect(sy, isNull);
    scaling = sx;
  }

  @override
  void drawPath(Path path, Paint paint) {
    this.path = path;
    color = paint.color;
  }

  @override
  dynamic noSuchMethod(Invocation invocation) => super.noSuchMethod(invocation);
}

final Finder painterFinder = find.descendant(
  of: find.byType(LoadingIndicator),
  matching: find.byType(CustomPaint),
);

// One row of the poses: what the indicator that is on the screen paints now
String pose(WidgetTester tester, String name, Object at) {
  final CustomPaint paint = tester.widget<CustomPaint>(painterFinder);
  final Size size = tester.getSize(painterFinder);
  final canvas = RecordingCanvas();
  paint.painter!.paint(canvas, size);
  expect(canvas.translations, hasLength(2));
  // the center of the indicator first (loading_indicator.dart:592, 596)
  expect(canvas.translations[0], (size.width / 2, size.height / 2));
  final Rect bounds = canvas.path!.getBounds();
  return row(<Object>[
    '"$name"',
    at,
    size.width,
    size.height,
    canvas.rotation!,
    canvas.scaling!,
    // the center of the path's bounds, as the painter takes it away
    // (loading_indicator.dart:591, 599)
    -canvas.translations[1].$1,
    -canvas.translations[1].$2,
    ...rectFields(bounds),
  ]);
}

Widget app(Widget indicator) {
  return Directionality(
    textDirection: TextDirection.ltr,
    child: Theme(
      data: ThemeData(),
      child: Center(child: indicator),
    ),
  );
}

// Microseconds since the indeterminate animation began. Whole frames of 120 and of 60 a
// second, the ends of the first morphs to the microsecond before and after, the end of the
// seven morphs (4550 ms), of a turn (4666 ms) and of the four quarter turns of 28 morphs
// (18200 ms).
const List<int> indeterminateTimes = <int>[
  0,
  8333,
  16667,
  50000,
  100000,
  200000,
  325000,
  500000,
  649999,
  650000,
  650001,
  666667,
  800000,
  1000000,
  1299999,
  1300000,
  1500000,
  1950000,
  2600000,
  3250000,
  3900000,
  4549999,
  4550000,
  4666000,
  4700000,
  5200000,
  9332000,
  18200000,
  20000000,
  61234567,
];

const List<double> determinateValues = <double>[
  0.0,
  0.001,
  0.1,
  0.25,
  0.5,
  0.75,
  0.999,
  1.0,
  // beyond the range: clamped (loading_indicator.dart:285)
  1.5,
  -1.0,
];

void main() {
  final out = StringBuffer();

  test('writes the reference of the shapes', () {
    final shapes = <String, RoundedPolygon>{...catalog, ...extras};
    expect(MaterialShapes.all, catalog.values.toList());

    out.writeln('        // polygon_reference: shapes begin');
    var offset = 0;
    for (final MapEntry<String, RoundedPolygon> shape in shapes.entries) {
      final RoundedPolygon polygon = shape.value;
      out.writeln(
        row(<Object>[
          '"${shape.key}"',
          '"${featureLetters(polygon)}"',
          offset,
          polygon.cubics.length,
          polygon.center.dx,
          polygon.center.dy,
          ...rectFields(polygon.calculateBounds()),
          ...rectFields(polygon.calculateApproximateBounds()),
          ...rectFields(polygon.calculateMaxBounds()),
        ]),
      );
      offset += polygon.cubics.length;
    }
    out.writeln('        // polygon_reference: shapes end');

    out.writeln('        // polygon_reference: shapecubics begin');
    for (final RoundedPolygon polygon in shapes.values) {
      for (final CubicBezier cubic in polygon.cubics) {
        out.writeln(row(cubicFields(cubic)));
      }
    }
    out.writeln('        // polygon_reference: shapecubics end');

    // The cubics of every feature of a few shapes, which are not those of the shape: the
    // shape leaves out the empty ones and begins in the middle of its first corner
    // (shapes/rounded_polygon.dart:429-516)
    out.writeln('        // polygon_reference: featurecubics begin');
    for (final name in <String>['pill', 'softBurst', 'x pillStar tall']) {
      final List<PolygonFeature> features = shapeNamed(name).features;
      for (var i = 0; i < features.length; ++i) {
        for (final CubicBezier cubic in features[i].cubics) {
          out.writeln(row(<Object>['"$name"', i, ...cubicFields(cubic)]));
        }
      }
    }
    out.writeln('        // polygon_reference: featurecubics end');

    // The same shapes normalized, by their bounds: what a loading indicator morphs between
    out.writeln('        // polygon_reference: normalized begin');
    for (final MapEntry<String, RoundedPolygon> shape in shapes.entries) {
      final RoundedPolygon polygon = shape.value.normalized();
      out.writeln(
        row(<Object>[
          '"${shape.key}"',
          polygon.cubics.length,
          polygon.center.dx,
          polygon.center.dy,
          ...rectFields(polygon.calculateBounds()),
          ...rectFields(polygon.calculateMaxBounds()),
        ]),
      );
    }
    out.writeln('        // polygon_reference: normalized end');
  });

  test('writes the reference of the morphs', () {
    out.writeln('        // polygon_reference: morphs begin');
    var offset = 0;
    final morphs = <Morph>[];
    for (final c in morphCases) {
      final Morph morph = c.morph();
      morphs.add(morph);
      final int count = morph.toCubics(0).length;
      out.writeln(
        row(<Object>[
          '"${c.name}"',
          '"${c.start}"',
          '"${c.end}"',
          c.normalized,
          offset,
          count,
          ...rectFields(morph.calculateBounds()),
          ...rectFields(morph.calculateMaxBounds()),
        ]),
      );
      offset += count * morphProgresses.length;
    }
    out.writeln('        // polygon_reference: morphs end');

    // for every morph, its cubics at each progress of morphProgresses, in that order
    out.writeln('        // polygon_reference: morphcubics begin');
    for (final morph in morphs) {
      for (final double progress in morphProgresses) {
        for (final CubicBezier cubic in morph.toCubics(progress)) {
          out.writeln(row(cubicFields(cubic)));
        }
      }
    }
    out.writeln('        // polygon_reference: morphcubics end');
  });

  testWidgets('writes the reference of the loading indicator', (
    WidgetTester tester,
  ) async {
    out.writeln('        // polygon_reference: poses begin');

    // Indeterminate, with its defaults. The animation begins with the frame that builds
    // the indicator, so the time of a pose is the time pumped since.
    Future<void> indeterminate(
      String name,
      Widget widget,
      List<int> times,
    ) async {
      await tester.pumpWidget(app(widget));
      var now = 0;
      for (final time in times) {
        await tester.pump(Duration(microseconds: time - now));
        now = time;
        out.writeln(pose(tester, name, time));
      }
      await tester.pumpWidget(const SizedBox());
    }

    await indeterminate(
      'indeterminate',
      const LoadingIndicator(),
      indeterminateTimes,
    );
    // Another size, and not a square: the shorter side counts (loading_indicator.dart:587)
    await indeterminate(
      'indeterminate 96 by 64',
      const LoadingIndicator.contained(
        constraints: BoxConstraints.tightFor(width: 96, height: 64),
      ),
      <int>[0, 100000, 650000, 1000000],
    );
    // Shapes of its own: three morphs, and their own scale
    final custom = <RoundedPolygon>[
      MaterialShapes.triangle,
      MaterialShapes.square,
      MaterialShapes.heart,
    ];
    await indeterminate(
      'indeterminate custom',
      LoadingIndicator(polygons: custom),
      <int>[0, 100000, 650000, 1000000, 1300000, 1950000, 2000000],
    );

    // Determinate: a function of the value
    for (final double value in determinateValues) {
      await tester.pumpWidget(app(LoadingIndicator(value: value)));
      out.writeln(pose(tester, 'determinate', (value * 1e6).round()));
    }
    for (final value in <double>[0.0, 0.25, 0.5, 0.6, 1.0]) {
      await tester.pumpWidget(
        app(LoadingIndicator(value: value, polygons: custom)),
      );
      out.writeln(pose(tester, 'determinate custom', (value * 1e6).round()));
    }
    await tester.pumpWidget(const SizedBox());

    // From a value to indeterminate: it goes on from the turn it was drawn at
    // (loading_indicator.dart:412-414)
    await tester.pumpWidget(app(const LoadingIndicator(value: 0.7)));
    await tester.pumpWidget(app(const LoadingIndicator()));
    var now = 0;
    for (final time in <int>[0, 100000, 650000, 700000]) {
      await tester.pump(Duration(microseconds: time - now));
      now = time;
      out.writeln(pose(tester, 'after 0.7', time));
    }
    // and from there, 700 ms on its way, to other shapes: again from the turn it has, and
    // from the first of them (loading_indicator.dart:410-417)
    await tester.pumpWidget(app(LoadingIndicator(polygons: custom)));
    now = 0;
    for (final time in <int>[0, 100000, 650000, 700000]) {
      await tester.pump(Duration(microseconds: time - now));
      now = time;
      out.writeln(pose(tester, 'after 0.7 and 700 ms', time));
    }
    await tester.pumpWidget(const SizedBox());

    out.writeln('        // polygon_reference: poses end');
  });

  tearDownAll(() {
    final file = File('build/polygon_reference.txt');
    file.parent.createSync(recursive: true);
    file.writeAsStringSync(out.toString());
  });
}
