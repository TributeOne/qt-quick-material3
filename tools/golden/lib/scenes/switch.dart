// The switch, centered. `tap_target` is the Switch's own box (60 x 48 with the
// padded tap target size on ios, 60 x 40 shrink-wrapped on macos,
// switch.dart:582-591); `track` is the painted track of 52 x 32 in its middle
// (switch.dart:1687-1692), which the painter draws without a widget of its
// own. The thumb has no box either: it is compared by its pixels.
//
// `off` and `on` begin with the value false and true. The value changes when
// the switch is tapped (`released-`) and, in the states `toggle-`, right after
// the first frame, as an app that sets it would change it.
//
// `hovered` is captured on macos only, in `off_hovered` and `on_hovered`, for
// the reason given in checkbox.dart.

import 'package:flutter/gestures.dart';
import 'package:flutter/rendering.dart';
import 'package:flutter_test/flutter_test.dart';
import 'package:material_ui/material_ui.dart';

import '../scene.dart';

const List<String> _states = <String>[
  'enabled',
  'focused',
  'disabled',
  'pressed-0050',
  'pressed-0150',
  'pressed-0250',
  'released-0030',
  'released-0080',
  'released-0150',
  'toggle-0020',
  'toggle-0060',
  'toggle-0190',
];

Rect? _middleTrack(Rect rect, Element element, RenderBox scene) =>
    Rect.fromCenter(center: rect.center, width: 52, height: 32);

class _ChangingSwitch extends StatefulWidget {
  const _ChangingSwitch({
    required this.initialValue,
    required this.enabled,
    required this.toggles,
  });

  final bool initialValue;
  final bool enabled;
  final bool toggles;

  @override
  State<_ChangingSwitch> createState() => _ChangingSwitchState();
}

class _ChangingSwitchState extends State<_ChangingSwitch> {
  late bool _value = widget.initialValue;

  @override
  void initState() {
    super.initState();
    if (widget.toggles) {
      WidgetsBinding.instance.addPostFrameCallback((Duration timeStamp) {
        setState(() => _value = !_value);
      });
    }
  }

  @override
  Widget build(BuildContext context) => Switch(
    key: targetKey,
    value: _value,
    onChanged: widget.enabled
        ? (bool value) => setState(() => _value = value)
        : null,
  );
}

Scene _switchScene(
  String name,
  bool value, {
  List<String> states = _states,
  List<String> platforms = const <String>['ios', 'macos'],
}) {
  return Scene(
    id: 'switch/$name',
    size: const Size(96, 80),
    states: states,
    themes: const <String>['light', 'dark'],
    platforms: platforms,
    // The tap competes with the drag of the thumb (gestures/constants.dart:14)
    pressDelay: kPressTimeout,
    tolerance: const <String, Object>{
      'max_ratio': 0.01,
      'reason':
          'a small picture with three round edges one in the other, which the '
          'two renderers smooth differently; measured up to 0.0091, with every '
          'different pixel at an edge',
    },
    parts: <Part>[
      Part.surface('track', find.byKey(targetKey), _middleTrack),
      Part.tapTarget(),
    ],
    builder: (SceneContext context) => _ChangingSwitch(
      initialValue: value,
      enabled: !context.disabled,
      toggles: context.state.startsWith('toggle-'),
    ),
  );
}

final List<Scene> switchScenes = <Scene>[
  _switchScene('off', false),
  _switchScene('on', true),
  _switchScene(
    'off_hovered',
    false,
    states: const <String>['hovered'],
    platforms: const <String>['macos'],
  ),
  _switchScene(
    'on_hovered',
    true,
    states: const <String>['hovered'],
    platforms: const <String>['macos'],
  ),
];
