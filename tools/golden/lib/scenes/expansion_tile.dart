// ExpansionTile (lib/src/expansion_tile.dart:138) over the full scene width.
// `container` is the whole tile with its two lines of 1, `header` the
// ListTile in it, one below its top; `row_<i>` are the titles of the content.
//
// `moving` is the tile on its way, 100 ms after it began to open or to close.
// `in_card` has the tile as the last of three rows in a Card, closed
// (`enabled`) and open (`expanded`).

import 'package:flutter_test/flutter_test.dart';
import 'package:material_ui/material_ui.dart';

import '../scene.dart';

final Finder _tile = find.byKey(targetKey);

List<Part> _parts() => <Part>[
  Part.surface('container', _tile),
  Part.surface('header', inside(_tile, find.byType(ListTile)).first),
  Part.text('title', inside(_tile, find.text('Title'))),
];

Widget _expansionTile({
  bool open = false,
  bool enabled = true,
  bool dense = false,
  String? subtitle = 'Supporting text',
  ExpansibleController? controller,
}) => ExpansionTile(
  key: targetKey,
  controller: controller,
  initiallyExpanded: open,
  enabled: enabled,
  leading: const Icon(Icons.bookmark_border),
  title: const Text('Title'),
  subtitle: subtitle == null ? null : Text(subtitle),
  children: <Widget>[
    for (final String row in const <String>['One', 'Two'])
      ListTile(dense: dense, title: Text(row)),
  ],
);

/// A tile that opens or closes right after its first frame.
class _Moving extends StatefulWidget {
  const _Moving({required this.opens});

  final bool opens;

  @override
  State<_Moving> createState() => _MovingState();
}

class _MovingState extends State<_Moving> {
  late final ExpansibleController _controller = ExpansibleController();

  @override
  void initState() {
    super.initState();
    if (!widget.opens) {
      _controller.expand();
    }
  }

  @override
  void dispose() {
    _controller.dispose();
    super.dispose();
  }

  @override
  Widget build(BuildContext context) => AtStart(
    onStart: (BuildContext context) => _controller.toggle(),
    child: _expansionTile(controller: _controller),
  );
}

final List<Scene> expansionTileScenes = <Scene>[
  Scene(
    id: 'expansion_tile/closed',
    size: const Size(360, 104),
    states: const <String>['enabled', 'pressed-0150', 'disabled'],
    parts: <Part>[
      ..._parts(),
      Part.text('subtitle', inside(_tile, find.text('Supporting text'))),
      Part.icon('leading', find.byIcon(Icons.bookmark_border)),
      Part.icon('arrow', find.byIcon(Icons.expand_more)),
    ],
    builder: (SceneContext context) =>
        _expansionTile(enabled: !context.disabled),
  ),
  Scene(
    id: 'expansion_tile/open',
    size: const Size(360, 200),
    alignment: Alignment.topCenter,
    parts: <Part>[
      ..._parts(),
      Part.text('subtitle', inside(_tile, find.text('Supporting text'))),
      Part.icon('leading', find.byIcon(Icons.bookmark_border)),
      Part.icon('arrow', find.byIcon(Icons.expand_more)),
      Part.text('row_0', find.text('One')),
      Part.text('row_1', find.text('Two')),
    ],
    builder: (SceneContext context) => _expansionTile(open: true),
  ),
  Scene(
    id: 'expansion_tile/moving',
    size: const Size(360, 200),
    alignment: Alignment.topCenter,
    states: const <String>['opening-0100', 'closing-0100'],
    themes: const <String>['light'],
    parts: <Part>[
      ..._parts(),
      Part.text('subtitle', inside(_tile, find.text('Supporting text'))),
      Part.icon('leading', find.byIcon(Icons.bookmark_border)),
    ],
    builder: (SceneContext context) =>
        _Moving(opens: context.state.startsWith('opening')),
  ),
  Scene(
    id: 'expansion_tile/in_card',
    size: const Size(360, 296),
    alignment: Alignment.topCenter,
    states: const <String>['enabled', 'expanded'],
    parts: <Part>[
      Part.surface('card', materialOf(find.byType(Card))),
      ..._parts(),
      Part.text('first', find.text('First')),
      Part.text('choice', find.text('Choice')),
      Part.text('row_0', find.text('One')).only(const <String>{'expanded'}),
      Part.text('row_1', find.text('Two')).only(const <String>{'expanded'}),
    ],
    builder: (SceneContext context) => Card(
      child: Column(
        mainAxisSize: MainAxisSize.min,
        children: <Widget>[
          const ListTile(title: Text('First')),
          RadioGroup<bool>(
            groupValue: true,
            onChanged: (bool? value) {},
            child: const RadioListTile<bool>(
              value: true,
              title: Text('Choice'),
            ),
          ),
          _expansionTile(
            open: context.state == 'expanded',
            dense: true,
            subtitle: null,
          ),
        ],
      ),
    ),
  ),
];
