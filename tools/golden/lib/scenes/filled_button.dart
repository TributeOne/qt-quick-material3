// FilledButton and its tonal variant (FilledButton.tonal), the latter under
// the component name `filled_tonal_button`.

import 'package:material_ui/material_ui.dart';

import '../scene.dart';
import 'label_button.dart';

final List<Scene> filledButtonScenes = <Scene>[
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
