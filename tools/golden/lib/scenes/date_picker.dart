// CalendarDatePicker (lib/src/calendar_date_picker.dart:147) and YearPicker
// (:1533).
//
// `month` is January 2016, six weeks, with the 15th selected, the 3rd as
// today, and the 1st and the days from the 28th on out of the range; the press
// is on the 20th. Its touch competes with the drag of the pages, which holds
// the tap back for 100 ms. `landscape` is the same in a scene that is wider
// than it is high. `selected_today` has one day as both. `years` is the list
// of years of a CalendarDatePicker, the press on 2017; `short_years` a
// YearPicker of three years, which the source fills up to 18. `turning` is
// 100 ms after a tap on the arrow to the next month.
//
// The scenes `dialog…` are a DatePickerDialog (lib/src/date_picker.dart:349),
// opened with showDialog and captured settled: with the calendar and, `_input`,
// with the field, in a scene that is higher than wide and, `_wide`, in one that
// is wider; `_rtl` from the right to the left, `_large` at a text scale of 2.
// The state `error` is after a tap on OK with the text 2/30/2016. The times of
// `dialog_switching` count from the button that changes to the field, whose
// onPressed is called, so that no ink is in the picture.
//
// Parts: every text is one, since glyphs are masked and not compared by pixels.
// `container` is the whole, `title` and `arrow` those of the button
// that changes the mode, `day_<i>` the Ink of a day, a circle, `label_<i>` its
// number, `year_<i>` the Container of a year and `year_label_<i>` its text.

import 'package:flutter/gestures.dart' show kPressTimeout;
import 'package:flutter_test/flutter_test.dart';
import 'package:material_ui/material_ui.dart';

import '../scene.dart';
import 'text_field.dart' show cursorRect, selectionRect;

const Size _portrait = Size(360, 388);

Finder _day(int day) =>
    find.ancestor(of: find.text('$day'), matching: find.byType(Ink));

Finder _year(int year) => find
    .ancestor(of: find.text('$year'), matching: find.byType(Container))
    .first;

/// The names of the weekdays of the month at [page] of the built ones.
List<Part> _weekdays({
  String prefix = '',
  int page = 0,
  int from = 0,
  int to = 6,
}) => <Part>[
  for (final (int i, (String name, int at)) in const <(String, int)>[
    ('S', 0),
    ('M', 0),
    ('T', 0),
    ('W', 0),
    ('T', 1),
    ('F', 0),
    ('S', 1),
  ].indexed)
    if (i >= from && i <= to)
      Part.text(
        '${prefix}weekday_$i',
        find.text(name).at(at + page * (name == 'S' || name == 'T' ? 2 : 1)),
      ),
];

/// January 2016 with the boxes of [days] and the numbers of all.
List<Part> _month(String title, List<int> days) => <Part>[
  Part.surface('container', find.byKey(targetKey)),
  Part.text('title', find.text(title)),
  Part.icon('arrow', find.byIcon(Icons.arrow_drop_down)),
  Part.icon('previous', find.byIcon(Icons.chevron_left)),
  Part.icon('next', find.byIcon(Icons.chevron_right)),
  ..._weekdays(),
  for (final int day in days) Part.surface('day_$day', _day(day)),
  for (int day = 1; day <= 31; ++day)
    Part.text('label_$day', find.text('$day')),
];

/// The boxes of [years] and the texts of the 18 from [first] on.
List<Part> _years(int first, List<int> years) => <Part>[
  Part.surface('container', find.byKey(targetKey)),
  for (final int year in years) Part.surface('year_$year', _year(year)),
  for (int year = first; year < first + 18; ++year)
    Part.text('year_label_$year', find.text('$year')),
];

Widget _picker({
  int selected = 15,
  DatePickerMode mode = DatePickerMode.day,
  DateTime? first,
  DateTime? last,
}) => CalendarDatePicker(
  key: targetKey,
  initialDate: DateTime(2016, 1, selected),
  firstDate: first ?? DateTime(2016, 1, 2),
  lastDate: last ?? DateTime(2016, 1, 27),
  currentDate: DateTime(2016, 1, 3),
  initialCalendarMode: mode,
  onDateChanged: (DateTime date) {},
);

