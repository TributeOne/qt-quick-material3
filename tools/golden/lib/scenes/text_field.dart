// Text fields, 280 wide.
//
// `filled` sets InputDecoration.filled; `outlined` sets an OutlineInputBorder.
// Neither is what the package gives without arguments: its default decoration
// is an underline without a fill (InputDecoration.filled defaults to false,
// lib/src/input_decorator.dart:3014), which is the scene `plain`.
//
// Parts: `container` is the box the fill and the border are painted in (it
// ends above the supporting text), `input` the editable line, `indicator`
// the active indicator: the underline as a rect of the border's width at the
// bottom of the container, or the whole outline as one rect.
//
// In `focused` the cursor is painted fully opaque (the start of its blink
// cycle). With text in the field the platforms differ: macos selects the
// whole text when the field gets the focus, ios puts the cursor at the end.
// Where a selection is painted the capture has the part `selection`, where a
// cursor is painted the part `cursor`.

import 'package:flutter/rendering.dart';
import 'package:flutter_test/flutter_test.dart';
import 'package:material_ui/material_ui.dart';

import '../scene.dart';

enum _Variant {
  plain(
    "the package's default decoration: underline, not filled (input_decorator.dart:3014)",
  ),
  filled(
    'differs from the default decoration by InputDecoration(filled: true)',
  ),
  outlined(
    'differs from the default decoration by InputDecoration(border: OutlineInputBorder())',
  );

  const _Variant(this.note);

  /// What index.json says about the family.
  final String note;
}

final Finder _field = find.byKey(targetKey);

// The private widget of the package that paints fill and border.
final Finder _borderBox = inside(
  _field,
  find.byWidgetPredicate(
    (Widget widget) => widget.runtimeType.toString() == '_BorderContainer',
  ),
);

Rect _underline(Rect container, Element element, RenderBox scene) {
  // ignore: avoid_dynamic_calls
  final border = (element.widget as dynamic).border as InputBorder;
  final double width = border.borderSide.width;
  return Rect.fromLTRB(
    container.left,
    container.bottom - width,
    container.right,
    container.bottom,
  );
}

/// The painted selection of a text field (also used by the text selection
/// scenes): the union of the boxes the editable
/// highlights. Null where nothing is selected or the field has no focus.
Rect? selectionRect(Rect rect, Element element, RenderBox scene) {
  final RenderEditable? editable = renderBelow<RenderEditable>(element);
  final TextSelection? selection = editable?.selection;
  if (editable == null ||
      selection == null ||
      selection.isCollapsed ||
      !editable.hasFocus) {
    return null;
  }
  Rect? union;
  for (final TextBox box in editable.getBoxesForSelection(selection)) {
    union = union?.expandToInclude(box.toRect()) ?? box.toRect();
  }
  if (union == null) {
    return null;
  }
  return MatrixUtils.transformRect(
    editable.getTransformTo(scene),
    union.intersect(Offset.zero & editable.size),
  );
}

/// The cursor of a text field as it is painted (also used by the scenes of
/// the search bar and its view), null where none is: beside a selection, and
/// while its color is transparent, as in a field without the focus. showCursor
/// is no sign of that: debugDeterministicCursor (capture.dart) keeps it true
/// (framework rendering/editable.dart:3027-3061,
/// widgets/editable_text.dart:4806-4815).
Rect? cursorRect(Rect rect, Element element, RenderBox scene) {
  final RenderEditable? editable = renderBelow<RenderEditable>(element);
  final TextSelection? selection = editable?.selection;
  if (editable == null ||
      selection == null ||
      !selection.isValid ||
      !selection.isCollapsed ||
      !editable.showCursor.value ||
      (editable.cursorColor?.a ?? 0) == 0) {
    return null;
  }
  return MatrixUtils.transformRect(
    editable.getTransformTo(scene),
    editable.getLocalRectForCaret(selection.extent),
  );
}

const String _helper = 'Supporting text';
const String _error = 'Error text';
const String _prefix = r'$ ';

Scene _textField(
  _Variant variant,
  String suffix, {
  required List<String> states,
  List<String> themes = const <String>['light'],
  String? text,
  bool helper = false,
  bool icons = false,
  bool prefix = false,
}) {
  return Scene(
    id: 'text_field/${variant.name}$suffix',
    size: const Size(320, 112),
    states: states,
    themes: themes,
    notes: <String>[variant.note],
    parts: <Part>[
      Part.surface('container', _borderBox),
      Part.text('label', inside(_field, find.text('Label'))),
      Part.text('input', inside(_field, find.byType(EditableText))),
      if (prefix) Part.text('prefix', inside(_field, find.text(_prefix))),
      if (helper) Part.text('supporting', inside(_field, find.text(_helper))),
      if (states.contains('error'))
        Part.text(
          'supporting',
          inside(_field, find.text(_error)),
        ).only(const <String>{'error'}),
      if (icons) ...<Part>[Part.icon('prefix_icon'), Part.icon('suffix_icon')],
      if (text != null)
        Part.surface(
          'selection',
          inside(_field, find.byType(EditableText)),
          selectionRect,
        ),
      Part.surface(
        'cursor',
        inside(_field, find.byType(EditableText)),
        cursorRect,
      ),
      Part.surface(
        'indicator',
        _borderBox,
        variant == _Variant.outlined ? null : _underline,
      ),
    ],
    builder: (SceneContext context) => SizedBox(
      width: 280,
      child: TextField(
        key: targetKey,
        enabled: !context.disabled,
        controller: text == null
            ? null
            : TextEditingController.fromValue(
                TextEditingValue(
                  text: text,
                  selection: TextSelection.collapsed(offset: text.length),
                ),
              ),
        decoration: InputDecoration(
          labelText: 'Label',
          filled: variant == _Variant.filled ? true : null,
          border: variant == _Variant.outlined
              ? const OutlineInputBorder()
              : null,
          helperText: helper ? _helper : null,
          prefixText: prefix ? _prefix : null,
          errorText: context.error ? _error : null,
          prefixIcon: icons
              ? Icon(Icons.menu, key: partKey('prefix_icon'))
              : null,
          suffixIcon: icons
              ? Icon(Icons.close, key: partKey('suffix_icon'))
              : null,
        ),
      ),
    ),
  );
}

List<Scene> _variantScenes(_Variant variant) => <Scene>[
  _textField(
    variant,
    '',
    states: const <String>[
      'enabled',
      'hovered',
      'focused',
      'disabled',
      'error',
    ],
    themes: const <String>['light', 'dark'],
  ),
  _textField(
    variant,
    '_text',
    states: const <String>['enabled', 'focused'],
    text: 'Input text',
  ),
  _textField(
    variant,
    '_helper',
    states: const <String>['enabled'],
    helper: true,
  ),
  _textField(variant, '_icons', states: const <String>['enabled'], icons: true),
  _textField(
    variant,
    '_prefix',
    states: const <String>['enabled', 'focused'],
    prefix: true,
  ),
];

final List<Scene> textFieldScenes = <Scene>[
  ..._variantScenes(_Variant.plain),
  ..._variantScenes(_Variant.filled),
  ..._variantScenes(_Variant.outlined),
];
