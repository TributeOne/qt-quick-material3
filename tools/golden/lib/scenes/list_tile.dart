// List tiles over the full scene width (360). `container` is the box of the
// tile; its ink is painted on the scene's Material.

import 'package:flutter_test/flutter_test.dart';
import 'package:material_ui/material_ui.dart';

import '../scene.dart';

final Finder _tile = find.byKey(targetKey);

const Widget _title = Text('Title');

/// A tile that is selected right after its first frame.
class _Selecting extends StatefulWidget {
  const _Selecting();

  @override
  State<_Selecting> createState() => _SelectingState();
}

class _SelectingState extends State<_Selecting> {
  bool _selected = false;

  @override
  Widget build(BuildContext context) => AtStart(
    onStart: (BuildContext context) => setState(() => _selected = true),
    child: ListTile(
      key: targetKey,
      title: _title,
      subtitle: const Text('Supporting text'),
      selected: _selected,
      onTap: () {},
    ),
  );
}

Part _container() => Part.surface('container', _tile);
Part _titlePart() => Part.text('title', inside(_tile, find.text('Title')));
Part _subtitlePart() => Part.text(
  'subtitle',
  inside(_tile, find.textContaining('Supporting text')),
);

final List<Scene> listTileScenes = <Scene>[
  Scene(
    id: 'list_tile/one_line',
    size: const Size(360, 88),
    states: const <String>[
      'enabled',
      'hovered',
      'focused',
      'pressed-0150',
      'disabled',
      'selected',
    ],
    parts: <Part>[_container(), _titlePart()],
    builder: (SceneContext context) => ListTile(
      key: targetKey,
      title: _title,
      enabled: !context.disabled,
      selected: context.selected,
      onTap: () {},
    ),
  ),
  Scene(
    id: 'list_tile/two_line',
    size: const Size(360, 104),
    themes: const <String>['light'],
    parts: <Part>[_container(), _titlePart(), _subtitlePart()],
    builder: (SceneContext context) => ListTile(
      key: targetKey,
      title: _title,
      subtitle: const Text('Supporting text'),
      onTap: () {},
    ),
  ),
  // The colors of the texts on their way to the selected one (list_tile.dart:
  // 933-937, 949-953).
  Scene(
    id: 'list_tile/selecting',
    size: const Size(360, 104),
    states: const <String>['selecting-0100'],
    themes: const <String>['light'],
    parts: <Part>[_container(), _titlePart(), _subtitlePart()],
    builder: (SceneContext context) => const _Selecting(),
  ),
  Scene(
    id: 'list_tile/three_line',
    size: const Size(360, 120),
    themes: const <String>['light'],
    parts: <Part>[_container(), _titlePart(), _subtitlePart()],
    builder: (SceneContext context) => ListTile(
      key: targetKey,
      title: _title,
      subtitle: const Text('Supporting text\nSecond line'),
      isThreeLine: true,
      onTap: () {},
    ),
  ),
  Scene(
    id: 'list_tile/leading_trailing',
    size: const Size(360, 88),
    themes: const <String>['light'],
    parts: <Part>[
      _container(),
      _titlePart(),
      Part.icon('leading'),
      Part.icon('trailing'),
    ],
    builder: (SceneContext context) => ListTile(
      key: targetKey,
      leading: Icon(Icons.bookmark_border, key: partKey('leading')),
      title: _title,
      trailing: Icon(Icons.more_vert, key: partKey('trailing')),
      onTap: () {},
    ),
  ),
  // Texts at the start and the end without a style of their own.
  Scene(
    id: 'list_tile/labels',
    size: const Size(360, 88),
    states: const <String>['enabled', 'disabled', 'selected'],
    themes: const <String>['light'],
    parts: <Part>[
      _container(),
      _titlePart(),
      Part.text('leading', inside(_tile, find.text('12'))),
      Part.text('trailing', inside(_tile, find.text('3:20'))),
    ],
    builder: (SceneContext context) => ListTile(
      key: targetKey,
      leading: const Text('12'),
      title: _title,
      trailing: const Text('3:20'),
      enabled: !context.disabled,
      selected: context.selected,
      onTap: () {},
    ),
  ),
  // A SwitchListTile, off (`enabled`) and on (`selected`). `trailing` is the
  // box of the Switch, which includes its own tap target padding.
  Scene(
    id: 'list_tile/switch',
    size: const Size(360, 88),
    states: const <String>['enabled', 'selected'],
    themes: const <String>['light'],
    parts: <Part>[
      _container(),
      _titlePart(),
      Part.surface('trailing', inside(_tile, find.byType(Switch))),
    ],
    builder: (SceneContext context) => SwitchListTile(
      key: targetKey,
      title: _title,
      value: context.selected,
      onChanged: (bool value) {},
    ),
  ),
  // A CheckboxListTile, off (`enabled`) and on (`selected`), with the
  // default affinity: the check box at the end. `trailing` is the box of the
  // Checkbox, 40 x 40 with the shrink-wrapped tap target size the tile asks
  // for (checkbox_list_tile.dart:561).
  Scene(
    id: 'list_tile/checkbox',
    size: const Size(360, 88),
    states: const <String>['enabled', 'selected'],
    themes: const <String>['light'],
    parts: <Part>[
      _container(),
      _titlePart(),
      Part.surface('trailing', inside(_tile, find.byType(Checkbox))),
    ],
    builder: (SceneContext context) => CheckboxListTile(
      key: targetKey,
      title: _title,
      value: context.selected,
      onChanged: (bool? value) {},
    ),
  ),
  // The same with the check box at the start and no content padding, as in a
  // dialog: `leading` is the box of the Checkbox.
  Scene(
    id: 'list_tile/checkbox_leading',
    size: const Size(360, 88),
    states: const <String>['enabled', 'selected'],
    themes: const <String>['light'],
    parts: <Part>[
      _container(),
      _titlePart(),
      Part.surface('leading', inside(_tile, find.byType(Checkbox))),
    ],
    builder: (SceneContext context) => CheckboxListTile(
      key: targetKey,
      title: _title,
      value: context.selected,
      onChanged: (bool? value) {},
      controlAffinity: ListTileControlAffinity.leading,
      contentPadding: EdgeInsets.zero,
    ),
  ),
];
