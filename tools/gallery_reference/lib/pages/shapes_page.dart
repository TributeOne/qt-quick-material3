// The counterpart of examples/gallery/pages/ShapesPage.qml.
//
// The shape tokens: one rectangle per corner radius of Shapes, with its name and value.
//
// The original has no class that names the shape scale: its generated defaults write the
// radii out where a component uses them. Each value below is cited with the line the Qt
// side's Shapes cites, and each rectangle has the shape the original builds from it:
// a RoundedRectangleBorder, a StadiumBorder for full (filled_button_defaults_m3.g.dart:122),
// and the BorderRadius forms of the four values that round two corners only.

import 'package:material_ui/material_ui.dart';

import '../section.dart';
import '../values.dart';

class ShapesPage extends StatelessWidget {
  const ShapesPage({super.key});

  // The radius of each name, null for full, which has no number of its own
  static const List<(String, double?)> scale = <(String, double?)>[
    ('none', 0), // list_tile_defaults_m3.g.dart:16
    ('extraSmall', 4), // menu_defaults_m3.g.dart:19
    ('small', 8), // chip_defaults_m3.g.dart:14
    ('medium', 12), // card_defaults_m3.g.dart:28
    ('large', 16), // fab_defaults_m3.g.dart:47
    ('extraLarge', 28), // dialog_defaults_m3.g.dart:15
    ('full', null), // filled_button_defaults_m3.g.dart:122
  ];

  // the values that round two corners only
  static const List<(String, double, BorderRadiusGeometry)> parts =
      <(String, double, BorderRadiusGeometry)>[
        // input_border.dart:155-158
        (
          'extraSmallTop',
          4,
          BorderRadius.only(
            topLeft: Radius.circular(4),
            topRight: Radius.circular(4),
          ),
        ),
        // bottom_sheet_defaults_m3.g.dart:16
        ('extraLargeTop', 28, BorderRadius.vertical(top: Radius.circular(28))),
        // drawer_defaults_m3.g.dart:40
        (
          'largeStart',
          16,
          BorderRadiusDirectional.horizontal(start: Radius.circular(16)),
        ),
        // drawer_defaults_m3.g.dart:32
        (
          'largeEnd',
          16,
          BorderRadiusDirectional.horizontal(end: Radius.circular(16)),
        ),
      ];

  @override
  Widget build(BuildContext context) {
    final Color color = Theme.of(context).brightness == Brightness.dark
        ? const Color(0xff505050)
        : const Color(0xffc8c8c8);
    // A grid of two columns, 24 apart, its rows 12 apart
    return PageColumn(
      spacing: 12,
      children: <Widget>[
        for (final (String name, double? radius) in scale)
          _ShapeRow(
            shape: radius == null
                ? const StadiumBorder()
                : RoundedRectangleBorder(
                    borderRadius: BorderRadius.all(Radius.circular(radius)),
                  ),
            color: color,
            text: radius == null
                ? 'full\nhalf of the shorter side'
                : '$name\n${qmlNumber(radius)}',
          ),
        for (final (String name, double radius, BorderRadiusGeometry corners)
            in parts)
          _ShapeRow(
            shape: RoundedRectangleBorder(borderRadius: corners),
            color: color,
            text: '$name\n${qmlNumber(radius)}',
          ),
      ],
    );
  }
}

/// A row of the grid: the shape, 120 by 64, and its text beside it.
class _ShapeRow extends StatelessWidget {
  const _ShapeRow({
    required this.shape,
    required this.color,
    required this.text,
  });

  final ShapeBorder shape;
  final Color color;
  final String text;

  @override
  Widget build(BuildContext context) {
    return Row(
      spacing: 24,
      children: <Widget>[
        SizedBox(
          width: 120,
          height: 64,
          child: DecoratedBox(
            decoration: ShapeDecoration(color: color, shape: shape),
          ),
        ),
        Expanded(child: PageText(text)),
      ],
    );
  }
}
