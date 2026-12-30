// The time picker (lib/src/time_picker.dart), as far as it stands in the
// dialog without its buttons: `_TimePicker` (:2797), the header and the dial.
//
// The source has it only inside TimePickerDialog (:2341). The scenes build that
// dialog at the top left of a box of its own and show the part of it that is
// the picker: its padding of 24 (generated/time_picker_defaults_m3.g.dart) and
// the inset of 16 and 24 (:2706-2713) are moved out of the picture, the row of
// buttons lies below it. The ground is the dialog's, surfaceContainerHigh.
//
// `hour` is 7:15, the press, the mouse and the focus on the minute. `minute` is
// 7:23 with the minute chosen: the selector stands between two labels and has
// its small dot. `minute_label` is 7:15, on a label. `hour_24` is 7:15 and
// `hour_24_inner` 19:15 with alwaysUse24HourFormat, `pm` 19:15 without. `turning`
// is 50, 100 and 150 ms after a tap on 3 in the outer ring, which goes on to the
// minutes, the selector from 3 to 40 minutes; `turning_24` the same from an hour
// of the inner ring. `dragged` has a finger at an angle between two hours.
// `a_h_mm`, `dot` and `french_canadian` are formats of a language. A scene is dark
// too where it shows a color that no other dark one shows.
//
// Parts: every text is one, since glyphs are masked and not compared by pixels.
// `hour`, `minute`, `am` and `pm` are the Materials of the controls, `dial` is
// the circle, `selector` that of the chosen value, `dial_<i>` the numbers, in
// the order the source draws them.

import 'dart:math' as math;

import 'package:flutter/foundation.dart' show SynchronousFuture;
import 'package:flutter_test/flutter_test.dart';
import 'package:material_ui/material_ui.dart';

import '../scene.dart';

/// What a capture on all three (GOLDEN_EVERY_PLATFORM) showed.
const String _onePlatform =
    'one platform: picture and parts were identical on ios and android with SDK '
    '3.47.9 and package 1.14.0; on macos the dialog leaves the picker 4 less '
    'height, and what is centered in it stands 2 higher, with the same sizes';

const Size _portrait = Size(310, 420);
const Size _landscape = Size(524, 294);

Finder _named(String name) => find.byWidgetPredicate(
  (Widget widget) => widget.runtimeType.toString() == name,
);

final Finder _dial = find.byWidgetPredicate(
  (Widget widget) =>
      widget is CustomPaint &&
      widget.painter.runtimeType.toString() == '_DialPainter',
);

final Finder _hour = _named('_DialHourControl');
final Finder _minute = _named('_DialMinuteControl');

/// The formats of a language, without its words.
class _Format extends DefaultMaterialLocalizations {
  const _Format(this.format);

  final TimeOfDayFormat format;

  @override
  TimeOfDayFormat timeOfDayFormat({bool alwaysUse24HourFormat = false}) =>
      format;

  @override
  String formatHour(
    TimeOfDay timeOfDay, {
    bool alwaysUse24HourFormat = false,
  }) => hourFormat(of: format) == HourFormat.h
      ? '${timeOfDay.hourOfPeriod == 0 ? 12 : timeOfDay.hourOfPeriod}'
      : timeOfDay.hour.toString().padLeft(2, '0');
}

class _FormatDelegate extends LocalizationsDelegate<MaterialLocalizations> {
  const _FormatDelegate(this.format);

  final TimeOfDayFormat format;

  @override
  bool isSupported(Locale locale) => true;

  @override
  Future<MaterialLocalizations> load(Locale locale) =>
      SynchronousFuture<MaterialLocalizations>(_Format(format));

  @override
  bool shouldReload(_FormatDelegate old) => old.format != format;
}

