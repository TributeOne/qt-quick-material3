// The counterpart of examples/gallery/pages/SelectableTextPage.qml.
//
// SelectableText: a paragraph in the default style, and lines in a style and a line height
// of the app's.

import 'package:material_ui/material_ui.dart';

import '../section.dart';

class SelectableTextPage extends StatelessWidget {
  const SelectableTextPage({super.key});

  @override
  Widget build(BuildContext context) => PageColumn(
    children: <Widget>[
      const PageText('The default style'),
      const SelectableText(
        'A part of this text can be selected and copied. It cannot be changed, '
        'and it wraps like any other text of the page.',
      ),
      const PageText('Size 24, line height 1.4'),
      SelectableText(
        'The first line\nThe second line, which is longer than the first\n\n'
        'And one after an empty line',
        style: Theme.of(context).textTheme.titleLarge!
            .copyWith(fontSize: 24, height: 1.4),
      ),
    ],
  );
}
