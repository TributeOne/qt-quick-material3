// The four icon buttons. `container` is the Material the button paints (a
// transparent one for the standard button), `tap_target` the outer box.
//
// The standard button also has `selected`: a toggle button (isSelected true)
// showing its selectedIcon. In every other state isSelected is null, so the
// button is a plain one, not an unselected toggle.
//
// The scenes `expressive_...` are the Material 3 Expressive form of the four,
// which an IconButtonTheme of the variant material3Expressive around the
// button switches on: per kind the default size, width and shape in the
// interactive states, the five sizes in the three widths, the square shape
// and the toggle button, also hovered, pressed and, not selected, disabled.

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

/// Builds one icon button of a kind below an IconButtonTheme of the variant
/// material3Expressive. [isSelected] is null for a plain button.
typedef _ExpressiveBuild = Widget Function({
  required Key key,
  required VoidCallback? onPressed,
  bool? isSelected,
  ButtonStyle? style,
});

Widget _expressive(Widget child) => IconButtonTheme(
  data: const IconButtonThemeData(variant: StyleVariant.material3Expressive),
  child: child,
);

/// The names of the size variants in part names, in the order of
/// ButtonSizeVariant.
const List<(String, ButtonSizeVariant)> _sizes = <(String, ButtonSizeVariant)>[
  ('xsmall', ButtonSizeVariant.xSmall),
  ('small', ButtonSizeVariant.small),
  ('medium', ButtonSizeVariant.medium),
  ('large', ButtonSizeVariant.large),
  ('xlarge', ButtonSizeVariant.xLarge),
];

/// The names of the width variants in part names, in the order of
/// IconButtonWidthVariant.
const List<(String, IconButtonWidthVariant)> _widths =
    <(String, IconButtonWidthVariant)>[
      ('narrow', IconButtonWidthVariant.narrow),
      ('standard', IconButtonWidthVariant.standard),
      ('wide', IconButtonWidthVariant.wide),
    ];

Key _cellKey(String size, String width) =>
    ValueKey<String>('button:$size:$width');

