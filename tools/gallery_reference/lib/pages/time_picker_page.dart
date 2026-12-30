// The counterpart of examples/gallery/pages/TimePickerPage.qml.
//
// The picker with 12 and with 24 hours, on the ground of a dialog, and in the
// wide form, which scrolls sideways where the page is narrower. The original
// has it only in its TimePickerDialog, which stands here in the page without
// its row of buttons, and tells the time only with the OK button that is not
// there: the text below the first one stays as it is.

import 'dart:math' as math;

import 'package:material_ui/material_ui.dart';

import '../section.dart';

class TimePickerPage extends StatelessWidget {
  const TimePickerPage({super.key});

  static const TimeOfDay _morning = TimeOfDay(hour: 7, minute: 15);

  static Widget _inPortrait(TimeOfDay time, {bool day = false}) =>
      LayoutBuilder(
        builder: (BuildContext context, BoxConstraints constraints) {
          final double width = math.min(358, constraints.maxWidth);
          return _DialogPart(
            size: Size(width, 468),
            window: Size(width + 32, 800),
            time: time,
            alwaysUse24HourFormat: day,
          );
        },
      );

  @override
  Widget build(BuildContext context) {
    return PageColumn(
      spacing: 0,
      children: <Widget>[
        const SectionTitle('12 hours', topMargin: 0, titleSmall: true),
        _inPortrait(_morning),
        const SizedBox(height: 8),
        PageText('${_morning.hour}:${_morning.minute}'),
        const SectionTitle('24 hours', topMargin: 16, titleSmall: true),
        _inPortrait(const TimeOfDay(hour: 19, minute: 40), day: true),
        const SectionTitle('Landscape', topMargin: 16, titleSmall: true),
        const SingleChildScrollView(
          scrollDirection: Axis.horizontal,
          child: _DialogPart(
            size: Size(572, 342),
            window: Size(800, 500),
            time: _morning,
          ),
        ),
      ],
    );
  }
}

/// A TimePickerDialog in a box of its [size], with the ground in the place of
/// its buttons: its inset (time_picker.dart:2706-2713) lies outside of the box,
/// and it is cut below the picker, 24 above the end of the box.
class _DialogPart extends StatelessWidget {
  const _DialogPart({
    required this.size,
    required this.window,
    required this.time,
    this.alwaysUse24HourFormat = false,
  });

  final Size size;
  final Size window;
  final TimeOfDay time;
  final bool alwaysUse24HourFormat;

  @override
  Widget build(BuildContext context) {
    return Container(
      width: size.width,
      height: size.height,
      alignment: Alignment.topLeft,
      decoration: BoxDecoration(
        color: Theme.of(context).colorScheme.surfaceContainerHigh,
        borderRadius: BorderRadius.circular(28),
      ),
      child: ClipRect(
        child: SizedBox(
          width: size.width,
          height: size.height - 24,
          child: Stack(
            children: <Widget>[
              Positioned(
                left: -16,
                top: -24,
                width: window.width,
                height: window.height,
                child: MediaQuery(
                  data: MediaQuery.of(context).copyWith(
                    size: window,
                    alwaysUse24HourFormat: alwaysUse24HourFormat,
                  ),
                  child: Theme(
                    data: Theme.of(context).copyWith(
                      dialogTheme: const DialogThemeData(
                        alignment: Alignment.topLeft,
                        elevation: 0,
                      ),
                    ),
                    child: TimePickerDialog(initialTime: time),
                  ),
                ),
              ),
            ],
          ),
        ),
      ),
    );
  }
}
