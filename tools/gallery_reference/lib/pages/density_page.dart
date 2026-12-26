// The counterpart of examples/gallery/pages/DensityPage.qml.
//
// The visual density and the tap target size of the platform, which the start page sets:
// their values, and what the density makes of the smallest heights controls have.
//
// The values are ThemeData's visualDensity and materialTapTargetSize, and
// kMinInteractiveDimension (constants.dart:27), which the Qt side's
// Theme.minInteractiveDimension ports. What the density makes of a height is
// VisualDensity.effectiveConstraints (theme_data.dart:3489), the Qt side's
// adjustedHeight().

import 'package:material_ui/material_ui.dart';

import '../section.dart';
import '../values.dart';

class DensityPage extends StatelessWidget {
  const DensityPage({super.key});

  // the smallest heights of controls at the standard density
  static const List<double> baseHeights = <double>[40, 48, 56, 72, 88];

  @override
  Widget build(BuildContext context) {
    final ThemeData theme = Theme.of(context);
    final VisualDensity density = theme.visualDensity;
    final Offset adjustment = density.baseSizeAdjustment;
    final List<(String, String)> values = <(String, String)>[
      (
        'visualDensity',
        'horizontal ${qmlNumber(density.horizontal)}, '
            'vertical ${qmlNumber(density.vertical)}',
      ),
      (
        'baseSizeAdjustment',
        '${qmlNumber(adjustment.dx)}, ${qmlNumber(adjustment.dy)}',
      ),
      (
        'tapTargetSize',
        theme.materialTapTargetSize == MaterialTapTargetSize.padded
            ? 'Padded'
            : 'ShrinkWrap',
      ),
      ('minInteractiveDimension', qmlNumber(kMinInteractiveDimension)),
    ];
    return PageColumn(
      spacing: 12,
      children: <Widget>[
        // A grid of two columns, 24 apart, its rows 8 apart
        Table(
          columnWidths: const <int, TableColumnWidth>{
            0: IntrinsicColumnWidth(),
            1: FlexColumnWidth(),
          },
          children: <TableRow>[
            for (final (String name, String value) in values)
              TableRow(
                children: <Widget>[
                  Padding(
                    padding: const EdgeInsetsDirectional.only(
                      end: 24,
                      bottom: 8,
                    ),
                    child: Text(name),
                  ),
                  Padding(
                    padding: const EdgeInsets.only(bottom: 8),
                    child: Text(value),
                  ),
                ],
              ),
          ],
        ),
        const Padding(
          padding: EdgeInsets.only(top: 16),
          child: Text(
            'Base heights, and beside each what the density makes of it',
          ),
        ),
        Row(
          spacing: 16,
          children: <Widget>[
            for (final double base in baseHeights)
              _Heights(
                base: base,
                adjusted: density
                    .effectiveConstraints(BoxConstraints(minHeight: base))
                    .minHeight,
              ),
          ],
        ),
      ],
    );
  }
}

/// A base height and what the density makes of it: two bars, 20 wide and 4
/// apart, standing on one line in a room 88 high, and both numbers below.
class _Heights extends StatelessWidget {
  const _Heights({required this.base, required this.adjusted});

  final double base;
  final double adjusted;

  @override
  Widget build(BuildContext context) {
    final ColorScheme scheme = Theme.of(context).colorScheme;
    return Column(
      spacing: 4,
      crossAxisAlignment: CrossAxisAlignment.start,
      children: <Widget>[
        SizedBox(
          height: 88,
          child: Row(
            spacing: 4,
            crossAxisAlignment: CrossAxisAlignment.end,
            children: <Widget>[
              Container(width: 20, height: base, color: scheme.outlineVariant),
              Container(width: 20, height: adjusted, color: scheme.primary),
            ],
          ),
        ),
        Text('${qmlNumber(base)}\n${qmlNumber(adjusted)}'),
      ],
    );
  }
}
