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

// `long`: a menu of twelve entries opened by a button in the middle of a
// window of 240 x 400, higher than the room below the button. The route lays
// the menu out at its size of the moment in every frame (the Align with
// heightFactor, lines 809-813, in a CustomSingleChildLayout; flutter:
// rendering/shifted_box.dart:1513-1524) and keeps that size 8 inside the
// window (lines 908-925): the menu begins at the button's top, grows
// downwards and is pushed up once its height no longer fits below. Its full
// height is the window's less 2 x 8 (lines 859-864), 384, and it scrolls.
// Parts `button`, `container` and `label_<i>`, the line of item i + 1, where
// it lies wholly inside the scene and the surface (each of them has faded in
// fully by then, lines 723-725): at open-0050 label_0, at open-0100
// label_0..2, at open-0150 label_0..3, at open-0200 label_0..5, at open-0250
// label_0..6, settled label_0..7. So their glyphs are compared by box and
// ink, not pixel by pixel, as in bottom_sheet.
//
// `scrolled` is the settled menu scrolled to its end. The menu's padding of
// 8 is inside what scrolls (the SingleChildScrollView with menuPadding, lines
// 784-787; flutter: widgets/single_child_scroll_view.dart:250-252), so the
// last item ends 8 above the surface's bottom and the items above it reach up
// to the surface's top edge, where the viewport clips them. The scroll extent
// is 12 x 48 + 16 - 384 = 208: label_4..11 lie wholly inside.
const Map<String, (int, int)> _longLabels = <String, (int, int)>{
  'open-0050': (0, 1),
  'open-0100': (0, 3),
  'open-0150': (0, 4),
  'open-0200': (0, 6),
  'open-0250': (0, 7),
  'open': (0, 8),
  'scrolled': (4, 12),
};

Set<String> _longLabelStates(int index) => <String>{
  for (final MapEntry<String, (int, int)> entry in _longLabels.entries)
    if (index >= entry.value.$1 && index < entry.value.$2) entry.key,
};

Scene _longMenu() {
  return Scene(
    id: 'popup_menu/long',
    size: const Size(240, 400),
    alignment: Alignment.topLeft,
    states: _longLabels.keys.toList(),
    parts: <Part>[
      Part.surface('button', materialOf(_button)),
      Part.surface('container', _menu.first),
      for (int i = 0; i < 12; i++)
        Part.text(
          'label_$i',
          find.text('Item ${i + 1}'),
        ).only(_longLabelStates(i)),
    ],
    drive: (SceneDriver driver) async {
      if (driver.state == 'scrolled') {
        await driver.settle();
        final ScrollableState scrollable = driver.tester.state(
          find.ancestor(
            of: find.byKey(_itemKey(0)),
            matching: find.byType(Scrollable),
          ),
        );
        scrollable.position.jumpTo(scrollable.position.maxScrollExtent);
        await driver.settle();
      }
    },
    builder: (SceneContext context) {
      final key = GlobalKey<PopupMenuButtonState<int>>();
      return Padding(
        padding: const EdgeInsets.fromLTRB(16, 200, 16, 16),
        child: AtStart(
          onStart: (BuildContext _) => key.currentState!.showButtonMenu(),
          child: PopupMenuButton<int>(
            key: key,
            itemBuilder: (BuildContext context) => <PopupMenuEntry<int>>[
              for (int i = 0; i < 12; i++)
                PopupMenuItem<int>(
                  key: _itemKey(i),
                  value: i,
                  child: Text('Item ${i + 1}'),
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
  _longMenu(),
];
