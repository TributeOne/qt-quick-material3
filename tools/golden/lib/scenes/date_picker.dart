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
// Parts: every text is one, since glyphs are masked and not compared by pixels.
// `container` is the whole, `title` and `arrow` those of the button
// that changes the mode, `day_<i>` the Ink of a day, a circle, `label_<i>` its
// number, `year_<i>` the Container of a year and `year_label_<i>` its text.

import 'package:flutter/gestures.dart' show kPressTimeout;
import 'package:flutter_test/flutter_test.dart';
import 'package:material_ui/material_ui.dart';

import '../scene.dart';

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

final List<Scene> datePickerScenes = <Scene>[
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
