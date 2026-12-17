// The description of one scene: what is built, which captures exist and which
// parts are measured. A scene file under lib/scenes/ only fills this in.

import 'package:flutter_test/flutter_test.dart';
import 'package:material_ui/material_ui.dart';

/// The default logical size of a scene.
const Size defaultSceneSize = Size(240, 120);

/// The kinds of parts a measure file knows.
enum PartKind { surface, text, icon }

/// The key a scene puts on the widget that stands for the part [name].
Key partKey(String name) => ValueKey<String>('part:$name');

/// The key of the widget that receives hover, focus and pointer input.
const Key targetKey = ValueKey<String>('target');

/// The note of a scene that was cut to one platform after a capture on all
/// three (GOLDEN_EVERY_PLATFORM) showed no difference.
const String identicalOnEveryPlatform =
    'one platform: picture and parts were identical on ios, macos and android '
    'with SDK 3.47.9 and package 1.13.0';

/// The time point of a state: the four digits a state name may end in
/// (`pressed-0150`, `open-0100`), in milliseconds; null for a settled state.
int? timeOf(String state) {
  final RegExpMatch? match = RegExp(r'-(\d{4})$').firstMatch(state);
  return match == null ? null : int.parse(match.group(1)!);
}

/// Finds what [matching] finds below (or at) the widget [of] finds: the
/// label, icon or Material inside a component.
Finder inside(Finder of, Finder matching) =>
    find.descendant(of: of, matching: matching, matchRoot: true);

/// The Material a button-like component paints itself on.
Finder materialOf(Finder of) => inside(of, find.byType(Material));

/// Changes a measured rect, for parts that are painted inside a larger box
/// (an underline at the bottom of a container, a text selection).
///
/// [rect] is the box of the found [element] in the scene, [scene] the render
/// box rects are relative to. Returning null leaves the part out of this
/// capture: it is not painted in this state or on this platform.
typedef RectAdjust = Rect? Function(
  Rect rect,
  Element element,
  RenderBox scene,
);

/// Computes a part that no single box gives (the magnified line in the lens
/// of a magnifier): its rect and, for a line of text, its baseline, both in
/// the coordinates of [scene]. [element] is what the part's finder found.
/// Returning null leaves the part out of this capture.
typedef PartCompute = (Rect, double?)? Function(
  Element element,
  RenderBox scene,
);

/// The first render object of type [T] at or below [root].
T? renderBelow<T extends RenderObject>(Element root) {
  T? found;
  void visit(Element element) {
    if (found != null) {
      return;
    }
    final RenderObject? object = element.renderObject;
    if (element is RenderObjectElement && object is T) {
      found = object;
      return;
    }
    element.visitChildren(visit);
  }

  visit(root);
  return found;
}

/// One measured part of a scene.
///
/// The name is shared with the Qt side, which has to deliver a part of the
/// same name. Without a [finder] the part is the widget keyed [partKey].
class Part {
  Part(
    this.name,
    this.kind, [
    Finder? finder,
    this.adjust,
    this.states,
    this.optional = false,
    this.compute,
  ]) : finder = finder ?? find.byKey(partKey(name));

  /// A painted box: the Material, ink or decoration itself, never a larger
  /// tap target (that one is a part of its own, see [Part.tapTarget]).
  Part.surface(String name, [Finder? finder, RectAdjust? adjust])
    : this(name, PartKind.surface, finder, adjust);

  /// A line of text; measured as its layout box plus the first alphabetic
  /// baseline. The finder may name any widget around the line.
  Part.text(String name, [Finder? finder]) : this(name, PartKind.text, finder);

  /// An icon; measured as the box of its glyph, a square of the icon's size.
  Part.icon(String name, [Finder? finder]) : this(name, PartKind.icon, finder);

  /// The box that takes the pointer where it is larger than what is painted:
  /// the outer box of the component [of] finds (default: the target), which
  /// includes the padding up to the minimum interactive size.
  Part.tapTarget([Finder? of])
    : this('tap_target', PartKind.surface, of ?? find.byKey(targetKey));

  /// A part measured by [compute] instead of the box of the widget [finder]
  /// finds; the finder still has to find exactly one widget.
  Part.computed(String name, PartKind kind, Finder finder, PartCompute compute)
    : this(name, kind, finder, null, null, false, compute);

  /// The same part, present only in [states] (an error text, for example).
  Part only(Set<String> states) =>
      Part(name, kind, finder, adjust, states, optional, compute);

  /// The same part, left out of a capture in which its finder finds nothing
  /// (the fifth button of a toolbar that has four).
  Part orAbsent() => Part(name, kind, finder, adjust, states, true, compute);

  final String name;
  final PartKind kind;
  final Finder finder;
  final RectAdjust? adjust;

  /// The states the part exists in; null for all.
  final Set<String>? states;

  /// Whether the part may be missing from the widget tree.
  final bool optional;

  /// Measures the part in place of the found widget's box; null for that box.
  final PartCompute? compute;
}

/// What a scene builder gets to know about the capture it builds for.
class SceneContext {
  const SceneContext({
    required this.state,
    required this.platform,
    required this.themeName,
    required this.theme,
  });

