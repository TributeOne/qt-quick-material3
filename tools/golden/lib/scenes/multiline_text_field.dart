// Text fields of several lines, 280 wide.
//
// `page` fills a height of its own (TextField.expands) with the text at the
// top, outlined, without a label: a hint, or a text longer than the field.
// `lines` is as high as its text, up to four lines, underlined, with a label.
//
// Parts as in text_field.dart; `input` is the editable, which is as high as the
// lines of it that show. `selection` is the union of the boxes the editable
// highlights, which belong to three lines.
//
// The field keeps the selection of its controller when the tab key gives it the
// focus: only a field of one line selects its whole text then (framework
// widgets/editable_text.dart:4968).

import 'package:flutter_test/flutter_test.dart';
import 'package:material_ui/material_ui.dart';

import '../scene.dart';
import 'text_field.dart' show selectionRect;

const String _hint = 'One thought per line';
const String _error = 'Error text';
const String _threeLines = 'Input text\nthat goes on\nto a third line';
const TextSelection _acrossLines = TextSelection(
  baseOffset: 6,
  extentOffset: 26,
);
final String _manyLines = List<String>.generate(
  20,
  (int i) => 'Line ${i + 1}',
).join('\n');

final Finder _field = find.byKey(targetKey);

// The private widget of the package that paints fill and border.
final Finder _borderBox = inside(
  _field,
  find.byWidgetPredicate(
    (Widget widget) => widget.runtimeType.toString() == '_BorderContainer',
  ),
);

Scene _page(String suffix, {required List<String> states, String? text}) =>
    Scene(
      id: 'multiline_text_field/page$suffix',
      size: const Size(320, 220),
      states: states,
      themes: const <String>['light'],
      parts: <Part>[
        Part.surface('container', _borderBox),
        Part.text('input', inside(_field, find.byType(EditableText))),
        if (text == null) Part.text('hint', inside(_field, find.text(_hint))),
        if (states.contains('error'))
          Part.text(
            'supporting',
            inside(_field, find.text(_error)),
          ).only(const <String>{'error'}),
      ],
      builder: (SceneContext context) => SizedBox(
        width: 280,
        height: 180,
        child: TextField(
          key: targetKey,
          controller: text == null ? null : TextEditingController(text: text),
          expands: true,
          maxLines: null,
          textAlignVertical: TextAlignVertical.top,
          decoration: InputDecoration(
            border: const OutlineInputBorder(),
            hintText: _hint,
            errorText: context.error ? _error : null,
          ),
        ),
      ),
    );

final Scene _lines = Scene(
  id: 'multiline_text_field/lines',
  size: const Size(320, 160),
  states: const <String>['enabled', 'focused'],
  themes: const <String>['light'],
  parts: <Part>[
    Part.surface('container', _borderBox),
    Part.text('label', inside(_field, find.text('Label'))),
    Part.text('input', inside(_field, find.byType(EditableText))),
    Part.surface(
      'selection',
      inside(_field, find.byType(EditableText)),
      selectionRect,
    ),
  ],
  builder: (SceneContext context) => SizedBox(
    width: 280,
    child: TextField(
      key: targetKey,
      controller: TextEditingController.fromValue(
        const TextEditingValue(text: _threeLines, selection: _acrossLines),
      ),
      minLines: 1,
      maxLines: 4,
      decoration: const InputDecoration(labelText: 'Label'),
    ),
  ),
);

final List<Scene> multilineTextFieldScenes = <Scene>[
  _page('', states: const <String>['enabled', 'focused', 'error']),
  _page('_text', states: const <String>['enabled'], text: _manyLines),
  _lines,
];
