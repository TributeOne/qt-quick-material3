// NavigationRail at the left of a Scaffold's body, as high as the scene.
// `container` is the rail's box, `destination_<i>` the box of a destination
// (its InkResponse, the tap target), `icon_<i>` the icons, `label_<i>` the
// lines of the labels and `indicator` the Ink of the chosen destination's
// indicator.
//
// `icons` drives its states on the last destination, which is not chosen:
// the ink is in the 56 x 32 of its icon box (lib/src/navigation_rail.dart:
// 1038-1052) and begins with the press, since the rail has no tooltip.
// `released-<ms>` is the time since the tap that chose it: both selections run
// 200 ms (:618), and the indicator that was chosen is drawn for the 100 ms
// of its fade (navigation_bar.dart:887-906). There the indicator is compared
// by its pixels.
//
// `labels` has NavigationRailLabelType.all, `selected_label` .selected, where
// the labels move and fade with the selection (:849-919). `extended` is an
// extended rail and `extending` one whose leading box extends it when it is
// tapped (:807-848). `disabled` has a disabled second destination (:1192),
// `no_indicator` useIndicator false (:319), `slots` leading and trailing with
// the group in the middle, `mirrored` an extended rail from right to left and
// `inset` the insets of a window through the MediaQuery (:583-585).

import 'package:flutter_test/flutter_test.dart';
import 'package:material_ui/material_ui.dart';

import '../scene.dart';

const List<String> _labels = <String>['Songs', 'Search', 'Queue'];
const List<IconData> _icons = <IconData>[
  Icons.library_music,
  Icons.search,
  Icons.queue_music,
];
const EdgeInsets _insets = EdgeInsets.fromLTRB(20, 24, 10, 34);
const Set<String> _settled = <String>{
  'enabled',
  'hovered',
  'focused',
  'pressed-0100',
};
const Key _leading = Key('leading');
const Key _trailing = Key('trailing');

// The InkResponse of a destination (navigation_rail.dart:985-996)
Finder _destination(int i) => find
    .descendant(
      of: find.byType(NavigationRail),
      matching: find.byWidgetPredicate((Widget w) => w is InkResponse),
    )
    .at(i);

// The Ink of a destination's indicator (navigation_bar.dart:899-906)
Finder _indicator(int i) => find
    .descendant(
      of: find.byType(NavigationIndicator).at(i),
      matching: find.byType(Ink),
    )
    .first;

List<Part> _parts({
  bool labels = true,
  bool indicator = true,
  Set<String>? indicatorStates,
}) => <Part>[
  Part.surface('container', find.byType(NavigationRail)),
  for (int i = 0; i < _labels.length; i++) ...<Part>[
    Part.surface('destination_$i', _destination(i)),
    Part.icon('icon_$i', find.byIcon(_icons[i])),
    if (labels) Part.text('label_$i', find.text(_labels[i])),
  ],
  if (indicator && indicatorStates == null)
    Part.surface('indicator', _indicator(0)),
  if (indicatorStates != null)
    Part.surface('indicator', _indicator(0)).only(indicatorStates),
];

/// The rail with its own selectedIndex, which a tap changes.
class _Rail extends StatefulWidget {
  const _Rail({
    this.labelType,
    this.extended = false,
    this.extendsOnTap = false,
    this.secondEnabled = true,
    this.useIndicator,
    this.slots = false,
    this.elevation,
  });

  final NavigationRailLabelType? labelType;
  final bool extended;

  /// Whether a tap on the leading box extends the rail.
  final bool extendsOnTap;
  final bool secondEnabled;
  final bool? useIndicator;
  final bool slots;
  final double? elevation;

  @override
  State<_Rail> createState() => _RailState();
}

class _RailState extends State<_Rail> {
  int _chosen = 0;
  late bool _extended = widget.extended;

  Widget _box(Key key, double width, double height) => GestureDetector(
    onTap: () => setState(() => _extended = true),
    child: ColoredBox(
      key: key,
      color: Theme.of(context).colorScheme.tertiaryContainer,
      child: SizedBox(width: width, height: height),
    ),
  );

  @override
  Widget build(BuildContext context) {
    return Scaffold(
      body: Row(
        children: <Widget>[
          NavigationRail(
            selectedIndex: _chosen,
            labelType: widget.labelType,
            extended: _extended,
            useIndicator: widget.useIndicator,
            elevation: widget.elevation,
            groupAlignment: widget.slots ? 0 : null,
            trailingAtBottom: widget.slots,
            leading: widget.slots || widget.extendsOnTap
                ? _box(_leading, 56, 40)
                : null,
            trailing: widget.slots ? _box(_trailing, 40, 24) : null,
            onDestinationSelected: (int index) =>
                setState(() => _chosen = index),
            destinations: <NavigationRailDestination>[
              for (int i = 0; i < _labels.length; i++)
                NavigationRailDestination(
                  icon: Icon(_icons[i]),
                  label: Text(_labels[i]),
                  disabled: i == 1 && !widget.secondEnabled,
                ),
            ],
          ),
        ],
      ),
    );
  }
}

