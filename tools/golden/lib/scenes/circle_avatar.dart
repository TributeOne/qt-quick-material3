// CircleAvatar (lib/src/circle_avatar.dart:73). `container_<n>` is the whole
// avatar, `label_<n>` the line of its text and `icon_<n>` an icon in it.
//
// `text` has the default one with initials, one with an icon, a larger and a
// small one, whose line is higher than the circle. `colors` has one with a
// background color, one with a foreground color and one with both of its own.
// `images` has a background image below the initials, a foreground image over
// both, a background image in a box that is wider than high, and a high image
// in a larger circle. `list_tile` and `chip` are its two places. `change` is
// 100 ms into a change of the radius and the color, which takes 200.

import 'dart:convert';
import 'dart:typed_data';

import 'package:flutter_test/flutter_test.dart';
import 'package:material_ui/material_ui.dart';

import '../scene.dart';

/// 48 x 32: four fields, and 8 at the left and the right end that a square
/// cuts off. The same bytes as in tools/compare/scenes/circle_avatar.
final Uint8List _wide = base64Decode(
  'iVBORw0KGgoAAAANSUhEUgAAADAAAAAgCAIAAADbtmxLAAAAR0lEQVR42u3OMREAIAwEwUiL'
  'DpRQIgphSMAAKdJR7MxV3/zGivWsmMvOjlb1LxAQEBAQEBDQJ6DMVnNEKyAgICAgICCgT0AX'
  'HRL2TOG/SmQAAAAASUVORK5CYII=',
);

/// 32 x 48: a diamond, and 8 at the top and the bottom that a square cuts off.
final Uint8List _high = base64Decode(
  'iVBORw0KGgoAAAANSUhEUgAAACAAAAAwCAIAAAD/zu84AAAAhUlEQVR42u3XywmAMBCE4SnM'
  's0V4tpAUYGEpS8GbkLjZzY4IA3v+P/CxURSU1IEAAT8A1v1IHQECHlO35Zos4K6PGnDUhwz4'
  '6nYD7rrRQKRuMRCsvxqI1/sGptQ7BmbVW8YXQPolYtxkxmPKeNEYq4Kx7BjrmnHgMI5MfbYI'
  'aAH6hRIgoJw/sPq76YVwQwAAAABJRU5ErkJggg==',
);

Key _key(int index) => ValueKey<String>('avatar:$index');

Finder _avatar(int index) => find.byKey(_key(index));

/// The parts of the avatar number [index].
List<Part> _parts(int index, {bool label = false, bool icon = false}) => <Part>[
  Part.surface('container_$index', _avatar(index)),
  if (label)
    Part.text('label_$index', inside(_avatar(index), find.byType(Text))),
  if (icon) Part.icon('icon_$index', inside(_avatar(index), find.byType(Icon))),
];

Widget _row(List<Widget> children) =>
    Row(mainAxisSize: MainAxisSize.min, spacing: 16, children: children);

/// Images are decoded outside of the fake clock of a test.
Future<void> _loadImages(SceneDriver driver) async {
  final Element element = driver.tester.element(_avatar(0));
  await driver.tester.runAsync(() async {
    await precacheImage(MemoryImage(_wide), element);
    await precacheImage(MemoryImage(_high), element);
  });
  await driver.settle();
}

/// An avatar that gets another radius and another color right after its first
/// frame.
class _Changing extends StatefulWidget {
  const _Changing();

  @override
  State<_Changing> createState() => _ChangingState();
}

class _ChangingState extends State<_Changing> {
  bool _changed = false;

  @override
  Widget build(BuildContext context) {
    final ColorScheme colors = Theme.of(context).colorScheme;
    return AtStart(
      onStart: (BuildContext context) => setState(() => _changed = true),
      child: CircleAvatar(
        key: _key(0),
        radius: _changed ? 30 : 16,
        backgroundColor: _changed ? colors.tertiary : colors.primaryContainer,
        child: const Text('AH'),
      ),
    );
  }
}