/// The dialog with its picker at the top left of the scene, in a [window] whose
/// size gives the dialog its own.
Widget _picker({
  TimeOfDay time = const TimeOfDay(hour: 7, minute: 15),
  bool alwaysUse24HourFormat = false,
  Size window = const Size(400, 800),
  double textScale = 1,
  TextDirection direction = TextDirection.ltr,
  TimeOfDayFormat? format,
}) {
  final Widget dialog = Builder(
    builder: (BuildContext context) => MediaQuery(
      data: MediaQuery.of(context).copyWith(
        size: window,
        alwaysUse24HourFormat: alwaysUse24HourFormat,
        textScaler: TextScaler.linear(textScale),
      ),
      child: Theme(
        data: Theme.of(context).copyWith(
          dialogTheme: const DialogThemeData(alignment: Alignment.topLeft),
        ),
        child: Directionality(
          textDirection: direction,
          child: TimePickerDialog(initialTime: time),
        ),
      ),
    ),
  );
  return Stack(
    clipBehavior: Clip.hardEdge,
    fit: StackFit.expand,
    children: <Widget>[
      Positioned(
        left: -16.0 - 24,
        top: -24.0 - 24,
        width: window.width,
        height: window.height,
        child: format == null
            ? dialog
            : Localizations.override(
                context: _context!,
                delegates: <LocalizationsDelegate<dynamic>>[
                  _FormatDelegate(format),
                ],
                child: dialog,
              ),
      ),
    ],
  );
}

/// The context of the scene that is being built, for Localizations.override.
BuildContext? _context;

Widget _in(Widget Function() build) => Builder(
  builder: (BuildContext context) {
    _context = context;
    return build();
  },
);

/// The numbers the painter of the dial has, by the way it draws them
/// (_DialPainter.paint, :1040-1083): from the top, clockwise, the outer ring at
/// 28 from the edge, the inner one another 28 inwards.
(Rect, double?) _number(Element element, RenderBox scene, int index) {
  final box = element.renderObject! as RenderBox;
  final dynamic painter = (element.widget as CustomPaint).painter;
  final labels = painter.primaryLabels as List<dynamic>;
  final dynamic label = labels[index];
  final bool inner = label.inner as bool;
  final List<dynamic> ring = labels
      .where((dynamic other) => other.inner == inner)
      .toList();
  final text = label.painter as TextPainter;
  final double angle =
      math.pi / 2 - ring.indexOf(label) * 2 * math.pi / ring.length;
  final double radius = _labelRadius(box.size) - (inner ? 28 : 0);
  final Offset origin =
      box.size.center(Offset.zero) +
      Offset(radius * math.cos(angle), -radius * math.sin(angle)) -
      Offset(text.width / 2, text.height / 2);
  final Matrix4 toScene = box.getTransformTo(scene);
  final Rect rect = MatrixUtils.transformRect(toScene, origin & text.size);
  return (
    rect,
    rect.top + text.computeDistanceToActualBaseline(TextBaseline.alphabetic),
  );
}

double _labelRadius(Size size) =>
    math.max(math.max(size.shortestSide / 2, 50 + 24) - 28, 50);

/// The circle of the chosen value (:1084-1092, 1097-1100).
(Rect, double?) _selector(Element element, RenderBox scene) {
  final box = element.renderObject! as RenderBox;
  final dynamic painter = (element.widget as CustomPaint).painter;
  final double radius = math.max(
    _labelRadius(box.size) - ((painter.radius as double) < 0.5 ? 28 : 0),
    50,
  );
  final theta = painter.theta as double;
  final Offset center =
      box.size.center(Offset.zero) +
      Offset(radius * math.cos(theta), -radius * math.sin(theta));
  return (
    MatrixUtils.transformRect(
      box.getTransformTo(scene),
      Rect.fromCircle(center: center, radius: 24),
    ),
    null,
  );
}

/// The circle in its box, which is higher than it is wide or the other way.
(Rect, double?) _circle(Element element, RenderBox scene) {
  final box = element.renderObject! as RenderBox;
  return (
    MatrixUtils.transformRect(
      box.getTransformTo(scene),
      Rect.fromCircle(
        center: box.size.center(Offset.zero),
        radius: math.max(box.size.shortestSide / 2, 50 + 24),
      ),
    ),
    null,
  );
}

