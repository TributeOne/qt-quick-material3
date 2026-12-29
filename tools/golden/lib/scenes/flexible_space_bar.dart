// FlexibleSpaceBar in the settings of a bar 200 high that collapses to 56, given by
// FlexibleSpaceBar.createSettings: 360 wide, with a background in tertiaryContainer that has a
// line in tertiary 20 high at its middle, over surface. The box is as high as the bar is at
// that moment, or higher where it is stretched.
//
// `background` is the block, a part where it does not reach out of the scene, and `mark` the
// line in it. The title is no part: it is drawn
// scaled, and a part of a text is measured as its unscaled line; it is compared in the
// picture.

import 'package:flutter_test/flutter_test.dart';
import 'package:material_ui/material_ui.dart';

import '../scene.dart';

const Key _background = Key('background');
const Key _mark = Key('mark');

Scene _scene(
  String name, {
  required double extent,
  double? height,
  CollapseMode collapseMode = CollapseMode.parallax,
  List<StretchMode> stretchModes = const <StretchMode>[
    StretchMode.zoomBackground,
  ],
  List<String> platforms = const <String>['android'],
  bool background = false,
  bool mark = true,
  TextDirection direction = TextDirection.ltr,
}) => Scene(
  id: 'flexible_space_bar/$name',
  size: const Size(360, 240),
  alignment: Alignment.topCenter,
  platforms: platforms,
  themes: const <String>['light', 'dark'],
  parts: <Part>[
    if (background) Part.surface('background', find.byKey(_background)),
    if (mark) Part.surface('mark', find.byKey(_mark)),
  ],
  builder: (SceneContext context) => Directionality(
    textDirection: direction,
    child: SizedBox(
      width: 360,
      height: height ?? extent,
      child: FlexibleSpaceBar.createSettings(
        minExtent: 56,
        maxExtent: 200,
        currentExtent: extent,
        child: FlexibleSpaceBar(
          title: const Text('Title'),
          collapseMode: collapseMode,
          stretchModes: stretchModes,
          background: const _Background(),
        ),
      ),
    ),
  ),
);

class _Background extends StatelessWidget {
  const _Background();

  @override
  Widget build(BuildContext context) {
    final ColorScheme colors = Theme.of(context).colorScheme;
    return ColoredBox(
      key: _background,
      color: colors.tertiaryContainer,
      child: Center(
        child: ColoredBox(
          key: _mark,
          color: colors.tertiary,
          child: const SizedBox(width: double.infinity, height: 20),
        ),
      ),
    );
  }
}

final List<Scene> flexibleSpaceBarScenes = <Scene>[
  _scene(
    'expanded',
    extent: 200,
    background: true,
    platforms: const <String>['ios', 'android'],
  ),
  _scene('half', extent: 128, platforms: const <String>['ios', 'android']),
  _scene('rtl', extent: 128, direction: TextDirection.rtl),
  // the background is half gone
  _scene('fading', extent: 84),
  _scene('pin', extent: 128, collapseMode: CollapseMode.pin),
  _scene('none', extent: 128, collapseMode: CollapseMode.none),
  _scene('collapsed', extent: 56, mark: false),
  _scene(
    'stretched',
    extent: 200,
    height: 240,
    background: true,
    stretchModes: const <StretchMode>[
      StretchMode.zoomBackground,
      StretchMode.fadeTitle,
    ],
  ),
];
