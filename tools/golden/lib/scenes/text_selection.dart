// The Material text selection of the package: the toolbar above the cursor
// or the selection, the drop-shaped handles and the magnifier. They are what
// a TextField gets on android (lib/src/text_field.dart:1668-1671 for the
// handles, lib/src/adaptive_text_selection_toolbar.dart:321-322 for the
// toolbar, lib/src/magnifier.dart:55-56 for the magnifier); ios and macos
// get the Cupertino ones (decision 0024). Two scenes take those on ios:
// `cupertino_handles_selection` and `cupertino_magnifier`.
//
// Every state is reached the way a user reaches it, with a touch pointer:
//   - collapsed cursor: a tap at the end of the second word;
//   - its toolbar: a tap on the handle of that cursor;
//   - a selected word: a long press on the second word, which also shows the
//     toolbar; the handles scene then hides the toolbar again;
//   - magnifier: the collapsed handle pressed and dragged 48 px to the left,
//     the pointer still down.
//
// The clipboard is answered by the harness: it holds text in every scene but
// `toolbar_collapsed_empty_clipboard`.
//
// Parts: `container` is the toolbar's Material; `button_<n>` and `label_<n>`
// are the buttons that are painted, in their order, `overflow` the "more"
// button where the buttons do not fit. `handle`, `handle_start` and
// `handle_end` are the bounds of the painted drop (a circle of 22 px with a
// square corner, rotated to point at the text). `selection` is the painted
// highlight. The magnifier's `container` is its lens, without the shadow.

import 'package:flutter/foundation.dart';
import 'package:flutter/gestures.dart';
import 'package:flutter/rendering.dart';
import 'package:flutter_test/flutter_test.dart';
import 'package:material_ui/material_ui.dart';

import '../scene.dart';
import 'text_field.dart' show selectionRect;

/// What index.json says about the scenes with the Material selection controls.
const String _androidNote =
    'reference rendered with platform android, where the package uses its '
    'Material selection controls; the port shows them on ios as well '
    '(text_field.dart:1630-1633, 1668-1671; '
    'adaptive_text_selection_toolbar.dart:313-322; magnifier.dart:52-61)';

/// What index.json says about the scenes with the Cupertino selection parts.
const String _iosNote =
    'reference rendered with platform ios, where the package uses the '
    'Cupertino handles and magnifier of cupertino_ui '
    '(text_field.dart:1630-1650; magnifier.dart:41-63); decision 0024';

/// What index.json says about the desktop toolbar scene.
const String _linuxNote =
    'reference rendered with platform linux, where the package uses its '
    'Material desktop toolbar; the port shows this menu on macos, because the '
    'package gives macos only its Cupertino toolbar '
    '(adaptive_text_selection_toolbar.dart:329-334)';

const String _text = 'Lorem ipsum dolor';
const TextSelection _word = TextSelection(baseOffset: 6, extentOffset: 11);
const int _maxButtons = 5;

final Finder _editable = find.byType(EditableText);
final Finder _toolbar = find.byType(TextSelectionToolbar);
final Finder _buttons = find.byType(TextSelectionToolbarTextButton);
final Finder _handles = find.byWidgetPredicate(
  (Widget widget) =>
      widget is CustomPaint &&
      widget.painter.runtimeType.toString() == '_TextSelectionHandlePainter',
);

/// The box of the collapsed Cupertino handle: drawn as nothing on ios, but
/// there to take the drag (cupertino_ui text_selection.dart:147-150), a
/// SizedBox without a child inside the overlay's handle.
final Finder _cupertinoCollapsedHandle = find.descendant(
  of: find.byWidgetPredicate(
    (Widget widget) =>
        widget.runtimeType.toString() == '_SelectionHandleOverlay',
  ),
  matching: find.byWidgetPredicate(
    (Widget widget) =>
        widget is SizedBox && widget.child == null && widget.width == 12,
  ),
);

RenderEditable _renderEditable(WidgetTester tester) =>
    tester.state<EditableTextState>(_editable).renderEditable;

/// The middle of the second word, in the view.
Offset _wordCenter(WidgetTester tester) {
  final RenderEditable editable = _renderEditable(tester);
  return editable.localToGlobal(
    editable.getBoxesForSelection(_word).first.toRect().center,
  );
}

