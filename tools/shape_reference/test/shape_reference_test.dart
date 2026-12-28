// SPDX-License-Identifier: BSD-3-Clause
// Writes the shape that the original's label buttons of Material 3 Expressive show at moments
// of its motion: a FilledButton, a TextButton, an OutlinedButton and an ElevatedButton under
// a theme of the variant material3Expressive are pressed, released and selected, time is
// pumped, and after every step the shape of the button's Material is read, the one its
// _MaterialInterior animates (material.dart:870-927), with the shape the InkWell clips its
// ink to (button_style_button.dart:596). Nothing of the original is repeated here: the
// program only builds the widgets and reads them. The output, build/shape_reference.txt, is
// the reference the port is tested against (tests/auto/buttons/tst_buttonshapemotion.cpp);
// see README.md.
//
// A test file because widgets need the engine's dart:ui, which plain Dart does not have: it
// is run by `flutter test`.

import 'dart:io';
import 'dart:ui' as ui;

import 'package:flutter_test/flutter_test.dart';
import 'package:material_ui/material_ui.dart';

enum Kind { filled, tonal, text, outlined, elevated }

// What a step does before the shape is read: an event, after which one frame without time is
// pumped, or time that passes
enum Op { press, release, select, deselect, wait }

class Step {
  const Step(this.op, [this.milliseconds = 0]);

  final Op op;
  final int milliseconds;
}

const Step press = Step(Op.press);
const Step release = Step(Op.release);
const Step select = Step(Op.select);
const Step deselect = Step(Op.deselect);

Step wait(int milliseconds) => Step(Op.wait, milliseconds);

// The whole way in quarters, and a frame after its end
final List<Step> quarters = <Step>[for (var i = 0; i < 5; ++i) wait(50)];

class Case {
  const Case(
    this.name,
    this.steps, {
    this.kind = Kind.filled,
    this.size = ButtonSizeVariant.small,
    this.shape = ButtonShapeVariant.round,
    this.selected,
  });

  final String name;
  final List<Step> steps;
  final Kind kind;
  final ButtonSizeVariant size;
  final ButtonShapeVariant shape;

  /// isSelected at the start; null: no toggle button
  final bool? selected;
}

final List<Case> cases = <Case>[
  // the press from rest, held
  Case('press', <Step>[press, ...quarters]),
  // released on the way: back from where the shape is
  Case('release at 100 ms', <Step>[
    press,
    wait(50),
    wait(50),
    release,
    ...quarters,
  ]),
  // pressed again on the way back
  Case('press again 50 ms after the release', <Step>[
    press,
    wait(50),
    wait(50),
    release,
    wait(50),
    press,
    ...quarters,
  ]),
  // nothing moves when the press ends in the frame it began in
  Case('release in the frame of the press', <Step>[
    press,
    release,
    wait(50),
    wait(150),
  ]),
  Case('press and release after the end', <Step>[
    press,
    wait(250),
    release,
    ...quarters,
  ]),
  // the other sizes
  for (final ButtonSizeVariant size in ButtonSizeVariant.values)
    Case('${size.name} round', size: size, <Step>[
      press,
      wait(50),
      wait(100),
      wait(50),
      release,
      wait(50),
      wait(100),
      wait(50),
    ]),
  // the square shape: a rounded rectangle to another one
  for (final ButtonSizeVariant size in ButtonSizeVariant.values)
    Case(
      '${size.name} square',
      size: size,
      shape: ButtonShapeVariant.square,
      <Step>[
        press,
        wait(50),
        wait(100),
        wait(50),
        release,
        wait(50),
        wait(100),
        wait(50),
      ],
    ),
  // the toggle
  Case('select and deselect, round', selected: false, <Step>[
    select,
    ...quarters,
    deselect,
    ...quarters,
  ]),
  Case(
    'select and deselect, square',
    selected: false,
    shape: ButtonShapeVariant.square,
    <Step>[select, ...quarters, deselect, ...quarters],
  ),
  Case('deselect on the way, round', selected: false, <Step>[
    select,
    wait(50),
    wait(50),
    deselect,
    ...quarters,
  ]),
  Case('press while selected, round', selected: true, <Step>[
    press,
    ...quarters,
    release,
    ...quarters,
  ]),
  Case(
    'press while selected, square',
    selected: true,
    shape: ButtonShapeVariant.square,
    <Step>[press, ...quarters, release, ...quarters],
  ),
  // a press on the way to the selected shape: the corner of the way stays until the end
  Case('press on the way to selected, round', selected: false, <Step>[
    select,
    wait(50),
    wait(50),
    press,
    ...quarters,
    release,
    ...quarters,
  ]),
  Case(
    'press on the way to selected, medium square',
    selected: false,
    size: ButtonSizeVariant.medium,
    shape: ButtonShapeVariant.square,
    <Step>[
      select,
      wait(50),
      wait(50),
      press,
      ...quarters,
      release,
      ...quarters,
    ],
  ),
  // selected while pressed: the pressed shape stays, the release goes to the selected one
  Case('select while pressed, round', selected: false, <Step>[
    press,
    wait(100),
    select,
    wait(100),
    wait(100),
    release,
    ...quarters,
  ]),
  // a tap that selects: the release and the selection in one frame
  Case('tap that selects, round', selected: false, <Step>[
    press,
    wait(50),
    wait(50),
    release,
    select,
    ...quarters,
  ]),
  // the other buttons
  Case('text button', kind: Kind.text, <Step>[
    press,
    wait(50),
    wait(50),
    release,
    ...quarters,
  ]),
  Case('outlined button', kind: Kind.outlined, <Step>[
    press,
    wait(50),
    wait(50),
    release,
    ...quarters,
  ]),
  Case('tonal button', kind: Kind.tonal, <Step>[
    press,
    wait(50),
    wait(50),
    release,
    ...quarters,
  ]),
  Case(
    'outlined button, selected',
    kind: Kind.outlined,
    selected: false,
    <Step>[select, ...quarters, press, ...quarters],
  ),
  Case('elevated button', kind: Kind.elevated, <Step>[
    press,
    wait(50),
    wait(50),
    release,
    ...quarters,
  ]),
  Case(
    'elevated button, selected',
    kind: Kind.elevated,
    selected: false,
    <Step>[select, ...quarters, press, ...quarters],
  ),
];

