import 'package:material_ui/material_ui.dart';

import '../scene.dart';
import 'label_button.dart';

ButtonStyle? _variants(ButtonSizeVariant? size, ButtonShapeVariant? shape) =>
    size == null && shape == null
    ? null
    : ButtonStyle(sizeVariant: size, shapeVariant: shape);

final List<Scene> elevatedButtonScenes = <Scene>[
  ..._elevatedButtonScenes,
  ...expressiveLabelButtonScenes(
    'elevated_button',
    ({
      required Key key,
      required VoidCallback? onPressed,
      Widget? icon,
      ButtonSizeVariant? size,
      ButtonShapeVariant? shape,
      bool? isSelected,
    }) => ElevatedButtonTheme(
      data: const ElevatedButtonThemeData(
        variant: StyleVariant.material3Expressive,
      ),
      child: icon == null
          ? ElevatedButton(
              key: key,
              onPressed: onPressed,
              isSelected: isSelected,
              style: _variants(size, shape),
              child: buttonLabel,
            )
          : ElevatedButton.icon(
              key: key,
              onPressed: onPressed,
              isSelected: isSelected,
              style: _variants(size, shape),
              icon: icon,
              label: buttonLabel,
            ),
    ),
  ),
];

final List<Scene> _elevatedButtonScenes = labelButtonScenes(
  'elevated_button',
  ({
    required Key key,
    required VoidCallback? onPressed,
    Widget? icon,
    IconAlignment? iconAlignment,
  }) => icon == null
      ? ElevatedButton(key: key, onPressed: onPressed, child: buttonLabel)
      : ElevatedButton.icon(
          key: key,
          onPressed: onPressed,
          icon: icon,
          label: buttonLabel,
          iconAlignment: iconAlignment,
        ),
);
