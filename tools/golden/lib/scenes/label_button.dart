// What the four buttons with a label have in common: a scene with the label
// alone in the interactive states, one with a leading icon and one with the
// icon at the end, and the scenes of their Material 3 Expressive form
// (`expressive_...`), which a component theme of the variant
// material3Expressive around the button switches on.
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

/// Builds one button below its component theme of the variant
/// material3Expressive; [icon] is null for the plain constructor and set for
/// the `.icon` one. [isSelected] is null for a plain button; a TextButton has
/// none.
typedef ExpressiveLabelButtonBuilder = Widget Function({
  required Key key,
  required VoidCallback? onPressed,
  Widget? icon,
  ButtonSizeVariant? size,
  ButtonShapeVariant? shape,
  bool? isSelected,
});

/// The names of the size variants in part names, in the order of
/// ButtonSizeVariant.
const List<(String, ButtonSizeVariant)> buttonSizes =
    <(String, ButtonSizeVariant)>[
      ('xsmall', ButtonSizeVariant.xSmall),
      ('small', ButtonSizeVariant.small),
      ('medium', ButtonSizeVariant.medium),
      ('large', ButtonSizeVariant.large),
      ('xlarge', ButtonSizeVariant.xLarge),
    ];

Key _sizeKey(String size) => ValueKey<String>('button:$size');

/// The Material 3 Expressive form of a label button. [toggle] is false for
/// the TextButton, which has no isSelected.
List<Scene> expressiveLabelButtonScenes(
  String component,
  ExpressiveLabelButtonBuilder build, {
  bool toggle = true,
}) {
  // The five sizes below each other, each with its parts.
  Scene sizes(String id, List<String> platforms, {required bool icon}) => Scene(
    id: '$component/$id',
    size: const Size(320, 448),
    platforms: platforms,
    themes: const <String>['light'],
    parts: <Part>[
      for (final (String size, _) in buttonSizes) ...<Part>[
        Part.surface('container_$size', materialOf(find.byKey(_sizeKey(size)))),
        Part.text(
          'label_$size',
          inside(find.byKey(_sizeKey(size)), find.text('Label')),
        ),
        if (icon)
          Part.icon(
            'icon_$size',
            inside(find.byKey(_sizeKey(size)), find.byType(Icon)),
          ),
        Part('tap_target_$size', PartKind.surface, find.byKey(_sizeKey(size))),
      ],
    ],
    builder: (SceneContext context) => Column(
      mainAxisSize: MainAxisSize.min,
      spacing: 8,
      children: <Widget>[
        for (final (String name, ButtonSizeVariant size) in buttonSizes)
          build(
            key: _sizeKey(name),
            onPressed: () {},
            size: size,
            icon: icon ? const Icon(Icons.add) : null,
          ),
      ],
    ),
  );

  return <Scene>[
    Scene(
      id: '$component/expressive_label',
      size: const Size(160, 80),
      states: const <String>[
        'enabled',
        'hovered',
        'focused',
        'pressed-0150',
        'disabled',
      ],
      platforms: const <String>['ios'],
      parts: <Part>[
        Part.surface('container', materialOf(_button)),
        Part.text('label', inside(_button, find.text('Label'))),
        Part.tapTarget(),
      ],
      builder: (SceneContext context) =>
          build(key: targetKey, onPressed: context.disabled ? null : () {}),
    ),
    // Both platforms: the theme's density and tap target size do not reach
    // the Expressive form.
    sizes('expressive_sizes', const <String>['ios', 'macos'], icon: false),
    sizes('expressive_icon', const <String>['ios'], icon: true),
    Scene(
      id: '$component/expressive_square',
      size: const Size(160, 80),
      states: const <String>['enabled', 'pressed-0150'],
      platforms: const <String>['ios'],
      themes: const <String>['light'],
      parts: <Part>[
        Part.surface('container', materialOf(_button)),
        Part.text('label', inside(_button, find.text('Label'))),
        Part.tapTarget(),
      ],
      builder: (SceneContext context) => build(
        key: targetKey,
        onPressed: () {},
        shape: ButtonShapeVariant.square,
      ),
    ),
    if (toggle)
      Scene(
        id: '$component/expressive_selected',
        size: const Size(160, 80),
        // `enabled` is the toggle button that is not selected.
        states: const <String>['enabled', 'selected'],
        platforms: const <String>['ios'],
        parts: <Part>[
          Part.surface('container', materialOf(_button)),
          Part.text('label', inside(_button, find.text('Label'))),
          Part.tapTarget(),
        ],
        builder: (SceneContext context) => build(
          key: targetKey,
          onPressed: () {},
          isSelected: context.selected,
        ),
      ),
  ];
}
