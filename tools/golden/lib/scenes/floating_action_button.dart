// FloatingActionButton.extended (lib/src/floating_action_button.dart:238), with
// its label alone and with an icon.
//
// `container` is the Material the button paints, `tap_target` the outer box of
// the button; they are the same here, since the button is larger than the
// minimum interactive size.

import 'package:flutter_test/flutter_test.dart';
import 'package:material_ui/material_ui.dart';

import '../scene.dart';

final Finder _button = find.byKey(targetKey);

Scene _scene(String name, {required bool withIcon}) => Scene(
  id: 'floating_action_button/$name',
  size: const Size(160, 96),
  states: const <String>[
    'enabled',
    'hovered',
    'focused',
    'pressed-0150',
    'disabled',
  ],
  parts: <Part>[
    Part.surface('container', materialOf(_button)),
    Part.text('label', inside(_button, find.text('Label'))),
    if (withIcon) Part.icon('icon', inside(_button, find.byType(Icon))),
    Part.tapTarget(),
  ],
  builder: (SceneContext context) => FloatingActionButton.extended(
    key: targetKey,
    onPressed: context.disabled ? null : () {},
    icon: withIcon ? const Icon(Icons.add) : null,
    label: const Text('Label'),
  ),
);

final List<Scene> floatingActionButtonScenes = <Scene>[
  _scene('label', withIcon: false),
  _scene('icon', withIcon: true),
];
