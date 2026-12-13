// The radio button, centered, and list tiles with one. `tap_target` is the
// Radio's own box: 48 x 48 with the padded tap target size on ios, 40 x 40
// shrink-wrapped and 8 less for the density on macos (radio.dart:713-723,
// generated/radio_defaults_m3.g.dart:83; a Checkbox has the standard density).
// `ring` is the painted circle: the radius 8 and half the stroke of 2
// (radio.dart:33, 725-741), which the painter draws without a widget.
//
// `released` is a tap on a button that is not chosen: the pointer is lifted
// after 200 ms and the value changes, so the dot grows while the reaction
// shrinks.
//
// `hovered` is captured on macos only, for the reason given in checkbox.dart.

import 'package:flutter_test/flutter_test.dart';
import 'package:material_ui/material_ui.dart';

import '../scene.dart';

const List<String> _states = <String>[
  'enabled',
  'focused',
  'pressed-0150',
  'disabled',
];

final Finder _target = find.byKey(targetKey);

Rect? _ring(Rect rect, Element element, RenderBox scene) =>
    Rect.fromCenter(center: rect.center, width: 18, height: 18);

Scene _radioScene(
  String name, {
  required bool on,
  List<String> states = _states,
  List<String> platforms = const <String>['ios', 'macos'],
}) {
  return Scene(
    id: 'radio/$name',
    size: const Size(96, 80),
    states: states,
    themes: const <String>['light', 'dark'],
    platforms: platforms,
    tolerance: const <String, Object>{
      'max_ratio': 0.007,
      'reason':
          'a small picture with three round edges one in the other, which the '
          'two renderers smooth differently; measured up to 0.0055, with every '
          'different pixel at an edge',
    },
    parts: <Part>[Part.surface('ring', _target, _ring), Part.tapTarget()],
    builder: (SceneContext context) =>
        _Chooser(on: on, enabled: !context.disabled),
  );
}

Scene _tileScene(String name, String side, ListTileControlAffinity? affinity) {
  return Scene(
    id: 'radio/$name',
    size: const Size(360, 88),
    states: const <String>['enabled', 'selected', 'pressed-0150'],
    themes: const <String>['light'],
    parts: <Part>[
      Part.surface('container', _target),
      Part.text('title', inside(_target, find.text('Title'))),
      Part.surface(side, inside(_target, find.byType(Radio<bool>))),
    ],
    builder: (SceneContext context) => RadioGroup<bool>(
      groupValue: context.selected ? true : null,
      onChanged: (bool? value) {},
      child: RadioListTile<bool>(
        key: targetKey,
        value: true,
        title: const Text('Title'),
        controlAffinity: affinity,
      ),
    ),
  );
}

/// A radio button that takes the choice.
class _Chooser extends StatefulWidget {
  const _Chooser({required this.on, required this.enabled});

  final bool on;
  final bool enabled;

  @override
  State<_Chooser> createState() => _ChooserState();
}

class _ChooserState extends State<_Chooser> {
  late bool? _chosen = widget.on ? true : null;

  @override
  Widget build(BuildContext context) {
    return RadioGroup<bool>(
      groupValue: _chosen,
      onChanged: (bool? value) => setState(() => _chosen = value),
      child: Radio<bool>(key: targetKey, value: true, enabled: widget.enabled),
    );
  }
}

final List<Scene> radioScenes = <Scene>[
  _radioScene(
    'off',
    on: false,
    states: const <String>[..._states, 'released-0050', 'released-0150'],
  ),
  _radioScene('on', on: true),
  _radioScene(
    'off_hovered',
    on: false,
    states: const <String>['hovered'],
    platforms: const <String>['macos'],
  ),
  _radioScene(
    'on_hovered',
    on: true,
    states: const <String>['hovered'],
    platforms: const <String>['macos'],
  ),
  _tileScene('tile', 'leading', null),
  _tileScene('tile_trailing', 'trailing', ListTileControlAffinity.trailing),
];
