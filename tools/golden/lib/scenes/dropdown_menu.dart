// DropdownMenu (lib/src/dropdown_menu.dart:192), its field and its menu.
//
// `field` is the closed field with a label and as wide as it asks for. `open`
// has the menu below it, with the entry of its text highlighted; the state
// `item_hovered` has a mouse pointer on another one. `icons` has an icon in
// the field, one before an entry and one behind another, closed and open, and
// `rtl` the same right to left. `filtered` is what is left of the menu after a
// letter was typed, `scrolled` a menu with a largest height after a search for
// an entry further down, `wrapped` a field with a width that a label is too long
// for, and `select_only` the field that can have the focus and takes no text.
//
// Parts: `container` and `indicator` are the box of the field's border, `label`
// and `input` its lines, `prefix_icon` and `arrow` its icons, `supporting` the
// error text and `cursor` the painted cursor. `menu` is the Material of the
// menu, `item_<i>` that of an entry, `label_<i>` its text.
//
// The source keeps a second copy of the entries and of the field's icons, laid
// out to measure them and not painted (dropdown_menu.dart:1432-1451): so the
// parts are looked for in the field and among what a pointer can reach.

import 'package:flutter_test/flutter_test.dart';
import 'package:material_ui/material_ui.dart';

import '../scene.dart';
import 'text_field.dart' show cursorRect;

final Finder _field = find.byType(TextField);

// The private widget of the package that paints the border.
final Finder _borderBox = inside(
  _field,
  find.byWidgetPredicate(
    (Widget widget) => widget.runtimeType.toString() == '_BorderContainer',
  ),
);

Finder _label(int index) =>
    find.byKey(ValueKey<String>('label:$index')).hitTestable();

Finder _item(int index) => find
    .ancestor(of: _label(index), matching: find.byType(MenuItemButton))
    .first;

Finder _menuOf(int index) =>
    find.ancestor(of: _item(index), matching: find.byType(Material)).first;

final Finder _menu = _menuOf(0);

// The line in its own width: an entry stretches what it is given to the room
// between its icons.
DropdownMenuEntry<int> _entry(
  int index,
  String text, {
  IconData? leading,
  IconData? trailing,
  bool enabled = true,
}) => DropdownMenuEntry<int>(
  value: index,
  label: text,
  enabled: enabled,
  leadingIcon: leading == null
      ? null
      : Icon(leading, key: const ValueKey<String>('entry:leading')),
  trailingIcon: trailing == null
      ? null
      : Icon(trailing, key: const ValueKey<String>('entry:trailing')),
  labelWidget: Align(
    alignment: AlignmentDirectional.centerStart,
    widthFactor: 1,
    child: Text(text, key: ValueKey<String>('label:$index')),
  ),
);

final List<DropdownMenuEntry<int>> _colors = <DropdownMenuEntry<int>>[
  _entry(0, 'Blue'),
  _entry(1, 'Pink'),
  _entry(2, 'Green'),
  _entry(3, 'Gray', enabled: false),
];

final List<DropdownMenuEntry<int>> _actions = <DropdownMenuEntry<int>>[
  _entry(0, 'Rename', leading: Icons.edit),
  _entry(1, 'Duplicate'),
  _entry(2, 'Remove', trailing: Icons.delete),
];

final MenuController _controller = MenuController();

List<Part> _fieldParts({bool input = false}) => <Part>[
  Part.surface('container', _borderBox),
  Part.surface('indicator', _borderBox),
  Part.text('label', inside(_field, find.text('Label'))),
  if (input) Part.text('input', inside(_field, find.byType(EditableText))),
];

Part _arrow(IconData icon) =>
    Part.icon('arrow', inside(_field, find.byIcon(icon)));

List<Part> _menuParts(int count) => <Part>[
  Part.surface('menu', _menu),
  for (int i = 0; i < count; i++) ...<Part>[
    Part.surface('item_$i', materialOf(_item(i)).first),
    Part.text('label_$i', _label(i)),
  ],
];

Future<void> _open(SceneDriver driver) async {
  await driver.settle();
  _controller.open();
  await driver.settle();
}

List<Part> _iconParts(Set<String> open) => <Part>[
  ..._fieldParts(),
  Part.icon('prefix_icon', inside(_field, find.byIcon(Icons.search))),
  _arrow(Icons.arrow_drop_up).only(open),
  for (final Part part in _menuParts(3)) part.only(open),
  Part.icon(
    'icon_0',
    find.byKey(const ValueKey<String>('entry:leading')).hitTestable(),
  ).only(open),
  Part.icon(
    'icon_2',
    find.byKey(const ValueKey<String>('entry:trailing')).hitTestable(),
  ).only(open),
];

Widget _withIcons() => Padding(
  padding: const EdgeInsets.all(16),
  child: DropdownMenu<int>(
    key: targetKey,
    menuController: _controller,
    label: const Text('Label'),
    leadingIcon: const Icon(Icons.search),
    dropdownMenuEntries: _actions,
  ),
);

final List<DropdownMenuEntry<int>> _letters = <DropdownMenuEntry<int>>[
  for (final (int index, String letter) in 'abcdefgh'.split('').indexed)
    _entry(index, 'Item $letter'),
];

