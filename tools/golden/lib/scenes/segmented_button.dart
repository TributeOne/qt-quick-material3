// SegmentedButton with three segments. `container` is the stadium of the
// outline, `segment_<i>` the Material of the TextButton of segment i (as high
// as the whole button: the render object gives every segment tight
// constraints, lib/src/segmented_button.dart:1059-1068), `label_<i>` its
// label, `check` (or `icon_<i>`) the icon before it and `tap_target` the
// outer box of the button.
//
// The outline has no box of its own: the render object paints it into the
// button's box less the padding of the tap target, half above and half below
// (segmented_button.dart:1082-1084). That padding is computed here as the
// button computes it (segmented_button.dart:673-703): the theme's density, the
// font size of labelLarge, no padding of the style and TextButton's minimum
// height of 40.
//
// `label` drives its interactive states on the first segment, which is not
// selected; `selected` drives them on the second one, which is.

import 'dart:math' as math;

import 'package:flutter_test/flutter_test.dart';
import 'package:material_ui/material_ui.dart';

import '../scene.dart';

const List<String> _day = <String>['Day', 'Week', 'Month'];
const List<String> _filter = <String>['All', 'Bookmarked', 'On this device'];

Finder _segment(String label) => find.widgetWithText(TextButton, label);

Rect? _outline(Rect rect, Element element, RenderBox scene) {
  final ThemeData theme = Theme.of(element);
  final double dy = theme.visualDensity.baseSizeAdjustment.dy;
  final double fontSize = theme.textTheme.labelLarge!.fontSize!;
  final double height = math.max(fontSize + 2 * dy, 40 + dy);
  final double padding =
      theme.materialTapTargetSize == MaterialTapTargetSize.padded
      ? math.max(0, kMinInteractiveDimension + dy - height)
      : 0;
  return Rect.fromLTRB(
    rect.left,
    rect.top + padding / 2,
    rect.right,
    rect.bottom - padding / 2,
  );
}

List<Part> _parts(List<String> labels, {required List<Part> icons}) => <Part>[
  Part.surface('container', find.byKey(targetKey), _outline),
  for (int i = 0; i < labels.length; i++) ...<Part>[
    Part.surface('segment_$i', materialOf(_segment(labels[i]))),
    Part.text('label_$i', inside(_segment(labels[i]), find.text(labels[i]))),
  ],
  ...icons,
  Part.tapTarget(),
];

Widget _button(
  SceneContext context,
  List<String> labels, {
  required int selected,
  List<IconData>? icons,
}) {
  return SegmentedButton<int>(
    key: targetKey,
    segments: <ButtonSegment<int>>[
      for (int i = 0; i < labels.length; i++)
        ButtonSegment<int>(
          value: i,
          label: Text(labels[i]),
          icon: icons == null ? null : Icon(icons[i]),
        ),
    ],
    selected: <int>{selected},
    onSelectionChanged: context.disabled ? null : (Set<int> selection) {},
  );
}

final Part _check = Part.icon(
  'check',
  inside(find.byKey(targetKey), find.byIcon(Icons.check)),
);

final List<Scene> segmentedButtonScenes = <Scene>[
  Scene(
    id: 'segmented_button/label',
    size: const Size(320, 80),
    states: const <String>[
      'enabled',
      'hovered',
      'focused',
      'pressed-0150',
      'disabled',
    ],
    target: _segment('Day'),
    parts: _parts(_day, icons: <Part>[_check]),
    builder: (SceneContext context) => _button(context, _day, selected: 1),
  ),
  Scene(
    id: 'segmented_button/selected',
    size: const Size(320, 80),
    states: const <String>['hovered', 'focused', 'pressed-0150'],
    themes: const <String>['light'],
    target: _segment('Week'),
    parts: _parts(_day, icons: <Part>[_check]),
    builder: (SceneContext context) => _button(context, _day, selected: 1),
  ),
  Scene(
    id: 'segmented_button/icon',
    size: const Size(360, 80),
    states: const <String>['enabled', 'disabled'],
    themes: const <String>['light'],
    parts: _parts(
      _day,
      icons: <Part>[
        Part.icon(
          'icon_0',
          inside(_segment('Day'), find.byIcon(Icons.calendar_view_day)),
        ),
        Part.icon('icon_1', inside(_segment('Week'), find.byIcon(Icons.check))),
        Part.icon(
          'icon_2',
          inside(_segment('Month'), find.byIcon(Icons.calendar_view_month)),
        ),
      ],
    ),
    builder: (SceneContext context) => _button(
      context,
      _day,
      selected: 1,
      icons: const <IconData>[
        Icons.calendar_view_day,
        Icons.calendar_view_week,
        Icons.calendar_view_month,
      ],
    ),
  ),
  Scene(
    id: 'segmented_button/stretched',
    size: const Size(360, 80),
    themes: const <String>['light'],
    parts: _parts(
      _filter,
      icons: <Part>[
        Part.icon('check', inside(_segment('All'), find.byIcon(Icons.check))),
      ],
    ),
    // A width given to the button: tight constraints, split into three
    // equal segments (segmented_button.dart:975-982)
    builder: (SceneContext context) =>
        SizedBox(width: 320, child: _button(context, _filter, selected: 0)),
  ),
];
