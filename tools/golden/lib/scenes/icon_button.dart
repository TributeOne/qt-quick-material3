// The four icon buttons. `container` is the Material the button paints (a
// transparent one for the standard button), `tap_target` the outer box.
//
// The standard button also has `selected`: a toggle button (isSelected true)
// showing its selectedIcon. In every other state isSelected is null, so the
// button is a plain one, not an unselected toggle.

import 'package:flutter_test/flutter_test.dart';
import 'package:material_ui/material_ui.dart';

import '../scene.dart';

const List<String> _states = <String>[
  'enabled',
  'hovered',
  'focused',
  'pressed-0150',
  'disabled',
];

final Finder _button = find.byKey(targetKey);

typedef _Build = Widget Function({
  required Key key,
  required VoidCallback? onPressed,
  required bool? isSelected,
});

Scene _iconButton(
  String name,
  _Build build, {
  List<String> states = _states,
  List<String> themes = const <String>['light'],
}) {
  return Scene(
    id: 'icon_button/$name',
    size: const Size(96, 80),
    states: states,
    themes: themes,
    parts: <Part>[
      Part.surface('container', materialOf(_button)),
      Part.icon('icon', inside(_button, find.byType(Icon))),
      Part.tapTarget(),
    ],
    builder: (SceneContext context) => build(
      key: targetKey,
      onPressed: context.disabled ? null : () {},
      isSelected: context.selected ? true : null,
    ),
  );
}

const Widget _icon = Icon(Icons.bookmark_border);
const Widget _selectedIcon = Icon(Icons.bookmark);

final List<Scene> iconButtonScenes = <Scene>[
  _iconButton(
    'standard',
    ({
      required Key key,
      required VoidCallback? onPressed,
      required bool? isSelected,
    }) => IconButton(
      key: key,
      onPressed: onPressed,
      isSelected: isSelected,
      icon: _icon,
      selectedIcon: _selectedIcon,
    ),
    states: const <String>[..._states, 'selected'],
    themes: const <String>['light', 'dark'],
  ),
  _iconButton(
    'filled',
    ({
      required Key key,
      required VoidCallback? onPressed,
      required bool? isSelected,
    }) => IconButton.filled(key: key, onPressed: onPressed, icon: _icon),
  ),
  _iconButton(
    'filled_tonal',
    ({
      required Key key,
      required VoidCallback? onPressed,
      required bool? isSelected,
    }) => IconButton.filledTonal(key: key, onPressed: onPressed, icon: _icon),
  ),
  _iconButton(
    'outlined',
    ({
      required Key key,
      required VoidCallback? onPressed,
      required bool? isSelected,
    }) => IconButton.outlined(key: key, onPressed: onPressed, icon: _icon),
  ),
];
