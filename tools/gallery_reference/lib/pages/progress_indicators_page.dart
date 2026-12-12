// The counterpart of examples/gallery/pages/ProgressIndicatorsPage.qml.
//
// LinearProgressIndicator and CircularProgressIndicator: with a few values and
// indeterminate.
//
// The original's widgets of the same names, with their default look, that of 2023
// (progress_indicator.dart:609), which the Qt side ports. The Qt side's indeterminate is
// the original's value null.

import 'package:material_ui/material_ui.dart';

import '../section.dart';

class ProgressIndicatorsPage extends StatelessWidget {
  const ProgressIndicatorsPage({super.key});

  static const List<double> values = <double>[0, 0.25, 0.5, 1];

  @override
  Widget build(BuildContext context) {
    final ColorScheme scheme = Theme.of(context).colorScheme;
    return PageColumn(
      spacing: 12,
      children: <Widget>[
        const PageText('linear: 0, 0.25, 0.5, 1'),
        for (final double value in values)
          LinearProgressIndicator(value: value),
        const SectionTitle('linear, indeterminate'),
        const LinearProgressIndicator(),
        const SectionTitle('linear, minHeight 8, borderRadius 4'),
        const LinearProgressIndicator(
          minHeight: 8,
          borderRadius: BorderRadius.all(Radius.circular(4)),
          value: 0.5,
        ),
        const SectionTitle('circular: 0, 0.25, 0.5, 1'),
        Row(
          spacing: 24,
          children: <Widget>[
            for (final double value in values)
              CircularProgressIndicator(value: value),
          ],
        ),
        const SectionTitle('circular, indeterminate'),
        const CircularProgressIndicator(),
        const SectionTitle('circular, with a track and round ends'),
        CircularProgressIndicator(
          backgroundColor: scheme.secondaryContainer,
          strokeCap: StrokeCap.round,
          value: 0.6,
        ),
      ],
    );
  }
}
