// CarouselView (lib/src/carousel.dart:144). `item_<n>` is the Material of the
// item number n, inside its padding, `label_<n>` the line of text in it, each
// where the scene holds all of it.
//
// `uncontained` has items of one length that shrink to 60, `weighted` a large
// item with a small one on either side, `weights` three different lengths,
// `rtl` them from the right, `vertical` from above. `scrolled` is between two
// items. `ink` has the first item hovered, focused and pressed; an item is in a
// scrollable, so the press is shown after kPressTimeout. `surface` has a color,
// an elevation, a radius and a padding of its own, below items that paint no
// ground. `elevation` has shadows, `scrolled` on by two items and a part: they
// fall on the item before.

import 'package:flutter/gestures.dart' show kPressTimeout;
import 'package:flutter_test/flutter_test.dart';
import 'package:material_ui/material_ui.dart';

import '../scene.dart';

const int _count = 6;

Key _key(int index) => ValueKey<String>('tile:$index');

/// The tile number [index] while it is seen: an item that waits at the edge is
/// built without a length.
Finder _tile(int index) => find.byElementPredicate((Element element) {
  if (element.widget.key != _key(index)) {
    return false;
  }
  final Size? size = element.size;
  return size != null && !size.isEmpty;
});

/// The Material of the item number [index], the only one around its tile that
/// cuts what is in it.
Finder _item(int index) => find.ancestor(
  of: _tile(index),
  matching: find.byWidgetPredicate(
    (Widget widget) =>
        widget is Material && widget.clipBehavior == Clip.antiAlias,
  ),
);

/// A part that the scene does not hold as a whole is left out: a line that is
/// cut, an item that has shrunk to its limit and slides out.
Rect? _whole(Rect rect, Element element, RenderBox scene) =>
    rect.intersect(Offset.zero & scene.size) == rect ? rect : null;

List<Part> _parts() => <Part>[
  for (int i = 0; i < _count; i++) ...<Part>[
    Part.surface('item_$i', _item(i), _whole).orAbsent(),
    Part(
      'label_$i',
      PartKind.text,
      inside(_tile(i), find.byType(Text)),
      _whole,
    ).orAbsent(),
  ],
];

/// The items: a color each, and a line that keeps its place and its length
/// however short the item is.
List<Widget> _tiles(SceneContext context, {bool filled = true}) {
  final ColorScheme colors = context.colors;
  final List<Color> grounds = <Color>[
    colors.primaryContainer,
    colors.secondaryContainer,
    colors.tertiaryContainer,
  ];
  return <Widget>[
    for (int i = 0; i < _count; i++)
      ColoredBox(
        key: _key(i),
        color: filled ? grounds[i % grounds.length] : Colors.transparent,
        child: OverflowBox(
          alignment: AlignmentDirectional.topStart,
          minWidth: 0,
          minHeight: 0,
          maxWidth: double.infinity,
          maxHeight: double.infinity,
          child: Padding(
            padding: const EdgeInsets.all(12),
            child: Text(
              'Item $i',
              style: context.text.bodyLarge!.copyWith(color: colors.onSurface),
            ),
          ),
        ),
      ),
  ];
}

/// Scrolls by [pixels] in the state `scrolled`.
SceneDrive _scrollBy(double pixels) => (SceneDriver driver) async {
  if (driver.state != 'scrolled') {
    return;
  }
  final ScrollPosition position = driver.tester
      .state<ScrollableState>(find.byType(Scrollable))
      .position;
  position.jumpTo(position.pixels + pixels);
};

const List<String> _states = <String>['enabled', 'scrolled'];

final List<Scene> carouselScenes = <Scene>[
  Scene(
    id: 'carousel/uncontained',
    size: const Size(360, 120),
    states: _states,
    platforms: const <String>['macos'],
    notes: const <String>[identicalOnEveryPlatform],
    parts: _parts(),
    drive: _scrollBy(120),
    builder: (SceneContext context) => CarouselView(
      itemExtent: 150,
      shrinkExtent: 60,
      children: _tiles(context),
    ),
  ),
  Scene(
    id: 'carousel/weighted',
    size: const Size(360, 120),
    states: _states,
    platforms: const <String>['macos'],
    notes: const <String>[identicalOnEveryPlatform],
    parts: _parts(),
    drive: _scrollBy(90),
    builder: (SceneContext context) => CarouselView.weighted(
      flexWeights: const <int>[1, 6, 1],
      controller: CarouselController(initialItem: 1),
      children: _tiles(context),
    ),
  ),
  Scene(
    id: 'carousel/weights',
    size: const Size(360, 120),
    states: _states,
    platforms: const <String>['macos'],
    notes: const <String>[identicalOnEveryPlatform],
    parts: _parts(),
    drive: _scrollBy(75),
    builder: (SceneContext context) => CarouselView.weighted(
      flexWeights: const <int>[3, 2, 1],
      consumeMaxWeight: false,
      children: _tiles(context),
    ),
  ),
  Scene(
    id: 'carousel/rtl',
    size: const Size(360, 120),
    states: _states,
    platforms: const <String>['macos'],
    notes: const <String>[identicalOnEveryPlatform],
    parts: _parts(),
    drive: _scrollBy(75),
    builder: (SceneContext context) => Directionality(
      textDirection: TextDirection.rtl,
      child: CarouselView.weighted(
        flexWeights: const <int>[3, 2, 1],
        children: _tiles(context),
      ),
    ),
  ),
  Scene(
    id: 'carousel/vertical',
    size: const Size(200, 240),
    states: _states,
    platforms: const <String>['macos'],
    notes: const <String>[identicalOnEveryPlatform],
    parts: _parts(),
    drive: _scrollBy(45),
    builder: (SceneContext context) => CarouselView.weighted(
      flexWeights: const <int>[1, 2, 1],
      scrollDirection: Axis.vertical,
      children: _tiles(context),
    ),
  ),
  Scene(
    id: 'carousel/ink',
    size: const Size(360, 120),
    states: const <String>['hovered', 'focused', 'pressed-0150'],
    platforms: const <String>['macos'],
    notes: const <String>[identicalOnEveryPlatform],
    parts: _parts(),
    target: _item(0),
    pressDelay: kPressTimeout,
    builder: (SceneContext context) =>
        CarouselView(itemExtent: 150, children: _tiles(context)),
  ),
  Scene(
    id: 'carousel/surface',
    size: const Size(360, 120),
    platforms: const <String>['macos'],
    notes: const <String>[identicalOnEveryPlatform],
    parts: _parts(),
    builder: (SceneContext context) => CarouselView(
      itemExtent: 150,
      backgroundColor: context.colors.surfaceContainerHigh,
      elevation: 3,
      padding: const EdgeInsets.all(12),
      shape: const RoundedRectangleBorder(
        borderRadius: BorderRadius.all(Radius.circular(12)),
      ),
      children: _tiles(context, filled: false),
    ),
  ),
  Scene(
    id: 'carousel/elevation',
    size: const Size(360, 120),
    states: _states,
    platforms: const <String>['macos'],
    notes: const <String>[identicalOnEveryPlatform],
    parts: _parts(),
    drive: _scrollBy(330),
    builder: (SceneContext context) =>
        CarouselView(itemExtent: 150, elevation: 6, children: _tiles(context)),
  ),
];
