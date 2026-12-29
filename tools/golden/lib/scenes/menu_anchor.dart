// MenuAnchor with its menu and a submenu, and MenuBar with a menu.
//
// menu_anchor/menu: a menu below a box of 80 x 40 at 16, 16. Its entries are a
// MenuItemButton with an icon and a shortcut, a CheckboxMenuButton, a
// RadioMenuButton, a SubmenuButton and a disabled MenuItemButton with a
// trailing icon.
//
// States: `open` is the menu alone, `item_hovered` has a mouse on the second
// entry, which gives it the focus too (lib/src/menu_anchor.dart:
// requestFocusOnHover), and `submenu` a mouse on the entry with the submenu,
// which opens that at once.
//
// menu_bar/bar: a bar of three menus at 16, 16. `enabled` is the bar alone,
// `open` has the first menu open by a click of a mouse that has gone away.

import 'package:flutter/gestures.dart';
import 'package:flutter/services.dart';
import 'package:flutter_test/flutter_test.dart';
import 'package:material_ui/material_ui.dart';

import '../scene.dart';

Key _key(String name) => ValueKey<String>('entry:$name');

// The buttons made of a MenuItemButton pass their key on to it, and a submenu that is open is
// below its button: so the first of what is found.
final Finder _checkbox = find.byKey(_key('check')).first;
final Finder _submenuEntry = find.byKey(_key('submenu'));

// The Material of the menu an entry is in: the nearest one above it that is
// not its own.
Finder _panelOf(String name) => find
    .ancestor(of: find.byKey(_key(name)), matching: find.byType(Material))
    .first;

// The line in its own width: an entry stretches what it is given to the room
// between its icons.
Widget _label(String name, String text) => Align(
  alignment: AlignmentDirectional.centerStart,
  widthFactor: 1,
  child: Text(text, key: ValueKey<String>('label:$name')),
);

final MenuController _anchorController = MenuController();

final Scene _anchor = Scene(
  id: 'menu_anchor/menu',
  size: const Size(400, 320),
  alignment: Alignment.topLeft,
  states: const <String>['open', 'item_hovered', 'submenu'],
  parts: <Part>[
    Part.surface('container', _panelOf('icon')),
    for (final String name in const <String>[
      'icon',
      'check',
      'radio',
      'submenu',
      'disabled',
    ]) ...<Part>[
      Part.surface('item_$name', materialOf(find.byKey(_key(name))).first),
      Part.text('label_$name', find.byKey(ValueKey<String>('label:$name'))),
    ],
    Part.icon('icon', find.byIcon(Icons.edit)),
    Part.text('shortcut', find.text('F5')),
    Part.icon('arrow', find.byIcon(Icons.arrow_right)),
    Part.icon('trailing', find.byIcon(Icons.delete)),
    Part.surface(
      'sub_container',
      _panelOf('sub'),
    ).only(const <String>{'submenu'}),
    Part.surface(
      'sub_item',
      materialOf(find.byKey(_key('sub'))),
    ).only(const <String>{'submenu'}),
    Part.text(
      'sub_label',
      find.byKey(const ValueKey<String>('label:sub')),
    ).only(const <String>{'submenu'}),
  ],
  drive: (SceneDriver driver) async {
    await driver.settle();
    final Finder? target = switch (driver.state) {
      'item_hovered' => _checkbox,
      'submenu' => _submenuEntry,
      _ => null,
    };
    if (target != null) {
      // the entry asks for the focus when a mouse moves on it, not when it
      // comes to be there
      final Offset center = driver.tester.getCenter(target);
      final TestGesture mouse = await driver.tester.createGesture(
        kind: PointerDeviceKind.mouse,
      );
      addTearDown(mouse.removePointer);
      await mouse.addPointer(location: center - const Offset(1, 0));
      await mouse.moveTo(center);
    }
    await driver.settle();
  },
  builder: (SceneContext context) {
    return Padding(
      padding: const EdgeInsets.all(16),
      child: AtStart(
        onStart: (BuildContext _) => _anchorController.open(),
        child: MenuAnchor(
          controller: _anchorController,
          menuChildren: <Widget>[
            MenuItemButton(
              key: _key('icon'),
              leadingIcon: const Icon(Icons.edit),
              shortcut: const SingleActivator(LogicalKeyboardKey.f5),
              onPressed: () {},
              child: _label('icon', 'Reload'),
            ),
            CheckboxMenuButton(
              key: _key('check'),
              value: true,
              onChanged: (_) {},
              child: _label('check', 'Hidden'),
            ),
            RadioMenuButton<int>(
              key: _key('radio'),
              value: 1,
              groupValue: 1,
              onChanged: (_) {},
              child: _label('radio', 'By name'),
            ),
            SubmenuButton(
              key: _key('submenu'),
              menuChildren: <Widget>[
                MenuItemButton(
                  key: _key('sub'),
                  onPressed: () {},
                  child: _label('sub', 'Archive'),
                ),
              ],
              child: _label('submenu', 'Move to'),
            ),
            MenuItemButton(
              key: _key('disabled'),
              trailingIcon: const Icon(Icons.delete),
              child: _label('disabled', 'Delete'),
            ),
          ],
          child: const SizedBox(width: 80, height: 40),
        ),
      ),
    );
  },
);

