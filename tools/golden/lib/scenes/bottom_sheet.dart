// Modal bottom sheet, opened with showModalBottomSheet(showDragHandle: true)
// and three ListTiles, captured settled and at time points of the opening.
//
// The route (lib/src/bottom_sheet.dart) runs forward in 250 ms
// (_kBottomSheetEnterDuration, line 29) with Easing.legacyDecelerate
// (_kModalBottomSheetCurve, lines 31 and 721-725). The sheet's top is the
// scene's height less the sheet's height times the curved value (lines
// 653-655). The scrim, the color scheme's scrim at 32 %
// (generated/bottom_sheet_defaults_m3.g.dart:34, lines 1432-1437), fades in
// along Curves.ease over the same value (lines 1264-1270).
//
// `container` is the sheet's Material, `drag_handle` the decorated bar of
// the drag handle (32 x 4, generated/bottom_sheet_defaults_m3.g.dart:40),
// `label_0..2` the titles and `icon_0..2` the leading icons. At a time point
// the titles and icons are measured where they lie wholly inside the scene by
// then: row 0 from 50 ms, row 1 from 100 ms, row 2 at 200 ms, on both
// platforms. So their glyphs are compared by box and ink, never pixel by
// pixel: the renderer of the reference rounds the baseline of a glyph to a
// whole device pixel (framework engine/src/flutter/impeller/entity/contents/
// text_contents.cc:170-178, 222-225), Qt Quick draws it where the rising
// sheet puts it. The drag handle is measured settled only. The scrim is in
// the picture only.

import 'package:flutter_test/flutter_test.dart';
import 'package:material_ui/material_ui.dart';

import '../scene.dart';

const List<String> _titles = <String>[
  'Add to queue',
  'Add to playlist',
  'Share',
];
const List<IconData> _icons = <IconData>[
  Icons.queue_music,
  Icons.playlist_add,
  Icons.share,
];

// The states in which the title and the icon of row `i` lie wholly inside the
// scene of 480. Both are 24 high in the middle of their tile, whose top is the
// sheet's top plus 48 plus the tiles above it (56 on ios, 48 on macos); with
// the tops in SCENES.md the title of row 2 ends at 468.8 (ios) and 472.3
// (macos) at 200 ms, that of row 1 at 100 ms at 460.8 and 467.0, that of row 0
// at 50 ms at 460 and 468. The next row's title begins below 480 each time.
const List<Set<String>> _rowStates = <Set<String>>[
  <String>{'enabled', 'open-0050', 'open-0100', 'open-0200'},
  <String>{'enabled', 'open-0100', 'open-0200'},
  <String>{'enabled', 'open-0200'},
];

// The sheet's Material: the nearest one above its first title.
final Finder _sheet = find.ancestor(
  of: find.text(_titles[0]),
  matching: find.byType(Material),
);

Scene _bottomSheet(
  String name, {
  required List<String> states,
  List<String> themes = const <String>['light'],
}) {
  return Scene(
    id: 'bottom_sheet/$name',
    size: const Size(360, 480),
    states: states,
    themes: themes,
    // The tiles follow the platform's density: 56 high on ios, 48 on macos.
    platforms: const <String>['ios', 'macos'],
    parts: <Part>[
      Part.surface('container', _sheet.first),
      Part.surface(
        'drag_handle',
        // The handle's Semantics widget, found by its label without the semantics tree,
        // which is not built while the scene list is made (bottom_sheet.dart:487-494).
        inside(
          find.byWidgetPredicate(
            (Widget widget) =>
                widget is Semantics && widget.properties.label == 'Dismiss',
          ),
          find.byType(Container),
        ),
      ).only(const <String>{'enabled'}),
      for (int i = 0; i < 3; i++) ...<Part>[
        Part.text('label_$i', find.text(_titles[i])).only(_rowStates[i]),
        Part.icon('icon_$i', find.byIcon(_icons[i])).only(_rowStates[i]),
      ],
    ],
    builder: (SceneContext context) => AtStart(
      onStart: (BuildContext context) {
        showModalBottomSheet<void>(
          context: context,
          showDragHandle: true,
          builder: (BuildContext context) => Column(
            mainAxisSize: MainAxisSize.min,
            children: <Widget>[
              for (int i = 0; i < 3; i++)
                ListTile(
                  leading: Icon(_icons[i]),
                  title: Text(_titles[i]),
                  onTap: () {},
                ),
            ],
          ),
        );
      },
    ),
  );
}

final List<Scene> bottomSheetScenes = <Scene>[
  _bottomSheet(
    'rows',
    states: const <String>['enabled', 'open-0050', 'open-0100', 'open-0200'],
    themes: const <String>['light', 'dark'],
  ),
];
