// The counterpart of examples/gallery/pages/WrapPage.qml.
//
// Wrap: the same five buttons without a room between the lines, and with one.

import 'package:material_ui/material_ui.dart';

import '../section.dart';

class WrapPage extends StatelessWidget {
  const WrapPage({super.key});

  static Widget _buttons(double runSpacing) => Wrap(
    spacing: 8,
    runSpacing: runSpacing,
    children: <Widget>[
      for (final String label in <String>[
        'Accept',
        'Search again',
        'Enter by hand',
        'Skip',
        'Open in the browser',
      ])
        TextButton(onPressed: () {}, child: Text(label)),
    ],
  );

  @override
  Widget build(BuildContext context) => PageColumn(
    children: <Widget>[
      const PageText('Lines without a spacing'),
      _buttons(0),
      const PageText('Lines 16 apart'),
      _buttons(16),
    ],
  );
}