// The canvas a shape paints its interior on: what it is asked to draw is the shape as drawn
class _Recorder implements ui.Canvas {
  ui.RRect? drawn;

  @override
  void drawRRect(ui.RRect rrect, ui.Paint paint) => drawn = rrect;

  @override
  void drawRect(ui.Rect rect, ui.Paint paint) =>
      drawn = ui.RRect.fromRectAndRadius(rect, ui.Radius.zero);

  @override
  dynamic noSuchMethod(Invocation invocation) => super.noSuchMethod(invocation);
}

// The corner radius a shape is drawn with in a box of the given size
double radiusOf(ShapeBorder shape, Size size) {
  final recorder = _Recorder();
  shape.paintInterior(recorder, Offset.zero & size, Paint());
  final ui.RRect drawn = recorder.drawn!;
  expect(drawn.tlRadiusX, drawn.tlRadiusY);
  expect(drawn.tlRadiusX, drawn.brRadiusX);
  return drawn.tlRadiusX;
}

const Key buttonKey = ValueKey<String>('button');

Widget button(Case c, bool? selected) {
  final style = ButtonStyle(sizeVariant: c.size, shapeVariant: c.shape);
  const Widget label = Text('Label');
  void onPressed() {}
  return switch (c.kind) {
    Kind.filled => FilledButtonTheme(
      data: const FilledButtonThemeData(
        variant: StyleVariant.material3Expressive,
      ),
      child: FilledButton(
        key: buttonKey,
        onPressed: onPressed,
        isSelected: selected,
        style: style,
        child: label,
      ),
    ),
    Kind.tonal => FilledButtonTheme(
      data: const FilledButtonThemeData(
        variant: StyleVariant.material3Expressive,
      ),
      child: FilledButton.tonal(
        key: buttonKey,
        onPressed: onPressed,
        isSelected: selected,
        style: style,
        child: label,
      ),
    ),
    Kind.text => TextButtonTheme(
      data: const TextButtonThemeData(
        variant: StyleVariant.material3Expressive,
      ),
      child: TextButton(
        key: buttonKey,
        onPressed: onPressed,
        style: style,
        child: label,
      ),
    ),
    Kind.outlined => OutlinedButtonTheme(
      data: const OutlinedButtonThemeData(
        variant: StyleVariant.material3Expressive,
      ),
      child: OutlinedButton(
        key: buttonKey,
        onPressed: onPressed,
        isSelected: selected,
        style: style,
        child: label,
      ),
    ),
    Kind.elevated => ElevatedButtonTheme(
      data: const ElevatedButtonThemeData(
        variant: StyleVariant.material3Expressive,
      ),
      child: ElevatedButton(
        key: buttonKey,
        onPressed: onPressed,
        isSelected: selected,
        style: style,
        child: label,
      ),
    ),
  };
}