/// Taps on the arrow to the next month.
void _next(BuildContext context) {
  void visit(Element element) {
    final Widget widget = element.widget;
    if (widget is IconButton && widget.tooltip == 'Next month') {
      widget.onPressed!();
    }
    element.visitChildren(visit);
  }

  context.visitChildElements(visit);
}

final Finder _dialog = find.byType(Dialog);
final Finder _input = find.byType(EditableText);
final Finder _action = find.byType(TextButton);

Widget _dialogOf({
  DatePickerEntryMode mode = DatePickerEntryMode.calendar,
  TextDirection direction = TextDirection.ltr,
  double scale = 1,
}) => AtStart(
  onStart: (BuildContext context) {
    showDialog<DateTime>(
      context: context,
      builder: (BuildContext context) => MediaQuery.withClampedTextScaling(
        minScaleFactor: scale,
        maxScaleFactor: scale,
        child: Directionality(
          textDirection: direction,
          child: DatePickerDialog(
            initialDate: DateTime(2016, 1, 15),
            firstDate: DateTime(2016, 1, 2),
            lastDate: DateTime(2016, 1, 27),
            currentDate: DateTime(2016, 1, 3),
            initialEntryMode: mode,
          ),
        ),
      ),
    );
  },
);

List<Part> _header(IconData icon) => <Part>[
  Part.surface('container', inside(_dialog, find.byType(Material)).first),
  Part.text('help', find.text('Select date')),
  Part.text('date', find.text('Fri, Jan 15')),
  Part.icon('mode', find.byIcon(icon)),
  Part.surface('action_0', materialOf(_action.at(0))),
  Part.surface('action_1', materialOf(_action.at(1))),
  Part.text('action_label_0', find.text('Cancel')),
  Part.text('action_label_1', find.text('OK')),
];

final List<Part> _calendarParts = <Part>[
  ..._header(Icons.edit_outlined),
  ..._month('January 2016', const <int>[1, 3, 15, 31]).skip(1),
];

final List<Part> _inputParts = <Part>[
  ..._header(Icons.calendar_today),
  Part.surface(
    'field',
    find.byWidgetPredicate(
      (Widget widget) => widget.runtimeType.toString() == '_BorderContainer',
    ),
  ),
  Part.text('label', find.text('Enter Date')),
  Part.text('input', _input),
  Part.surface('selection', _input, selectionRect),
  Part.surface('cursor', _input, cursorRect),
];

Future<void> _makeError(SceneDriver driver) async {
  if (driver.state != 'error') {
    return;
  }
  await driver.settle();
  await driver.tester.enterText(_input, '2/30/2016');
  await driver.tester.tap(find.text('OK'));
}

Future<void> _switch(SceneDriver driver) async {
  await driver.settle();
  driver.tester
      .widget<IconButton>(find.widgetWithIcon(IconButton, Icons.edit_outlined))
      .onPressed!();
  // The field asks for the focus only after the first frame that has it
  // (flutter 3.47.9: widgets/editable_text.dart:3364-3371). Without a frame at
  // 0 ms its focused look would begin at the time of the picture.
  await driver.tester.pump();
}

