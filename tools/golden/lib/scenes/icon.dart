// Material Icons at the default size, and one icon at four sizes.

import 'package:material_ui/material_ui.dart';

import '../scene.dart';

const List<(String, IconData)> _common = <(String, IconData)>[
  ('play_arrow', Icons.play_arrow),
  ('pause', Icons.pause),
  ('skip_next', Icons.skip_next),
  ('skip_previous', Icons.skip_previous),
  ('more_vert', Icons.more_vert),
  ('menu', Icons.menu),
  ('close', Icons.close),
  ('check', Icons.check),
  ('add', Icons.add),
  ('delete', Icons.delete),
  ('home', Icons.home),
  ('bookmark_border', Icons.bookmark_border),
];

const List<double> _sizes = <double>[18, 24, 36, 48];

final List<Scene> iconScenes = <Scene>[
  Scene(
    id: 'icon/common',
    size: const Size(256, 96),
    platforms: const <String>['macos'],
    parts: <Part>[for (final (String name, _) in _common) Part.icon(name)],
    builder: (SceneContext context) => SizedBox(
      width: 6 * 24 + 5 * 16,
      child: Wrap(
        spacing: 16,
        runSpacing: 16,
        children: <Widget>[
          for (final (String name, IconData icon) in _common)
            Icon(icon, key: partKey(name)),
        ],
      ),
    ),
  ),
  Scene(
    id: 'icon/sizes',
    size: const Size(208, 80),
    platforms: const <String>['macos'],
    themes: const <String>['light'],
    parts: <Part>[
      for (final double size in _sizes) Part.icon('size_${size.round()}'),
    ],
    builder: (SceneContext context) => Row(
      mainAxisSize: MainAxisSize.min,
      spacing: 16,
      children: <Widget>[
        for (final double size in _sizes)
          Icon(Icons.home, key: partKey('size_${size.round()}'), size: size),
      ],
    ),
  ),
];