final List<Scene> circleAvatarScenes = <Scene>[
  Scene(
    id: 'circle_avatar/text',
    size: const Size(240, 80),
    platforms: const <String>['macos'],
    notes: const <String>[identicalOnEveryPlatform],
    parts: <Part>[
      ..._parts(0, label: true),
      ..._parts(1, icon: true),
      ..._parts(2, label: true),
      ..._parts(3, label: true),
    ],
    builder: (SceneContext context) => _row(<Widget>[
      CircleAvatar(key: _key(0), child: const Text('AH')),
      CircleAvatar(key: _key(1), child: const Icon(Icons.person)),
      CircleAvatar(key: _key(2), radius: 28, child: const Text('B')),
      CircleAvatar(key: _key(3), radius: 10, child: const Text('C')),
    ]),
  ),
  Scene(
    id: 'circle_avatar/colors',
    size: const Size(200, 80),
    platforms: const <String>['macos'],
    notes: const <String>[identicalOnEveryPlatform],
    parts: <Part>[
      ..._parts(0, label: true),
      ..._parts(1, label: true),
      ..._parts(2, icon: true),
    ],
    builder: (SceneContext context) => _row(<Widget>[
      CircleAvatar(
        key: _key(0),
        backgroundColor: context.colors.tertiaryContainer,
        child: const Text('AH'),
      ),
      CircleAvatar(
        key: _key(1),
        foregroundColor: context.colors.error,
        child: const Text('AH'),
      ),
      CircleAvatar(
        key: _key(2),
        backgroundColor: context.colors.primary,
        foregroundColor: context.colors.onPrimary,
        child: const Icon(Icons.person),
      ),
    ]),
  ),
  Scene(
    id: 'circle_avatar/images',
    size: const Size(260, 80),
    platforms: const <String>['macos'],
    notes: const <String>[identicalOnEveryPlatform],
    parts: <Part>[
      ..._parts(0, label: true),
      ..._parts(1, label: true),
      ..._parts(2),
      ..._parts(3),
    ],
    drive: _loadImages,
    builder: (SceneContext context) => _row(<Widget>[
      CircleAvatar(
        key: _key(0),
        foregroundColor: const Color(0xFFFFFFFF),
        backgroundImage: MemoryImage(_wide),
        child: const Text('AH'),
      ),
      CircleAvatar(
        key: _key(1),
        backgroundImage: MemoryImage(_wide),
        foregroundImage: MemoryImage(_high),
        child: const Text('AH'),
      ),
      SizedBox(
        width: 60,
        height: 40,
        child: CircleAvatar(key: _key(2), backgroundImage: MemoryImage(_wide)),
      ),
      CircleAvatar(
        key: _key(3),
        radius: 24,
        foregroundImage: MemoryImage(_high),
      ),
    ]),
  ),
  Scene(
    id: 'circle_avatar/list_tile',
    size: const Size(240, 80),
    parts: <Part>[
      ..._parts(0, label: true),
      Part.text('title', find.byKey(partKey('title'))),
    ],
    builder: (SceneContext context) => ListTile(
      leading: CircleAvatar(key: _key(0), child: const Text('A')),
      title: Text('Ada', key: partKey('title')),
    ),
  ),
  Scene(
    id: 'circle_avatar/chip',
    size: const Size(160, 80),
    parts: <Part>[
      ..._parts(0, label: true),
      Part.surface('chip', materialOf(find.byKey(targetKey))),
      Part.text('label', find.byKey(partKey('label'))),
    ],
    builder: (SceneContext context) => FilterChip(
      key: targetKey,
      avatar: CircleAvatar(key: _key(0), child: const Text('A')),
      label: Text('Ada', key: partKey('label')),
      onSelected: (bool value) {},
    ),
  ),
  Scene(
    id: 'circle_avatar/change',
    size: const Size(120, 80),
    states: const <String>['changing-0100'],
    platforms: const <String>['macos'],
    notes: const <String>[identicalOnEveryPlatform],
    parts: _parts(0, label: true),
    builder: (SceneContext context) => const _Changing(),
  ),
];
