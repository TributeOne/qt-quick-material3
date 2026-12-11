// The generator. Run it through ../generate.sh, which checks the SDK and
// passes the options as defines:
//
//   GOLDEN_OUT   folder the files are written to, relative to this package
//   GOLDEN_ONLY  glob over scene ids (default: every scene)
//   GOLDEN_FONT  roboto (default) or system
//   GOLDEN_DPR   device pixel ratio of the captures, for a trial into a
//                local folder (default: the ratio of the reference)
//   GOLDEN_EVERY_PLATFORM  true: capture every scene on ios, macos and
//                android, whatever it declares (to re-check that a scene
//                cut to one platform still cannot differ; never for the
//                committed reference)

import 'dart:convert';
import 'dart:io';

import 'package:flutter_test/flutter_test.dart';
import 'package:material3_golden/capture.dart';
import 'package:material3_golden/scene.dart';
import 'package:material3_golden/scenes.dart';

const String _out = String.fromEnvironment('GOLDEN_OUT');
const String _only = String.fromEnvironment('GOLDEN_ONLY', defaultValue: '*');
const String _fontName = String.fromEnvironment(
  'GOLDEN_FONT',
  defaultValue: 'roboto',
);

const bool _everyPlatform = bool.fromEnvironment('GOLDEN_EVERY_PLATFORM');

const String _package = 'material_ui';
const String _packageVersion = '1.13.0';

/// The icon font is the Material Icons font the SDK ships in its artifact
/// cache, the file an app with `uses-material-design` gets. It is read from
/// the SDK the generator runs with and is not stored in this repository.
const String _iconFontInCache = 'material_fonts/MaterialIcons-Regular.otf';

/// The places the SDK's artifact cache can be found from inside a test: the
/// test engine itself lies in it (`<sdk>/bin/cache/artifacts/engine/<host>/`),
/// and the `flutter` tool exports the SDK's root as FLUTTER_ROOT.
List<String> _iconFontCandidates() {
  final String? root = Platform.environment['FLUTTER_ROOT'];
  return <String>[
    '${File(Platform.resolvedExecutable).parent.parent.parent.path}/$_iconFontInCache',
    if (root != null && root.isNotEmpty)
      '$root/bin/cache/artifacts/$_iconFontInCache',
  ];
}

const JsonEncoder _json = JsonEncoder.withIndent('  ');

RegExp _glob(String pattern) => RegExp(
  '^${pattern.split('*').map((String piece) => piece.split('?').map(RegExp.escape).join('.')).join('.*')}\$',
);

num _whole(double value) => measure(value);

void main() {
  final FontMode font = FontMode.values.byName(_fontName);
  final String sdk = File('FLUTTER_VERSION').readAsStringSync().trim();
  final source = <String, Object>{
    'package': _package,
    'version': _packageVersion,
    'sdk': sdk,
  };
  final RegExp only = _glob(_only);

  setUpAll(() async {
    if (_out.isEmpty) {
      fail(
        'GOLDEN_OUT is not set: run tools/golden/generate.sh instead of this file.',
      );
    }
    final String lock = File('pubspec.lock').readAsStringSync();
    if (!RegExp('  $_package:\\n(    .*\\n)*?    version: "$_packageVersion"')
        .hasMatch(lock)) {
      fail('pubspec.lock does not resolve $_package to $_packageVersion.');
    }
    final List<String> candidates = _iconFontCandidates();
    final String? iconFont = candidates
        .where((String path) => File(path).existsSync())
        .firstOrNull;
    if (iconFont == null) {
      fail(
        'The Material Icons font was not found in the artifact cache of the SDK. '
        'Looked for:\n  ${candidates.join('\n  ')}\n'
        'Run any flutter command of that SDK once so that it fills its cache.',
      );
    }
    await loadFonts('fonts', iconFont, font);
  });

  test('scene ids are unique', () {
    final ids = <String>{};
    for (final Scene scene in allScenes) {
      expect(
        ids.add(scene.id),
        isTrue,
        reason: 'scene ${scene.id} is listed twice',
      );
    }
  });

  test('index.json', () {
    final index = <String, Object>{
      'schema': 1,
      'dpr': _whole(capturePixelRatio),
      'font': font.name,
      'source': source,
      'scenes': <Object>[
        for (final Scene scene in allScenes)
          <String, Object>{
            'id': scene.id,
            'size': <num>[_whole(scene.size.width), _whole(scene.size.height)],
            'states': scene.states,
            'platforms': scene.platforms,
            'themes': scene.themes,
            'tolerance': ?scene.tolerance,
            if (scene.notes.isNotEmpty || forcesAndroidRipple(scene))
              'notes': <String>[
                ...scene.notes,
                if (forcesAndroidRipple(scene)) androidSplashNote,
              ],
          },
      ],
    };
    File('$_out/index.json')
      ..createSync(recursive: true)
      ..writeAsStringSync('${_json.convert(index)}\n');
  });

  final List<Scene> selected = allScenes
      .where((Scene scene) => only.hasMatch(scene.id))
      .toList();

  test('the selection matches a scene', () {
    expect(selected, isNotEmpty, reason: 'no scene id matches "$_only"');
  });

  for (final Scene scene in selected) {
    for (final String state in scene.states) {
      for (final String platform
          in _everyPlatform && !scene.platformBound
              ? const <String>['ios', 'macos', 'android']
              : scene.platforms) {
        for (final String theme in scene.themes) {
          final name = '${scene.id}.$state.$platform.$theme';
          testWidgets(name, (WidgetTester tester) async {
            final Capture result = await capture(
              tester,
              scene,
              state: state,
              platform: platform,
              themeName: theme,
              font: font,
            );
            final measures = <String, Object>{
              'schema': 1,
              'scene': scene.id,
              'state': state,
              'platform': platform,
              'theme': theme,
              'font': font.name,
              'size': <num>[
                _whole(scene.size.width),
                _whole(scene.size.height),
              ],
              'dpr': _whole(capturePixelRatio),
              'source': source,
              'parts': result.parts,
            };
            File('$_out/$name.png')
              ..createSync(recursive: true)
              ..writeAsBytesSync(result.png);
            File('$_out/$name.json')
                .writeAsStringSync('${_json.convert(measures)}\n');
          });
        }
      }
    }
  }
}