/// The end of the second word, in the view.
Offset _wordEnd(WidgetTester tester) {
  final RenderEditable editable = _renderEditable(tester);
  return editable.localToGlobal(
    editable
        .getLocalRectForCaret(TextPosition(offset: _word.extentOffset))
        .center,
  );
}

/// The bounds of the painted drop: the circle that fills the handle's 22 px
/// box and the square over its top left quarter, both under the rotation of
/// the handle (lib/src/text_selection.dart:290-306 and 93-104).
Rect _drop(Rect rect, Element element, RenderBox scene) {
  final box = element.renderObject! as RenderBox;
  final Matrix4 transform = box.getTransformTo(scene);
  final double radius = box.size.width / 2;
  final Offset center = MatrixUtils.transformPoint(
    transform,
    Offset(radius, radius),
  );
  Rect bounds = Rect.fromCircle(center: center, radius: radius);
  for (final corner in <Offset>[
    Offset.zero,
    Offset(radius, 0),
    Offset(0, radius),
    Offset(radius, radius),
  ]) {
    final Offset point = MatrixUtils.transformPoint(transform, corner);
    bounds = bounds.expandToInclude(Rect.fromPoints(point, point));
  }
  return bounds;
}

/// The handle whose painted drop lies furthest left ([index] 0) or right.
Finder _handle(int index) => index == 0 ? _handles.first : _handles.last;

// Buttons that do not fit are laid out but not painted, and finders do not
// see them, so a part that finds nothing is simply not in that capture.
List<Part> _toolbarParts() => <Part>[
  Part.surface('container', inside(_toolbar, find.byType(Material)).first),
  for (int i = 0; i < _maxButtons; i++) ...<Part>[
    Part.surface('button_$i', _At(_buttons, i)).orAbsent(),
    Part.text('label_$i', _At(_buttons, i)).orAbsent(),
  ],
  Part.surface(
    'overflow',
    inside(_toolbar, find.byType(IconButton)),
  ).orAbsent(),
];

/// The [index]th match of [parent], or nothing where there are fewer.
class _At extends Finder {
  _At(this.parent, this.index);

  final Finder parent;
  final int index;

  @override
  String get description =>
      '${parent.describeMatch(Plurality.many)} (number $index)';

  @override
  Iterable<Element> findInCandidates(Iterable<Element> candidates) =>
      parent.findInCandidates(candidates).skip(index).take(1);
}

Future<void> _tapCollapsed(SceneDriver driver) async {
  await driver.tester.tapAt(_wordEnd(driver.tester));
  await driver.settle();
}

Future<void> _selectWord(SceneDriver driver) async {
  await driver.tester.longPressAt(_wordCenter(driver.tester));
  await driver.settle();
}

// The buttons of both Material toolbars set a text style without a font
// family (lib/src/text_selection_toolbar_text_button.dart:182-186 and
// lib/src/desktop_text_selection_toolbar_button.dart:14-19), and nothing
// above them can add one: the theme's fontFamily does not reach their labels.
// An app shows them in the default font of the system, which on android is
// Roboto. The test engine's default font is its box font and cannot be
// replaced, so the scenes build the toolbar the way
// AdaptiveTextSelectionToolbar.getAdaptiveButtons does
// (lib/src/adaptive_text_selection_toolbar.dart:267-290), with one change:
// the label names the family Roboto.
const TextStyle _systemFont = TextStyle(fontFamily: 'Roboto');

// The label style of the desktop button, copied from
// lib/src/desktop_text_selection_toolbar_button.dart:14-19.
const TextStyle _desktopLabel = TextStyle(
  inherit: false,
  fontSize: 14.0,
  letterSpacing: -0.15,
  fontWeight: FontWeight.w400,
  fontFamily: 'Roboto',
);

