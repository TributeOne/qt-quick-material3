// SnackBar in a Scaffold, shown through the ScaffoldMessenger and captured
// settled, which is before it leaves again (it stays 4000 ms,
// _snackBarDisplayDuration, lib/src/snack_bar.dart:31; the timer starts when
// the entrance has ended, lib/src/scaffold.dart:675-677).
//
// The entrance (lib/src/snack_bar.dart) runs 250 ms
// (_snackBarTransitionDuration, line 30); the transition is chosen by the
// behavior (lines 871-896). The fixed bar, the default, grows in height with
// Curves.fastOutSlowIn (_snackBarHeightCurve, lines 32 and 596) in an Align
// with AlignmentDirectional.topStart (line 892) and does not fade: its top
// edge rises from the Scaffold's bottom edge and the rest is cut off below.
// The floating bar grows with Curves.easeInOutQuart (_snackBarM3HeightCurve,
// line 33) in an Align with Alignment.bottomLeft (line 883) and fades in over
// Interval(0.4, 0.6, curve: Curves.easeInCirc) (_snackBarM3FadeInCurve,
// line 36), that is between 100 and 150 ms. The scene `text`, a fixed bar,
// has the time points `open-0100` and `open-0175`; the entrance of the
// floating bar is not captured.
//
// `container` is the bar's Material, `action` the painted box of the action's
// TextButton, `close_icon` the glyph of the close button.

import 'package:flutter_test/flutter_test.dart';
import 'package:material_ui/material_ui.dart';

import '../scene.dart';

final Finder _bar = find.byType(SnackBar);

Scene _snackBar(
  String name, {
  List<String> states = const <String>['enabled'],
  List<String> themes = const <String>['light'],
  bool action = false,
  bool closeIcon = false,
  SnackBarBehavior? behavior,
  bool after = false,
}) {
  return Scene(
    id: 'snack_bar/$name',
    // The Scaffold is 360 x 160 in every scene. The floating bar keeps 10 px
    // to the Scaffold's bottom edge, less than its shadow reaches, so that
    // scene has 16 px of air below the Scaffold for the shadow.
    size: Size(360, behavior == SnackBarBehavior.floating ? 176 : 160),
    alignment: Alignment.topCenter,
    states: states,
    themes: themes,
    // Only the buttons in a bar depend on the platform.
    platforms: action || closeIcon
        ? const <String>['ios', 'macos']
        : const <String>['macos'],
    notes: action || closeIcon
        ? const <String>[]
        : const <String>[identicalOnEveryPlatform],
    parts: <Part>[
      Part.surface('container', inside(_bar, find.byType(Material)).first),
      Part.text('label', inside(_bar, find.text('Supporting text'))),
      if (action)
        Part.surface('action', materialOf(find.byType(SnackBarAction))),
      if (closeIcon)
        Part.icon('close_icon', inside(_bar, find.byIcon(Icons.close))),
    ],
    builder: (SceneContext context) => SizedBox(
      width: 360,
      height: 160,
      child: Scaffold(
        body: AtStart(
          onStart: (BuildContext context) {
            final ScaffoldMessengerState messenger = ScaffoldMessenger.of(
              context,
            );
            if (after) {
              messenger.showSnackBar(
                SnackBar(
                  content: const Text('First'),
                  action: SnackBarAction(label: 'Action', onPressed: () {}),
                  behavior: SnackBarBehavior.floating,
                  showCloseIcon: true,
                ),
              );
            }
            messenger.showSnackBar(
              SnackBar(
                content: const Text('Supporting text'),
                action: action
                    ? SnackBarAction(label: 'Action', onPressed: () {})
                    : null,
                showCloseIcon: closeIcon ? true : null,
                behavior: behavior,
              ),
            );
            if (after) {
              messenger.removeCurrentSnackBar();
            }
          },
        ),
      ),
    ),
  );
}

final List<Scene> snackBarScenes = <Scene>[
  _snackBar(
    'text',
    states: const <String>['enabled', 'open-0100', 'open-0175'],
    themes: const <String>['light', 'dark'],
  ),
  _snackBar('action', action: true),
  _snackBar('close_icon', closeIcon: true),
  _snackBar('floating', behavior: SnackBarBehavior.floating),
  _snackBar('second', after: true),
];
