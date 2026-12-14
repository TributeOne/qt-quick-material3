// AlertDialog, opened with showDialog and captured settled (the route fades
// in over 150 ms with Curves.easeOut, lib/src/dialog.dart:1843 and 1855).
//
// The scene is 360 wide, like a phone: the dialog keeps 40 px to each side
// (_defaultInsetPadding, dialog.dart:35) and is at least 280 wide
// (dialog.dart:278), so it is exactly 280 here.
//
// `container` is the dialog's Material, `action_0` and `action_1` are the
// painted boxes of the two buttons. The barrier is in the picture only.
//
// `fading` is captured on its way in, with a filled button as the second: the
// route's FadeTransition fades the dialog as one picture (dialog.dart:1869), so
// the page shows through the button as much as through the surface.

import 'package:flutter_test/flutter_test.dart';
import 'package:material_ui/material_ui.dart';

import '../scene.dart';

final Finder _dialog = find.byType(AlertDialog);

Scene _alertDialog(
  String name, {
  List<String> themes = const <String>['light'],
  List<String> states = const <String>['enabled'],
  bool icon = false,
  bool actions = true,
  bool filled = false,
}) {
  return Scene(
    id: 'alert_dialog/$name',
    size: const Size(360, 320),
    states: states,
    themes: themes,
    // Without buttons nothing in the dialog depends on the platform.
    platforms: actions
        ? const <String>['ios', 'macos']
        : const <String>['macos'],
    notes: actions
        ? const <String>[]
        : const <String>[identicalOnEveryPlatform],
    parts: <Part>[
      Part.surface('container', inside(_dialog, find.byType(Material)).first),
      if (icon)
        Part.icon('icon', inside(_dialog, find.byIcon(Icons.delete_outline))),
      Part.text('title', inside(_dialog, find.text('Title'))),
      Part.text('content', inside(_dialog, find.text('Supporting text'))),
      if (actions) ...<Part>[
        Part.surface(
          'action_0',
          materialOf(find.widgetWithText(TextButton, 'Cancel')),
        ),
        Part.surface(
          'action_1',
          materialOf(
            filled
                ? find.widgetWithText(FilledButton, 'OK')
                : find.widgetWithText(TextButton, 'OK'),
          ),
        ),
      ],
    ],
    builder: (SceneContext context) => AtStart(
      onStart: (BuildContext context) {
        showDialog<void>(
          context: context,
          builder: (BuildContext context) => AlertDialog(
            icon: icon ? const Icon(Icons.delete_outline) : null,
            title: const Text('Title'),
            content: const Text('Supporting text'),
            actions: actions
                ? <Widget>[
                    TextButton(onPressed: () {}, child: const Text('Cancel')),
                    if (filled)
                      FilledButton(onPressed: () {}, child: const Text('OK'))
                    else
                      TextButton(onPressed: () {}, child: const Text('OK')),
                  ]
                : null,
          ),
        );
      },
    ),
  );
}

final List<Scene> alertDialogScenes = <Scene>[
  _alertDialog('actions', themes: const <String>['light', 'dark']),
  _alertDialog('plain', actions: false),
  _alertDialog('icon', icon: true),
  _alertDialog(
    'fading',
    states: const <String>['open-0030', 'open-0075'],
    themes: const <String>['light', 'dark'],
    filled: true,
  ),
];
