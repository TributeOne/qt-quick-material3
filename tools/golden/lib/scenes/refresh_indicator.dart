// RefreshIndicator (lib/src/refresh_indicator.dart) and its circle, a
// RefreshProgressIndicator (lib/src/progress_indicator.dart:1334). `circle` is
// the circle's Material, 41 across, without the margin of 4.
//
// `pulled` has a finger that pulls a list of 400, so the whole way is 100 (a
// quarter of it, refresh_indicator.dart:23). The list has the clamping physics
// on every platform: a friction would make the way another one. At 30 the circle
// is cut off by the upper edge, so it is no part there.
//
// `turning` is the circle alone, from the value it has when the refresh begins
// (0.75 * 2 / 3, refresh_indicator.dart:395, 629); the time counts from there.

import 'package:flutter_test/flutter_test.dart';
import 'package:material_ui/material_ui.dart';

import '../scene.dart';

List<Part> _parts([Set<String>? states]) {
  final part = Part.surface(
    'circle',
    materialOf(find.byType(RefreshProgressIndicator)),
  );
  return <Part>[if (states == null) part else part.only(states)];
}

/// A circle with a value that turns from the first frame on.
class _Turning extends StatefulWidget {
  const _Turning();

  @override
  State<_Turning> createState() => _TurningState();
}

class _TurningState extends State<_Turning> {
  double? _value = 0.5;

  @override
  Widget build(BuildContext context) => AtStart(
    onStart: (BuildContext context) => setState(() => _value = null),
    child: RefreshProgressIndicator(value: _value),
  );
}

final List<Scene> refreshIndicatorScenes = <Scene>[
  Scene(
    id: 'refresh_indicator/pulled',
    size: const Size(160, 400),
    states: const <String>['pulled_030', 'pulled_067', 'pulled_100'],
    parts: _parts(const <String>{'pulled_067', 'pulled_100'}),
    drive: (SceneDriver driver) async {
      final TestGesture finger = await driver.press(const Offset(80, 150));
      await finger.moveBy(
        Offset(0, double.parse(driver.state.split('_').last)),
      );
    },
    builder: (SceneContext context) => RefreshIndicator(
      onRefresh: () async {},
      child: ListView(
        physics: const AlwaysScrollableScrollPhysics(
          parent: ClampingScrollPhysics(),
        ),
        children: const <Widget>[SizedBox(height: 50)],
      ),
    ),
  ),
  Scene(
    id: 'refresh_indicator/turning',
    size: const Size(96, 96),
    states: const <String>['turning-0300', 'turning-0900'],
    themes: const <String>['light'],
    parts: _parts(),
    builder: (SceneContext context) => const _Turning(),
  ),
];
