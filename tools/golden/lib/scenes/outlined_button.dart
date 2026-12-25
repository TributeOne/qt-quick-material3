import 'package:material_ui/material_ui.dart';

import '../scene.dart';
import 'label_button.dart';

final List<Scene> outlinedButtonScenes = labelButtonScenes(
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
