// Standard bottom sheet: the bottomSheet of a Scaffold over the whole scene,
// with a DraggableScrollableSheet(expand: false) of three ListTiles in it,
// captured at a low and at a high size.
//
// The Scaffold gives its bottom sheet the body's room, here the scene
// (lib/src/scaffold.dart:1250-1257), and lays it out as high as it asks for,
// in the middle of the bottom edge (lines 1258-1261). The persistent sheet's
// controller stands at 1.0 (lines 2527-2528): nothing moves. Its BottomSheet
// has no drag handle (enableDrag is false for it, line 2701;
// lib/src/bottom_sheet.dart:392-393). The DraggableScrollableSheet asks for
// its size times the room (framework
// widgets/draggable_scrollable_sheet.dart:716-721): 0.1 of 560 in `low`, 0.7
// in `high`.
//
// `container` is the sheet's Material, `label_0..2` the titles and
// `icon_0..2` the leading icons. In `low` only the first row is a part: the
// sheet is 56 high, one row on ios; on macos, where a row is 48, the upper 8
// of the second row are in the picture, above its title and its icon.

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

// The states in which the title and the icon of row `i` are in the sheet.
const List<Set<String>> _rowStates = <Set<String>>[
  <String>{'low', 'high'},
  <String>{'high'},
  <String>{'high'},
];

// The sheet's Material: the nearest one above its first title.
final Finder _sheet = find.ancestor(
  of: find.text(_titles[0]),
  matching: find.byType(Material),
);

final List<Scene> standardBottomSheetScenes = <Scene>[
  Scene(
    id: 'standard_bottom_sheet/draggable',
    size: const Size(360, 560),
    states: const <String>['low', 'high'],
    // The tiles follow the platform's density: 56 high on ios, 48 on macos.
    platforms: const <String>['ios', 'macos'],
    parts: <Part>[
      Part.surface('container', _sheet.first),
      for (int i = 0; i < 3; i++) ...<Part>[
        Part.text('label_$i', find.text(_titles[i])).only(_rowStates[i]),
        Part.icon('icon_$i', find.byIcon(_icons[i])).only(_rowStates[i]),
      ],
    ],
    builder: (SceneContext context) => SizedBox(
      width: 360,
      height: 560,
      child: Scaffold(
        bottomSheet: DraggableScrollableSheet(
          expand: false,
          initialChildSize: context.state == 'high' ? 0.7 : 0.1,
          minChildSize: 0.1,
          builder: (BuildContext context, ScrollController controller) =>
              ListView(
                controller: controller,
                padding: EdgeInsets.zero,
                children: <Widget>[
                  for (int i = 0; i < 3; i++)
                    ListTile(leading: Icon(_icons[i]), title: Text(_titles[i])),
                ],
              ),
        ),
      ),
    ),
  ),
];
