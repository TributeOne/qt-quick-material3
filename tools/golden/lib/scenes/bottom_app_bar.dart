// BottomAppBar as the bottomNavigationBar of a Scaffold, which it asks for a
// floating action button (lib/src/bottom_app_bar.dart:202), over the whole
// scene. `container` is the bar's box, `icon_<i>` the icons, `label` the line
// of a text.
//
// `inset` gives the bar the insets of a window, 34 at the bottom and 20 at
// the left, through the MediaQuery around the Scaffold: the SafeArea in the
// bar (bottom_app_bar.dart:238) lies around the 80, so the bar is 114 high.

import 'package:flutter_test/flutter_test.dart';
import 'package:material_ui/material_ui.dart';

import '../scene.dart';

const EdgeInsets _insets = EdgeInsets.only(left: 20, bottom: 34);

Part _container() => Part.surface('container', find.byType(BottomAppBar));

Widget _bar(double height, Widget child) => SizedBox(
  width: 360,
  height: height,
  child: Scaffold(bottomNavigationBar: BottomAppBar(child: child)),
);

Widget _buttons() => Row(
  children: <Widget>[
    IconButton(icon: const Icon(Icons.menu), onPressed: () {}),
    IconButton(icon: const Icon(Icons.search), onPressed: () {}),
  ],
);

List<Part> _buttonParts() => <Part>[
  _container(),
  Part.icon('icon_0', find.byIcon(Icons.menu)),
  Part.icon('icon_1', find.byIcon(Icons.search)),
];

final List<Scene> bottomAppBarScenes = <Scene>[
  Scene(
    id: 'bottom_app_bar/buttons',
    size: const Size(360, 80),
    alignment: Alignment.bottomCenter,
    parts: _buttonParts(),
    builder: (SceneContext context) => _bar(80, _buttons()),
  ),
  Scene(
    id: 'bottom_app_bar/column',
    size: const Size(360, 80),
    alignment: Alignment.bottomCenter,
    themes: const <String>['light'],
    parts: <Part>[
      _container(),
      Part.icon('icon_0', find.byIcon(Icons.queue_music)),
      Part.text('label', find.text('Queue')),
    ],
    builder: (SceneContext context) => _bar(
      80,
      const Center(
        child: Column(
          mainAxisSize: MainAxisSize.min,
          children: <Widget>[Icon(Icons.queue_music), Text('Queue')],
        ),
      ),
    ),
  ),
  Scene(
    id: 'bottom_app_bar/inset',
    size: const Size(360, 114),
    alignment: Alignment.bottomCenter,
    themes: const <String>['light'],
    parts: _buttonParts(),
    builder: (SceneContext context) => Builder(
      builder: (BuildContext context) => MediaQuery(
        data: MediaQuery.of(context)
            .copyWith(padding: _insets, viewPadding: _insets),
        child: _bar(114, _buttons()),
      ),
    ),
  ),
];
