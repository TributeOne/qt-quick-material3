import 'package:material_ui/material_ui.dart';

import '../scene.dart';
import 'label_button.dart';

ButtonStyle? _variants(ButtonSizeVariant? size, ButtonShapeVariant? shape) =>
    size == null && shape == null
    ? null
    : ButtonStyle(sizeVariant: size, shapeVariant: shape);

final List<Scene> textButtonScenes = <Scene>[
  ..._textButtonScenes,
  ...expressiveLabelButtonScenes(
    'text_button',
    toggle: false,
    ({
      required Key key,
      required VoidCallback? onPressed,
      Widget? icon,
      ButtonSizeVariant? size,
      ButtonShapeVariant? shape,
      bool? isSelected,
    }) => TextButtonTheme(
      data: const TextButtonThemeData(
        variant: StyleVariant.material3Expressive,
      ),
      child: icon == null
          ? TextButton(
              key: key,
              onPressed: onPressed,
              style: _variants(size, shape),
              child: buttonLabel,
            )
          : TextButton.icon(
              key: key,
              onPressed: onPressed,
              style: _variants(size, shape),
              icon: icon,
              label: buttonLabel,
            ),
    ),
  ),
];

final List<Scene> _textButtonScenes = labelButtonScenes(
  'text_button',
  ({
    required Key key,
    required VoidCallback? onPressed,
    Widget? icon,
    IconAlignment? iconAlignment,
  }) => icon == null
      ? TextButton(key: key, onPressed: onPressed, child: buttonLabel)
      : TextButton.icon(
          key: key,
          onPressed: onPressed,
          icon: icon,
          label: buttonLabel,
          iconAlignment: iconAlignment,
        ),
);
