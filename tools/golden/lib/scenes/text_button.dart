import 'package:material_ui/material_ui.dart';

import '../scene.dart';
import 'label_button.dart';

final List<Scene> textButtonScenes = labelButtonScenes(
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
