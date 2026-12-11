// The M3 shape scale as filled boxes.
//
// material_ui 1.13.0 has no public constants for the scale. Each corner size
// below is the literal the package's defaults use for at least one component
// (files under lib/src/generated/ of the package unless a path is given):
//
//   none         0     lib/src/material.dart:529 (canvas Material),
//                      date_picker_defaults_m3.g.dart:20 (range picker)
//   extra_small  4     popup_menu_defaults_m3.g.dart:41, menu_defaults_m3.g.dart:19
//   small        8     chip_defaults_m3.g.dart:14, action_chip_defaults_m3.g.dart:13
//   medium       12    card_defaults_m3.g.dart:28
//   large        16    drawer_defaults_m3.g.dart:32 (on the trailing corners)
//   extra_large  28    dialog_defaults_m3.g.dart:15, date_picker_defaults_m3.g.dart:14
//   full         stadium   elevated_button_defaults_m3.g.dart:122

import 'package:material_ui/material_ui.dart';

import '../scene.dart';

typedef _Shape = (String name, ShapeBorder border);

RoundedRectangleBorder _rounded(double radius) => RoundedRectangleBorder(
  borderRadius: BorderRadius.all(Radius.circular(radius)),
);

final List<_Shape> _scale = <_Shape>[
  ('none', _rounded(0)),
  ('extra_small', _rounded(4)),
  ('small', _rounded(8)),
  ('medium', _rounded(12)),
  ('large', _rounded(16)),
  ('extra_large', _rounded(28)),
  ('full', const StadiumBorder()),
];

final List<Scene> shapeScenes = <Scene>[
  Scene(
    id: 'shapes/scale',
    size: const Size(376, 184),
    platforms: const <String>['macos'],
    themes: const <String>['light'],
    parts: <Part>[for (final _Shape shape in _scale) Part.surface(shape.$1)],
    builder: (SceneContext context) => SizedBox(
      width: 4 * 80 + 3 * 8,
      child: Wrap(
        spacing: 8,
        runSpacing: 8,
        children: <Widget>[
          for (final _Shape shape in _scale)
            Material(
              key: partKey(shape.$1),
              color: context.colors.primaryContainer,
              shape: shape.$2,
              child: const SizedBox(width: 80, height: 72),
            ),
        ],
      ),
    ),
  ),
];