final List<Scene> navigationRailScenes = <Scene>[
  Scene(
    id: 'navigation_rail/icons',
    size: const Size(120, 160),
    states: const <String>[
      'enabled',
      'hovered',
      'focused',
      'pressed-0100',
      'released-0020',
      'released-0060',
      'released-0120',
    ],
    target: _destination(2),
    parts: _parts(labels: false, indicatorStates: _settled),
    builder: (SceneContext context) =>
        const SizedBox(width: 120, height: 160, child: _Rail()),
  ),
  Scene(
    id: 'navigation_rail/labels',
    size: const Size(120, 220),
    states: const <String>['enabled', 'pressed-0100'],
    target: _destination(2),
    parts: _parts(),
    builder: (SceneContext context) => const SizedBox(
      width: 120,
      height: 220,
      child: _Rail(labelType: NavigationRailLabelType.all),
    ),
  ),
  Scene(
    id: 'navigation_rail/selected_label',
    size: const Size(120, 180),
    states: const <String>['enabled', 'released-0050', 'released-0120'],
    themes: const <String>['light'],
    target: _destination(2),
    parts: _parts(indicatorStates: const <String>{'enabled'}),
    builder: (SceneContext context) => const SizedBox(
      width: 120,
      height: 180,
      child: _Rail(labelType: NavigationRailLabelType.selected),
    ),
  ),
  Scene(
    id: 'navigation_rail/extended',
    size: const Size(280, 160),
    states: const <String>['enabled', 'hovered', 'pressed-0100'],
    target: _destination(2),
    parts: _parts(),
    builder: (SceneContext context) =>
        const SizedBox(width: 280, height: 160, child: _Rail(extended: true)),
  ),
  Scene(
    id: 'navigation_rail/extending',
    size: const Size(280, 200),
    states: const <String>['released-0050', 'released-0100', 'released-0150'],
    themes: const <String>['light'],
    target: find.byKey(_leading),
    parts: <Part>[..._parts(), Part.surface('leading', find.byKey(_leading))],
    builder: (SceneContext context) => const SizedBox(
      width: 280,
      height: 200,
      child: _Rail(extendsOnTap: true),
    ),
  ),
  Scene(
    id: 'navigation_rail/disabled',
    size: const Size(120, 220),
    parts: _parts(),
    builder: (SceneContext context) => const SizedBox(
      width: 120,
      height: 220,
      child: _Rail(
        labelType: NavigationRailLabelType.all,
        secondEnabled: false,
      ),
    ),
  ),
  Scene(
    id: 'navigation_rail/no_indicator',
    size: const Size(120, 200),
    states: const <String>['enabled', 'pressed-0100'],
    themes: const <String>['light'],
    target: _destination(2),
    parts: _parts(indicator: false),
    builder: (SceneContext context) => const SizedBox(
      width: 120,
      height: 200,
      child: _Rail(labelType: NavigationRailLabelType.all, useIndicator: false),
    ),
  ),
  Scene(
    id: 'navigation_rail/slots',
    size: const Size(120, 320),
    parts: <Part>[
      ..._parts(labels: false),
      Part.surface('leading', find.byKey(_leading)),
      Part.surface('trailing', find.byKey(_trailing)),
    ],
    builder: (SceneContext context) => const SizedBox(
      width: 120,
      height: 320,
      child: _Rail(slots: true, elevation: 3),
    ),
  ),
  Scene(
    id: 'navigation_rail/mirrored',
    size: const Size(280, 160),
    states: const <String>['enabled', 'pressed-0100'],
    themes: const <String>['light'],
    target: _destination(2),
    parts: _parts(),
    builder: (SceneContext context) => const Directionality(
      textDirection: TextDirection.rtl,
      child: SizedBox(width: 280, height: 160, child: _Rail(extended: true)),
    ),
  ),
  Scene(
    id: 'navigation_rail/inset',
    size: const Size(140, 220),
    themes: const <String>['light'],
    parts: _parts(labels: false),
    builder: (SceneContext context) => Builder(
      builder: (BuildContext context) => MediaQuery(
        data: MediaQuery.of(context)
            .copyWith(padding: _insets, viewPadding: _insets),
        child: const SizedBox(width: 140, height: 220, child: _Rail()),
      ),
    ),
  ),
];
