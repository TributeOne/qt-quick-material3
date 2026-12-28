// NavigationDrawer with a headline, three destinations, a divider and a fourth
// one, disabled: `modal` as the drawer of a Scaffold, opened by the API and settled,
// and `destinations` by itself at the left of the scene, for the states of a
// destination, which begin with the scene.
//
// `container` is the drawer's Material, `tile_<i>` the box of a destination's
// InkWell (lib/src/navigation_drawer.dart:382), 280 x 56 between the paddings of 12,
// `icon_<i>` the icons, `label_<i>` the labels, `headline` the text above them and
// `indicator` the Ink of the chosen destination's indicator (:390).
//
// The states are driven on the second destination, which is not chosen. Its tap
// competes with the drags of the list and of the drawer, so the ink begins 100 ms
// after a finger went down (pressDelay). `released-<ms>` is the time since the tap
// that chose it: the indicators of both begin their 500 ms (:170; navigation_bar.dart:
// 866-885), and the one before is drawn for the 100 ms of its fade
// (navigation_bar.dart:887-906). There the indicator is compared by its pixels.

import 'package:flutter/gestures.dart';
import 'package:flutter_test/flutter_test.dart';
import 'package:material_ui/material_ui.dart';

import '../scene.dart';

const List<String> _labels = <String>['Songs', 'Search', 'Queue', 'Settings'];
const List<IconData> _icons = <IconData>[
  Icons.library_music,
  Icons.search,
  Icons.queue_music,
  Icons.settings,
];

Finder _destination(int i) => find.byType(NavigationDrawerDestination).at(i);

Finder _tile(int i) =>
    find.descendant(of: _destination(i), matching: find.byType(InkWell));

/// The drawer with its own selectedIndex, which a tap changes.
class _Menu extends StatefulWidget {
  const _Menu();

  @override
  State<_Menu> createState() => _MenuState();
}

class _MenuState extends State<_Menu> {
  int _chosen = 0;

  NavigationDrawerDestination _item(int i) => NavigationDrawerDestination(
    icon: Icon(_icons[i]),
    label: Text(_labels[i]),
    enabled: i != 3,
  );

  @override
  Widget build(BuildContext context) {
    return NavigationDrawer(
      selectedIndex: _chosen,
      onDestinationSelected: (int index) => setState(() => _chosen = index),
      children: <Widget>[
        Padding(
          padding: const EdgeInsets.fromLTRB(28, 16, 16, 10),
          child: Text('Library', style: Theme.of(context).textTheme.titleSmall),
        ),
        for (int i = 0; i < 3; i++) _item(i),
        const Divider(indent: 28, endIndent: 28),
        _item(3),
      ],
    );
  }
}

final List<Part> _parts = <Part>[
  Part.surface(
    'container',
    inside(find.byType(Drawer), find.byType(Material)).first,
  ),
  Part.text('headline', find.text('Library')),
  for (int i = 0; i < 4; i++) ...<Part>[
    Part.surface('tile_$i', _tile(i)),
    Part.icon('icon_$i', find.byIcon(_icons[i])),
    Part.text('label_$i', find.text(_labels[i])),
  ],
  Part.surface(
    'indicator',
    find
        .descendant(
          of: find.byType(NavigationIndicator).first,
          matching: find.byType(Ink),
        )
        .first,
  ).only(const <String>{'enabled', 'hovered', 'focused', 'pressed-0150'}),
];

final List<Scene> navigationDrawerScenes = <Scene>[
  Scene(
    id: 'navigation_drawer/destinations',
    size: const Size(400, 480),
    states: const <String>[
      'enabled',
      'hovered',
      'focused',
      'pressed-0150',
      'released-0050',
      'released-0120',
      'released-0250',
    ],
    target: _tile(1),
    pressDelay: kPressTimeout,
    alignment: Alignment.topLeft,
    parts: _parts,
    builder: (SceneContext context) => const _Menu(),
  ),
  Scene(
    id: 'navigation_drawer/modal',
    size: const Size(400, 480),
    parts: _parts,
    builder: (SceneContext context) => Scaffold(
      drawer: const _Menu(),
      body: AtStart(
        onStart: (BuildContext context) => Scaffold.of(context).openDrawer(),
      ),
    ),
  ),
];
