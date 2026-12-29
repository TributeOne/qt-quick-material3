// ReorderableListView (lib/src/reorderable_list.dart:83) with rows of three
// heights.
//
// `vertical`, `mirrored` (right to left) and `horizontal` are lists at rest: on
// macos every row has its handle, on ios it has none. `lifted` is the second row,
// picked up and held in its place, once its shadow has come to rest: `proxy` is
// the Material behind it, `row_1` the row in it. `dragged` is the same row held 110
// pixels further down, once the rows have made room.
//
// The rows are boxes of colors of the color scheme with a text, and the lists take
// no drags: a list that takes them holds a press back for 100 ms.

import 'package:flutter/gestures.dart';
import 'package:flutter_test/flutter_test.dart';
import 'package:material_ui/material_ui.dart';

import '../scene.dart';

const List<double> _extents = <double>[56, 72, 48, 64];

Widget _row(BuildContext context, int index, Axis axis) {
  final ColorScheme scheme = Theme.of(context).colorScheme;
  final double extent = _extents[index % _extents.length];
  return SizedBox(
    key: partKey('row_$index'),
    width: axis == Axis.horizontal ? extent + 32 : null,
    height: axis == Axis.vertical ? extent : null,
    child: Padding(
      padding: const EdgeInsets.all(4),
      child: ColoredBox(
        color: index.isEven
            ? scheme.surfaceContainerHigh
            : scheme.secondaryContainer,
        child: Align(
          alignment: AlignmentDirectional.centerStart,
          child: Padding(
            padding: const EdgeInsets.all(8),
            child: Text(
              'Row $index',
              key: partKey('text_$index'),
              style: Theme.of(context).textTheme.bodyMedium,
            ),
          ),
        ),
      ),
    ),
  );
}

Widget _list({Axis axis = Axis.vertical, int count = 4}) =>
    ReorderableListView.builder(
      key: targetKey,
      scrollDirection: axis,
      physics: const NeverScrollableScrollPhysics(),
      itemCount: count,
      itemBuilder: (BuildContext context, int index) =>
          _row(context, index, axis),
      onReorderItem: (int oldIndex, int newIndex) {},
    );

List<Part> _rows(int count) => <Part>[
  for (int i = 0; i < count; i++) ...<Part>[
    Part.surface('row_$i'),
    Part.text('text_$i'),
  ],
];

List<Part> _handleParts(int count) => <Part>[
  for (int i = 0; i < count; i++)
    // none on ios
    Part.icon('handle_$i', _handle(i)).orAbsent(),
];

Rect _boxOf(Element element) {
  final box = element.renderObject! as RenderBox;
  return box.localToGlobal(Offset.zero) & box.size;
}

/// The handle of a row, found by its place, in the middle of the row along the
/// list: the dragged row is the last in the tree, and lies over others.
Finder _handle(int index) => find.byElementPredicate((Element element) {
  final Widget widget = element.widget;
  if (widget is! Icon || widget.icon != Icons.drag_handle) {
    return false;
  }
  final Rect row = _boxOf(find.byKey(partKey('row_$index')).evaluate().single);
  final Offset off = _boxOf(element).center - row.center;
  return row.contains(row.center + off) &&
      (off.dx.abs() < 0.5 || off.dy.abs() < 0.5);
}, description: 'the handle of row $index');

/// Picks the second row up by a long press or by its handle and moves it on.
SceneDrive _drag(double way) => (SceneDriver driver) async {
  final Finder handle = _handle(1);
  final bool pointed = handle.evaluate().isNotEmpty;
  final TestGesture finger = await driver.press(
    driver.tester.getCenter(pointed ? handle : find.byKey(partKey('text_1'))),
  );
  if (pointed) {
    // A finger drags a handle once it went 18 pixels
    await finger.moveBy(const Offset(0, kTouchSlop + 1));
    await driver.tester.pump();
    await finger.moveBy(Offset(0, way - kTouchSlop - 1));
  } else {
    await driver.tester.pump(kLongPressTimeout);
    await finger.moveBy(Offset(0, way));
  }
  await driver.tester.pump();
};

/// The Material behind the dragged row, which is the last one in the overlay.
final Part _proxy = Part.surface(
  'proxy',
  find
      .ancestor(
        of: find.byKey(partKey('row_1')),
        matching: find.byType(Material),
      )
      .first,
);

final List<Scene> reorderableListViewScenes = <Scene>[
  Scene(
    id: 'reorderable_list_view/vertical',
    size: const Size(300, 256),
    platforms: const <String>['ios', 'macos'],
    parts: <Part>[..._rows(4), ..._handleParts(4)],
    builder: (SceneContext context) => _list(),
  ),
  Scene(
    id: 'reorderable_list_view/mirrored',
    size: const Size(300, 256),
    platforms: const <String>['macos'],
    themes: const <String>['light'],
    parts: <Part>[..._rows(4), ..._handleParts(4)],
    builder: (SceneContext context) =>
        Directionality(textDirection: TextDirection.rtl, child: _list()),
  ),
  Scene(
    id: 'reorderable_list_view/horizontal',
    size: const Size(280, 120),
    platforms: const <String>['macos'],
    themes: const <String>['light'],
    parts: <Part>[..._rows(3), ..._handleParts(3)],
    builder: (SceneContext context) => _list(axis: Axis.horizontal, count: 3),
  ),
  Scene(
    id: 'reorderable_list_view/lifted',
    size: const Size(300, 256),
    states: const <String>['held'],
    platforms: const <String>['ios', 'macos'],
    parts: <Part>[..._rows(4), ..._handleParts(4), _proxy],
    drive: _drag(0),
    builder: (SceneContext context) => _list(),
  ),
  Scene(
    id: 'reorderable_list_view/dragged',
    size: const Size(300, 256),
    states: const <String>['held'],
    platforms: const <String>['ios', 'macos'],
    parts: <Part>[..._rows(4), ..._handleParts(4), _proxy],
    drive: _drag(110),
    builder: (SceneContext context) => _list(),
  ),
];
