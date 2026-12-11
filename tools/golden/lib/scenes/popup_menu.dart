// PopupMenuButton (the default more_vert button) and its menu.
//
// States: `enabled` is the closed button, `open` the settled menu,
// `item_hovered` the settled menu with a mouse pointer on the second item,
// and `open-<ms>` the opening animation that long after its first frame.
//
// The opening animation (lib/src/popup_menu.dart): the route runs 300 ms
// (_kMenuDuration, line 44) on a linear curve (line 998). With n entries and
// unit = 1 / (n + 1.5) (line 741), all on the route's 0..1 time:
//   - the menu surface fades in over Interval(0, 1/3) (line 768),
//   - its width grows from zero over Interval(0, unit) (line 769) and its
//     height over Interval(0, unit * n) (line 770), anchored at the top end
//     corner (Align with widthFactor and heightFactor, lines 809-813),
//   - entry i fades in over Interval((i + 1) * unit, (i + 2.5) * unit)
//     (lines 723-725).
// With three entries that is: surface opaque at 100 ms, full width at 67 ms,
// full height at 200 ms, last entry opaque at 300 ms. The time points 50,
// 100, 150 and 250 ms cover it; 300 ms is the settled `open`.
//
// At a time point only `container` is measured: the box of the menu surface
// as it is laid out at that time. The entries are parts in the settled
// states only.

import 'package:flutter_test/flutter_test.dart';
import 'package:material_ui/material_ui.dart';

import '../scene.dart';

const Set<String> _settledOpen = <String>{'open', 'item_hovered'};

final Finder _button = find.byWidgetPredicate(
  (Widget widget) => widget is PopupMenuButton,
);

Key _itemKey(int index) => ValueKey<String>('item:$index');

// The Material of the menu: the nearest one above its first entry.
final Finder _menu = find.ancestor(
  of: find.byKey(_itemKey(0)),
  matching: find.byType(Material),
);

Scene _popupMenu(
  String name, {
  required List<String> states,
  required bool divider,
  List<String> themes = const <String>['light'],
}) {
  return Scene(
    id: 'popup_menu/$name',
    size: const Size(240, 240),
    alignment: Alignment.topLeft,
    states: states,
    themes: themes,
    parts: <Part>[
      Part.surface('button', materialOf(_button)),
      Part(
        'container',
        PartKind.surface,
        _menu.first,
        null,
        states.where((String state) => state != 'enabled').toSet(),
      ),
      for (int i = 0; i < 3; i++) ...<Part>[
        Part.surface('item_$i', find.byKey(_itemKey(i))).only(_settledOpen),
        Part.text('label_$i', find.byKey(_itemKey(i))).only(_settledOpen),
      ],
      if (divider)
        Part.surface(
          'divider',
          inside(find.byType(PopupMenuDivider), find.byType(DecoratedBox)),
        ).only(_settledOpen),
    ],
    drive: (SceneDriver driver) async {
      if (driver.state == 'item_hovered') {
        await driver.settle();
        await driver.hover(find.byKey(_itemKey(1)));
      }
    },
    builder: (SceneContext context) {
      final key = GlobalKey<PopupMenuButtonState<int>>();
      return Padding(
        padding: const EdgeInsets.all(16),
        child: AtStart(
          onStart: (BuildContext _) {
            if (context.state != 'enabled') {
              key.currentState!.showButtonMenu();
            }
          },
          child: PopupMenuButton<int>(
            key: key,
            itemBuilder: (BuildContext context) => <PopupMenuEntry<int>>[
              PopupMenuItem<int>(
                key: _itemKey(0),
                value: 0,
                child: const Text('Item 1'),
              ),
              PopupMenuItem<int>(
                key: _itemKey(1),
                value: 1,
                child: const Text('Item 2'),
              ),
              if (divider) const PopupMenuDivider(),
              PopupMenuItem<int>(
                key: _itemKey(2),
                value: 2,
                enabled: false,
                child: const Text('Item 3'),
              ),
            ],
          ),
        ),
      );
    },
  );
}

final List<Scene> popupMenuScenes = <Scene>[
  _popupMenu(
    'menu',
    states: const <String>[
      'enabled',
      'open',
      'item_hovered',
      'open-0050',
      'open-0100',
      'open-0150',
      'open-0250',
    ],
    divider: false,
    themes: const <String>['light', 'dark'],
  ),
  _popupMenu('divider', states: const <String>['open'], divider: true),
];
