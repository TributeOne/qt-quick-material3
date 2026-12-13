// The scroll bar over a list of 100 x 200 with a content of 600, at 100, which
// has nothing on it but the bar. It stays (thumbVisibility). `thumb` is the
// thumb as it is painted: the scroll bar is a painter without boxes, so the
// part is read from what the painter draws.
//
// In the states past an end the list stands still there: a drag would end at a
// place that depends on the friction of the platform.
//
// In the state `mouse` a mouse moves on the thumb once the bar is there: it fades
// in also where it stays, and is hovered only after that. A drag is not
// captured: the touch of the states `pressed-` goes down with the first frame,
// when there is no bar yet to take it.

import 'package:flutter/gestures.dart';
import 'package:flutter_test/flutter_test.dart';
import 'package:material_ui/material_ui.dart';

import '../scene.dart';

const Size _size = Size(100, 200);

/// The rectangle the painter of a scroll bar draws its thumb in: the last one
/// of its calls, after the track and the track's border.
Rect? _thumb(Rect rect, Element element, RenderBox scene) =>
    _painted(element, rect, (List<Object?> shapes) => shapes.last);

/// The track, which is drawn first.
Rect? _track(Rect rect, Element element, RenderBox scene) =>
    _painted(element, rect, (List<Object?> shapes) => shapes.first);

Rect _painted(
  Element element,
  Rect rect,
  Object? Function(List<Object?> shapes) choose,
) {
  ScrollbarPainter? painter;
  void visit(Element child) {
    if (child.widget case CustomPaint(
      foregroundPainter: final ScrollbarPainter found,
    )) {
      painter ??= found;
    }
    child.visitChildren(visit);
  }

  visit(element);
  final canvas = TestRecordingCanvas();
  painter!.paint(canvas, rect.size);
  final Object? shape = choose(<Object?>[
    for (final RecordedInvocation call in canvas.invocations)
      call.invocation.positionalArguments.first,
  ]);
  return (shape is RRect ? shape.outerRect : shape! as Rect).shift(
    rect.topLeft,
  );
}

Future<void> _mouseOnThumb(SceneDriver driver) async {
  await driver.settle();
  if (driver.state != 'mouse') {
    return;
  }
  final Finder spot = find.byKey(_spotKey);
  await driver.hover(spot);
  // the bar looks where the mouse is when it moves, not when it appears
  await driver.tester.sendEventToBinding(
    PointerHoverEvent(
      kind: PointerDeviceKind.mouse,
      device: 1,
      position: driver.tester.getCenter(spot),
    ),
  );
}

/// Where the mouse goes: a spot on the thumb that takes nothing itself.
const Key _spotKey = ValueKey<String>('spot');

class _WithSpot extends StatelessWidget {
  const _WithSpot(this.list);

  final Widget list;

  @override
  Widget build(BuildContext context) => Stack(
    children: <Widget>[
      list,
      const Positioned(
        right: 4,
        top: 50,
        width: 2,
        height: 2,
        child: IgnorePointer(child: SizedBox.expand(key: _spotKey)),
      ),
    ],
  );
}

/// A list that can be past its ends and stays there.
class _NoSpring extends ScrollPhysics {
  const _NoSpring({super.parent});

  @override
  _NoSpring applyTo(ScrollPhysics? ancestor) =>
      _NoSpring(parent: buildParent(ancestor));

  @override
  double applyBoundaryConditions(ScrollMetrics position, double value) => 0;

  @override
  Simulation? createBallisticSimulation(
    ScrollMetrics position,
    double velocity,
  ) => null;
}

class _List extends StatefulWidget {
  const _List({
    required this.place,
    this.track = false,
    this.axis = Axis.vertical,
  });

  final double place;
  final bool track;
  final Axis axis;

  @override
  State<_List> createState() => _ListState();
}

class _ListState extends State<_List> {
  late final ScrollController _controller = ScrollController(
    initialScrollOffset: widget.place,
  );

  @override
  void dispose() {
    _controller.dispose();
    super.dispose();
  }

  @override
  Widget build(BuildContext context) => SizedBox.fromSize(
    key: targetKey,
    size: widget.axis == Axis.vertical ? _size : _size.flipped,
    child: ScrollConfiguration(
      behavior: const MaterialScrollBehavior().copyWith(scrollbars: false),
      child: Scrollbar(
        controller: _controller,
        thumbVisibility: true,
        trackVisibility: widget.track,
        child: ListView(
          controller: _controller,
          physics: const _NoSpring(),
          scrollDirection: widget.axis,
          children: const <Widget>[SizedBox(width: 600, height: 600)],
        ),
      ),
    ),
  );
}

final List<Scene> scrollbarScenes = <Scene>[
  Scene(
    id: 'scrollbar/list',
    size: _size,
    states: const <String>['enabled', 'past_start', 'past_end'],
    platforms: const <String>['ios', 'macos', 'android'],
    parts: <Part>[Part.surface('thumb', find.byKey(targetKey), _thumb)],
    builder: (SceneContext context) => _List(
      place: switch (context.state) {
        'past_start' => -20,
        'past_end' => 430,
        _ => 100,
      },
    ),
  ),
  Scene(
    id: 'scrollbar/hover',
    size: _size,
    states: const <String>['mouse'],
    platforms: const <String>['macos'],
    drive: _mouseOnThumb,
    parts: <Part>[Part.surface('thumb', find.byKey(targetKey), _thumb)],
    builder: (SceneContext context) => const _WithSpot(_List(place: 100)),
  ),
  Scene(
    id: 'scrollbar/track',
    size: _size,
    states: const <String>['enabled', 'mouse'],
    platforms: const <String>['macos'],
    drive: _mouseOnThumb,
    parts: <Part>[
      Part.surface('thumb', find.byKey(targetKey), _thumb),
      Part.surface('track', find.byKey(targetKey), _track),
    ],
    builder: (SceneContext context) =>
        const _WithSpot(_List(place: 100, track: true)),
  ),
  Scene(
    id: 'scrollbar/horizontal',
    size: _size.flipped,
    platforms: const <String>['ios', 'macos', 'android'],
    parts: <Part>[Part.surface('thumb', find.byKey(targetKey), _thumb)],
    builder: (SceneContext context) =>
        const _List(place: 100, axis: Axis.horizontal),
  ),
];
