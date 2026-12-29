// SliverAppBar, .medium and .large over a scroll view that fills the scene, 360 wide: a block
// in primaryContainer stands for its content, so that its start is seen. `offset` is how far
// the scroll view is scrolled from the start on; the title in the toolbar, which fades in 500
// ms once content is under the bar (app_bar.dart:1401-1409), is then there from the start.
//
// `container` is the bar's Material, `content` the block, `expanded_title` the title under
// the toolbar (_ScrollUnderFlexibleSpace), measured as its whole line also where it is cut,
// and `title` the one in the toolbar.

import 'package:flutter_test/flutter_test.dart';
import 'package:material_ui/material_ui.dart';

import '../scene.dart';

final Finder _bar = find.byType(AppBar);

// The flexible space comes before the toolbar in the bar's Stack (app_bar.dart:1222-1246)
Part _expandedTitle(String text) =>
    Part.text('expanded_title', inside(_bar, find.text(text)).first);
Part _title() => Part.text('title', inside(_bar, find.text('Title')).last);

Scene _scene(
  String name, {
  required double offset,
  required SliverAppBar bar,
  required List<Part> parts,
  bool container = true,
  List<String> platforms = const <String>['android'],
  double height = 200,
  TextDirection direction = TextDirection.ltr,
}) => Scene(
  id: 'sliver_app_bar/$name',
  size: Size(360, height),
  alignment: Alignment.topCenter,
  platforms: platforms,
  themes: const <String>['light', 'dark'],
  parts: <Part>[
    if (container)
      Part.surface('container', inside(_bar, find.byType(Material)).first),
    ...parts,
  ],
  builder: (SceneContext context) => Directionality(
    textDirection: direction,
    child: SizedBox(
      width: 360,
      height: height,
      child: _Scrolled(offset: offset, bar: bar),
    ),
  ),
);

class _Scrolled extends StatefulWidget {
  const _Scrolled({required this.offset, required this.bar});

  final double offset;
  final SliverAppBar bar;

  @override
  State<_Scrolled> createState() => _ScrolledState();
}

class _ScrolledState extends State<_Scrolled> {
  late final ScrollController _controller = ScrollController(
    initialScrollOffset: widget.offset,
  );

  @override
  void dispose() {
    _controller.dispose();
    super.dispose();
  }

  @override
  Widget build(BuildContext context) => CustomScrollView(
    controller: _controller,
    slivers: <Widget>[
      widget.bar,
      SliverToBoxAdapter(
        child: ColoredBox(
          color: Theme.of(context).colorScheme.primaryContainer,
          child: const SizedBox(height: 1000),
        ),
      ),
    ],
  );
}

const String _long =
    'A title that is longer than one line of the bar can hold in this size';

final List<Scene> sliverAppBarScenes = <Scene>[
  _scene(
    'medium_expanded',
    offset: 0,
    bar: const SliverAppBar.medium(title: Text('Title')),
    parts: <Part>[_expandedTitle('Title')],
  ),
  _scene(
    'medium_on_the_way',
    offset: 20,
    bar: const SliverAppBar.medium(title: Text('Title')),
    parts: <Part>[_expandedTitle('Title')],
  ),
  _scene(
    'medium_collapsed',
    offset: 100,
    platforms: const <String>['ios', 'android'],
    bar: const SliverAppBar.medium(title: Text('Title')),
    parts: <Part>[_title()],
  ),
  _scene(
    'large_expanded',
    offset: 0,
    platforms: const <String>['ios', 'android'],
    bar: const SliverAppBar.large(title: Text('Title')),
    parts: <Part>[_expandedTitle('Title')],
  ),
  _scene(
    'large_on_the_way',
    offset: 44,
    bar: const SliverAppBar.large(title: Text('Title')),
    parts: <Part>[_expandedTitle('Title')],
  ),
  _scene(
    'large_collapsed',
    offset: 100,
    bar: const SliverAppBar.large(title: Text('Title')),
    parts: <Part>[_title()],
  ),
  _scene(
    'large_long_title',
    offset: 0,
    bar: const SliverAppBar.large(title: Text(_long)),
    parts: <Part>[_expandedTitle(_long)],
  ),
  _scene(
    'large_rtl',
    offset: 0,
    direction: TextDirection.rtl,
    bar: const SliverAppBar.large(title: Text('Title')),
    parts: <Part>[_expandedTitle('Title')],
  ),
  // a quarter of the toolbar is gone: its title has faded in part (app_bar.dart:1012-1034)
  _scene(
    'small_going',
    offset: 14,
    height: 120,
    // it reaches out of the scene
    container: false,
    bar: const SliverAppBar(title: Text('Title')),
    parts: <Part>[_title()],
  ),
];
