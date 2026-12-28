// The range slider, 240 wide in the middle of the scene. `tap_target` is the
// RangeSlider's own box, 240 x 48; `track` is the way of the track in it,
// 192 x 4 (range_slider_parts.dart:415-458). Everything is drawn by one
// painter, as in the scenes of the slider: the thumbs, the tick marks and the
// boxes of the value indicators are compared by their pixels. `label_start` and
// `label_end` are the lines in those boxes, computed as the painter places them.
//
// What scenes/slider.dart says of its press applies here too. The press is in
// the middle of the box, where the end thumb is the nearer one
// (range_slider.dart:717-754), so the end value becomes 0.5. A touch asks for
// the focus, but shows none.
//
// `focused` is the start thumb, the first one the tab key reaches.
//
// In the states `change-` and `disabling-` the values and the enabled state
// change right after the first frame, as an app would change them.

import 'package:flutter_test/flutter_test.dart';
import 'package:material_ui/material_ui.dart';

import '../scene.dart';

const double _width = 240;

Rect? _track(Rect rect, Element element, RenderBox scene) =>
    Rect.fromCenter(center: rect.center, width: _width - 48, height: 4);

/// A label in the middle of its value indicator
/// (slider_value_indicator_shape.dart:445-495), above the thumb of a slider with
/// divisions (range_slider.dart:1730-1754).
Part _label(String name, bool start) => Part.computed(
  name,
  PartKind.text,
  find.byKey(targetKey),
  (Element element, RenderBox scene) {
    final RangeSlider slider = element.widget as RangeSlider;
    final RenderBox box = element.renderObject! as RenderBox;
    final TextPainter painter = TextPainter(
      text: TextSpan(
        text: start ? slider.labels!.start : slider.labels!.end,
        style: Theme.of(element).textTheme.bodyLarge,
      ),
      textDirection: TextDirection.ltr,
    )..layout();
    final Offset thumb = box.localToGlobal(
      Offset(
        24 +
            2 +
            (start ? slider.values.start : slider.values.end) *
                (_width - 48 - 4),
        box.size.height / 2,
      ),
      ancestor: scene,
    );
    // the tip is 14 above the thumb, the box 8 above the tip, its padding 8
    final Rect line = Rect.fromLTWH(
      thumb.dx - painter.width / 2,
      thumb.dy - 14 - 8 - 8 - painter.height,
      painter.width,
      painter.height,
    );
    final double baseline =
        line.top +
        painter.computeDistanceToActualBaseline(TextBaseline.alphabetic);
    painter.dispose();
    return (line, baseline);
  },
).only(const <String>{'pressed-0250'});

class _ChangingRangeSlider extends StatefulWidget {
  const _ChangingRangeSlider({
    required this.values,
    required this.divisions,
    required this.enabled,
    required this.changes,
    required this.disables,
  });

  final RangeValues values;
  final int? divisions;
  final bool enabled;
  final bool changes;
  final bool disables;

  @override
  State<_ChangingRangeSlider> createState() => _ChangingRangeSliderState();
}

class _ChangingRangeSliderState extends State<_ChangingRangeSlider> {
  late RangeValues _values = widget.values;
  late bool _enabled = widget.enabled;

  @override
  void initState() {
    super.initState();
    if (widget.changes || widget.disables) {
      WidgetsBinding.instance.addPostFrameCallback((Duration timeStamp) {
        setState(() {
          if (widget.changes) {
            _values = const RangeValues(0.4, 1);
          }
          if (widget.disables) {
            _enabled = false;
          }
        });
      });
    }
  }

  static String _percent(double value) => '${(value * 100).round()}';

  @override
  Widget build(BuildContext context) => SizedBox(
    width: _width,
    child: Column(
      mainAxisSize: MainAxisSize.min,
      children: <Widget>[
        RangeSlider(
          key: targetKey,
          values: _values,
          divisions: widget.divisions,
          labels: widget.divisions == null
              ? null
              : RangeLabels(_percent(_values.start), _percent(_values.end)),
          onChanged: _enabled
              ? (RangeValues values) => setState(() => _values = values)
              : null,
        ),
      ],
    ),
  );
}

Scene _rangeSliderScene(
  String name,
  RangeValues values, {
  int? divisions,
  double height = 120,
  List<String> states = const <String>['enabled', 'disabled'],
  List<String> platforms = const <String>['ios', 'macos'],
}) {
  return Scene(
    id: 'range_slider/$name',
    size: Size(280, height),
    states: states,
    themes: const <String>['light', 'dark'],
    platforms: platforms,
    parts: <Part>[
      Part.surface('track', find.byKey(targetKey), _track),
      Part.tapTarget(),
      if (divisions != null) ...<Part>[
        _label('label_start', true),
        _label('label_end', false),
      ],
    ],
    builder: (SceneContext context) => _ChangingRangeSlider(
      values: values,
      divisions: divisions,
      enabled: !context.disabled,
      changes: context.state.startsWith('change-'),
      disables: context.state.startsWith('disabling-'),
    ),
  );
}

final List<Scene> rangeSliderScenes = <Scene>[
  _rangeSliderScene(
    'range',
    const RangeValues(0.2, 0.7),
    states: const <String>[
      'enabled',
      'disabled',
      'focused',
      'pressed-0250',
      'disabling-0040',
    ],
  ),
  _rangeSliderScene('overlap', const RangeValues(0.4, 0.45)),
  _rangeSliderScene(
    'discrete',
    const RangeValues(0.2, 0.7),
    divisions: 10,
    height: 140,
    states: const <String>[
      'enabled',
      'disabled',
      'focused',
      'pressed-0250',
      'change-0040',
    ],
  ),
  _rangeSliderScene(
    'labels_overlap',
    const RangeValues(0.3, 0.6),
    divisions: 10,
    height: 140,
    states: const <String>['pressed-0250'],
  ),
  _rangeSliderScene(
    'hovered',
    const RangeValues(0.5, 0.9),
    states: const <String>['hovered'],
    platforms: const <String>['macos'],
  ),
];