final List<Scene> dropdownMenuScenes = <Scene>[
  Scene(
    id: 'dropdown_menu/select_only',
    size: const Size(320, 112),
    states: const <String>['focused'],
    focusTarget: _field,
    parts: <Part>[..._fieldParts(), _arrow(Icons.arrow_drop_down)],
    builder: (SceneContext context) => DropdownMenu<int>(
      key: targetKey,
      requestFocusOnTap: true,
      selectOnly: true,
      label: const Text('Label'),
      dropdownMenuEntries: _colors,
    ),
  ),
  Scene(
    id: 'dropdown_menu/scrolled',
    size: const Size(320, 240),
    alignment: Alignment.topLeft,
    states: const <String>['open'],
    parts: <Part>[
      Part.surface('container', _borderBox),
      Part.text('input', inside(_field, find.byType(EditableText))),
      Part.surface('menu', _menuOf(5)),
      Part.surface('item_5', materialOf(_item(5)).first),
      Part.text('label_5', _label(5)),
      Part.text('label_6', _label(6)),
    ],
    drive: (SceneDriver driver) async {
      await driver.settle();
      await driver.tester.enterText(_field, 'f');
      await driver.settle();
    },
    builder: (SceneContext context) => Padding(
      padding: const EdgeInsets.all(16),
      child: DropdownMenu<int>(
        key: targetKey,
        requestFocusOnTap: true,
        menuHeight: 150,
        label: const Text('Label'),
        dropdownMenuEntries: _letters,
      ),
    ),
  ),
  Scene(
    id: 'dropdown_menu/wrapped',
    size: const Size(320, 240),
    alignment: Alignment.topLeft,
    states: const <String>['open'],
    parts: <Part>[
      ..._fieldParts(),
      _arrow(Icons.arrow_drop_up),
      ..._menuParts(2),
    ],
    drive: _open,
    builder: (SceneContext context) => Padding(
      padding: const EdgeInsets.all(16),
      child: DropdownMenu<int>(
        key: targetKey,
        width: 160,
        menuController: _controller,
        label: const Text('Label'),
        dropdownMenuEntries: <DropdownMenuEntry<int>>[
          _entry(0, 'A label too long for the field'),
          _entry(1, 'Short'),
        ],
      ),
    ),
  ),
  Scene(
    id: 'dropdown_menu/field',
    size: const Size(320, 112),
    states: const <String>['enabled', 'focused', 'disabled', 'error'],
    focusTarget: _field,
    parts: <Part>[
      ..._fieldParts(),
      _arrow(Icons.arrow_drop_down),
      Part.text(
        'supporting',
        inside(_field, find.text('Error text')),
      ).only(const <String>{'error'}),
      Part.surface(
        'cursor',
        inside(_field, find.byType(EditableText)),
        cursorRect,
      ).only(const <String>{'focused'}),
    ],
    builder: (SceneContext context) => DropdownMenu<int>(
      key: targetKey,
      enabled: !context.disabled,
      requestFocusOnTap: true,
      label: const Text('Label'),
      errorText: context.error ? 'Error text' : null,
      dropdownMenuEntries: _colors,
    ),
  ),
  Scene(
    id: 'dropdown_menu/open',
    size: const Size(320, 304),
    alignment: Alignment.topLeft,
    states: const <String>['open', 'item_hovered', 'marked_hovered'],
    parts: <Part>[
      ..._fieldParts(input: true),
      _arrow(Icons.arrow_drop_up),
      ..._menuParts(4),
    ],
    drive: (SceneDriver driver) async {
      await _open(driver);
      if (driver.state == 'item_hovered') {
        await driver.hover(_item(2));
      } else if (driver.state == 'marked_hovered') {
        await driver.hover(_item(1));
      }
    },
    builder: (SceneContext context) => Padding(
      padding: const EdgeInsets.all(16),
      child: DropdownMenu<int>(
        key: targetKey,
        menuController: _controller,
        label: const Text('Label'),
        initialSelection: 1,
        dropdownMenuEntries: _colors,
      ),
    ),
  ),
  Scene(
    id: 'dropdown_menu/icons',
    size: const Size(320, 256),
    alignment: Alignment.topLeft,
    states: const <String>['enabled', 'open'],
    parts: _iconParts(const <String>{'open'}),
    drive: (SceneDriver driver) async {
      if (driver.state == 'open') {
        await _open(driver);
      }
    },
    builder: (SceneContext context) => _withIcons(),
  ),
  Scene(
    id: 'dropdown_menu/rtl',
    size: const Size(320, 256),
    alignment: Alignment.topRight,
    states: const <String>['open'],
    parts: _iconParts(const <String>{'open'}),
    drive: _open,
    builder: (SceneContext context) =>
        Directionality(textDirection: TextDirection.rtl, child: _withIcons()),
  ),
  Scene(
    id: 'dropdown_menu/filtered',
    size: const Size(320, 208),
    alignment: Alignment.topLeft,
    states: const <String>['open'],
    parts: <Part>[
      ..._fieldParts(input: true),
      _arrow(Icons.arrow_drop_up),
      Part.surface(
        'cursor',
        inside(_field, find.byType(EditableText)),
        cursorRect,
      ),
      Part.surface('menu', _menuOf(2)),
      Part.surface('item_0', materialOf(_item(2)).first),
      Part.text('label_0', _label(2)),
      Part.surface('item_1', materialOf(_item(3)).first),
      Part.text('label_1', _label(3)),
    ],
    drive: (SceneDriver driver) async {
      await driver.settle();
      await driver.tester.enterText(_field, 'g');
      await driver.settle();
    },
    builder: (SceneContext context) => Padding(
      padding: const EdgeInsets.all(16),
      child: DropdownMenu<int>(
        key: targetKey,
        requestFocusOnTap: true,
        enableFilter: true,
        label: const Text('Label'),
        dropdownMenuEntries: _colors,
      ),
    ),
  ),
];
