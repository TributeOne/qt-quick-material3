// TabBar over the whole scene. `container` is the bar's box, `tab_<i>` the
// InkWell of a tab, `label_<i>` the line of its text, `icon_<i>` its icon and
// `indicator` the line below the chosen tab.
//
// The indicator has no box of its own: _IndicatorPainter paints it into the
// bar's box (lib/src/tabs.dart:650-678). Its place at rest is computed here as
// the painter computes it (tabs.dart:609-648): below the label, at least 24
// wide and 3 high, or below the whole tab and 2 high. In the states
// `released-` it is on its way, so there it is compared by its pixels.
//
// `primary` and `secondary` drive their states on the last tab, which is not
// chosen, `primary_chosen` on the first one, which is. `released-<ms>` is the
// time since the tap that chose the last tab: the indicator and the colors
// begin their 300 ms with it.

import 'dart:math' as math;

import 'package:flutter_test/flutter_test.dart';
import 'package:material_ui/material_ui.dart';

import '../scene.dart';

const List<String> _labels = <String>['Artists', 'Albums', 'Tracks'];
const List<String> _states = <String>[
  'enabled',
  'hovered',
  'focused',
  'pressed-0150',
  'released-0050',
  'released-0120',
  'released-0220',
];

Finder _tab(String label) =>
    find.ancestor(of: find.text(label), matching: find.byType(InkWell)).first;

Rect? _belowLabel(Rect rect, Element element, RenderBox scene) {
  final double width = math.max(24, rect.width);
  return Rect.fromLTWH(rect.center.dx - width / 2, 45, width, 3);
}

Rect? _belowTab(Rect rect, Element element, RenderBox scene) =>
    Rect.fromLTWH(rect.left, rect.bottom - 2, rect.width, 2);

List<Part> _parts(
  List<String> labels, {
  required int chosen,
  required bool secondary,
}) => <Part>[
  Part.surface('container', find.byType(TabBar)),
  for (int i = 0; i < labels.length; i++) ...<Part>[
    Part.surface('tab_$i', _tab(labels[i])),
    Part.text('label_$i', find.text(labels[i])),
  ],
  Part.surface(
    'indicator',
    secondary ? _tab(labels[chosen]) : find.text(labels[chosen]),
    secondary ? _belowTab : _belowLabel,
  ).only(const <String>{'enabled', 'hovered', 'focused', 'pressed-0150'}),
];

Widget _bar(
  List<Widget> tabs, {
  int chosen = 0,
  bool secondary = false,
  bool scrollable = false,
}) => DefaultTabController(
  length: tabs.length,
  initialIndex: chosen,
  child: secondary
      ? TabBar.secondary(tabs: tabs, isScrollable: scrollable)
      : TabBar(tabs: tabs, isScrollable: scrollable),
);

List<Widget> _texts(List<String> labels) => <Widget>[
  for (final String label in labels) Tab(text: label),
];

const List<String> _genres = <String>[
  'Jazz',
  'Ambient',
  'Folk',
  'Electronic',
  'Pop',
  'Classical',
  'Film music',
  'Soul',
];

final List<Scene> tabsScenes = <Scene>[
  Scene(
    id: 'tabs/primary',
    size: const Size(360, 48),
    alignment: Alignment.topCenter,
    states: _states,
    target: _tab('Tracks'),
    parts: _parts(_labels, chosen: 0, secondary: false),
    builder: (SceneContext context) => _bar(_texts(_labels)),
  ),
  Scene(
    id: 'tabs/primary_chosen',
    size: const Size(360, 48),
    alignment: Alignment.topCenter,
    states: const <String>['hovered', 'focused', 'pressed-0150'],
    themes: const <String>['light'],
    target: _tab('Artists'),
    parts: _parts(_labels, chosen: 0, secondary: false),
    builder: (SceneContext context) => _bar(_texts(_labels)),
  ),
  Scene(
    id: 'tabs/secondary',
    size: const Size(360, 48),
    alignment: Alignment.topCenter,
    states: _states,
    target: _tab('Tracks'),
    parts: _parts(_labels, chosen: 0, secondary: true),
    builder: (SceneContext context) => _bar(_texts(_labels), secondary: true),
  ),
  Scene(
    id: 'tabs/icons',
    size: const Size(360, 74),
    alignment: Alignment.topCenter,
    themes: const <String>['light'],
    parts: <Part>[
      Part.surface('container', find.byType(TabBar)),
      Part.icon('icon_0', find.byIcon(Icons.album)),
      Part.text('label_0', find.text('Albums')),
      Part.icon('icon_1', find.byIcon(Icons.person)),
      Part.text('label_2', find.text('Tracks')),
    ],
    builder: (SceneContext context) => _bar(const <Widget>[
      Tab(text: 'Albums', icon: Icon(Icons.album)),
      Tab(icon: Icon(Icons.person)),
      Tab(text: 'Tracks'),
    ]),
  ),
  // The chosen tab lies between the ends, 52 beyond the middle of the bar
  // (tabs.dart:1892-1908, 2235-2237)
  Scene(
    id: 'tabs/scrollable',
    size: const Size(360, 48),
    alignment: Alignment.topCenter,
    themes: const <String>['light'],
    tolerance: const <String, Object>{
      'max_ratio': 0.01,
      'reason':
          'the first and the last label are cut off by the edge, so they are no '
          'parts, and their letters are compared by pixels, which the two '
          'renderers smooth differently; measured 0.0065',
    },
    parts: <Part>[
      Part.surface('container', find.byType(TabBar)),
      Part.surface('tab_3', _tab('Electronic')),
      // those that are wholly seen
      for (int i = 1; i < 5; i++) Part.text('label_$i', find.text(_genres[i])),
      Part.surface('indicator', find.text('Electronic'), _belowLabel),
    ],
    builder: (SceneContext context) =>
        _bar(_texts(_genres), chosen: 3, scrollable: true),
  ),
];