List<Part> _parts({
  required String hour,
  required String minute,
  String separator = ':',
  bool period = true,
  int numbers = 12,
}) => <Part>[
  Part.text('help', find.text('Select time')),
  Part.surface('hour', materialOf(_hour)),
  Part.text('hour_text', inside(_hour, find.text(hour))),
  Part.text('separator', find.text(separator)),
  Part.surface('minute', materialOf(_minute)),
  Part.text('minute_text', inside(_minute, find.text(minute))),
  if (period)
    for (final (int i, String name) in const <String>[
      'AM',
      'PM',
    ].indexed) ...<Part>[
      Part.surface(name.toLowerCase(), materialOf(_named('_AmPmButton').at(i))),
      Part.text('${name.toLowerCase()}_text', find.text(name)),
    ],
  Part.computed('dial', PartKind.surface, _dial, _circle),
  Part.computed('selector', PartKind.surface, _dial, _selector),
  for (int i = 0; i < numbers; ++i)
    Part.computed(
      'dial_$i',
      PartKind.text,
      _dial,
      (Element element, RenderBox scene) => _number(element, scene, i),
    ),
];

/// Taps on the dial at [angle] of a clock in degrees, [radius] from its center.
Future<void> _tapDial(SceneDriver driver, double angle, double radius) =>
    driver.tester.tapAt(_at(driver, angle, radius));

Offset _at(SceneDriver driver, double angle, double radius) =>
    driver.tester.getCenter(_dial) +
    Offset(
      radius * math.sin(angle * math.pi / 180),
      -radius * math.cos(angle * math.pi / 180),
    );

Future<void> _toMinutes(SceneDriver driver) async {
  await driver.tester.tap(_minute);
  await driver.settle();
}

Scene _scene(
  String name,
  Widget Function() build, {
  required List<Part> parts,
  Size size = _portrait,
  List<String> states = const <String>['enabled'],
  List<String> themes = const <String>['light', 'dark'],
  Finder? target,
  SceneDrive? drive,
}) => Scene(
  id: 'time_picker/$name',
  size: size,
  states: states,
  themes: themes,
  platforms: const <String>['ios'],
  target: target ?? _minute,
  drive: drive,
  notes: const <String>[_onePlatform],
  parts: parts,
  builder: (SceneContext context) => _in(build),
);

