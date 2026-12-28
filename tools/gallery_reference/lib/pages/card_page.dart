// The counterpart of examples/gallery/pages/CardPage.qml.
//
// Card: around a text, with a padding of its own; around list tiles, whose ink lies on the
// card; one with another color, elevation, radius and margin; and the filled and the outlined
// card. A tap on the text's card does nothing: a card takes none.

import 'package:material_ui/material_ui.dart';

import '../section.dart';

class CardPage extends StatefulWidget {
  const CardPage({super.key});

  @override
  State<CardPage> createState() => _CardPageState();
}

class _CardPageState extends State<CardPage> {
  int _taps = 0;

  void _tap() => setState(() => ++_taps);

  @override
  Widget build(BuildContext context) {
    final ColorScheme colors = Theme.of(context).colorScheme;
    return PageColumn(
      spacing: 0,
      children: <Widget>[
        const SectionTitle('With a text', topMargin: 0, titleSmall: true),
        const SizedBox(
          width: double.infinity,
          child: Card(
            child: Padding(
              padding: EdgeInsets.all(16),
              child: PageText(
                'A surface with rounded corners and a low shadow around what belongs together.',
              ),
            ),
          ),
        ),
        const SectionTitle('With list tiles', topMargin: 16, titleSmall: true),
        Card(
          child: Column(
            children: <Widget>[
              ListTile(
                leading: const Icon(Icons.album),
                title: const Text('Album'),
                subtitle: const Text('With the tracks of each'),
                onTap: _tap,
              ),
              ListTile(
                leading: const Icon(Icons.person),
                title: const Text('Artist'),
                onTap: _tap,
              ),
            ],
          ),
        ),
        PageText('Taps: $_taps'),
        const SectionTitle(
          'Another color, elevation, radius and margin',
          topMargin: 16,
          titleSmall: true,
        ),
        SizedBox(
          width: double.infinity,
          child: Card(
            color: colors.secondaryContainer,
            elevation: 6,
            shape: const RoundedRectangleBorder(
              borderRadius: BorderRadius.all(Radius.circular(28)),
            ),
            margin: const EdgeInsets.all(12),
            child: Padding(
              padding: const EdgeInsets.all(16),
              child: DefaultTextStyle.merge(
                style: TextStyle(color: colors.onSecondaryContainer),
                child: const PageText('Elevation 6'),
              ),
            ),
          ),
        ),
        const SectionTitle('Filled', topMargin: 16, titleSmall: true),
        const SizedBox(
          width: double.infinity,
          child: Card.filled(
            child: Padding(
              padding: EdgeInsets.all(16),
              child: PageText('A stronger color and no shadow.'),
            ),
          ),
        ),
        const SectionTitle('Outlined', topMargin: 16, titleSmall: true),
        Card.outlined(
          child: Column(
            children: <Widget>[
              ListTile(
                leading: const Icon(Icons.queue_music),
                title: const Text('Playlist'),
                onTap: _tap,
              ),
              ListTile(
                leading: const Icon(Icons.history),
                title: const Text('History'),
                onTap: _tap,
              ),
            ],
          ),
        ),
      ],
    );
  }
}
