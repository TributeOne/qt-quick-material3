// FilledButton and its tonal variant (FilledButton.tonal), the latter under
// the component name `filled_tonal_button`.

import 'package:material_ui/material_ui.dart';

import '../scene.dart';
import 'label_button.dart';

ButtonStyle? _variants(ButtonSizeVariant? size, ButtonShapeVariant? shape) =>
    size == null && shape == null
    ? null
    : ButtonStyle(sizeVariant: size, shapeVariant: shape);

// Both under a FilledButtonTheme: the tonal button has no theme of its own
// (filled_button.dart:553-556).
Widget _expressive(Widget button) => FilledButtonTheme(
  data: const FilledButtonThemeData(variant: StyleVariant.material3Expressive),
  child: button,
);

final List<Scene> filledButtonScenes = <Scene>[
  ..._filledButtonScenes,
  ...expressiveLabelButtonScenes(
    'filled_button',
    ({
      required Key key,
      required VoidCallback? onPressed,
      Widget? icon,
      ButtonSizeVariant? size,
      ButtonShapeVariant? shape,
      bool? isSelected,
    }) => _expressive(
      icon == null
          ? FilledButton(
              key: key,
              onPressed: onPressed,
              isSelected: isSelected,
              style: _variants(size, shape),
              child: buttonLabel,
            )
          : FilledButton.icon(
              key: key,
              onPressed: onPressed,
              isSelected: isSelected,
              style: _variants(size, shape),
              icon: icon,
              label: buttonLabel,
            ),
    ),
  ),
  ...expressiveLabelButtonScenes(
    'filled_tonal_button',
    ({
      required Key key,
      required VoidCallback? onPressed,
      Widget? icon,
      ButtonSizeVariant? size,
      ButtonShapeVariant? shape,
      bool? isSelected,
    }) => _expressive(
      icon == null
          ? FilledButton.tonal(
              key: key,
              onPressed: onPressed,
              isSelected: isSelected,
              style: _variants(size, shape),
              child: buttonLabel,
            )
          : FilledButton.tonalIcon(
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

final List<Scene> _filledButtonScenes = <Scene>[
  ...labelButtonScenes(
    'filled_button',
    ({
      required Key key,
      required VoidCallback? onPressed,
      Widget? icon,
      IconAlignment? iconAlignment,
    }) => icon == null
        ? FilledButton(key: key, onPressed: onPressed, child: buttonLabel)
        : FilledButton.icon(
            key: key,
            onPressed: onPressed,
            icon: icon,
            label: buttonLabel,
            iconAlignment: iconAlignment,
          ),
  ),
  ...labelButtonScenes(
    'filled_tonal_button',
    ({
      required Key key,
      required VoidCallback? onPressed,
      Widget? icon,
      IconAlignment? iconAlignment,
    }) => icon == null
        ? FilledButton.tonal(key: key, onPressed: onPressed, child: buttonLabel)
        : FilledButton.tonalIcon(
            key: key,
            onPressed: onPressed,
            icon: icon,
            label: buttonLabel,
            iconAlignment: iconAlignment,
          ),
  ),
];
