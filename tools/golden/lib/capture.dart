// Builds one scene for one state, platform and theme, drives it into the
// state, and returns the picture and the measures.
//
// Runs under the test binding (headless, fake clock, software rendering).

import 'dart:io';
import 'dart:ui' as ui;

import 'package:flutter/foundation.dart';
import 'package:flutter/gestures.dart';
import 'package:flutter/rendering.dart';
import 'package:flutter/services.dart';
import 'package:flutter_test/flutter_test.dart';
import 'package:material_ui/material_ui.dart';

import 'scene.dart';

/// Device pixel ratio of every capture: 3, the one ratio at which the test
/// engine's shadows fit the rest of the picture. The engine draws a shadow
/// with the pixel ratio of its own view metrics, which the test program fixes
/// at 3 and which the ratio set on the test view does not change (see
/// "Pixel ratio" in the README). The define GOLDEN_DPR overrides it for a
/// trial into a local folder; the reference is always made with the default.
const double capturePixelRatio = _pixelRatio * 1.0;
const int _pixelRatio = int.fromEnvironment('GOLDEN_DPR', defaultValue: 3);

/// The pointer is lifted this long after it went down in `released-<ms>`.
const Duration releaseAfter = Duration(milliseconds: 200);

/// Note added to the index for scenes whose android captures show a splash.
const String androidSplashNote =
    'android: splashFactory forced to InkRipple (documented deviation of the port)';

/// Which font files the captures are set in.
enum FontMode {
  /// Roboto on every platform, through ThemeData(fontFamily: 'Roboto').
  roboto,

  /// The Mac's system font for ios and macos, registered under the family
  /// names the package's typography asks for. Local use only.
  system,
}

const Key _sceneKey = ValueKey<String>('scene');

const Map<String, TargetPlatform> _platforms = <String, TargetPlatform>{
  'ios': TargetPlatform.iOS,
  'macos': TargetPlatform.macOS,
  'android': TargetPlatform.android,
  'linux': TargetPlatform.linux,
};

/// The family names of Typography.blackCupertino / whiteCupertino (iOS) and
/// blackRedwoodCity / whiteRedwoodCity (macOS) in typography.dart.
const List<String> _appleFamilies = <String>[
  'CupertinoSystemDisplay',
  'CupertinoSystemText',
  '.AppleSystemUIFont',
];

const String _systemFontFile = '/System/Library/Fonts/SFNS.ttf';

Future<ByteData> _fontBytes(String path) async =>
    ByteData.sublistView(await File(path).readAsBytes());

/// Registers the fonts. The test engine starts with asset fonts disabled and
/// a box font as the default, so every family used has to be loaded here.
///
/// [fontsDirectory] holds the Roboto files, [iconFont] is the icon font file.
Future<void> loadFonts(
  String fontsDirectory,
  String iconFont,
  FontMode mode,
) async {
  final roboto = FontLoader('Roboto')
    ..addFont(_fontBytes('$fontsDirectory/Roboto-Regular.ttf'))
    ..addFont(_fontBytes('$fontsDirectory/Roboto-Medium.ttf'));
  await roboto.load();
  final icons = FontLoader('MaterialIcons')..addFont(_fontBytes(iconFont));
  await icons.load();
  if (mode == FontMode.system) {
    for (final String family in _appleFamilies) {
      final loader = FontLoader(family)..addFont(_fontBytes(_systemFontFile));
      await loader.load();
    }
  }
}

bool _showsSplash(String state) =>
    state.startsWith('pressed-') || state.startsWith('released-');

/// Whether the android captures of [scene] get the InkRipple splash factory.
bool forcesAndroidRipple(Scene scene) =>
    scene.platforms.contains('android') && scene.states.any(_showsSplash);

/// The theme of a capture: what an app gets from ThemeData(), with the
/// platform named and, in Roboto mode, the font family overridden (the Qt
/// side sets its font through the equivalent theme override).
ThemeData buildTheme({
  required String platform,
  required String themeName,
  required String state,
  required FontMode font,
}) {
  final bool apple = platform == 'ios' || platform == 'macos';
  return ThemeData(
    platform: _platforms[platform],
    brightness: themeName == 'dark' ? Brightness.dark : null,
    fontFamily: font == FontMode.system && apple ? null : 'Roboto',
    // The package gives android InkSparkle; the port draws InkRipple on every
    // platform, so the splash captures use it there too.
    splashFactory: platform == 'android' && _showsSplash(state)
        ? InkRipple.splashFactory
        : null,
  );
}

/// The result of one capture.
class Capture {
  const Capture(this.png, this.parts);

  final Uint8List png;

  /// Part name to its measure entry, in the order the scene declares them.
  final Map<String, Map<String, Object>> parts;
}

