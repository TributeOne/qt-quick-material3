import 'package:material_ui/material_ui.dart';

import '../scene.dart';
import 'label_button.dart';

ButtonStyle? _variants(ButtonSizeVariant? size, ButtonShapeVariant? shape) =>
    size == null && shape == null
    ? null
    : ButtonStyle(sizeVariant: size, shapeVariant: shape);

final List<Scene> outlinedButtonScenes = <Scene>[
  ..._outlinedButtonScenes,
  ...expressiveLabelButtonScenes(
    'outlined_button',
    ({
      required Key key,
      required VoidCallback? onPressed,
      Widget? icon,
      ButtonSizeVariant? size,
      ButtonShapeVariant? shape,
      bool? isSelected,
    }) => OutlinedButtonTheme(
      data: const OutlinedButtonThemeData(
        variant: StyleVariant.material3Expressive,
      ),
      child: icon == null
          ? OutlinedButton(
              key: key,
              onPressed: onPressed,
              isSelected: isSelected,
              style: _variants(size, shape),
              child: buttonLabel,
            )
          : OutlinedButton.icon(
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

final List<Scene> _outlinedButtonScenes = labelButtonScenes(
  'outlined_button',
  ({
    required Key key,
    required VoidCallback? onPressed,
    Widget? icon,
    IconAlignment? iconAlignment,
  }) => icon == null
      ? OutlinedButton(key: key, onPressed: onPressed, child: buttonLabel)
      : OutlinedButton.icon(
          key: key,
          onPressed: onPressed,
          icon: icon,
          label: buttonLabel,
          iconAlignment: iconAlignment,
        ),
);
