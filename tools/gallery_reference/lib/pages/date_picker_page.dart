// The counterpart of examples/gallery/pages/DatePickerPage.qml.
//
// CalendarDatePicker with the date it gives; one in which only some days can be
// chosen, with a mark of the app's own on others; a YearPicker; showDatePicker(),
// with the date it gives; and its field alone.

import 'package:material_ui/material_ui.dart';

import '../section.dart';

class DatePickerPage extends StatefulWidget {
  const DatePickerPage({super.key});

  @override
  State<DatePickerPage> createState() => _DatePickerPageState();
}

class _DatePickerPageState extends State<DatePickerPage> {
  DateTime _day = DateTime(2026, 3, 14);
  DateTime _year = DateTime(2020);
  DateTime _dialogDay = DateTime(2026, 3, 14);

  Future<void> _choose(DatePickerEntryMode mode) async {
    final DateTime? day = await showDatePicker(
      context: context,
      initialDate: _dialogDay,
      firstDate: DateTime(2020),
      lastDate: DateTime(2030, 12, 31),
      currentDate: DateTime(2026, 3, 3),
      initialEntryMode: mode,
    );
    if (day != null && mounted) {
      setState(() => _dialogDay = day);
    }
  }

  static Widget _narrow(Widget child, {double? height}) => Align(
    alignment: AlignmentDirectional.centerStart,
    child: ConstrainedBox(
      constraints: const BoxConstraints(maxWidth: 360),
      child: SizedBox(width: double.infinity, height: height, child: child),
    ),
  );

  @override
  Widget build(BuildContext context) {
    final ColorScheme colors = Theme.of(context).colorScheme;
    return PageColumn(
      sideMargin: 0,
      spacing: 0,
      children: <Widget>[
        const SectionTitle(
          'Calendar',
          topMargin: 0,
          sideMargin: 16,
          titleSmall: true,
        ),
        _narrow(
          CalendarDatePicker(
            initialDate: _day,
            firstDate: DateTime(2020),
            lastDate: DateTime(2030, 12, 31),
            currentDate: DateTime(2026, 3, 3),
            onDateChanged: (DateTime date) => setState(() => _day = date),
          ),
        ),
        Padding(
          padding: const EdgeInsets.symmetric(horizontal: 16),
          child: PageText(
            MaterialLocalizations.of(context).formatFullDate(_day),
          ),
        ),
        const SectionTitle('Some days', sideMargin: 16, titleSmall: true),
        _narrow(
          CalendarDatePicker(
            initialDate: null,
            firstDate: DateTime(2026, 3, 5),
            lastDate: DateTime(2026, 5, 20),
            currentDate: DateTime(2026, 3, 3),
            selectableDayPredicate: (DateTime date) =>
                date.weekday != DateTime.saturday &&
                date.weekday != DateTime.sunday,
            onDateChanged: (DateTime date) {},
            dayBuilder:
                (BuildContext context, CalendarDatePickerDayDetails details) =>
                    Stack(
                      alignment: Alignment.bottomCenter,
                      children: <Widget>[
                        details.child,
                        if (details.day.day % 9 == 0)
                          Container(
                            width: 4,
                            height: 4,
                            // the picker's own padding of 4 lies around it
                            decoration: ShapeDecoration(
                              shape: const CircleBorder(),
                              color: colors.tertiary,
                            ),
                          ),
                      ],
                    ),
          ),
        ),
        const SectionTitle('Years', sideMargin: 16, titleSmall: true),
        _narrow(
          YearPicker(
            firstDate: DateTime(1990),
            lastDate: DateTime(2030, 12, 31),
            currentDate: DateTime(2026, 3, 3),
            selectedDate: _year,
            onChanged: (DateTime date) => setState(() => _year = date),
          ),
          height: 240,
        ),
        const SectionTitle('In a dialog', sideMargin: 16, titleSmall: true),
        Padding(
          padding: const EdgeInsets.symmetric(horizontal: 16),
          child: Wrap(
            spacing: 8,
            runSpacing: 8,
            children: <Widget>[
              FilledButton.tonal(
                onPressed: () => _choose(DatePickerEntryMode.calendar),
                child: const Text('From a calendar'),
              ),
              FilledButton.tonal(
                onPressed: () => _choose(DatePickerEntryMode.input),
                child: const Text('As a text'),
              ),
            ],
          ),
        ),
        Padding(
          padding: const EdgeInsets.fromLTRB(16, 8, 16, 0),
          child: PageText(
            MaterialLocalizations.of(context).formatFullDate(_dialogDay),
          ),
        ),
        const SectionTitle('In a field', sideMargin: 16, titleSmall: true),
        Padding(
          padding: const EdgeInsets.symmetric(horizontal: 16),
          child: Align(
            alignment: AlignmentDirectional.centerStart,
            child: ConstrainedBox(
              constraints: const BoxConstraints(maxWidth: 328),
              child: InputDatePickerFormField(
                initialDate: DateTime(2026, 3, 14),
                firstDate: DateTime(2020),
                lastDate: DateTime(2030, 12, 31),
              ),
            ),
          ),
        ),
      ],
    );
  }
}
