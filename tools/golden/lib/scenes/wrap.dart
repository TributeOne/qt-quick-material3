// Wrap (the framework's widgets/basic.dart): four text buttons in two lines.

import 'package:flutter_test/flutter_test.dart';
import 'package:material_ui/material_ui.dart';

import '../scene.dart';

const List<String> _labels = <String>[
  'Accept',
  'Search again',
  'Enter by hand',
  'Skip',
];

final List<Scene> wrapScenes = <Scene>[
  Scene(
    id: 'wrap/lines',
    size: const Size(260, 120),
    themes: const <String>['light'],
    parts: <Part>[
      for (final (int i, String label) in _labels.indexed)
        Part.text('label_$i', find.text(label)),
    ],
    builder: (SceneContext context) => Align(
      alignment: Alignment.topLeft,
      child: Wrap(
        spacing: 8,
        runSpacing: 4,
        children: <Widget>[
          for (final String label in _labels)
            TextButton(onPressed: () {}, child: Text(label)),
        ],
      ),
    ),
  ),
];
