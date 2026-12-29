// SearchBar (lib/src/search_anchor.dart:1538), the pill bar alone, without a
// SearchAnchor. The scene is 400 wide: the bar's row takes the width up to
// its constraints' 800 (generated/search_bar_defaults_m3.g.dart:67-68), so the
// bar is as wide as the scene.
//
// `hint` has the hint "Search" and a search icon as leading; its press at the
// center lands on the TextField, which takes it from the InkWell: no ink.
// `edge_press` is the same bar pressed in the padding above the text's line,
// where the InkWell takes the press and shows its ink. `plain` has the hint
// alone; `slots` the text "Input text", an IconButton with `menu` as leading
// and two with `close` and `more_vert` as trailing.
//
// Parts: `container` is the bar's Material, `input` the editable line, `hint`
// the line of the hint, `leading` and `trailing_<i>` the icons, `selection`
// the painted selection and `cursor` the painted cursor, where there is one.
// The InkWell takes no focus (search_anchor.dart:1910): the tab key reaches the
// TextField inside.

import 'package:flutter_test/flutter_test.dart';
import 'package:material_ui/material_ui.dart';

import '../scene.dart';
import 'text_field.dart' show cursorRect, selectionRect;

final Finder _bar = find.byKey(targetKey);
final Finder _editable = inside(_bar, find.byType(EditableText));

Part _container() =>
    Part.surface('container', inside(_bar, find.byType(Material)).first);
Part _input() => Part.text('input', _editable);
Part _cursor() => Part.surface('cursor', _editable, cursorRect);
Part _hint() => Part.text('hint', inside(_bar, find.text('Search')));

final List<Scene> searchBarScenes = <Scene>[
  Scene(
    id: 'search_bar/hint',
    size: const Size(400, 96),
    states: const <String>[
      'enabled',
      'hovered',
      'focused',
      'pressed-0150',
      'disabled',
    ],
    focusTarget: _editable,
    parts: <Part>[
      _container(),
      _input(),
      // not in pressed-0150: on macos the original has the focus and its cursor
      // there at once, the style's bar at the release
      // (docs/known-differences.md, SearchBar)
      _cursor().only(const <String>{
        'enabled',
        'hovered',
        'focused',
        'disabled',
      }),
      _hint(),
      Part.icon('leading', find.byIcon(Icons.search)),
    ],
    builder: (SceneContext context) => SearchBar(
      key: targetKey,
      enabled: !context.disabled,
      hintText: 'Search',
      leading: const Icon(Icons.search),
    ),
  ),
  Scene(
    id: 'search_bar/edge_press',
    size: const Size(400, 96),
    states: const <String>['pressed-0150'],
    themes: const <String>['light'],
    pressAt: const Offset(200, 6),
    parts: <Part>[
      _container(),
      _input(),
      _cursor(),
      _hint(),
      Part.icon('leading', find.byIcon(Icons.search)),
    ],
    builder: (SceneContext context) => const SearchBar(
      key: targetKey,
      hintText: 'Search',
      leading: Icon(Icons.search),
    ),
  ),
  Scene(
    id: 'search_bar/plain',
    size: const Size(400, 96),
    themes: const <String>['light'],
    focusTarget: _editable,
    parts: <Part>[_container(), _input(), _cursor(), _hint()],
    builder: (SceneContext context) =>
        const SearchBar(key: targetKey, hintText: 'Search'),
  ),
  Scene(
    id: 'search_bar/slots',
    size: const Size(400, 96),
    states: const <String>['enabled', 'focused'],
    themes: const <String>['light'],
    focusTarget: _editable,
    parts: <Part>[
      _container(),
      _input(),
      _cursor(),
      Part.icon('leading', find.byIcon(Icons.menu)),
      Part.icon('trailing_0', find.byIcon(Icons.close)),
      Part.icon('trailing_1', find.byIcon(Icons.more_vert)),
      Part.surface('selection', _editable, selectionRect),
    ],
    builder: (SceneContext context) => SearchBar(
      key: targetKey,
      controller: TextEditingController(text: 'Input text'),
      hintText: 'Search',
      leading: IconButton(icon: const Icon(Icons.menu), onPressed: () {}),
      trailing: <Widget>[
        IconButton(icon: const Icon(Icons.close), onPressed: () {}),
        IconButton(icon: const Icon(Icons.more_vert), onPressed: () {}),
      ],
    ),
  ),
];
