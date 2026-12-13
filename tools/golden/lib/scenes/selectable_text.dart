// SelectableText (lib/src/selectable_text.dart:156): a text 240 wide that wraps, in the size 24
// with the height 1.4, whose lines are 34 high. `text` is its editable.

import 'package:flutter_test/flutter_test.dart';
import 'package:material_ui/material_ui.dart';

import '../scene.dart';

final List<Scene> selectableTextScenes = <Scene>[
  Scene(
    id: 'selectable_text/lines',
    size: const Size(280, 160),
    parts: <Part>[
      Part.text(
        'text',
        inside(find.byKey(targetKey), find.byType(EditableText)),
      ),
    ],
    builder: (SceneContext context) => SizedBox(
      width: 240,
      child: Builder(
        builder: (BuildContext context) => SelectableText(
          'The quick brown fox\njumps over the lazy dog',
          key: targetKey,
          style: Theme.of(context).textTheme.titleLarge!
              .copyWith(fontSize: 24, height: 1.4),
        ),
      ),
    ),
  ),
];
