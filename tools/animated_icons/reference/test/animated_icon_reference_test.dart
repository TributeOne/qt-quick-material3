// SPDX-License-Identifier: BSD-3-Clause
// Writes what the original draws of its animated icons at a progress: the painter of the
// Material library's AnimatedIcon (animated_icons/animated_icons.dart) is given a canvas that
// records, and the commands of its paths a path that records. Nothing of the original is
// repeated here: the numbers are what its own code computes from its own data. The output,
// build/animated_icon_reference.txt, is the reference the C++ port is tested against
// (tests/auto/animatedicon/tst_animatediconframe.cpp); see ../README.md.
//
// A test file because the widget needs the engine's dart:ui, which plain Dart does not have:
// it is run by `flutter test`.

import 'dart:io';

import 'package:flutter_test/flutter_test.dart';
import 'package:material_ui/material_ui.dart';

// The ends, a key frame (0.4 is the seventh of sixteen), moments between two, one while the
// third path fades (0.3), and two beyond the ends, which the painter clamps
const List<double> moments = <double>[
  0, 0.1, 0.25, 0.3, 0.4, 0.5, 0.77, 0.999, 1, -0.5, 1.5, //
];

// Takes the commands of a path as they come, in doubles: a Path of the engine keeps them in
// single precision and gives none of them back
class RecordingPath implements Path {
  final List<double> numbers = <double>[];
  int closed = 0;

  @override
  void moveTo(double x, double y) => numbers.addAll(<double>[x, y]);

  @override
  void cubicTo(
    double x1,
    double y1,
    double x2,
    double y2,
    double x3,
    double y3,
  ) => numbers.addAll(<double>[x1, y1, x2, y2, x3, y3]);

  @override
  void close() => ++closed;

  @override
  dynamic noSuchMethod(Invocation invocation) =>
      throw UnsupportedError('${invocation.memberName}');
}

class RecordingCanvas implements Canvas {
  double? scaling;
  final List<Color> colors = <Color>[];
  final List<Rect> bounds = <Rect>[];

  @override
  void scale(double sx, [double? sy]) {
    expect(sy, sx);
    scaling = sx;
  }

  @override
  void drawPath(Path path, Paint paint) {
    expect(paint.style, PaintingStyle.fill);
    expect(path.fillType, PathFillType.nonZero);
    colors.add(paint.color);
    bounds.add(path.getBounds());
  }

  // A rotation or a translation of an icon that is mirrored would end here: play_pause has
  // no matchTextDirection
  @override
  dynamic noSuchMethod(Invocation invocation) =>
      throw UnsupportedError('${invocation.memberName}');
}

void main() {
  testWidgets('writes the reference', (WidgetTester tester) async {
    final lines = <String>['        // animated_icon_reference: paths begin'];
    for (final double progress in moments) {
      for (final TextDirection direction in TextDirection.values) {
        await tester.pumpWidget(
          Directionality(
            textDirection: direction,
            child: Center(
              child: AnimatedIcon(
                icon: AnimatedIcons.play_pause,
                progress: AlwaysStoppedAnimation<double>(progress),
                color: const Color(0xFF000000),
                size: 24,
              ),
            ),
          ),
        );
        final CustomPaint paint = tester.widget<CustomPaint>(
          find.descendant(
            of: find.byType(AnimatedIcon),
            matching: find.byType(CustomPaint),
          ),
        );
        final canvas = RecordingCanvas();
        paint.painter!.paint(canvas, const Size(24, 24));
        expect(canvas.scaling, 0.5);
        if (direction == TextDirection.rtl) {
          continue;
        }

        // The painter and its paths are private classes with fields and methods of public
        // names. The commands get the progress as the painter clamps it.
        // ignore: avoid_dynamic_calls
        final paths = (paint.painter! as dynamic).paths as List<dynamic>;
        expect(canvas.colors, hasLength(paths.length));
        for (var i = 0; i < paths.length; ++i) {
          final path = RecordingPath();
          // ignore: avoid_dynamic_calls
          for (final dynamic command in paths[i].commands as List<dynamic>) {
            // ignore: avoid_dynamic_calls
            command.apply(path, progress.clamp(0.0, 1.0));
          }
          expect(path.closed, 1);
          expect(path.numbers, hasLength(26));
          // what was recorded is what was drawn
          final Rect bounds = canvas.bounds[i];
          expect(bounds.left, _within(path.numbers, 0, lowest: true));
          expect(bounds.bottom, _within(path.numbers, 1, lowest: false));
          lines
            ..add('        { $progress, $i, ${canvas.colors[i].a},')
            ..add('          { ${path.numbers.join(',\n            ')} } },');
        }
      }
    }
    lines.add('        // animated_icon_reference: paths end');
    final Directory build = Directory('build')..createSync();
    File('${build.path}/animated_icon_reference.txt')
        .writeAsStringSync('${lines.join('\n')}\n');
  });
}

// The lowest or the highest of every second number, to the precision the engine keeps
Matcher _within(List<double> numbers, int first, {required bool lowest}) {
  final values = <double>[
    for (var i = first; i < numbers.length; i += 2) numbers[i],
  ]..sort();
  return moreOrLessEquals(lowest ? values.first : values.last, epsilon: 1e-5);
}
