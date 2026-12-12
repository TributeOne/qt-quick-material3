// Tooltip around a box of 40 x 40, the size of an icon button, shown when the
// scene starts and captured settled.
//
// The tooltip is shown with TooltipState.ensureTooltipVisible, which keeps it
// until something dismisses it (flutter 3.47.9: widgets/raw_tooltip.dart:
// 771-789): no time runs out before the capture. It fades in over 150 ms
// (raw_tooltip.dart:26-30); the settled capture is after that.
//
// Look (lib/src/tooltip.dart): no Material 3 defaults, the same in both
// themes' rules: grey[700] at 90 % in light and white at 90 % in dark, radius
// 4 (lines 548-581); the message in bodyMedium, white in light and black in
// dark, 12 on macos and 14 on ios (lines 510-515); padding 8 x 4 on macos and
// 16 x 4 on ios (lines 499-508); at least 24 high on macos and 32 on ios
// (lines 492-497).
//
// Place (lib/src/tooltip.dart:517-538; framework painting/geometry.dart:
// 41-67): 24 from the center of the target (line 426), below where it fits
// (line 427), at least 10 from the scene's edges, centered on the target.
// `below` has the target 16 from the top, `above` 16 from the bottom, where
// the tooltip does not fit below and shows above.
//
// `target` is the box the tooltip is around, `container` the tooltip's
// decorated box, `label` the line of the message.

import 'package:flutter_test/flutter_test.dart';
import 'package:material_ui/material_ui.dart';

import '../scene.dart';

const String _message = 'Settings';

Scene _tooltip(String name, {required bool atBottom}) {
  final GlobalKey<TooltipState> tooltipKey = GlobalKey<TooltipState>();
  return Scene(
    id: 'tooltip/$name',
    size: const Size(240, 120),
    alignment: atBottom ? Alignment.bottomCenter : Alignment.topCenter,
    parts: <Part>[
      Part.surface('target'),
      Part.surface(
        'container',
        find
            .ancestor(of: find.text(_message), matching: find.byType(Container))
            .first,
      ),
      Part.text('label', find.text(_message)),
    ],
    builder: (SceneContext context) => Padding(
      padding: EdgeInsets.only(
        top: atBottom ? 0 : 16,
        bottom: atBottom ? 16 : 0,
      ),
      child: AtStart(
        onStart: (BuildContext context) =>
            tooltipKey.currentState!.ensureTooltipVisible(),
        child: Tooltip(
          key: tooltipKey,
          message: _message,
          child: SizedBox(key: partKey('target'), width: 40, height: 40),
        ),
      ),
    ),
  );
}

final List<Scene> tooltipScenes = <Scene>[
  _tooltip('below', atBottom: false),
  _tooltip('above', atBottom: true),
];
