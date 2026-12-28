// Autocomplete (lib/src/autocomplete.dart:91) with its default field, which
// has the focus from the first frame on, and its options over the scene.
//
// `down` has eight options below the field, of which the list shows its 200
// (:98): `open`, and `option_hovered` with a mouse pointer on the second. `up`
// has two options above a field at the lower edge of the scene.
//
// Parts: `container` is the Material of the list, `field` the default field,
// `option_<i>` the InkWell of an option and `label_<i>` its text. The first
// option is the highlighted one.

import 'package:flutter_test/flutter_test.dart';
import 'package:material_ui/material_ui.dart';

import '../scene.dart';

const List<String> _options = <String>[
  'One',
  'Two',
  'Three',
  'Four',
  'Five',
  'Six',
  'Seven',
  'Eight',
];

final Finder _field = find.byType(TextFormField);

Finder _ink(int index) => find.ancestor(
  of: find.text(_options[index]),
  matching: find.byType(InkWell),
);

/// An Autocomplete whose field gets the focus right after the first frame.
class _Open extends StatefulWidget {
  const _Open({required this.count, required this.direction});

  final int count;
  final OptionsViewOpenDirection direction;

  @override
  State<_Open> createState() => _OpenState();
}

class _OpenState extends State<_Open> {
  final FocusNode _focusNode = FocusNode();
  final TextEditingController _controller = TextEditingController();

  @override
  void dispose() {
    _focusNode.dispose();
    _controller.dispose();
    super.dispose();
  }

  @override
  Widget build(BuildContext context) => AtStart(
    onStart: (BuildContext context) => _focusNode.requestFocus(),
    child: Padding(
      padding: const EdgeInsets.all(16),
      child: Autocomplete<String>(
        key: targetKey,
        focusNode: _focusNode,
        textEditingController: _controller,
        optionsBuilder: (TextEditingValue value) => _options.take(widget.count),
        optionsViewOpenDirection: widget.direction,
      ),
    ),
  );
}

List<Part> _parts(List<int> shown) => <Part>[
  Part.surface('field', _field),
  Part.surface(
    'container',
    find.ancestor(of: _ink(0), matching: find.byType(Material)).first,
  ),
  for (final int index in shown) ...<Part>[
    Part.surface('option_$index', _ink(index)),
    Part.text('label_$index', find.text(_options[index])),
  ],
];

final List<Scene> autocompleteScenes = <Scene>[
  Scene(
    id: 'autocomplete/down',
    size: const Size(360, 304),
    alignment: Alignment.topCenter,
    states: const <String>['open', 'option_hovered'],
    parts: _parts(const <int>[0, 1, 2]),
    drive: (SceneDriver driver) async {
      if (driver.state == 'option_hovered') {
        await driver.settle();
        await driver.hover(_ink(1));
      }
    },
    builder: (SceneContext context) =>
        const _Open(count: 8, direction: OptionsViewOpenDirection.down),
  ),
  Scene(
    id: 'autocomplete/up',
    size: const Size(360, 220),
    alignment: Alignment.bottomCenter,
    states: const <String>['open'],
    parts: _parts(const <int>[0, 1]),
    builder: (SceneContext context) =>
        const _Open(count: 2, direction: OptionsViewOpenDirection.up),
  ),
];
