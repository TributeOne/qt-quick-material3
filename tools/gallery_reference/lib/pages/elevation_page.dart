// The counterpart of examples/gallery/pages/ElevationPage.qml.
//
// The shadow of a Material: one surface per elevation level, with its shadow, on the
// page.
//
// The original has no public names for the levels: the values are the ones its
// elevation_overlay.dart lists as the levels 0 to 5 (elevation_overlay.dart:164-169),
// the values of the Qt side's Elevations. Each surface is a Material of that elevation in
// surfaceContainerLow with the scheme's shadow color, the corner radius 12 (the Qt page's
// Shapes.medium) and no surface tint (Material's surfaceTintColor is null by default,
// material.dart:312), as the Qt page draws an ElevationShadow behind a plain rectangle.

import 'package:material_ui/material_ui.dart';

import '../section.dart';
import '../values.dart';

class ElevationPage extends StatelessWidget {
  const ElevationPage({super.key});

  // elevation_overlay.dart:164-169
  static const List<(String, double)> levels = <(String, double)>[
    ('level0', 0),
    ('level1', 1),
    ('level2', 3),
    ('level3', 6),
    ('level4', 8),
    ('level5', 12),
  ];

  @override
  Widget build(BuildContext context) {
    final ColorScheme scheme = Theme.of(context).colorScheme;
    return PageColumn(
      margin: 32,
      spacing: 40,
      children: <Widget>[
        for (final (String name, double elevation) in levels)
          SizedBox(
            width: 200,
            height: 64,
            child: Material(
              elevation: elevation,
              color: scheme.surfaceContainerLow,
              shadowColor: scheme.shadow,
              borderRadius: const BorderRadius.all(Radius.circular(12)),
              child: Center(
                child: Text(
                  '$name: ${qmlNumber(elevation)}',
                  style: TextStyle(color: scheme.onSurface, fontSize: 16),
                ),
              ),
            ),
          ),
      ],
    );
  }
}