final List<Scene> datePickerScenes = <Scene>[
  Scene(
    id: 'date_picker/dialog',
    size: const Size(400, 640),
    parts: _calendarParts,
    builder: (SceneContext context) => _dialogOf(),
  ),
  Scene(
    id: 'date_picker/dialog_wide',
    size: const Size(560, 400),
    themes: const <String>['light'],
    parts: _calendarParts,
    builder: (SceneContext context) => _dialogOf(),
  ),
  Scene(
    id: 'date_picker/dialog_rtl',
    size: const Size(400, 640),
    themes: const <String>['light'],
    parts: _calendarParts,
    builder: (SceneContext context) => _dialogOf(direction: TextDirection.rtl),
  ),
  Scene(
    id: 'date_picker/dialog_input',
    size: const Size(360, 400),
    states: const <String>['enabled', 'error'],
    drive: _makeError,
    parts: <Part>[
      ..._inputParts,
      Part.text(
        'supporting',
        find.text('Invalid format.'),
      ).only(const <String>{'error'}),
    ],
    builder: (SceneContext context) =>
        _dialogOf(mode: DatePickerEntryMode.input),
  ),
  Scene(
    id: 'date_picker/dialog_input_wide',
    size: const Size(560, 240),
    themes: const <String>['light'],
    parts: _inputParts,
    builder: (SceneContext context) =>
        _dialogOf(mode: DatePickerEntryMode.input),
  ),
  Scene(
    id: 'date_picker/dialog_large',
    size: const Size(700, 720),
    themes: const <String>['light'],
    parts: _inputParts,
    builder: (SceneContext context) =>
        _dialogOf(mode: DatePickerEntryMode.input, scale: 2),
  ),
  Scene(
    id: 'date_picker/dialog_switching',
    size: const Size(400, 640),
    states: const <String>[
      'switching-0050',
      'switching-0100',
      'switching-0150',
    ],
    themes: const <String>['light'],
    drive: _switch,
    parts: _inputParts,
    builder: (SceneContext context) => _dialogOf(),
  ),
  Scene(
    id: 'date_picker/month',
    size: _portrait,
    states: const <String>['enabled', 'pressed-0150'],
    pressAt: const Offset(180, 268),
    parts: _month('January 2016', const <int>[1, 3, 15, 20, 31]),
    builder: (SceneContext context) => _picker(),
  ),
  Scene(
    id: 'date_picker/landscape',
    size: const Size(420, 346),
    parts: _month('January 2016', const <int>[1, 3, 15, 31]),
    builder: (SceneContext context) => _picker(),
  ),
  Scene(
    id: 'date_picker/selected_today',
    size: _portrait,
    parts: _month('January 2016', const <int>[3, 4]),
    builder: (SceneContext context) => _picker(
      selected: 3,
      first: DateTime(2015),
      last: DateTime(2016, 12, 31),
    ),
  ),
  Scene(
    id: 'date_picker/turning',
    size: _portrait,
    states: const <String>['opening-0100'],
    themes: const <String>['light'],
    parts: <Part>[
      Part.surface('container', find.byKey(targetKey)),
      Part.text('title', find.text('February 2016')),
      // of the month that goes and of the one that comes
      Part.surface('going', _day(23).first),
      Part.surface('coming', _day(21).last),
      Part.icon('arrow', find.byIcon(Icons.arrow_drop_down)),
      Part.icon('previous', find.byIcon(Icons.chevron_left)),
      Part.icon('next', find.byIcon(Icons.chevron_right)),
      // In sight are the Saturdays of January and all but those of February.
      ..._weekdays(prefix: 'going_', from: 6),
      ..._weekdays(prefix: 'coming_', page: 1, to: 5),
      for (int day = 2; day <= 30; day += 7)
        Part.text('going_label_$day', find.text('$day').first),
      for (int day = 1; day <= 29; ++day)
        if (day % 7 != 6)
          Part.text('coming_label_$day', find.text('$day').last),
    ],
    builder: (SceneContext context) => AtStart(
      onStart: _next,
      child: _picker(last: DateTime(2016, 12, 31)),
    ),
  ),
  Scene(
    id: 'date_picker/years',
    size: _portrait,
    states: const <String>['enabled', 'pressed-0150'],
    pressAt: const Offset(180, 198),
    pressDelay: kPressTimeout,
    parts: <Part>[
      Part.text('title', find.text('January 2016')),
      Part.icon('arrow', find.byIcon(Icons.arrow_drop_down)),
      ..._years(2010, const <int>[2010, 2015, 2016, 2017]),
    ],
    builder: (SceneContext context) => _picker(
      mode: DatePickerMode.year,
      first: DateTime(2001),
      last: DateTime(2031, 12, 31),
    ),
  ),
  Scene(
    id: 'date_picker/short_years',
    size: const Size(328, 336),
    parts: _years(2009, const <int>[2009, 2016, 2017, 2018, 2025]),
    builder: (SceneContext context) => SizedBox(
      width: 328,
      height: 336,
      child: YearPicker(
        key: targetKey,
        firstDate: DateTime(2016),
        lastDate: DateTime(2018, 12, 31),
        currentDate: DateTime(2016),
        selectedDate: DateTime(2017),
        onChanged: (DateTime date) {},
      ),
    ),
  ),
];
