// The fifteen text styles of the M3 type scale, one scene per style, each as
// one sample line with ascenders, descenders and digits.

import 'package:material_ui/material_ui.dart';

import '../scene.dart';

// Checked with all three platforms declared: with the font family overridden
// the platform changes nothing in a line of text.
const String _samePlatforms =
    'one platform: picture and parts were identical on ios, macos and android '
    'with SDK 3.47.9 and package 1.13.0';

const String _sample = 'Hamburg 123';

typedef _Style = (
  String name,
  Size size,
  TextStyle? Function(TextTheme text) style,
);

Scene _line(_Style style, {List<String> themes = const <String>['light']}) {
  return Scene(
    id: 'type_scale/${style.$1}',
    size: style.$2,
    platforms: const <String>['macos'],
    notes: const <String>[_samePlatforms],
    themes: themes,
    parts: <Part>[Part.text('label')],
    builder: (SceneContext context) =>
        Text(_sample, key: partKey('label'), style: style.$3(context.text)),
  );
}

final List<Scene> typeScaleScenes = <Scene>[
  _line((
    'display_large',
    const Size(360, 96),
    (TextTheme t) => t.displayLarge,
  )),
  _line((
    'display_medium',
    const Size(320, 80),
    (TextTheme t) => t.displayMedium,
  )),
  _line((
    'display_small',
    const Size(240, 64),
    (TextTheme t) => t.displaySmall,
  )),
  _line((
    'headline_large',
    const Size(240, 64),
    (TextTheme t) => t.headlineLarge,
  )),
  _line((
    'headline_medium',
    const Size(200, 56),
    (TextTheme t) => t.headlineMedium,
  )),
  _line((
    'headline_small',
    const Size(200, 56),
    (TextTheme t) => t.headlineSmall,
  )),
  _line(('title_large', const Size(160, 48), (TextTheme t) => t.titleLarge)),
  _line(('title_medium', const Size(160, 40), (TextTheme t) => t.titleMedium)),
  _line(('title_small', const Size(120, 40), (TextTheme t) => t.titleSmall)),
  _line(
    ('body_large', const Size(160, 40), (TextTheme t) => t.bodyLarge),
    themes: const <String>['light', 'dark'],
  ),
  _line(('body_medium', const Size(120, 40), (TextTheme t) => t.bodyMedium)),
  _line(('body_small', const Size(120, 32), (TextTheme t) => t.bodySmall)),
  _line(('label_large', const Size(120, 40), (TextTheme t) => t.labelLarge)),
  _line(('label_medium', const Size(120, 32), (TextTheme t) => t.labelMedium)),
  _line(('label_small', const Size(120, 32), (TextTheme t) => t.labelSmall)),
];