Widget _toolbarBuilder(BuildContext context, EditableTextState editable) {
  final List<ContextMenuButtonItem> items = editable.contextMenuButtonItems;
  final bool desktop = Theme.of(context).platform != TargetPlatform.android;
  return AdaptiveTextSelectionToolbar(
    anchors: editable.contextMenuAnchors,
    children: <Widget>[
      for (int i = 0; i < items.length; i++)
        if (desktop)
          DesktopTextSelectionToolbarButton(
            onPressed: items[i].onPressed,
            child: Text(
              AdaptiveTextSelectionToolbar.getButtonLabel(context, items[i]),
              overflow: TextOverflow.ellipsis,
              style: _desktopLabel.copyWith(
                color:
                    Theme.of(context).colorScheme.brightness == Brightness.dark
                    ? Colors.white
                    : Colors.black87,
              ),
            ),
          )
        else
          TextSelectionToolbarTextButton(
            padding: TextSelectionToolbarTextButton.getPadding(i, items.length),
            onPressed: items[i].onPressed,
            alignment: AlignmentDirectional.centerStart,
            child: Text(
              AdaptiveTextSelectionToolbar.getButtonLabel(context, items[i]),
              style: _systemFont,
            ),
          ),
    ],
  );
}

Widget _field(SceneContext context, {double width = 280}) => SizedBox(
  width: width,
  child: TextField(
    key: targetKey,
    controller: TextEditingController(text: _text),
    contextMenuBuilder: _toolbarBuilder,
  ),
);

Scene _scene(
  String name, {
  required List<Part> parts,
  required SceneDrive drive,
  Size size = const Size(320, 200),
  List<String> themes = const <String>['light'],
  String? clipboard = 'Clipboard text',
  bool ios = false,
  Map<String, Object>? tolerance,
}) {
  return Scene(
    id: 'text_selection/$name',
    size: size,
    platforms: ios ? const <String>['ios'] : const <String>['android'],
    platformBound: true,
    notes: ios ? const <String>[_iosNote] : const <String>[_androidNote],
    tolerance: tolerance,
    themes: themes,
    clipboard: clipboard,
    parts: parts,
    drive: drive,
    builder: (SceneContext context) {
      _platformMagnifierConfiguration();
      return _field(context, width: size.width - 40);
    },
  );
}

/// TextMagnifier.adaptiveMagnifierConfiguration is a static field, so the
/// platform of the first capture that reads it fixes its
/// shouldDisplayHandlesInMagnifier (material_ui magnifier.dart:44-45). After an
/// ios scene the handles would then lie inside the lens on android as well,
/// which an android app never shows (widgets/text_selection.dart:1199-1203).
/// It is made again here for the platform of the capture, as the field's
/// initializer makes it; the builder stays the package's.
void _platformMagnifierConfiguration() {
  TextMagnifier.adaptiveMagnifierConfiguration = TextMagnifierConfiguration(
    shouldDisplayHandlesInMagnifier:
        defaultTargetPlatform == TargetPlatform.iOS,
    magnifierBuilder:
        TextMagnifier.adaptiveMagnifierConfiguration.magnifierBuilder,
  );
}

/// The magnified line in the lens of the Material magnifier: as wide as the
/// lens, 1.25 lines high, centred in it, its baseline the line's baseline
/// magnified 1.25 times about the lens centre. The lens magnifies the point
/// below its centre at which the line's middle lies by Magnifier._magnification
/// (material_ui magnifier.dart:375, 438-441), so the line's glyphs are drawn
/// there; the Qt side declares the same box.
(Rect, double?)? _lensText(Element magnifier, RenderBox scene) {
  const double scale = 1.25;
  final RenderBox lens = magnifier.renderObject! as RenderBox;
  final Rect rect = MatrixUtils.transformRect(
    lens.getTransformTo(scene),
    Offset.zero & lens.size,
  );
  final RenderEditable editable = renderBelow<RenderEditable>(
    _editable.evaluate().single,
  )!;
  final double line = editable.preferredLineHeight;
  // The render object's own answer; it may only be asked for through this
  // method outside of layout.
  // ignore: invalid_use_of_protected_member
  final double baseline = editable.computeDistanceToActualBaseline(
    TextBaseline.alphabetic,
  );
  final double middle = rect.center.dy;
  return (
    Rect.fromLTWH(
      rect.left,
      middle - line * scale / 2,
      rect.width,
      line * scale,
    ),
    middle + (baseline - line / 2) * scale,
  );
}