/// Rounds to three decimals; whole numbers are written without a fraction.
num measure(double value) {
  final double rounded = (value * 1000).roundToDouble() / 1000;
  return rounded == rounded.truncateToDouble() ? rounded.toInt() : rounded;
}

/// Frames pumped for a state without a time suffix: long enough for every
/// implicit animation, and twice so that an animation started by the end of
/// another one ends too.
const Duration _settle = Duration(seconds: 1);

/// Lets a held touch grow [held] old. One pump draws one frame, at its end, and
/// an animation starts with the first frame it is drawn in. So where the press
/// counts only after a while ([Scene.pressDelay]), a frame is drawn at that
/// moment, or the animation would begin in the captured picture.
Future<void> _pumpHeld(WidgetTester tester, Scene scene, Duration held) async {
  final Duration? delay = scene.pressDelay;
  if (delay == null || held <= delay) {
    await tester.pump(held);
    return;
  }
  await tester.pump(delay);
  await tester.pump(held - delay);
}

Future<void> _pumpSettled(WidgetTester tester) async {
  await tester.pump();
  await tester.pump(_settle);
  await tester.pump(_settle);
}

class _Driver implements SceneDriver {
  _Driver(this.tester, this.state);

  @override
  final WidgetTester tester;
  TestGesture? mouse;

  @override
  final String state;

  @override
  Future<void> settle() => _pumpSettled(tester);

  @override
  Future<void> hover(Finder target) async {
    mouse ??= await tester.createGesture(kind: PointerDeviceKind.mouse);
    await mouse!.addPointer(location: tester.getCenter(target));
  }

  /// The pointers the scene put down; lifted when the capture is done.
  final List<TestGesture> held = <TestGesture>[];

  @override
  Future<TestGesture> press(Offset position) async {
    final TestGesture gesture = await tester.startGesture(position);
    held.add(gesture);
    return gesture;
  }
}

bool _isInside(BuildContext? context, Element target) {
  var inside = context == target;
  context?.visitAncestorElements((Element ancestor) {
    inside = inside || ancestor == target;
    return !inside;
  });
  return inside;
}

/// The render box a text part is measured by: the first paragraph or
/// editable line at or below [root].
RenderBox? _textBox(Element root) =>
    renderBelow<RenderParagraph>(root) ?? renderBelow<RenderEditable>(root);

/// Puts a mouse pointer on the center of the scene's target and returns it.
Future<TestGesture> _hover(WidgetTester tester, Scene scene) async {
  final TestGesture mouse = await tester.createGesture(
    kind: PointerDeviceKind.mouse,
  );
  await mouse.addPointer(location: tester.getCenter(scene.target));
  // A slider looks where the mouse is when it moves, not when it appears.
  await mouse.moveTo(tester.getCenter(scene.target));
  return mouse;
}

/// Gives the scene's focus target the keyboard focus with the tab key.
Future<void> _focus(WidgetTester tester, Scene scene) async {
  // Keyboard focus: the highlight shows only in the traditional mode,
  // which mobile platforms do not start in.
  FocusManager.instance.highlightStrategy =
      FocusHighlightStrategy.alwaysTraditional;
  final Element target = (scene.focusTarget ?? scene.target).evaluate().single;
  for (
    var presses = 0;
    presses < 16 && !_isInside(primaryFocus?.context, target);
    presses++
  ) {
    await tester.sendKeyEvent(LogicalKeyboardKey.tab);
    await tester.pump();
  }
  if (!_isInside(primaryFocus?.context, target)) {
    fail('${scene.id}: the tab key did not reach the focus target');
  }
}

/// Where the touch of `pressed-` and `released-` goes down: the center of
/// the target, or the scene's press point measured from its top left corner.
Offset _pressPoint(WidgetTester tester, Scene scene) {
  final Offset? at = scene.pressAt;
  if (at == null) {
    return tester.getCenter(scene.target);
  }
  final Rect target = tester.getRect(scene.target);
  if (!(Offset.zero & target.size).contains(at)) {
    fail('${scene.id}: the press point $at is outside the target $target');
  }
  return target.topLeft + at;
}

