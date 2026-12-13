// The scroll bar over a list of 100 x 200 with a content of 600, at 100, which
// has nothing on it but the bar. It stays (thumbVisibility). `thumb` is the
// thumb as it is painted: the scroll bar is a painter without boxes, so the
// part is read from what the painter draws.
//
// In the states past an end the list stands still there: a drag would end at a
// place that depends on the friction of the platform.

import 'package:flutter_test/flutter_test.dart';
import 'package:material_ui/material_ui.dart';

import '../scene.dart';

const Size _size = Size(100, 200);

/// The rectangle the painter of a scroll bar draws its thumb in: the last one
/// of its calls, after the track and the track's border.
Rect? _thumb(Rect rect, Element element, RenderBox scene) {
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
  final Object? thumb =
      canvas.invocations.last.invocation.positionalArguments.first;
  return (thumb is RRect ? thumb.outerRect : thumb! as Rect).shift(
    rect.topLeft,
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
  const _List({required this.place});

  final double place;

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
    size: _size,
    child: ScrollConfiguration(
      behavior: const MaterialScrollBehavior().copyWith(scrollbars: false),
      child: Scrollbar(
        controller: _controller,
        thumbVisibility: true,
        child: ListView(
          controller: _controller,
          physics: const _NoSpring(),
          children: const <Widget>[SizedBox(height: 600)],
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
];