/// The line of text in the lens of cupertino_ui's magnifier: as wide as the
/// lens, one line high, its baseline the line's. The lens shows the scene at
/// the size it has (magnificationScale 1, cupertino_ui magnifier.dart:274),
/// moved by the focal point's offset (framework widgets/magnifier.dart:632-641),
/// so the line lies that much above or below its place in the field; the Qt
/// side declares the same box.
(Rect, double?)? _cupertinoLensText(Element magnifier, RenderBox scene) {
  final RawMagnifier raw = magnifier.widget as RawMagnifier;
  final RenderBox lens = magnifier.renderObject! as RenderBox;
  final Rect rect = MatrixUtils.transformRect(
    lens.getTransformTo(scene),
    Offset.zero & lens.size,
  );
  final RenderEditable editable = renderBelow<RenderEditable>(
    _editable.evaluate().single,
  )!;
  // ignore: invalid_use_of_protected_member
  final double baseline = editable.computeDistanceToActualBaseline(
    TextBaseline.alphabetic,
  );
  final double top =
      MatrixUtils.transformPoint(
        editable.getTransformTo(scene),
        Offset.zero,
      ).dy -
      raw.focalPointOffset.dy;
  return (
    Rect.fromLTWH(rect.left, top, rect.width, editable.preferredLineHeight),
    top + baseline,
  );
}

Future<void> _collapsedToolbar(SceneDriver driver) async {
  await _tapCollapsed(driver);
  await driver.tester.tap(_handles);
}

final List<Scene> textSelectionScenes = <Scene>[
  _scene(
    'toolbar_collapsed',
    themes: const <String>['light', 'dark'],
    parts: _toolbarParts(),
    drive: _collapsedToolbar,
  ),
  _scene(
    'toolbar_collapsed_empty_clipboard',
    clipboard: null,
    parts: _toolbarParts(),
    drive: _collapsedToolbar,
  ),
  _scene(
    'toolbar_selection',
    themes: const <String>['light', 'dark'],
    parts: <Part>[
      ..._toolbarParts(),
      Part.surface('selection', _editable, selectionRect),
    ],
    drive: _selectWord,
  ),
  // The same selection in a narrower scene: the buttons do not fit and the
  // last ones move behind the "more" button.
  _scene(
    'toolbar_overflow',
    size: const Size(280, 200),
    parts: <Part>[
      ..._toolbarParts(),
      Part.surface('selection', _editable, selectionRect),
    ],
    drive: _selectWord,
  ),
  _scene(
    'handles_collapsed',
    themes: const <String>['light', 'dark'],
    parts: <Part>[
      Part.surface('handle', _handles, _drop),
      Part.text('input', _editable),
    ],
    drive: _tapCollapsed,
  ),
  _scene(
    'handles_selection',
    themes: const <String>['light', 'dark'],
    parts: <Part>[
      Part.surface('handle_start', _handle(0), _drop),
      Part.surface('handle_end', _handle(1), _drop),
      Part.surface('selection', _editable, selectionRect),
      Part.text('input', _editable),
    ],
    drive: (SceneDriver driver) async {
      await _selectWord(driver);
      // The long press shows the toolbar too; this scene is about the
      // handles, so it is put away again (the handles stay).
      driver.tester.state<EditableTextState>(_editable).hideToolbar(false);
    },
  ),
  _scene(
    'magnifier',
    parts: <Part>[
      Part.surface('container', find.byType(Magnifier)).orAbsent(),
      Part.computed(
        'lens_text',
        PartKind.text,
        find.byType(Magnifier),
        _lensText,
      ).orAbsent(),
      Part.surface('handle', _handles, _drop),
    ],
    drive: (SceneDriver driver) async {
      await _tapCollapsed(driver);
      final TestGesture drag = await driver.press(
        driver.tester.getCenter(_handles),
      );
      await driver.tester.pump();
      // Past the pan slop of a touch pointer (36 px) in small steps, on to
      // 48 px left of where the pointer went down, and held there.
      for (var step = 0; step < 8; step++) {
        await drag.moveBy(const Offset(-6, 0));
        await driver.tester.pump();
      }
    },
  ),
  // handles_selection on ios: a double tap selects the second word, with the
  // Cupertino handles (a long press gives a cursor in an editable field on
  // ios); the toolbar is put away again. The port's knobs are the native
  // 16.7 pt, not the 12 of cupertino_ui, and have the cursor's color, not
  // systemBlue (decision 0024): the handles are no parts here, and their
  // pixels are let through with a reason.
  _scene(
    'cupertino_handles_selection',
    ios: true,
    tolerance: const <String, Object>{
      'max_ratio': 0.01,
      'reason':
          'knob 16.7 and the cursor\'s color, native (decision 0024): the '
          'handles of the port are larger than the 12 of cupertino_ui '
          '(text_selection.dart:17-19) and have the field\'s primary, where '
          'cupertino_ui\'s are systemBlue (theme.dart:23-35, '
          'colors.dart:135-141), so their pixels differ; they are not compared '
          'as parts',
    },
    parts: <Part>[
      Part.surface('selection', _editable, selectionRect),
      Part.text('input', _editable),
    ],
    drive: (SceneDriver driver) async {
      final Offset word = _wordCenter(driver.tester);
      await driver.tester.tapAt(word);
      await driver.tester.pump(const Duration(milliseconds: 50));
      await driver.tester.tapAt(word);
      await driver.settle();
      driver.tester.state<EditableTextState>(_editable).hideToolbar(false);
    },
  ),
  // magnifier on ios: the collapsed handle, drawn as nothing, pressed in its
  // middle and dragged 48 px to the left in steps of 6, the finger held; the
  // lens comes in 150 ms (cupertino_ui magnifier.dart:329), so the scene
  // waits past that. `container` is the lens without its shadow, `lens_text`
  // the line in it, so that its letters are checked by coverage, not by pixels.
  _scene(
    'cupertino_magnifier',
    ios: true,
    parts: <Part>[
      Part.surface('container', find.byType(RawMagnifier)).orAbsent(),
      Part.computed(
        'lens_text',
        PartKind.text,
        find.byType(RawMagnifier),
        _cupertinoLensText,
      ).orAbsent(),
      Part.text('input', _editable),
    ],
    drive: (SceneDriver driver) async {
      await _tapCollapsed(driver);
      final TestGesture drag = await driver.press(
        driver.tester.getCenter(_cupertinoCollapsedHandle),
      );
      await driver.tester.pump();
      for (var step = 0; step < 8; step++) {
        await drag.moveBy(const Offset(-6, 0));
        await driver.tester.pump();
      }
      await driver.tester.pump(const Duration(milliseconds: 200));
    },
  ),
];

