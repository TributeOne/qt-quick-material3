// Dividers. `line` is the painted line: the decorated box inside the
// divider's larger layout box.

import 'package:flutter_test/flutter_test.dart';
import 'package:material_ui/material_ui.dart';

import '../scene.dart';

final Part _line = Part.surface(
  'line',
  inside(find.byKey(targetKey), find.byType(DecoratedBox)),
);

final List<Scene> dividerScenes = <Scene>[
  Scene(
    id: 'divider/horizontal',
    size: const Size(240, 48),
    platforms: const <String>['macos'],
    notes: const <String>[identicalOnEveryPlatform],
    parts: <Part>[_line],
    builder: (SceneContext context) =>
        const SizedBox(width: 200, child: Divider(key: targetKey)),
  ),
  Scene(
    id: 'divider/indented',
    size: const Size(240, 48),
    themes: const <String>['light'],
    platforms: const <String>['macos'],
    notes: const <String>[identicalOnEveryPlatform],
    parts: <Part>[_line],
    builder: (SceneContext context) => const SizedBox(
      width: 200,
      child: Divider(key: targetKey, indent: 16, endIndent: 24),
    ),
  ),
  Scene(
    id: 'divider/vertical',
    size: const Size(48, 80),
    themes: const <String>['light'],
    platforms: const <String>['macos'],
    notes: const <String>[identicalOnEveryPlatform],
    parts: <Part>[_line],
    builder: (SceneContext context) =>
        const SizedBox(height: 48, child: VerticalDivider(key: targetKey)),
  ),
];
