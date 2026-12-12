// AppBar over the whole scene (360 x 56). `container` is the bar's Material,
// `title` the line of the title, `leading` and `action_<i>` the icons.
//
// `scrolled_under` sets the scrolled-under state through
// FlexibleSpaceBar.createSettings(isScrolledUnder: true), which the bar reads
// before its own scroll listener (lib/src/app_bar.dart:941-945), so no list
// has to be scrolled under it.

import 'package:flutter_test/flutter_test.dart';
import 'package:material_ui/material_ui.dart';

import '../scene.dart';

final Finder _bar = find.byType(AppBar);

Part _container() =>
    Part.surface('container', inside(_bar, find.byType(Material)).first);
Part _title() => Part.text('title', inside(_bar, find.text('Title')));

Widget _sized(Widget bar) => SizedBox(width: 360, height: 56, child: bar);

final List<Scene> appBarScenes = <Scene>[
  Scene(
    id: 'app_bar/title',
    size: const Size(360, 56),
    alignment: Alignment.topCenter,
    platforms: const <String>['ios', 'android'],
    themes: const <String>['light', 'dark'],
    parts: <Part>[_container(), _title()],
    builder: (SceneContext context) =>
        _sized(AppBar(title: const Text('Title'))),
  ),
  Scene(
    id: 'app_bar/leading_actions',
    size: const Size(360, 56),
    alignment: Alignment.topCenter,
    platforms: const <String>['ios', 'android'],
    themes: const <String>['light'],
    parts: <Part>[
      _container(),
      _title(),
      Part.icon('leading', inside(find.byType(BackButton), find.byType(Icon))),
      Part.icon('action_0', find.byIcon(Icons.bookmark_border)),
      Part.icon(
        'action_1',
        inside(find.byType(PopupMenuButton<int>), find.byType(Icon)),
      ),
    ],
    builder: (SceneContext context) => _sized(
      AppBar(
        leading: BackButton(onPressed: () {}),
        title: const Text('Title'),
        actions: <Widget>[
          IconButton(
            icon: const Icon(Icons.bookmark_border),
            onPressed: () {},
          ),
          PopupMenuButton<int>(
            itemBuilder: (BuildContext context) => <PopupMenuEntry<int>>[
              const PopupMenuItem<int>(value: 0, child: Text('Item 1')),
            ],
          ),
        ],
      ),
    ),
  ),
  Scene(
    id: 'app_bar/scrolled_under',
    size: const Size(360, 56),
    alignment: Alignment.topCenter,
    platforms: const <String>['android'],
    themes: const <String>['light', 'dark'],
    parts: <Part>[_container(), _title()],
    builder: (SceneContext context) => _sized(
      FlexibleSpaceBar.createSettings(
        currentExtent: 56,
        isScrolledUnder: true,
        child: AppBar(title: const Text('Title')),
      ),
    ),
  ),
];