/// The Material 3 Expressive form of one kind of icon button.
List<Scene> _expressiveScenes(String kind, _ExpressiveBuild build) {
  List<Part> parts() => <Part>[
    Part.surface('container', materialOf(_button)),
    Part.icon('icon', inside(_button, find.byType(Icon))),
    Part.tapTarget(),
  ];
  return <Scene>[
    Scene(
      id: 'icon_button/expressive_$kind',
      size: const Size(96, 80),
      states: _states,
      platforms: const <String>['ios'],
      // Only the filled one is over the limit of all scenes, in dark.
      tolerance: kind == 'filled'
          ? const <String, Object>{
              'max_ratio': 0.006,
              'reason':
                  'a small dark picture whose round button takes most of it, and '
                  'the two renderers smooth its rim differently; measured up to '
                  '0.0052, the shape itself exact',
            }
          : null,
      parts: parts(),
      builder: (SceneContext context) =>
          build(key: targetKey, onPressed: context.disabled ? null : () {}),
    ),
    // The five sizes below each other, each in the three widths beside each
    // other. Both platforms: the theme's density and tap target size do not
    // reach the Expressive form.
    Scene(
      id: 'icon_button/expressive_${kind}_sizes',
      size: const Size(480, 448),
      themes: const <String>['light'],
      parts: <Part>[
        for (final (String size, _) in _sizes)
          for (final (String width, _) in _widths) ...<Part>[
            Part.surface(
              'container_${size}_$width',
              materialOf(find.byKey(_cellKey(size, width))),
            ),
            Part.icon(
              'icon_${size}_$width',
              inside(find.byKey(_cellKey(size, width)), find.byType(Icon)),
            ),
            Part(
              'tap_target_${size}_$width',
              PartKind.surface,
              find.byKey(_cellKey(size, width)),
            ),
          ],
      ],
      builder: (SceneContext context) => Column(
        mainAxisSize: MainAxisSize.min,
        spacing: 8,
        children: <Widget>[
          for (final (String sizeName, ButtonSizeVariant size) in _sizes)
            Row(
              mainAxisSize: MainAxisSize.min,
              spacing: 8,
              children: <Widget>[
                for (final (String widthName, IconButtonWidthVariant width)
                    in _widths)
                  build(
                    key: _cellKey(sizeName, widthName),
                    onPressed: () {},
                    style: ButtonStyle(
                      sizeVariant: size,
                      iconButtonWidth: width,
                    ),
                  ),
              ],
            ),
        ],
      ),
    ),
    Scene(
      id: 'icon_button/expressive_${kind}_square',
      size: const Size(96, 80),
      states: const <String>['enabled', 'pressed-0150'],
      platforms: const <String>['ios'],
      themes: const <String>['light'],
      parts: parts(),
      builder: (SceneContext context) => build(
        key: targetKey,
        onPressed: () {},
        style: const ButtonStyle(shapeVariant: ButtonShapeVariant.square),
      ),
    ),
    Scene(
      id: 'icon_button/expressive_${kind}_selected',
      size: const Size(96, 80),
      // `enabled` is the toggle button that is not selected, `disabled` the
      // selected one without onPressed.
      states: const <String>['enabled', 'selected', 'disabled'],
      platforms: const <String>['ios'],
      parts: parts(),
      builder: (SceneContext context) => build(
        key: targetKey,
        onPressed: context.disabled ? null : () {},
        isSelected: context.selected || context.disabled,
      ),
    ),
    // The states of a scene are what its pointer does, so the selected button
    // under the pointer and the toggle button that is not selected, disabled,
    // are scenes of their own.
    Scene(
      id: 'icon_button/expressive_${kind}_selected_states',
      size: const Size(96, 80),
      states: const <String>['hovered', 'pressed-0150'],
      platforms: const <String>['ios'],
      themes: const <String>['light'],
      parts: parts(),
      builder: (SceneContext context) =>
          build(key: targetKey, onPressed: () {}, isSelected: true),
    ),
    Scene(
      id: 'icon_button/expressive_${kind}_unselected',
      size: const Size(96, 80),
      states: const <String>['disabled'],
      platforms: const <String>['ios'],
      themes: const <String>['light'],
      parts: parts(),
      builder: (SceneContext context) =>
          build(key: targetKey, onPressed: null, isSelected: false),
    ),
  ];
}

final List<Scene> iconButtonScenes = <Scene>[
  ..._iconButtonScenes,
  ..._expressiveScenes(
    'standard',
    ({
      required Key key,
      required VoidCallback? onPressed,
      bool? isSelected,
      ButtonStyle? style,
    }) => _expressive(
      IconButton(
        key: key,
        onPressed: onPressed,
        isSelected: isSelected,
        style: style,
        icon: _icon,
        selectedIcon: _selectedIcon,
      ),
    ),
  ),
  ..._expressiveScenes(
    'filled',
    ({
      required Key key,
      required VoidCallback? onPressed,
      bool? isSelected,
      ButtonStyle? style,
    }) => _expressive(
      IconButton.filled(
        key: key,
        onPressed: onPressed,
        isSelected: isSelected,
        style: style,
        icon: _icon,
        selectedIcon: _selectedIcon,
      ),
    ),
  ),
  ..._expressiveScenes(
    'filled_tonal',
    ({
      required Key key,
      required VoidCallback? onPressed,
      bool? isSelected,
      ButtonStyle? style,
    }) => _expressive(
      IconButton.filledTonal(
        key: key,
        onPressed: onPressed,
        isSelected: isSelected,
        style: style,
        icon: _icon,
        selectedIcon: _selectedIcon,
      ),
    ),
  ),
  ..._expressiveScenes(
    'outlined',
    ({
      required Key key,
      required VoidCallback? onPressed,
      bool? isSelected,
      ButtonStyle? style,
    }) => _expressive(
      IconButton.outlined(
        key: key,
        onPressed: onPressed,
        isSelected: isSelected,
        style: style,
        icon: _icon,
        selectedIcon: _selectedIcon,
      ),
    ),
  ),
];

final List<Scene> _iconButtonScenes = <Scene>[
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
