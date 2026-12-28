// Drawer as the drawer and the endDrawer of a Scaffold, opened by the API at
// t = 0, with three ListTiles in a ListView.
//
// The width is 304 (lib/src/drawer.dart:65, 302), the corners at the free side 16
// (generated/drawer_defaults_m3.g.dart:31-42). DrawerController opens it with
// an AnimationController.fling (drawer.dart:680-684), so its place is a spring's
// and no curve's. The scrim, the color scheme's scrim at 32 %
// (generated/drawer_defaults_m3.g.dart:20), follows the place (drawer.dart:757-759,
// 783-787) and is in the picture only.
//
// `container` is the drawer's Material, `label_0..2` the titles and `icon_0..2`
// the leading icons. At a time point their place is a fraction of a pixel, so they
// are measured where they lie wholly inside the scene and, as in bottom_sheet,
// compared by box and ink: at `open-0200` only.

import 'package:flutter_test/flutter_test.dart';
import 'package:material_ui/material_ui.dart';

import '../scene.dart';

const List<String> _titles = <String>['Songs', 'Albums', 'Artists'];
const List<IconData> _icons = <IconData>[
  Icons.library_music,
  Icons.album,
  Icons.person,
];
const Set<String> _inside = <String>{'enabled', 'open-0200'};

Widget _drawer() => Drawer(
  child: ListView(
    children: <Widget>[
      for (int i = 0; i < 3; i++)
        ListTile(
          leading: Icon(_icons[i]),
          title: Text(_titles[i]),
          onTap: () {},
        ),
    ],
  ),
);

Scene _scene(
  String name, {
  required bool end,
  List<String> states = const <String>['enabled'],
  List<String> themes = const <String>['light'],
}) => Scene(
  id: 'drawer/$name',
  size: const Size(400, 480),
  states: states,
  themes: themes,
  parts: <Part>[
    Part.surface(
      'container',
      inside(find.byType(Drawer), find.byType(Material)).first,
    ),
    for (int i = 0; i < 3; i++) ...<Part>[
      Part.text('label_$i', find.text(_titles[i])).only(_inside),
      Part.icon('icon_$i', find.byIcon(_icons[i])).only(_inside),
    ],
  ],
  builder: (SceneContext context) => Scaffold(
    drawer: end ? null : _drawer(),
    endDrawer: end ? _drawer() : null,
    body: AtStart(
      onStart: (BuildContext context) => end
          ? Scaffold.of(context).openEndDrawer()
          : Scaffold.of(context).openDrawer(),
    ),
  ),
);

final List<Scene> drawerScenes = <Scene>[
  _scene(
    'start',
    end: false,
    states: const <String>['enabled', 'open-0050', 'open-0100', 'open-0200'],
    themes: const <String>['light', 'dark'],
  ),
  _scene('end', end: true, states: const <String>['enabled', 'open-0100']),
];
