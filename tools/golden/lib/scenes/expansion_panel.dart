// ExpansionPanelList (lib/src/expansion_panel.dart:191) with panels whose
// headers and bodies are ListTiles, 16 from the edges of the scene, so that
// its shadows are in the picture. `slice_<i>` is the material of a panel with
// its dividers, `header_<i>` the ListTile in its header, `title_<i>` the line
// in that, `arrow_<i>` the glyph of its arrow, on its way the box around it;
// `body` is the ListTile in the body of the second panel.
//
// `closed` is pressed on the arrow of the second panel. `header_tap` is one
// panel that takes the tap on its whole header. `moving` is the second panel
// on its way, 100 ms after it began to open or to close.

import 'package:flutter_test/flutter_test.dart';
import 'package:material_ui/material_ui.dart';

import '../scene.dart';

const List<String> _titles = <String>['First', 'Second', 'Third'];

Key _header(int index) => ValueKey<String>('header_$index');
const Key _body = ValueKey<String>('body');

/// The decorated box that MergeableMaterial makes for a slice
/// (mergeable_material.dart:586), the nearest one around the header.
Finder _slice(int index) => find
    .ancestor(
      of: find.byKey(_header(index)),
      matching: find.byWidgetPredicate(
        (Widget widget) =>
            widget is Container && widget.decoration is BoxDecoration,
      ),
    )
    .first;

List<Part> _parts({int count = 3}) => <Part>[
  for (int i = 0; i < count; ++i) ...<Part>[
    Part.surface('slice_$i', _slice(i)),
    Part.surface('header_$i', find.byKey(_header(i))),
    Part.text('title_$i', find.text(_titles[i])),
    Part.icon('arrow_$i', find.byIcon(Icons.expand_more).at(i)),
  ],
];

Widget _list({
  int count = 3,
  Set<int> open = const <int>{},
  bool canTapOnHeader = false,
}) => SingleChildScrollView(
  // the list takes only a height without an end (mergeable_material.dart:602)
  padding: const EdgeInsets.all(16),
  child: ExpansionPanelList(
    expansionCallback: (int index, bool expanded) {},
    children: <ExpansionPanel>[
      for (int i = 0; i < count; ++i)
        ExpansionPanel(
          isExpanded: open.contains(i),
          canTapOnHeader: canTapOnHeader,
          headerBuilder: (BuildContext context, bool expanded) =>
              ListTile(key: _header(i), title: Text(_titles[i])),
          body: ListTile(
            key: i == 1 ? _body : null,
            title: const Text('Body'),
            subtitle: const Text('Supporting text'),
          ),
        ),
    ],
  ),
);

/// The list, whose second panel opens or closes right after its first frame.
class _Moving extends StatefulWidget {
  const _Moving({required this.opens});

  final bool opens;

  @override
  State<_Moving> createState() => _MovingState();
}

class _MovingState extends State<_Moving> {
  late bool _open = !widget.opens;

  @override
  Widget build(BuildContext context) => AtStart(
    onStart: (BuildContext context) => setState(() => _open = widget.opens),
    child: _list(open: <int>{if (_open) 1}),
  );
}

final List<Scene> expansionPanelScenes = <Scene>[
  Scene(
    id: 'expansion_panel/closed',
    size: const Size(360, 208),
    alignment: Alignment.topCenter,
    states: const <String>['enabled', 'pressed-0150'],
    target: find.byType(IconButton).at(1),
    parts: _parts(),
    builder: (SceneContext context) => _list(),
  ),
  Scene(
    id: 'expansion_panel/open',
    size: const Size(360, 344),
    alignment: Alignment.topCenter,
    parts: <Part>[
      ..._parts(),
      Part.surface('body', find.byKey(_body)),
      Part.text('body_title', inside(find.byKey(_body), find.text('Body'))),
    ],
    builder: (SceneContext context) => _list(open: const <int>{1}),
  ),
  Scene(
    id: 'expansion_panel/header_tap',
    size: const Size(360, 96),
    alignment: Alignment.topCenter,
    states: const <String>['enabled', 'pressed-0150', 'focused'],
    target: find.byKey(_header(0)),
    // the InkWell that the list puts around the whole header
    focusTarget: find
        .ancestor(of: find.byKey(_header(0)), matching: find.byType(InkWell))
        .first,
    parts: _parts(count: 1),
    builder: (SceneContext context) => _list(count: 1, canTapOnHeader: true),
  ),
  Scene(
    id: 'expansion_panel/moving',
    size: const Size(360, 344),
    alignment: Alignment.topCenter,
    states: const <String>['opening-0100', 'closing-0100'],
    themes: const <String>['light'],
    parts: _parts(),
    builder: (SceneContext context) =>
        _Moving(opens: context.state.startsWith('opening')),
  ),
];
