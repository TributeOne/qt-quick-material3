// MaterialBanner (lib/src/banner.dart:97) put into a page, the form without an
// animation. `container` is its Material, which ends above the margin of 10 that
// a banner with an elevation has.
//
// `single` has one action, beside the text; `actions` a leading icon and two
// actions below a text that wraps; `column` two actions that do not fit side by
// side; `raised` an elevation of 1, so the shadow in place of the line.

import 'package:flutter_test/flutter_test.dart';
import 'package:material_ui/material_ui.dart';

import '../scene.dart';

final Finder _banner = find.byType(MaterialBanner);

Scene _scene(
  String name, {
  required String text,
  required List<String> actions,
  List<String> themes = const <String>['light'],
  bool leading = false,
  double? elevation,
}) => Scene(
  id: 'material_banner/$name',
  size: const Size(360, 200),
  alignment: Alignment.topCenter,
  themes: themes,
  parts: <Part>[
    Part.surface('container', materialOf(_banner).first),
    if (leading)
      Part.icon('icon', inside(_banner, find.byIcon(Icons.cloud_off))),
    Part.text('label', find.text(text)),
    for (final (int i, String action) in actions.indexed) ...<Part>[
      Part.surface(
        'action_$i',
        materialOf(find.widgetWithText(TextButton, action)),
      ),
      Part.text('action_label_$i', find.text(action)),
    ],
  ],
  builder: (SceneContext context) => MaterialBanner(
    content: Text(text),
    leading: leading ? const Icon(Icons.cloud_off) : null,
    elevation: elevation,
    actions: <Widget>[
      for (final String action in actions)
        TextButton(onPressed: () {}, child: Text(action)),
    ],
  ),
);

final List<Scene> materialBannerScenes = <Scene>[
  _scene(
    'single',
    text: 'Supporting text',
    actions: const <String>['Action'],
    themes: const <String>['light', 'dark'],
  ),
  _scene(
    'actions',
    text: 'A supporting text that is too long for one line of the banner',
    actions: const <String>['Dismiss', 'Try again'],
    leading: true,
  ),
  _scene(
    'column',
    text: 'Supporting text',
    actions: const <String>[
      'Do not ask for this again',
      'Open the settings now',
    ],
  ),
  _scene(
    'raised',
    text: 'Supporting text',
    actions: const <String>['Action'],
    elevation: 1,
  ),
];