final List<Scene> timePickerScenes = <Scene>[
  _scene(
    'hour',
    _picker,
    states: const <String>['enabled', 'hovered', 'focused', 'pressed-0150'],
    parts: _parts(hour: '7', minute: '15'),
  ),
  _scene(
    'period',
    _picker,
    target: _named('_AmPmButton').last,
    states: const <String>['hovered', 'focused', 'pressed-0150'],
    parts: _parts(hour: '7', minute: '15'),
  ),
  _scene(
    'minute',
    () => _picker(time: const TimeOfDay(hour: 7, minute: 23)),
    drive: _toMinutes,
    parts: _parts(hour: '7', minute: '23'),
  ),
  _scene(
    'minute_label',
    _picker,
    themes: const <String>['light'],
    drive: _toMinutes,
    parts: _parts(hour: '7', minute: '15'),
  ),
  _scene(
    'pm',
    () => _picker(time: const TimeOfDay(hour: 19, minute: 15)),
    themes: const <String>['light'],
    parts: _parts(hour: '7', minute: '15'),
  ),
  _scene(
    'hour_24',
    () => _picker(alwaysUse24HourFormat: true),
    parts: _parts(hour: '07', minute: '15', period: false, numbers: 24),
  ),
  _scene(
    'hour_24_inner',
    () => _picker(
      time: const TimeOfDay(hour: 19, minute: 15),
      alwaysUse24HourFormat: true,
    ),
    parts: _parts(hour: '19', minute: '15', period: false, numbers: 24),
  ),
  _scene(
    'landscape',
    () => _picker(window: const Size(800, 500)),
    size: _landscape,
    themes: const <String>['light'],
    parts: _parts(hour: '7', minute: '15'),
  ),
  _scene(
    'landscape_24',
    () => _picker(window: const Size(800, 500), alwaysUse24HourFormat: true),
    size: _landscape,
    themes: const <String>['light'],
    parts: _parts(hour: '07', minute: '15', period: false, numbers: 24),
  ),
  _scene(
    'a_h_mm',
    () => _picker(format: TimeOfDayFormat.a_space_h_colon_mm),
    themes: const <String>['light'],
    parts: _parts(hour: '7', minute: '15'),
  ),
  _scene(
    'a_h_mm_landscape',
    () => _picker(
      window: const Size(800, 500),
      format: TimeOfDayFormat.a_space_h_colon_mm,
    ),
    size: _landscape,
    themes: const <String>['light'],
    parts: _parts(hour: '7', minute: '15'),
  ),
  _scene(
    'dot',
    () => _picker(format: TimeOfDayFormat.HH_dot_mm),
    themes: const <String>['light'],
    parts: _parts(
      hour: '07',
      minute: '15',
      separator: '.',
      period: false,
      numbers: 24,
    ),
  ),
  _scene(
    'french_canadian',
    () => _picker(format: TimeOfDayFormat.frenchCanadian),
    themes: const <String>['light'],
    parts: _parts(
      hour: '07',
      minute: '15',
      separator: 'h',
      period: false,
      numbers: 24,
    ),
  ),
  _scene(
    'rtl',
    () => _picker(direction: TextDirection.rtl),
    themes: const <String>['light'],
    parts: _parts(hour: '7', minute: '15'),
  ),
  _scene(
    'rtl_landscape',
    () => _picker(window: const Size(800, 500), direction: TextDirection.rtl),
    size: _landscape,
    themes: const <String>['light'],
    parts: _parts(hour: '7', minute: '15'),
  ),
  _scene(
    'text_scale_2',
    () => _picker(textScale: 2),
    size: const Size(310, 466),
    themes: const <String>['light'],
    parts: _parts(hour: '7', minute: '15'),
  ),
  _scene(
    'narrow',
    () => _picker(window: const Size(320, 568)),
    size: const Size(240, 420),
    themes: const <String>['light'],
    parts: _parts(hour: '7', minute: '15'),
  ),
  _scene(
    'turning',
    () => _picker(time: const TimeOfDay(hour: 7, minute: 40)),
    states: const <String>['turning-0050', 'turning-0100', 'turning-0150'],
    themes: const <String>['light'],
    drive: (SceneDriver driver) => _tapDial(driver, 90, 100),
    parts: _parts(hour: '3', minute: '40'),
  ),
  _scene(
    'turning_24',
    () => _picker(
      time: const TimeOfDay(hour: 1, minute: 55),
      alwaysUse24HourFormat: true,
    ),
    states: const <String>['turning-0100'],
    themes: const <String>['light'],
    drive: (SceneDriver driver) => _tapDial(driver, 90, 72),
    parts: _parts(hour: '15', minute: '55', period: false),
  ),
  _scene(
    'dragged',
    _picker,
    states: const <String>['dragged'],
    themes: const <String>['light'],
    drive: (SceneDriver driver) async {
      final TestGesture finger = await driver.press(_at(driver, 0, 100));
      await finger.moveTo(_at(driver, 45, 100));
      // a frame with time in it: moves of one frame count together on iOS
      // (flutter: gestures/monodrag.dart:555-559, 580-592)
      await driver.tester.pump(const Duration(milliseconds: 16));
      await finger.moveTo(_at(driver, 104, 100));
    },
    parts: _parts(hour: '3', minute: '15'),
  ),
];
