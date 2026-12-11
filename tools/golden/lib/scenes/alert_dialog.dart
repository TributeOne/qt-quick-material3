// AlertDialog, opened with showDialog and captured settled (the route fades
// in over 150 ms with Curves.easeOut, lib/src/dialog.dart:1843 and 1855).
//
// The scene is 360 wide, like a phone: the dialog keeps 40 px to each side
// (_defaultInsetPadding, dialog.dart:35) and is at least 280 wide
// (dialog.dart:278), so it is exactly 280 here.
//
// `container` is the dialog's Material, `action_0` and `action_1` are the
// painted boxes of the two TextButtons. The barrier is in the picture only.

import 'package:flutter_test/flutter_test.dart';
import 'package:material_ui/material_ui.dart';

import '../scene.dart';

final Finder _dialog = find.byType(AlertDialog);

Scene _alertDialog(
  String name, {
  List<String> themes = const <String>['light'],
  bool icon = false,
  bool actions = true,
}) {
  return Scene(
    id: 'alert_dialog/$name',
    size: const Size(360, 320),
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
          materialOf(find.widgetWithText(TextButton, 'OK')),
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
];