/// The package's Material context menu of the desktop,
/// DesktopTextSelectionToolbar: what the adaptive toolbar builds on linux and
/// windows (lib/src/adaptive_text_selection_toolbar.dart:329-332), opened by
/// a secondary click on the selected word. macos gets the Cupertino one.
///
/// Captured with the platform `linux`. Its buttons are 28 high there: the
/// 36 of their minimum size less the compact density of desktop platforms.
final Scene desktopToolbarScene = Scene(
  id: 'text_selection/desktop_toolbar',
  size: const Size(320, 280),
  alignment: Alignment.topCenter,
  platforms: const <String>['linux'],
  platformBound: true,
  notes: const <String>[_linuxNote],
  clipboard: 'Clipboard text',
  parts: <Part>[
    Part.surface(
      'container',
      inside(
        find.byType(DesktopTextSelectionToolbar),
        find.byType(Material),
      ).first,
    ),
    for (int i = 0; i < 4; i++) ...<Part>[
      Part.surface(
        'button_$i',
        materialOf(find.byType(DesktopTextSelectionToolbarButton).at(i)),
      ),
      Part.text(
        'label_$i',
        find.byType(DesktopTextSelectionToolbarButton).at(i),
      ),
    ],
    Part.surface('selection', _editable, selectionRect),
  ],
  drive: (SceneDriver driver) async {
    final WidgetTester tester = driver.tester;
    // A double click selects the word, a secondary click opens the menu.
    final Offset word = _wordCenter(tester);
    for (var click = 0; click < 2; click++) {
      final TestGesture mouse = await tester.startGesture(
        word,
        kind: PointerDeviceKind.mouse,
      );
      await mouse.up();
      await tester.pump(const Duration(milliseconds: 50));
    }
    await driver.settle();
    final TestGesture secondary = await tester.startGesture(
      word,
      kind: PointerDeviceKind.mouse,
      buttons: kSecondaryMouseButton,
    );
    await secondary.up();
    await secondary.removePointer();
  },
  builder: (SceneContext context) =>
      Padding(padding: const EdgeInsets.only(top: 24), child: _field(context)),
);
