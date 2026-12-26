// SimpleDialog (lib/src/dialog.dart:1145), opened with showDialog and captured settled, in a
// scene of 400 x 320, which leaves it 320.
//
// `options` has two options, `radios` two list tiles with a radio button. `container` is the
// dialog's Material, `row_<i>` the box of a row and `text_<i>` the line in it.

import 'package:flutter_test/flutter_test.dart';
import 'package:material_ui/material_ui.dart';

import '../scene.dart';

final Finder _dialog = find.byType(SimpleDialog);
const List<String> _rows = <String>['Name', 'Date'];

Scene _simpleDialog(
  String name, {
  required List<String> themes,
  required Type row,
  required List<Widget> children,
}) => Scene(
  id: 'simple_dialog/$name',
  size: const Size(400, 320),
  themes: themes,
  parts: <Part>[
    Part.surface('container', inside(_dialog, find.byType(Material)).first),
    Part.text('title', inside(_dialog, find.text('Sort by'))),
    for (final (int i, String text) in _rows.indexed) ...<Part>[
      Part.surface('row_$i', find.widgetWithText(row, text)),
      Part.text('text_$i', inside(_dialog, find.text(text))),
    ],
  ],
  builder: (SceneContext context) => AtStart(
    onStart: (BuildContext context) {
      showDialog<void>(
        context: context,
        builder: (BuildContext context) => RadioGroup<String>(
          groupValue: _rows.first,
          onChanged: (String? value) {},
          child: SimpleDialog(title: const Text('Sort by'), children: children),
        ),
      );
    },
  ),
);

final List<Scene> simpleDialogScenes = <Scene>[
  _simpleDialog(
    'options',
    themes: const <String>['light', 'dark'],
    row: SimpleDialogOption,
    children: <Widget>[
      for (final String text in _rows)
        SimpleDialogOption(onPressed: () {}, child: Text(text)),
    ],
  ),
  _simpleDialog(
    'radios',
    themes: const <String>['light'],
    row: RadioListTile<String>,
    children: <Widget>[
      for (final String text in _rows)
        RadioListTile<String>(value: text, title: Text(text)),
    ],
  ),
];
