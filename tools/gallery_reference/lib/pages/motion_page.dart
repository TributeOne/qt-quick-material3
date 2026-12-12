// The counterpart of examples/gallery/pages/MotionPage.qml.
//
// The motion tokens: every curve of Easing moves a dot along a track, all with the
// duration chosen at the top, and the durations of Durations as a table.
//
// The curves and durations are the original's classes Easing and Durations
// (generated/motion_defaults_m3.g.dart:16-226), which the Qt side's Easings and Durations
// port. The duration box is Qt's Basic ComboBox on the Qt page and the Replay button Qt's
// Basic Button (the style has neither yet, docs/decisions/0007); here they are the
// closest controls of the original, a DropdownButton, as on the start page, and an
// ElevatedButton. A dot rests at the start of its track until Replay is pressed.

import 'package:material_ui/material_ui.dart';

import '../section.dart';
import '../values.dart';

class MotionPage extends StatefulWidget {
  const MotionPage({super.key});

  // in the order of the source
  static const List<(String, Curve)> easings = <(String, Curve)>[
    ('emphasizedAccelerate', Easing.emphasizedAccelerate),
    ('emphasizedDecelerate', Easing.emphasizedDecelerate),
    ('linear', Easing.linear),
    ('standard', Easing.standard),
    ('standardAccelerate', Easing.standardAccelerate),
    ('standardDecelerate', Easing.standardDecelerate),
    ('legacyDecelerate', Easing.legacyDecelerate),
    ('legacyAccelerate', Easing.legacyAccelerate),
    ('legacy', Easing.legacy),
  ];
  static const List<(String, Duration)> durations = <(String, Duration)>[
    ('short1', Durations.short1),
    ('short2', Durations.short2),
    ('short3', Durations.short3),
    ('short4', Durations.short4),
    ('medium1', Durations.medium1),
    ('medium2', Durations.medium2),
    ('medium3', Durations.medium3),
    ('medium4', Durations.medium4),
    ('long1', Durations.long1),
    ('long2', Durations.long2),
    ('long3', Durations.long3),
    ('long4', Durations.long4),
    ('extralong1', Durations.extralong1),
    ('extralong2', Durations.extralong2),
    ('extralong3', Durations.extralong3),
    ('extralong4', Durations.extralong4),
  ];

  @override
  State<MotionPage> createState() => _MotionPageState();
}

class _MotionPageState extends State<MotionPage>
    with SingleTickerProviderStateMixin {
  // long4
  int _durationIndex = 11;

  late final AnimationController _controller = AnimationController(
    vsync: this,
    duration: MotionPage.durations[_durationIndex].$2,
  );

  // one per curve, in the order of MotionPage.easings
  late final List<CurvedAnimation> _curves = <CurvedAnimation>[
    for (final (String _, Curve curve) in MotionPage.easings)
      CurvedAnimation(parent: _controller, curve: curve),
  ];

  @override
  void dispose() {
    for (final CurvedAnimation curve in _curves) {
      curve.dispose();
    }
    _controller.dispose();
    super.dispose();
  }

  void _replay() => _controller.forward(from: 0);

  @override
  Widget build(BuildContext context) {
    final bool dark = Theme.of(context).brightness == Brightness.dark;
    final List<(String, Duration)> durations = MotionPage.durations;
    return PageColumn(
      children: <Widget>[
        Row(
          spacing: 12,
          children: <Widget>[
            Expanded(
              child: DropdownButton<int>(
                isExpanded: true,
                value: _durationIndex,
                items: <DropdownMenuItem<int>>[
                  for (int i = 0; i < durations.length; ++i)
                    DropdownMenuItem<int>(
                      value: i,
                      child: Text(durations[i].$1),
                    ),
                ],
                onChanged: (int? index) {
                  if (index != null) {
                    setState(() {
                      _durationIndex = index;
                      _controller.duration = durations[index].$2;
                    });
                  }
                },
              ),
            ),
            ElevatedButton(onPressed: _replay, child: const Text('Replay')),
          ],
        ),
        for (int i = 0; i < MotionPage.easings.length; ++i)
          Column(
            spacing: 2,
            crossAxisAlignment: CrossAxisAlignment.start,
            children: <Widget>[
              PageText(MotionPage.easings[i].$1),
              _Track(animation: _curves[i], dark: dark),
            ],
          ),
        const SectionTitle('Durations in milliseconds', topMargin: 16),
        // A row for each kind (short, medium, long, extralong), or two rows for each
        // when four columns of the widest cell do not fit the page
        const _DurationGrid(),
      ],
    );
  }
}

/// The durations: cells of the name over the milliseconds, in columns 24
/// apart and rows 4 apart. Four columns where four of the widest cell fit,
/// else two.
class _DurationGrid extends StatelessWidget {
  const _DurationGrid();

  static const double _columnSpacing = 24;

  static String _cell((String, Duration) duration) =>
      '${duration.$1}\n${qmlNumber(duration.$2.inMilliseconds)}';

  @override
  Widget build(BuildContext context) {
    final TextStyle style = Theme.of(context).textTheme.bodyMedium!
        .copyWith(fontSize: 14);
    final TextScaler textScaler = MediaQuery.textScalerOf(context);
    final TextDirection textDirection = Directionality.of(context);
    // the widest of the cells, each as wide as its longer line
    double widest = 0;
    for (final (String, Duration) duration in MotionPage.durations) {
      final double width = TextPainter.computeWidth(
        text: TextSpan(text: _cell(duration), style: style),
        textDirection: textDirection,
        textScaler: textScaler,
      );
      if (width > widest) {
        widest = width;
      }
    }
    return LayoutBuilder(
      builder: (BuildContext context, BoxConstraints constraints) {
        final int columns =
            constraints.maxWidth >= 4 * widest + 3 * _columnSpacing ? 4 : 2;
        final List<(String, Duration)> durations = MotionPage.durations;
        return Column(
          spacing: 4,
          crossAxisAlignment: CrossAxisAlignment.start,
          children: <Widget>[
            for (int row = 0; row < durations.length; row += columns)
              Row(
                spacing: _columnSpacing,
                crossAxisAlignment: CrossAxisAlignment.start,
                children: <Widget>[
                  for (final (String, Duration) duration in durations.sublist(
                    row,
                    row + columns,
                  ))
                    Expanded(child: PageText(_cell(duration), fontSize: 14)),
                ],
              ),
          ],
        );
      },
    );
  }
}

/// A track 12 high with fully rounded ends and a dot of its height that the
/// animation moves from its start to its end.
class _Track extends StatelessWidget {
  const _Track({required this.animation, required this.dark});

  final Animation<double> animation;
  final bool dark;

  @override
  Widget build(BuildContext context) {
    return SizedBox(
      height: 12,
      width: double.infinity,
      child: DecoratedBox(
        decoration: ShapeDecoration(
          shape: const StadiumBorder(),
          color: dark ? const Color(0xff404040) : const Color(0xffd0d0d0),
        ),
        child: AnimatedBuilder(
          animation: animation,
          builder: (BuildContext context, Widget? dot) => Align(
            alignment: Alignment(animation.value * 2 - 1, 0),
            child: dot,
          ),
          child: SizedBox.square(
            dimension: 12,
            child: DecoratedBox(
              decoration: ShapeDecoration(
                shape: const CircleBorder(),
                color: dark ? const Color(0xffffffff) : const Color(0xff000000),
              ),
            ),
          ),
        ),
      ),
    );
  }
}
