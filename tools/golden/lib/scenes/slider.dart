// The slider, 240 wide in the middle of the scene. `tap_target` is the
// Slider's own box, 240 x 48; `track` is the way of the track in it, 192 x 4
// (slider_parts.dart:224-259), which the painter draws without a widget of its
// own. The thumb, the tick marks and the value indicator have no boxes either:
// they are compared by their pixels.
//
// The original's slider is as high as it may be (slider.dart:1729-1731). The
// column sets no limit, so it takes the 48 of its own.
//
// A press goes down in the middle of the box, so the value becomes 0.5. The
// original's slider has no rival for the touch here and takes the value at the
// press: its tap and its drag are a team (slider.dart:1153-1168), one member of
// the gesture arena, which wins at once when it is alone
// (flutter: gestures/arena.dart:254-275). So the scene has no press delay. The
// port waits for 100 ms, as the original does in a list. So only a press that is
// settled in both is compared (`pressed-0250`). There is no `released-` state:
// the pointer is lifted after 200 ms, the very moment at which the port's
// overlay has just grown.
//
// In the states `change-` and `disabling-` the value and the enabled state
// change right after the first frame, as an app would change them.

import 'package:flutter_test/flutter_test.dart';
import 'package:material_ui/material_ui.dart';

import '../scene.dart';

const double _width = 240;

Rect? _track(Rect rect, Element element, RenderBox scene) =>
    Rect.fromCenter(center: rect.center, width: _width - 48, height: 4);

class _ChangingSlider extends StatefulWidget {
  const _ChangingSlider({
    required this.value,
    required this.divisions,
    required this.secondary,
    required this.enabled,
    required this.changes,
    required this.disables,
  });

  final double value;
  final int? divisions;
  final double? secondary;
  final bool enabled;
  final bool changes;
  final bool disables;

  @override
  State<_ChangingSlider> createState() => _ChangingSliderState();
}

class _ChangingSliderState extends State<_ChangingSlider> {
  late double _value = widget.value;
  late bool _enabled = widget.enabled;

  @override
  void initState() {
    super.initState();
    if (widget.changes || widget.disables) {
      WidgetsBinding.instance.addPostFrameCallback((Duration timeStamp) {
        setState(() {
          if (widget.changes) {
            _value = 1;
          }
          if (widget.disables) {
            _enabled = false;
          }
        });
      });
    }
  }

  @override
  Widget build(BuildContext context) => SizedBox(
    width: _width,
    child: Column(
      mainAxisSize: MainAxisSize.min,
      children: <Widget>[
        Slider(
          key: targetKey,
          value: _value,
          divisions: widget.divisions,
          secondaryTrackValue: widget.secondary,
          label: widget.divisions == null ? null : '${(_value * 100).round()}',
          onChanged: _enabled
              ? (double value) => setState(() => _value = value)
              : null,
        ),
      ],
    ),
  );
}

Scene _sliderScene(
  String name,
  double value, {
  int? divisions,
  double? secondary,
  List<String> states = const <String>['enabled', 'disabled'],
  List<String> platforms = const <String>['ios', 'macos'],
}) {
  return Scene(
    id: 'slider/$name',
    size: const Size(280, 120),
    states: states,
    themes: const <String>['light', 'dark'],
    platforms: platforms,
    parts: <Part>[
      Part.surface('track', find.byKey(targetKey), _track),
      Part.tapTarget(),
    ],
    builder: (SceneContext context) => _ChangingSlider(
      value: value,
      divisions: divisions,
      secondary: secondary,
      enabled: !context.disabled,
      changes: context.state.startsWith('change-'),
      disables: context.state.startsWith('disabling-'),
    ),
  );
}

final List<Scene> sliderScenes = <Scene>[
  _sliderScene('start', 0),
  _sliderScene(
    'middle',
    0.4,
    states: const <String>[
      'enabled',
      'disabled',
      'focused',
      'pressed-0250',
      'disabling-0040',
    ],
  ),
  _sliderScene('end', 1),
  _sliderScene('secondary', 0.4, secondary: 0.7),
  _sliderScene(
    'discrete',
    0.4,
    divisions: 10,
    states: const <String>[
      'enabled',
      'disabled',
      'focused',
      'pressed-0250',
      'change-0040',
    ],
  ),
  _sliderScene(
    'hovered',
    0.5,
    states: const <String>['hovered'],
    platforms: const <String>['macos'],
  ),
];