Future<Capture> capture(
  WidgetTester tester,
  Scene scene, {
  required String state,
  required String platform,
  required String themeName,
  required FontMode font,
}) async {
  final ThemeData theme = buildTheme(
    platform: platform,
    themeName: themeName,
    state: state,
    font: font,
  );
  final int? time = timeOf(state);

  // The test binding replaces shadows by outlines; captures want the real ones.
  final bool shadowsDisabled = debugDisableShadows;
  debugDisableShadows = false;
  // Some widgets read the platform directly instead of from the theme.
  debugDefaultTargetPlatformOverride = _platforms[platform];
  // A defined blink phase: the cursor of a focused text field is always
  // painted, fully opaque.
  EditableText.debugDeterministicCursor = true;
  // A clipboard of the scene's choosing instead of none at all.
  tester.binding.defaultBinaryMessenger.setMockMethodCallHandler(
    SystemChannels.platform,
    (MethodCall call) async {
      return switch (call.method) {
        'Clipboard.hasStrings' => <String, Object?>{
          'value': scene.clipboard?.isNotEmpty ?? false,
        },
        'Clipboard.getData' =>
          scene.clipboard == null
              ? null
              : <String, Object?>{'text': scene.clipboard},
        _ => null,
      };
    },
  );
  tester.view.devicePixelRatio = capturePixelRatio;
  tester.view.physicalSize = scene.size * capturePixelRatio;

  TestGesture? held;
  TestGesture? mouse;
  final driver = _Driver(tester, state);
  try {
    await tester.pumpWidget(
      MaterialApp(
        debugShowCheckedModeBanner: false,
        theme: theme,
        // The boundary sits above the Navigator and its Overlay, so routes,
        // barriers and popups are part of the picture. The view has the size
        // of the scene, so the boundary is the scene box.
        builder: (BuildContext context, Widget? child) =>
            RepaintBoundary(key: _sceneKey, child: child),
        home: Material(
          color: theme.colorScheme.surface,
          child: Align(
            alignment: scene.alignment,
            // Theme.of gives the localized theme, the one whose text styles
            // carry the sizes of the type scale.
            child: Builder(
              builder: (BuildContext context) => scene.builder(
                SceneContext(
                  state: state,
                  platform: platform,
                  themeName: themeName,
                  theme: Theme.of(context),
                ),
              ),
            ),
          ),
        ),
      ),
    );

    // Drive the scene into its state. States the harness does not know
    // (`disabled`, `selected`, `open-0100`, ...) are built by the scene.
    if (state == 'hovered') {
      mouse = await _hover(tester, scene);
      await _pumpSettled(tester);
    } else if (state == 'focused') {
      await _focus(tester, scene);
      await _pumpSettled(tester);
    } else if (state == 'hovered_focused') {
      // Both at once: the keyboard focus first, then the mouse, as a user
      // who tabbed to the target and then moved the pointer onto it.
      await _focus(tester, scene);
      await _pumpSettled(tester);
      mouse = await _hover(tester, scene);
      await _pumpSettled(tester);
    } else if (state.startsWith('pressed-')) {
      // A touch pointer on every platform, so that no hover mixes in.
      held = await tester.startGesture(_pressPoint(tester, scene));
      await tester.pump();
      await _pumpHeld(tester, scene, Duration(milliseconds: time!));
    } else if (state.startsWith('released-')) {
      final TestGesture touch = await tester.startGesture(
        _pressPoint(tester, scene),
      );
      await tester.pump();
      await _pumpHeld(tester, scene, releaseAfter);
      await touch.up();
      await tester.pump();
      await tester.pump(Duration(milliseconds: time!));
    } else if (time != null) {
      await scene.drive?.call(driver);
      // Any other time point: the scene started what the state names while
      // it was built. An animation takes its start time from its first
      // frame, which is this zero-length one; then exactly the duration.
      await tester.pump();
      await tester.pump(Duration(milliseconds: time));
    } else {
      await scene.drive?.call(driver);
      await _pumpSettled(tester);
    }

    final RenderRepaintBoundary boundary = tester.renderObject(
      find.byKey(_sceneKey),
    );
    final Rect sceneRect = Offset.zero & scene.size;
    if (boundary.size != scene.size) {
      fail(
        '${scene.id}: the capture boundary is ${boundary.size}, not ${scene.size}',
      );
    }
    final parts = <String, Map<String, Object>>{};
    for (final Part part in scene.parts) {
      if (parts.containsKey(part.name)) {
        fail('${scene.id}: part ${part.name} is declared twice');
      }
      if (part.states != null && !part.states!.contains(state)) {
        continue;
      }
      final List<Element> elements = part.finder.evaluate().toList();
      if (elements.isEmpty && part.optional) {
        continue;
      }
      if (elements.length != 1) {
        fail(
          '${scene.id}: part ${part.name} matches ${elements.length} widgets',
        );
      }
      if (part.compute != null) {
        final (Rect, double?)? computed = part.compute!(
          elements.single,
          boundary,
        );
        if (computed == null) {
          continue;
        }
        final (Rect rect, double? baseline) = computed;
        if (rect.isEmpty || rect.intersect(sceneRect) != rect) {
          fail(
            '${scene.id}: part ${part.name} at $rect is empty or leaves the scene $sceneRect',
          );
        }
        parts[part.name] = <String, Object>{
          'kind': part.kind.name,
          'rect': <num>[
            measure(rect.left),
            measure(rect.top),
            measure(rect.width),
            measure(rect.height),
          ],
          if (baseline != null) 'baseline': measure(baseline),
        };
        continue;
      }
      final RenderBox? box = switch (part.kind) {
        PartKind.text => _textBox(elements.single),
        // The glyph of an Icon is one line of the icon font, as wide and as
        // high as the icon's size. Components may lay the Icon out in a
        // larger box (a text field stretches its prefix icon to the tap
        // target size), so the glyph box is the one that is measured.
        PartKind.icon =>
          renderBelow<RenderParagraph>(elements.single) ??
              elements.single.renderObject as RenderBox?,
        PartKind.surface => elements.single.renderObject as RenderBox?,
      };
      if (box == null) {
        fail('${scene.id}: part ${part.name} has no ${part.kind.name} box');
      }
      final Matrix4 toScene = box.getTransformTo(boundary);
      Rect rect = MatrixUtils.transformRect(toScene, Offset.zero & box.size);
      if (part.adjust != null) {
        final Rect? adjusted = part.adjust!(rect, elements.single, boundary);
        if (adjusted == null) {
          continue;
        }
        rect = adjusted;
      }
      if (time != null && rect.overlaps(sceneRect)) {
        // On its way in, a part may still be partly outside (a snack bar
        // rising from the bottom edge): what is measured is what is seen.
        rect = rect.intersect(sceneRect);
      }
      if (rect.isEmpty || rect.intersect(sceneRect) != rect) {
        fail(
          '${scene.id}: part ${part.name} at $rect is empty or leaves the scene $sceneRect',
        );
      }
      final entry = <String, Object>{
        'kind': part.kind.name,
        'rect': <num>[
          measure(rect.left),
          measure(rect.top),
          measure(rect.width),
          measure(rect.height),
        ],
      };
      // Only lines of text carry a baseline. It is the baseline as painted:
      // the distance inside the box goes through the same transform as the
      // rect, so a scale between the line and the scene (the floated label
      // of a text field) scales it too.
      final double? baseline = switch (box) {
        _ when part.kind != PartKind.text => null,
        RenderParagraph() => _firstBaseline(box),
        // The render object's own answer; it may only be asked for through
        // this method outside of layout.
        // ignore: invalid_use_of_protected_member
        RenderEditable() => box.computeDistanceToActualBaseline(
          TextBaseline.alphabetic,
        ),
        _ => null,
      };
      if (baseline != null) {
        entry['baseline'] = measure(
          MatrixUtils.transformPoint(toScene, Offset(0, baseline)).dy,
        );
      }
      parts[part.name] = entry;
    }

    final Uint8List png = (await tester.runAsync(() async {
      final ui.Image image = await boundary.toImage(
        pixelRatio: capturePixelRatio,
      );
      final ByteData? bytes = await image.toByteData(
        format: ui.ImageByteFormat.png,
      );
      image.dispose();
      return bytes!.buffer.asUint8List();
    }))!;
    return Capture(png, parts);
  } finally {
    await held?.up();
    await mouse?.removePointer();
    await driver.mouse?.removePointer();
    for (final TestGesture gesture in driver.held) {
      await gesture.up();
    }
    // Take the scene down so that its animations and timers end with it.
    await tester.pumpWidget(const SizedBox());
    await tester.pump(const Duration(seconds: 2));
    FocusManager.instance.highlightStrategy = FocusHighlightStrategy.automatic;
    tester.view.reset();
    tester.binding.defaultBinaryMessenger.setMockMethodCallHandler(
      SystemChannels.platform,
      null,
    );
    EditableText.debugDeterministicCursor = false;
    debugDefaultTargetPlatformOverride = null;
    debugDisableShadows = shadowsDisabled;
  }
}

/// The distance from the top of [paragraph] to its first alphabetic baseline.
///
/// RenderBox.getDistanceToBaseline may only be called during layout or paint,
/// so the same text is laid out once more under the same constraints.
double _firstBaseline(RenderParagraph paragraph) {
  final painter =
      TextPainter(
        text: paragraph.text,
        textAlign: paragraph.textAlign,
        textDirection: paragraph.textDirection,
        textScaler: paragraph.textScaler,
        maxLines: paragraph.maxLines,
        locale: paragraph.locale,
        strutStyle: paragraph.strutStyle,
        textWidthBasis: paragraph.textWidthBasis,
        textHeightBehavior: paragraph.textHeightBehavior,
      )..layout(
        minWidth: paragraph.constraints.minWidth,
        maxWidth: paragraph.constraints.maxWidth,
      );
  final double baseline = painter.computeDistanceToActualBaseline(
    TextBaseline.alphabetic,
  );
  painter.dispose();
  return baseline;
}