  /// The state axis, e.g. `enabled`, `pressed-0150`, `selected`.
  final String state;

  /// `ios`, `macos`, `android` or `linux`.
  final String platform;

  /// `light` or `dark`.
  final String themeName;

  /// The theme as widgets see it through Theme.of (localized: its text
  /// styles carry the geometry of the type scale).
  final ThemeData theme;

  ColorScheme get colors => theme.colorScheme;
  TextTheme get text => theme.textTheme;

  /// Whether the component is to be built without its callbacks.
  bool get disabled => state == 'disabled';

  /// Whether the component is to be built selected (checked, switched on).
  bool get selected => state == 'selected';

  /// Whether the component is to be built in its error state.
  bool get error => state == 'error';

  /// The time point of the state in milliseconds, null for a settled state.
  int? get time => timeOf(state);
}

typedef SceneBuilder = Widget Function(SceneContext context);

/// What a scene may do to reach a state of its own after it was built (the
/// harness handles `hovered`, `focused`, `hovered_focused`, `pressed-` and
/// `released-` itself).
abstract interface class SceneDriver {
  /// The state being captured.
  String get state;

  /// Pumps until every animation has ended.
  Future<void> settle();

  /// Puts a mouse pointer on the center of [target] and leaves it there.
  Future<void> hover(Finder target);

  /// Puts a touch pointer down at [position] and returns it; it may be moved
  /// and stays down for the capture unless the scene lifts it.
  Future<TestGesture> press(Offset position);

  /// For gestures the helpers above do not cover (a tap, a long press).
  WidgetTester get tester;
}

typedef SceneDrive = Future<void> Function(SceneDriver driver);

/// Runs [onStart] once, right after the first frame of the scene: the way a
/// scene opens a dialog, a menu or a snack bar at t = 0. The route or
/// animation it starts gets its first frame from the harness.
class AtStart extends StatefulWidget {
  const AtStart({
    super.key,
    required this.onStart,
    this.child = const SizedBox.shrink(),
  });

  final void Function(BuildContext context) onStart;
  final Widget child;

  @override
  State<AtStart> createState() => _AtStartState();
}

class _AtStartState extends State<AtStart> {
  @override
  void initState() {
    super.initState();
    WidgetsBinding.instance.addPostFrameCallback((Duration timeStamp) {
      if (mounted) {
        widget.onStart(context);
      }
    });
  }

  @override
  Widget build(BuildContext context) => widget.child;
}

/// One scene: a small widget tree on a box of [size], captured once per
/// declared state, platform and theme.
class Scene {
  Scene({
    required this.id,
    required this.builder,
    required this.parts,
    this.size = defaultSceneSize,
    this.states = const <String>['enabled'],
    this.platforms = const <String>['ios', 'macos'],
    this.themes = const <String>['light', 'dark'],
    this.alignment = Alignment.center,
    Finder? target,
    this.focusTarget,
    this.pressAt,
    this.pressDelay,
    this.drive,
    this.clipboard,
    this.platformBound = false,
    this.tolerance,
    this.notes = const <String>[],
  }) : target = target ?? find.byKey(targetKey),
       assert(RegExp(r'^[a-z0-9_]+/[a-z0-9_]+$').hasMatch(id), 'scene id $id'),
       assert(
         tolerance == null || tolerance['reason'] is String,
         'a tolerance needs a reason',
       );

  /// `<component>/<scene>` in lower snake case.
  final String id;

  final Size size;
  final List<String> states;
  final List<String> platforms;
  final List<String> themes;

  /// Where the built widget sits in the scene box.
  final Alignment alignment;

  final SceneBuilder builder;
  final List<Part> parts;

  /// The widget hovered, focused or pressed by the interactive states.
  final Finder target;

  /// The widget the tab key has to reach in the `focused` state, where that
  /// is not the [target] (a scene with several focusable widgets).
  final Finder? focusTarget;

  /// Where the touch of the `pressed-` and `released-` states goes down, in
  /// logical pixels from the top left corner of the [target]; null for its
  /// center.
  final Offset? pressAt;

  /// How long the touch of the `pressed-` and `released-` states is held before
  /// the [target] takes it for a press, where another gesture competes with its
  /// tap (a drag, say); null where it does so at once.
  final Duration? pressDelay;

  /// Drives the scene into states of its own that building alone does not
  /// reach (an open menu with one item hovered). Called for every state the
  /// harness does not drive itself, before the final pumps.
  final SceneDrive? drive;

  /// The text on the system clipboard while the scene is captured; null for
  /// an empty clipboard. The harness answers the clipboard channel itself, so
  /// what a text field offers to paste never depends on the machine.
  final String? clipboard;

  /// Whether the scene exists on its declared platforms only, because what
  /// it shows is not built on the others. Such a scene is left out of the
  /// capture on every platform (GOLDEN_EVERY_PLATFORM).
  final bool platformBound;

  /// Overrides of the comparison tolerances, with a `reason` string.
  final Map<String, Object>? tolerance;

  /// Remarks that end up in index.json.
  final List<String> notes;

  String get component => id.split('/').first;
  String get name => id.split('/').last;
}