String kindName(Kind kind) => switch (kind) {
  Kind.filled => 'Filled',
  Kind.tonal => 'Tonal',
  Kind.text => 'Text',
  Kind.outlined => 'Outlined',
  Kind.elevated => 'Elevated',
};

String sizeName(ButtonSizeVariant size) => switch (size) {
  ButtonSizeVariant.xSmall => 'ButtonSizeVariant::XSmall',
  ButtonSizeVariant.small => 'ButtonSizeVariant::Small',
  ButtonSizeVariant.medium => 'ButtonSizeVariant::Medium',
  ButtonSizeVariant.large => 'ButtonSizeVariant::Large',
  ButtonSizeVariant.xLarge => 'ButtonSizeVariant::XLarge',
};

String shapeName(ButtonShapeVariant shape) => switch (shape) {
  ButtonShapeVariant.round => 'ButtonShapeVariant::Round',
  ButtonShapeVariant.square => 'ButtonShapeVariant::Square',
};

String opName(Op op) => switch (op) {
  Op.press => 'Press',
  Op.release => 'Release',
  Op.select => 'Select',
  Op.deselect => 'Deselect',
  Op.wait => 'Wait',
};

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

void main() {
  testWidgets('writes the reference of the shape of the Expressive buttons', (
    WidgetTester tester,
  ) async {
    final caseRows = <String>[];
    final stepRows = <String>[];
    for (final c in cases) {
      final selected = ValueNotifier<bool?>(c.selected);
      await tester.pumpWidget(
        MaterialApp(
          key: ValueKey<String>(c.name),
          home: Center(
            child: ValueListenableBuilder<bool?>(
              valueListenable: selected,
              builder: (BuildContext context, bool? value, Widget? child) =>
                  button(c, value),
            ),
          ),
        ),
      );
      await tester.pumpAndSettle();

      final Finder material = find.descendant(
        of: find.byKey(buttonKey),
        matching: find.byType(PhysicalShape),
      );
      final Finder inkWell = find.descendant(
        of: find.byKey(buttonKey),
        matching: find.byType(InkWell),
      );
      final Size size = tester.getSize(material);
      double shown() {
        final clipper =
            tester.widget<PhysicalShape>(material).clipper
                as ShapeBorderClipper;
        return radiusOf(clipper.shape, size);
      }

      double ink() =>
          radiusOf(tester.widget<InkWell>(inkWell).customBorder!, size);

      caseRows.add(
        row(<Object>[
          '"${c.name}"',
          kindName(c.kind),
          sizeName(c.size),
          shapeName(c.shape),
          switch (c.selected) {
            null => -1,
            false => 0,
            true => 1,
          },
          size.shortestSide,
          shown(),
        ]),
      );

      TestGesture? gesture;
      for (final Step step in c.steps) {
        switch (step.op) {
          case Op.press:
            gesture = await tester.startGesture(
              tester.getCenter(find.byKey(buttonKey)),
            );
            await tester.pump();
          case Op.release:
            await gesture!.up();
            gesture = null;
            await tester.pump();
          case Op.select:
            selected.value = true;
            await tester.pump();
          case Op.deselect:
            selected.value = false;
            await tester.pump();
          case Op.wait:
            await tester.pump(Duration(milliseconds: step.milliseconds));
        }
        expect(tester.getSize(material), size);
        stepRows.add(
          row(<Object>[
            '"${c.name}"',
            opName(step.op),
            step.milliseconds,
            shown(),
            ink(),
          ]),
        );
      }
      await gesture?.up();
      await tester.pumpAndSettle();
      selected.dispose();
    }

    final out = StringBuffer();
    out.writeln('        // shape_reference: cases begin');
    caseRows.forEach(out.writeln);
    out.writeln('        // shape_reference: cases end');
    out.writeln('        // shape_reference: steps begin');
    stepRows.forEach(out.writeln);
    out.writeln('        // shape_reference: steps end');

    final file = File('build/shape_reference.txt');
    file.parent.createSync(recursive: true);
    file.writeAsStringSync(out.toString());
  });
}