final Scene _bar = Scene(
  id: 'menu_bar/bar',
  size: const Size(320, 200),
  alignment: Alignment.topLeft,
  states: const <String>['enabled', 'open'],
  parts: <Part>[
    Part.surface('bar', materialOf(find.byType(MenuBar)).first),
    for (final String name in const <String>['file', 'view', 'help']) ...<Part>[
      Part.surface('item_$name', materialOf(find.byKey(_key(name))).first),
      Part.text('label_$name', find.byKey(ValueKey<String>('label:$name'))),
    ],
    Part.surface('container', _panelOf('new')).only(const <String>{'open'}),
    Part.text(
      'label_new',
      find.byKey(const ValueKey<String>('label:new')),
    ).only(const <String>{'open'}),
  ],
  drive: (SceneDriver driver) async {
    if (driver.state == 'open') {
      // The item has the focus from then on (lib/src/menu_anchor.dart:
      // _SubmenuButtonState._handleOpen), which is shown after a mouse and not
      // after a finger; the mouse goes away, so that it alone is seen.
      final TestGesture mouse = await driver.tester.createGesture(
        kind: PointerDeviceKind.mouse,
      );
      addTearDown(mouse.removePointer);
      await mouse.addPointer(
        location: driver.tester.getCenter(find.byKey(_key('file'))),
      );
      await mouse.down(driver.tester.getCenter(find.byKey(_key('file'))));
      await mouse.up();
      await driver.settle();
      await mouse.moveTo(const Offset(310, 190));
      await driver.settle();
    }
  },
  builder: (SceneContext context) {
    Widget entry(String name, String text) => MenuItemButton(
      key: _key(name),
      onPressed: () {},
      child: _label(name, text),
    );
    return Padding(
      padding: const EdgeInsets.all(16),
      child: MenuBar(
        children: <Widget>[
          SubmenuButton(
            key: _key('file'),
            menuChildren: <Widget>[entry('new', 'New'), entry('open', 'Open')],
            child: _label('file', 'File'),
          ),
          SubmenuButton(
            key: _key('view'),
            menuChildren: <Widget>[entry('zoom', 'Zoom')],
            child: _label('view', 'A longer name'),
          ),
          SubmenuButton(
            key: _key('help'),
            menuChildren: const <Widget>[],
            child: _label('help', 'Help'),
          ),
        ],
      ),
    );
  },
);

final List<Scene> menuAnchorScenes = <Scene>[_anchor, _bar];
