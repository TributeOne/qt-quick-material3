// Card (lib/src/card.dart:95), the elevated one, Card.filled (:124) and
// Card.outlined (:152). `container` is its Material, which lies inside the
// card's margin of 4, `card` the whole box with it.
//
// `box` is a card around an empty box, `raised` one with a color, an elevation
// of 6, a radius and a margin of its own. `rows` is one over the full width with
// two list tiles; the first is hovered or pressed, and its ink covers the
// card's rounded corners (Clip.none).
//
// `filled` and `outlined` are the other two kinds around the empty box of `box`,
// `outlined_rows` an outlined card with the tiles of `rows`: its outline is
// painted over the ink (borderOnForeground).

import 'package:flutter_test/flutter_test.dart';
import 'package:material_ui/material_ui.dart';

import '../scene.dart';

final Finder _card = find.byType(Card);

List<Part> _parts() => <Part>[
  Part.surface('card', _card),
  Part.surface('container', materialOf(_card)),
];

Widget _rows() => Column(
  mainAxisSize: MainAxisSize.min,
  children: <Widget>[
    ListTile(key: targetKey, title: const Text('First'), onTap: () {}),
    ListTile(title: const Text('Second'), onTap: () {}),
  ],
);

final List<Scene> cardScenes = <Scene>[
  Scene(
    id: 'card/box',
    parts: _parts(),
    builder: (SceneContext context) =>
        const Card(child: SizedBox(width: 160, height: 72)),
  ),
  Scene(
    id: 'card/raised',
    parts: _parts(),
    builder: (SceneContext context) => Card(
      color: context.colors.secondaryContainer,
      elevation: 6,
      shape: const RoundedRectangleBorder(
        borderRadius: BorderRadius.all(Radius.circular(28)),
      ),
      margin: const EdgeInsets.all(12),
      child: const SizedBox(width: 160, height: 72),
    ),
  ),
  Scene(
    id: 'card/rows',
    size: const Size(360, 144),
    states: const <String>['enabled', 'hovered', 'pressed-0150'],
    themes: const <String>['light'],
    parts: <Part>[
      ..._parts(),
      Part.text('title_0', find.text('First')),
      Part.text('title_1', find.text('Second')),
    ],
    builder: (SceneContext context) => Card(child: _rows()),
  ),
  Scene(
    id: 'card/filled',
    parts: _parts(),
    builder: (SceneContext context) =>
        const Card.filled(child: SizedBox(width: 160, height: 72)),
  ),
  Scene(
    id: 'card/outlined',
    parts: _parts(),
    builder: (SceneContext context) =>
        const Card.outlined(child: SizedBox(width: 160, height: 72)),
  ),
  Scene(
    id: 'card/outlined_rows',
    size: const Size(360, 144),
    states: const <String>['enabled', 'hovered', 'pressed-0150'],
    parts: <Part>[
      ..._parts(),
      Part.text('title_0', find.text('First')),
      Part.text('title_1', find.text('Second')),
    ],
    builder: (SceneContext context) => Card.outlined(child: _rows()),
  ),
];
