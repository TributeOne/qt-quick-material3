// The counterpart of examples/gallery/pages/TokensPage.qml.
//
// The tokens that are plain numbers: the levels of Elevations and the opacities of
// StateLayers, as a table.
//
// The original has no public names for either: the levels are the ones its
// elevation_overlay.dart lists (elevation_overlay.dart:164-169, the list of the Elevation
// page), the opacities the numbers its generated defaults write out wherever a component
// uses them, cited below with the lines the Qt side's StateLayers cites.

import 'package:material_ui/material_ui.dart';

import '../section.dart';
import '../values.dart';
import 'elevation_page.dart';

class TokensPage extends StatelessWidget {
  const TokensPage({super.key});

  static const List<(String, double)> opacities = <(String, double)>[
    ('hoverOpacity', 0.08), // filled_button_defaults_m3.g.dart:50
    ('focusOpacity', 0.1), // filled_button_defaults_m3.g.dart:53
    ('pressedOpacity', 0.1), // filled_button_defaults_m3.g.dart:47
    ('disabledContentOpacity', 0.38), // filled_button_defaults_m3.g.dart:38
    // filled_button_defaults_m3.g.dart:29, outlined_button_defaults_m3.g.dart:103
    ('disabledContainerOpacity', 0.12),
  ];

  @override
  Widget build(BuildContext context) {
    return PageColumn(
      children: <Widget>[
        const PageText('Elevations', bold: true),
        for (final (String name, double value) in ElevationPage.levels)
          _TokenRow(name: name, value: value),
        const SectionTitle('StateLayers', topMargin: 16, bold: true),
        for (final (String name, double value) in opacities)
          _TokenRow(name: name, value: value),
      ],
    );
  }
}

/// A row of the table: the name over the free width, the value at the end.
class _TokenRow extends StatelessWidget {
  const _TokenRow({required this.name, required this.value});

  final String name;
  final double value;

  @override
  Widget build(BuildContext context) {
    return Row(
      spacing: 5,
      children: <Widget>[
        Expanded(child: PageText(name)),
        PageText(qmlNumber(value)),
      ],
    );
  }
}
