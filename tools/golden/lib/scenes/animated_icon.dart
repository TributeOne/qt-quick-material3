// AnimatedIcon with AnimatedIcons.play_pause at five moments of its progress.
//
// An icon part is the box of the icon, a square of its size
// (lib/src/animated_icons/animated_icons.dart:121). The comparison measures an
// icon by its box, its mean color and its ink; the numbers of the paths are
// compared apart from the pictures (tools/animated_icons/reference).
//
// The icon is three paths, each drawn over the one before (lines 169-171). The
// third lies over the middle of the triangle and is gone at a third of the way
// (lib/src/animated_icons/data/play_pause.g.dart:540-558), so in `translucent`
// that middle is darker: the color shows twice there.

import 'package:material_ui/material_ui.dart';

import '../scene.dart';

const List<int> _percents = <int>[0, 25, 50, 75, 100];

Scene _playPause(String name, List<String> themes, Color? color) => Scene(
  id: 'animated_icon/$name',
  size: const Size(256, 80),
  platforms: const <String>['macos'],
  themes: themes,
  parts: <Part>[
    for (final int percent in _percents) Part.icon('progress_$percent'),
  ],
  builder: (SceneContext context) => Row(
    mainAxisSize: MainAxisSize.min,
    spacing: 16,
    children: <Widget>[
      for (final int percent in _percents)
        AnimatedIcon(
          key: partKey('progress_$percent'),
          icon: AnimatedIcons.play_pause,
          progress: AlwaysStoppedAnimation<double>(percent / 100),
          color: color,
          size: 32,
        ),
    ],
  ),
);

final List<Scene> animatedIconScenes = <Scene>[
  _playPause('play_pause', const <String>['light', 'dark'], null),
  _playPause('translucent', const <String>['light'], const Color(0x61000000)),
];
