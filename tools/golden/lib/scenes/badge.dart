// Badge (lib/src/badge.dart:50). `box_<n>` is the whole badge, which is as large
// as its child, `container_<n>` the dot or the stadium it draws, which reaches
// out of that box, `label_<n>` the line of its label and `icon_<n>` its child.
//
// `icon` is the small badge, one with a digit and one with a count above
// maxCount, each on an icon; `mirrored` the same from right to left. `placed` has
// other alignments and an offset, `own` sizes, colors, a text style and a
// padding of its own, and a badge without a child. `icon_button` is a badge
// around the icon in an IconButton, also hovered: it lies over the ink.

import 'package:flutter_test/flutter_test.dart';
import 'package:material_ui/material_ui.dart';

import '../scene.dart';

Key _key(int index) => ValueKey<String>('badge:$index');

Finder _badge(int index) => find.byKey(_key(index));

/// The parts of the badge number [index].
List<Part> _parts(int index, {bool label = true, bool icon = true}) => <Part>[
  Part.surface('box_$index', _badge(index)),
  Part.surface(
    'container_$index',
    inside(_badge(index), find.byType(Container)),
  ),
  if (label)
    Part.text('label_$index', inside(_badge(index), find.byType(Text))),
  if (icon) Part.icon('icon_$index', inside(_badge(index), find.byType(Icon))),
];

const Widget _icon = Icon(Icons.mail);

Widget _row(List<Widget> children, {double spacing = 32}) =>
    Row(mainAxisSize: MainAxisSize.min, spacing: spacing, children: children);

Widget _icons() => _row(<Widget>[
  Badge(key: _key(0), child: _icon),
  Badge(key: _key(1), label: const Text('3'), child: _icon),
  Badge.count(key: _key(2), count: 1000, child: _icon),
]);

List<Part> _iconParts() => <Part>[
  ..._parts(0, label: false),
  ..._parts(1),
  ..._parts(2),
];

final List<Scene> badgeScenes = <Scene>[
  Scene(
    id: 'badge/icon',
    size: const Size(200, 64),
    platforms: const <String>['macos'],
    notes: const <String>[identicalOnEveryPlatform],
    parts: _iconParts(),
    builder: (SceneContext context) => _icons(),
  ),
  Scene(
    id: 'badge/mirrored',
    size: const Size(200, 64),
    platforms: const <String>['macos'],
    notes: const <String>[identicalOnEveryPlatform],
    parts: _iconParts(),
    builder: (SceneContext context) =>
        Directionality(textDirection: TextDirection.rtl, child: _icons()),
  ),
  Scene(
    id: 'badge/placed',
    size: const Size(320, 80),
    platforms: const <String>['macos'],
    themes: const <String>['light'],
    notes: const <String>[identicalOnEveryPlatform],
    parts: <Part>[
      ..._parts(0, label: false),
      ..._parts(1, label: false),
      ..._parts(2),
      ..._parts(3),
      ..._parts(4),
    ],
    builder: (SceneContext context) => _row(<Widget>[
      Badge(
        key: _key(0),
        alignment: AlignmentDirectional.topStart,
        child: _icon,
      ),
      Badge(key: _key(1), alignment: Alignment.bottomCenter, child: _icon),
      Badge(
        key: _key(2),
        alignment: AlignmentDirectional.bottomEnd,
        label: const Text('12'),
        child: _icon,
      ),
      Badge(
        key: _key(3),
        alignment: Alignment.center,
        label: const Text('3'),
        child: _icon,
      ),
      Badge(
        key: _key(4),
        offset: const Offset(10, -8),
        label: const Text('3'),
        child: _icon,
      ),
    ]),
  ),
  Scene(
    id: 'badge/own',
    size: const Size(240, 80),
    platforms: const <String>['macos'],
    notes: const <String>[identicalOnEveryPlatform],
    parts: <Part>[
      ..._parts(0, label: false),
      ..._parts(1),
      ..._parts(2, icon: false),
    ],
    builder: (SceneContext context) => _row(<Widget>[
      Badge(
        key: _key(0),
        backgroundColor: context.colors.primary,
        smallSize: 12,
        child: _icon,
      ),
      Badge(
        key: _key(1),
        backgroundColor: context.colors.tertiaryContainer,
        textColor: context.colors.onTertiaryContainer,
        largeSize: 24,
        textStyle: context.text.titleSmall,
        padding: const EdgeInsets.symmetric(horizontal: 8, vertical: 4),
        label: const Text('12'),
        child: _icon,
      ),
      Badge(key: _key(2), label: const Text('new')),
    ]),
  ),
  Scene(
    id: 'badge/icon_button',
    size: const Size(96, 80),
    states: const <String>['enabled', 'hovered'],
    parts: <Part>[..._parts(0), Part.tapTarget()],
    builder: (SceneContext context) => IconButton(
      key: targetKey,
      onPressed: () {},
      icon: Badge(key: _key(0), label: const Text('3'), child: _icon),
    ),
  ),
];
