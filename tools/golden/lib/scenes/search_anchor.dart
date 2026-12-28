// SearchAnchor.bar and SearchAnchor with an IconButton (lib/src/search_anchor.dart): the search
// view they open, docked and full screen.
//
// `docked` is a bar 16 from the edges of a window of 400 x 480 whose view opens over it: as wide
// as the bar, 368, and two thirds of the window high, 320 (lines 850-859); `icon` an IconButton at
// the right edge, low in the window, whose view is wider than the button, does not fit beside or
// below it and is moved into the window (lines 861-878). `full_screen` is the bar on ios and
// android, whose view fills the window. The three suggestions are ListTiles.
//
// States: `open` is the settled view, `text` the one of an anchor that has a text, with the button
// that clears it; `open-<ms>` the way open that long after its first frame, `closing-<ms>` the way
// shut from the settled view. The route takes 600 ms (line 41).
//
// Parts: `container` is the view's Material, `input` the editable line, `cursor` the
// painted cursor in it, none beside a selection, `hint` the hint's, `back` and `clear` the icons in the header, `divider` the line below it, `title_<i>` the suggestions.
// While the view is on its way its texts and icons are parts too, which keeps their glyphs out of
// the pixel comparison, as in `bottom_sheet`; the line is not. The last row of `icon.open-0100`
// is below the scene, and no part.

import 'package:flutter/rendering.dart';
import 'package:flutter_test/flutter_test.dart';
import 'package:material_ui/material_ui.dart';

import '../scene.dart';

const Set<String> _settled = <String>{'open', 'text'};

// The SearchBar in the header of the view, the one with autoFocus (line 1267)
Finder _header() => find.byWidgetPredicate(
  (Widget widget) => widget is SearchBar && widget.autoFocus,
);

Finder _inHeader(Finder matching) =>
    find.descendant(of: _header(), matching: matching);

// Where the docked view is so low that its list has not made the later rows
const Set<String> _low = <String>{'open-0050', 'closing-0150'};

// The cursor as it is painted, null where none is (rendering/editable.dart:3027-3061). While the
// view closes the header has no focus (widgets/routes.dart:1221) and its cursor no opacity
// (widgets/editable_text.dart:4806-4811), and showCursor is true all the same, by the
// debugDeterministicCursor of capture.dart (4812-4814)
Rect? _cursorRect(Rect rect, Element element, RenderBox scene) {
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

List<Part> _parts(String name, List<String> states) {
  final Set<String> measured = states.toSet();
  return <Part>[
    Part.surface(
      'container',
      find.ancestor(of: _header(), matching: find.byType(Material)).first,
    ),
    Part.icon(
      'back',
      _inHeader(
        find.descendant(
          of: find.byType(BackButton),
          matching: find.byType(Icon),
        ),
      ),
    ).only(measured),
    Part.text('input', _inHeader(find.byType(EditableText))).only(measured),
    Part.surface(
      'cursor',
      _inHeader(find.byType(EditableText)),
      _cursorRect,
    ).only(measured),
    Part.text(
      'hint',
      _inHeader(find.text('Search')),
    ).only(measured.difference(const <String>{'text'})),
    if (states.contains('text'))
      Part.icon(
        'clear',
        _inHeader(find.byIcon(Icons.close)),
      ).only(const <String>{'text'}),
    Part.surface(
      'divider',
      inside(find.byType(Divider), find.byType(DecoratedBox)),
    ).only(_settled),
    for (int i = 0; i < 3; i++)
      Part.text(
        'title_$i',
        find.text('Suggestion ${i + 1}'),
      ).only(switch (name) {
        'docked' => measured.difference(_low),
        'icon' when i == 2 => measured.difference(const <String>{'open-0100'}),
        _ => measured,
      }),
  ];
}

class _Anchor extends StatefulWidget {
  const _Anchor({super.key, required this.state, required this.icon});

  final String state;
  final bool icon;

  @override
  State<_Anchor> createState() => _AnchorState();
}

class _AnchorState extends State<_Anchor> {
  late final SearchController controller = SearchController();

  @override
  void initState() {
    super.initState();
    if (widget.state == 'text') {
      controller.text = 'Input text';
    }
  }

  @override
  void dispose() {
    controller.dispose();
    super.dispose();
  }

  Iterable<Widget> _suggestions(
    BuildContext context,
    SearchController _,
  ) => <Widget>[
    for (int i = 0; i < 3; i++) ListTile(title: Text('Suggestion ${i + 1}')),
  ];

  @override
  Widget build(BuildContext context) => AtStart(
    onStart: (BuildContext _) => controller.openView(),
    child: widget.icon
        ? SearchAnchor(
            searchController: controller,
            viewHintText: 'Search',
            suggestionsBuilder: _suggestions,
            builder: (BuildContext context, SearchController controller) =>
                IconButton(
                  icon: const Icon(Icons.search),
                  onPressed: controller.openView,
                ),
          )
        : SearchAnchor.bar(
            searchController: controller,
            barHintText: 'Search',
            suggestionsBuilder: _suggestions,
          ),
  );
}

Scene _scene(
  String name, {
  required List<String> states,
  required List<String> platforms,
  Size size = const Size(400, 480),
  bool icon = false,
  List<String> themes = const <String>['light', 'dark'],
}) => Scene(
  id: 'search_anchor/$name',
  size: size,
  alignment: icon ? Alignment.bottomRight : Alignment.topLeft,
  states: states,
  platforms: platforms,
  themes: themes,
  parts: _parts(name, states),
  drive: (SceneDriver driver) async {
    if (driver.state.startsWith('closing-')) {
      await driver.settle();
      Navigator.of(driver.tester.element(_header())).pop();
    }
  },
  builder: (SceneContext context) => Padding(
    padding: const EdgeInsets.all(16),
    child: _Anchor(key: targetKey, state: context.state, icon: icon),
  ),
);

final List<Scene> searchAnchorScenes = <Scene>[
  _scene(
    'docked',
    states: const <String>[
      'open',
      'text',
      'open-0050',
      'open-0100',
      'open-0150',
      'open-0300',
      'closing-0050',
      'closing-0150',
    ],
    platforms: const <String>['macos'],
  ),
  _scene(
    'icon',
    states: const <String>['open', 'open-0100', 'open-0150', 'open-0300'],
    platforms: const <String>['macos'],
    icon: true,
    themes: const <String>['light'],
  ),
  _scene(
    'full_screen',
    size: const Size(360, 480),
    states: const <String>[
      'open',
      'text',
      'open-0050',
      'open-0150',
      'open-0300',
      'closing-0150',
    ],
    platforms: const <String>['ios', 'android'],
  ),
];
