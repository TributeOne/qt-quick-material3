// The check box, centered. `tap_target` is the Checkbox's own box (48 x 48
// with the padded tap target size on ios, 40 x 40 shrink-wrapped on macos,
// checkbox.dart:549-559); `box` is the painted box of 18 in its middle
// (checkbox.dart:438, 873), which the painter draws without a widget of its
// own, so it is the middle 18 x 18 of that box.
//
// `unchecked` and `checked` (value false and true) have the interactive
// states and `error` (isError); `indeterminate` is a tristate check box with
// the value null.
//
// `hovered` is captured on macos only, in `unchecked_hovered` and
// `checked_hovered`. On ios the source's Checkbox shows a mouse's hover only
// in the traditional focus highlight mode (framework widgets/actions.dart:
// 1270-1280, 1333-1334, through widgets/toggleable.dart:378-385), and the
// mode is touch there until a key is pressed, unless a mouse is connected
// when it is first read (widgets/focus_manager.dart:2191-2238, 2373-2393).
// The harness adds its mouse after the first frame, so the reference showed
// no hover at all on ios: a state of the mode's history, not of the check
// box. The port keeps the hover of a mouse on every platform.

import 'package:flutter/rendering.dart';
import 'package:flutter_test/flutter_test.dart';
import 'package:material_ui/material_ui.dart';

import '../scene.dart';

const List<String> _states = <String>[
  'enabled',
  'focused',
  'pressed-0150',
  'disabled',
  'error',
];

final Finder _checkbox = find.byKey(targetKey);

Rect? _middleSquare(Rect rect, Element element, RenderBox scene) =>
    Rect.fromCenter(center: rect.center, width: 18, height: 18);

Scene _checkboxScene(
  String name,
  bool? value, {
  List<String> states = _states,
  List<String> themes = const <String>['light', 'dark'],
  List<String> platforms = const <String>['ios', 'macos'],
}) {
  return Scene(
    id: 'checkbox/$name',
    size: const Size(96, 80),
    states: states,
    themes: themes,
    platforms: platforms,
    parts: <Part>[
      Part.surface('box', _checkbox, _middleSquare),
      Part.tapTarget(),
    ],
    builder: (SceneContext context) => Checkbox(
      key: targetKey,
      value: value,
      tristate: value == null,
      isError: context.error,
      onChanged: context.disabled ? null : (bool? value) {},
    ),
  );
}

final List<Scene> checkboxScenes = <Scene>[
  _checkboxScene('unchecked', false),
  _checkboxScene('checked', true),
  _checkboxScene(
    'unchecked_hovered',
    false,
    states: const <String>['hovered'],
    platforms: const <String>['macos'],
  ),
  _checkboxScene(
    'checked_hovered',
    true,
    states: const <String>['hovered'],
    platforms: const <String>['macos'],
  ),
  _checkboxScene(
    'indeterminate',
    null,
    states: const <String>['enabled', 'disabled'],
    themes: const <String>['light'],
  ),
];
