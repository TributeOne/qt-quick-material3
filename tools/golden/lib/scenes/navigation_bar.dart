// NavigationBar as the bottomNavigationBar of a Scaffold, at the bottom of
// the scene. `container` is the bar's box, `destination_<i>` the box of a
// destination (its InkResponse, the tap target), `icon_<i>` the icons,
// `label_<i>` the lines of the labels and `indicator` the Ink of the chosen
// destination's indicator.
//
// `destinations` drives its states on the last destination, which is not
// chosen: the ink is in its icon box (lib/src/navigation_bar.dart:645-666),
// and begins 100 ms after a finger went down, when the tap recognizer's
// deadline ends its contest with the tooltip's long press (pressDelay),
// and the hover shows the label's tooltip 42 above its middle (:1076-1082),
// for which the scene has room above the bar. `released-<ms>` is the time
// since the tap that chose it: the indicators of both destinations begin
// their 500 ms (:329, 863-870), and the one that was chosen is drawn for the
// 100 ms of its fade (:887-906). There the indicator is compared by its
// pixels.
//
// `only_selected` has NavigationDestinationLabelBehavior.onlyShowSelected:
// the labels move and fade with the selection (:995-1007, 1125-1160).
// `no_labels` has alwaysHide, `disabled` a disabled second destination
// (:443), and `inset` the insets of a window, 34 at the bottom and 20 at the
// left, through the MediaQuery around the Scaffold: the SafeArea in the bar
// (:312) lies around the 80, so the bar is 114 high.

import 'package:flutter/gestures.dart';
import 'package:flutter_test/flutter_test.dart';
import 'package:material_ui/material_ui.dart';

import '../scene.dart';

const List<String> _labels = <String>['Songs', 'Search', 'Queue'];
const List<IconData> _icons = <IconData>[
  Icons.library_music,
  Icons.search,
  Icons.queue_music,
];
const EdgeInsets _insets = EdgeInsets.only(left: 20, bottom: 34);
const Set<String> _settled = <String>{
  'enabled',
  'hovered',
  'focused',
  'pressed-0150',
};

Finder _destination(int i) => find.byType(NavigationDestination).at(i);

// The label in the destination's layout (navigation_bar.dart:951-967), not
// the tooltip's copy of it, which its OverlayPortal builds below the
// destination too
Finder _label(int i) => find.descendant(
  of: find.descendant(
    of: _destination(i),
    matching: find.byType(CustomMultiChildLayout),
  ),
  matching: find.text(_labels[i]),
);

// The Ink of a destination's indicator (navigation_bar.dart:899-906)
Finder _indicator(int i) => find
    .descendant(
      of: find.byType(NavigationIndicator).at(i),
      matching: find.byType(Ink),
    )
    .first;

List<Part> _parts({
  int chosen = 0,
  bool labels = true,
  Set<String>? indicatorStates,
}) => <Part>[
  Part.surface('container', find.byType(NavigationBar)),
  for (int i = 0; i < _labels.length; i++) ...<Part>[
    Part.surface('destination_$i', _destination(i)),
    Part.icon('icon_$i', find.byIcon(_icons[i])),
    if (labels) Part.text('label_$i', _label(i)),
  ],
  if (indicatorStates == null)
    Part.surface('indicator', _indicator(chosen))
  else
    Part.surface('indicator', _indicator(chosen)).only(indicatorStates),
];

Widget _bar(
  double height, {
  NavigationDestinationLabelBehavior? labelBehavior,
  bool secondEnabled = true,
}) => SizedBox(
  width: 360,
  height: height,
  child: _Bar(labelBehavior: labelBehavior, secondEnabled: secondEnabled),
);

/// The bar with its own selectedIndex, which a tap changes.
class _Bar extends StatefulWidget {
  const _Bar({this.labelBehavior, this.secondEnabled = true});

  final NavigationDestinationLabelBehavior? labelBehavior;
  final bool secondEnabled;

  @override
  State<_Bar> createState() => _BarState();
}

class _BarState extends State<_Bar> {
  int _chosen = 0;

  @override
  Widget build(BuildContext context) {
    return Scaffold(
      bottomNavigationBar: NavigationBar(
        selectedIndex: _chosen,
        labelBehavior: widget.labelBehavior,
        onDestinationSelected: (int index) => setState(() => _chosen = index),
        destinations: <Widget>[
          for (int i = 0; i < _labels.length; i++)
            NavigationDestination(
              icon: Icon(_icons[i]),
              label: _labels[i],
              enabled: i != 1 || widget.secondEnabled,
            ),
        ],
      ),
    );
  }
}

final List<Scene> navigationBarScenes = <Scene>[
  Scene(
    id: 'navigation_bar/destinations',
    size: const Size(360, 160),
    alignment: Alignment.bottomCenter,
    states: const <String>[
      'enabled',
      'hovered',
      'focused',
      'pressed-0150',
      'released-0050',
      'released-0120',
      'released-0250',
    ],
    target: _destination(2),
    // The tap competes with the tooltip's long press (framework:
    // widgets/raw_tooltip.dart:632-650, gestures/constants.dart:14)
    pressDelay: kPressTimeout,
    parts: _parts(indicatorStates: _settled),
    builder: (SceneContext context) => _bar(160),
  ),
  Scene(
    id: 'navigation_bar/only_selected',
    size: const Size(360, 80),
    alignment: Alignment.bottomCenter,
    states: const <String>['enabled', 'released-0100', 'released-0250'],
    themes: const <String>['light'],
    target: _destination(2),
    pressDelay: kPressTimeout,
    parts: <Part>[
      Part.surface('container', find.byType(NavigationBar)),
      for (int i = 0; i < _labels.length; i++) ...<Part>[
        Part.surface('destination_$i', _destination(i)),
        Part.icon('icon_$i', find.byIcon(_icons[i])),
        Part.text('label_$i', _label(i)),
      ],
      Part.surface('indicator', _indicator(0)).only(const <String>{'enabled'}),
    ],
    builder: (SceneContext context) => _bar(
      80,
      labelBehavior: NavigationDestinationLabelBehavior.onlyShowSelected,
    ),
  ),
  Scene(
    id: 'navigation_bar/no_labels',
    size: const Size(360, 80),
    alignment: Alignment.bottomCenter,
    themes: const <String>['light'],
    parts: _parts(labels: false),
    builder: (SceneContext context) =>
        _bar(80, labelBehavior: NavigationDestinationLabelBehavior.alwaysHide),
  ),
  Scene(
    id: 'navigation_bar/disabled',
    size: const Size(360, 80),
    alignment: Alignment.bottomCenter,
    parts: _parts(),
    builder: (SceneContext context) => _bar(80, secondEnabled: false),
  ),
  Scene(
    id: 'navigation_bar/inset',
    size: const Size(360, 114),
    alignment: Alignment.bottomCenter,
    themes: const <String>['light'],
    parts: _parts(),
    builder: (SceneContext context) => Builder(
      builder: (BuildContext context) => MediaQuery(
        data: MediaQuery.of(context)
            .copyWith(padding: _insets, viewPadding: _insets),
        child: _bar(114),
      ),
    ),
  ),
];
