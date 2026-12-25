// What the four buttons with a label have in common: a scene with the label
// alone in the interactive states, one with a leading icon and one with the
// icon at the end.
//
// `container` is the Material the button paints (for text and outlined
// buttons a transparent one), `tap_target` the outer box of the button, which
// is larger where the theme pads buttons to the minimum interactive size.

import 'package:flutter_test/flutter_test.dart';
import 'package:material_ui/material_ui.dart';

import '../scene.dart';

/// Builds one button; [icon] is null for the plain constructor and set for
/// the `.icon` one, which takes [iconAlignment].
typedef LabelButtonBuilder = Widget Function({
  required Key key,
  required VoidCallback? onPressed,
  Widget? icon,
  IconAlignment? iconAlignment,
});

/// The label every button scene shows.
const Widget buttonLabel = Text('Label');

final Finder _button = find.byKey(targetKey);

List<Scene> labelButtonScenes(String component, LabelButtonBuilder build) {
  return <Scene>[
    Scene(
      id: '$component/label',
      size: const Size(160, 80),
      states: const <String>[
        'enabled',
        'hovered',
        'focused',
        'pressed-0150',
        'disabled',
      ],
      parts: <Part>[
        Part.surface('container', materialOf(_button)),
        Part.text('label', inside(_button, find.text('Label'))),
        Part.tapTarget(),
      ],
      builder: (SceneContext context) =>
          build(key: targetKey, onPressed: context.disabled ? null : () {}),
    ),
    Scene(
      id: '$component/icon',
      size: const Size(160, 80),
      states: const <String>['enabled', 'disabled'],
      themes: const <String>['light'],
      parts: <Part>[
        Part.surface('container', materialOf(_button)),
        Part.text('label', inside(_button, find.text('Label'))),
        Part.icon('icon', inside(_button, find.byType(Icon))),
        Part.tapTarget(),
      ],
      builder: (SceneContext context) => build(
        key: targetKey,
        onPressed: context.disabled ? null : () {},
        icon: const Icon(Icons.add),
      ),
    ),
    Scene(
      id: '$component/icon_end',
      size: const Size(160, 80),
      states: const <String>['enabled', 'disabled'],
      themes: const <String>['light'],
      parts: <Part>[
        Part.surface('container', materialOf(_button)),
        Part.text('label', inside(_button, find.text('Label'))),
        Part.icon('icon', inside(_button, find.byType(Icon))),
        Part.tapTarget(),
      ],
      builder: (SceneContext context) => build(
        key: targetKey,
        onPressed: context.disabled ? null : () {},
        icon: const Icon(Icons.add),
        iconAlignment: IconAlignment.end,
      ),
    ),
  ];
}
