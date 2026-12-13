// The counterpart of examples/gallery/pages/ExpansionTilePage.qml.
//
// ExpansionTile: one that is closed, one that is open from the start, and a disabled one; a
// tile whose expanded belongs to the app, which closes the other when one is opened; and a tile
// in a card with other rows around it, which grows with the tile.
//
// The tiles of which one is open at a time have a controller each: the source's tile always
// turns itself with a tap, and the page closes the one that was open.

import 'package:material_ui/material_ui.dart';

import '../section.dart';

class ExpansionTilePage extends StatefulWidget {
  const ExpansionTilePage({super.key});

  @override
  State<ExpansionTilePage> createState() => _ExpansionTilePageState();
}

class _ExpansionTilePageState extends State<ExpansionTilePage> {
  static const List<String> _groups = <String>['Small', 'Medium', 'Large'];

  final List<ExpansibleController> _controllers = <ExpansibleController>[
    for (final String _ in _groups) ExpansibleController(),
  ];
  String _version = 'Original';

  @override
  void dispose() {
    for (final ExpansibleController controller in _controllers) {
      controller.dispose();
    }
    super.dispose();
  }

  void _opened(ExpansibleController opened) {
    for (final ExpansibleController controller in _controllers) {
      if (controller != opened) {
        controller.collapse();
      }
    }
  }

  @override
  Widget build(BuildContext context) {
    return PageColumn(
      sideMargin: 0,
      spacing: 0,
      children: <Widget>[
        const SectionTitle(
          'Tiles',
          topMargin: 0,
          sideMargin: 16,
          titleSmall: true,
        ),
        const ExpansionTile(
          leading: Icon(Icons.album),
          title: Text('Tracks'),
          subtitle: Text('Three of them'),
          children: <Widget>[
            ListTile(title: Text('First track')),
            ListTile(title: Text('Second track')),
            ListTile(title: Text('Third track')),
          ],
        ),
        const ExpansionTile(
          initiallyExpanded: true,
          title: Text('Open from the start'),
          expandedAlignment: Alignment.centerLeft,
          childrenPadding: EdgeInsets.fromLTRB(16, 0, 16, 16),
          children: <Widget>[PageText('A text in the content')],
        ),
        const ExpansionTile(
          enabled: false,
          leading: Icon(Icons.album),
          title: Text('Disabled'),
        ),
        const SectionTitle(
          'One open at a time',
          topMargin: 16,
          sideMargin: 16,
          titleSmall: true,
        ),
        for (int i = 0; i < _groups.length; ++i)
          ExpansionTile(
            controller: _controllers[i],
            title: Text(_groups[i]),
            onExpansionChanged: (bool open) {
              if (open) {
                _opened(_controllers[i]);
              }
            },
            children: const <Widget>[ListTile(title: Text('Inside'))],
          ),
        const SectionTitle(
          'In a card',
          topMargin: 16,
          sideMargin: 16,
          titleSmall: true,
        ),
        Card(
          margin: const EdgeInsets.symmetric(horizontal: 8, vertical: 4),
          child: Column(
            children: <Widget>[
              const ListTile(
                title: Text('Two versions'),
                subtitle: Text('Choose the one to keep'),
              ),
              RadioGroup<String>(
                groupValue: _version,
                onChanged: (String? value) => setState(() => _version = value!),
                child: Column(
                  children: <Widget>[
                    for (final String version in const <String>[
                      'Original',
                      'Remastered',
                    ])
                      RadioListTile<String>(
                        value: version,
                        title: Text(version),
                      ),
                  ],
                ),
              ),
              ExpansionTile(
                title: const Text('Tracks'),
                children: <Widget>[
                  for (int track = 1; track <= 8; ++track)
                    ListTile(dense: true, title: Text('Track $track')),
                ],
              ),
            ],
          ),
        ),
      ],
    );
  }
}
