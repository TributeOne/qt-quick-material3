// FloatingActionButton.extended (lib/src/floating_action_button.dart:251), with
// its label alone and with an icon.
//
// `container` is the Material the button paints, `tap_target` the outer box of
// the button; they are the same here, since the button is larger than the
// minimum interactive size.
//
// `regular`, `small` and `large` are the button of the unnamed constructor
// (lib/src/floating_action_button.dart:119), of FloatingActionButton.small (:164)
// and of FloatingActionButton.large (:207), each with an icon as its child.
// There the tap target is larger than the container where the theme pads tap
// targets and the container is below the minimum interactive size: the small
// button on `ios`.
//
// The scenes `expressive_...` are the same below a FloatingActionButtonTheme of
// the variant material3Expressive, which switches on the button's Material 3
// Expressive form (lib/src/floating_action_button.dart:536-541).

import 'package:flutter_test/flutter_test.dart';
import 'package:material_ui/material_ui.dart';

import '../scene.dart';

final Finder _button = find.byKey(targetKey);

Scene _scene(String name, {required bool withIcon, bool expressive = false}) =>
    Scene(
      id: 'floating_action_button/$name',
      size: const Size(160, 96),
      states: const <String>[
        'enabled',
        'hovered',
        'focused',
        'pressed-0150',
        'disabled',
      ],
      platforms: expressive
          ? const <String>['ios']
          : const <String>['ios', 'macos'],
      parts: <Part>[
        Part.surface('container', materialOf(_button)),
        Part.text('label', inside(_button, find.text('Label'))),
        if (withIcon) Part.icon('icon', inside(_button, find.byType(Icon))),
        Part.tapTarget(),
      ],
      builder: (SceneContext context) {
        final Widget button = FloatingActionButton.extended(
          key: targetKey,
          onPressed: context.disabled ? null : () {},
          icon: withIcon ? const Icon(Icons.add) : null,
          label: const Text('Label'),
        );
        return expressive
            ? FloatingActionButtonTheme(
                data: const FloatingActionButtonThemeData(
                  variant: StyleVariant.material3Expressive,
                ),
                child: button,
              )
            : button;
      },
    );

enum _Size { regular, small, large }

Scene _sizeScene(String name, _Size size, {bool expressive = false}) => Scene(
  id: 'floating_action_button/$name',
  // room for the large button, 96, and its shadow
  size: size == _Size.large ? const Size(160, 144) : const Size(160, 96),
  states: const <String>[
    'enabled',
    'hovered',
    'focused',
    'pressed-0150',
    'disabled',
  ],
  platforms: expressive
      ? const <String>['ios']
      : const <String>['ios', 'macos'],
  parts: <Part>[
    Part.surface('container', materialOf(_button)),
    Part.icon('icon', inside(_button, find.byType(Icon))),
    Part.tapTarget(),
  ],
  builder: (SceneContext context) {
    final VoidCallback? onPressed = context.disabled ? null : () {};
    const Widget icon = Icon(Icons.add);
    final Widget button = switch (size) {
      _Size.regular => FloatingActionButton(
        key: targetKey,
        onPressed: onPressed,
        child: icon,
      ),
      _Size.small => FloatingActionButton.small(
        key: targetKey,
        onPressed: onPressed,
        child: icon,
      ),
      _Size.large => FloatingActionButton.large(
        key: targetKey,
        onPressed: onPressed,
        child: icon,
      ),
    };
    return expressive
        ? FloatingActionButtonTheme(
            data: const FloatingActionButtonThemeData(
              variant: StyleVariant.material3Expressive,
            ),
            child: button,
          )
        : button;
  },
);

final List<Scene> floatingActionButtonScenes = <Scene>[
  _scene('label', withIcon: false),
  _scene('icon', withIcon: true),
  _scene('expressive_label', withIcon: false, expressive: true),
  _scene('expressive_icon', withIcon: true, expressive: true),
  _sizeScene('regular', _Size.regular),
  _sizeScene('small', _Size.small),
  _sizeScene('large', _Size.large),
  _sizeScene('expressive_regular', _Size.regular, expressive: true),
  _sizeScene('expressive_small', _Size.small, expressive: true),
  _sizeScene('expressive_large', _Size.large, expressive: true),
];
