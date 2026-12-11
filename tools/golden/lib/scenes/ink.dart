// An InkWell on a plain surface: the hover and focus overlays, and the phases
// of the splash while the pointer is held and after it is lifted, with the
// touch on the center of the well and beside it.
//
// The InkWell gets an overlay color the way the package's M3 components give
// one to theirs: resolved by state in the order pressed, hovered, focused,
// with the opacities 0.1, 0.08 and 0.1, exactly like
// lib/src/generated/text_button_defaults_m3.g.dart:39-51, here of the color
// onSurface. A bare InkWell is not used, because without an overlay color it
// falls back to the theme's legacy ink colors (lib/src/theme_data.dart:561-562
// and 595-596: black or white at 4 % and 12 %, 0x66BCBCBC, 0x66C8C8C8,
// 0x40CCCCCC), which no M3 component shows and which are not roles of the
// color scheme.

// The opacities are applied with withOpacity, as the package's defaults do.
// ignore_for_file: deprecated_member_use

import 'package:material_ui/material_ui.dart';

import '../scene.dart';

// Checked with all three platforms declared (android with the InkRipple
// splash factory forced, see capture.dart): every state gave the same
// picture on each of them.
const String _samePlatforms =
    'one platform: picture and parts were identical on ios, macos and android '
    'with SDK 3.47.9 and package 1.13.0 (android with splashFactory forced '
    'to InkRipple, the documented deviation of the port; the package uses '
    'InkSparkle there)';

/// The well of both scenes: 160 x 56 on surfaceContainer, the part
/// `container`.
Widget _well(SceneContext context) => Material(
  key: partKey('container'),
  color: context.colors.surfaceContainer,
  child: InkWell(
    key: targetKey,
    onTap: () {},
    overlayColor: WidgetStateProperty.resolveWith((Set<WidgetState> states) {
      if (states.contains(WidgetState.pressed)) {
        return context.colors.onSurface.withOpacity(0.1);
      }
      if (states.contains(WidgetState.hovered)) {
        return context.colors.onSurface.withOpacity(0.08);
      }
      if (states.contains(WidgetState.focused)) {
        return context.colors.onSurface.withOpacity(0.1);
      }
      return null;
    }),
    child: const SizedBox(width: 160, height: 56),
  ),
);

final List<Scene> inkScenes = <Scene>[
  Scene(
    id: 'ink/ink_well',
    states: const <String>[
      'enabled',
      'hovered',
      'focused',
      'hovered_focused',
      'pressed-0050',
      'pressed-0150',
      'pressed-0300',
      'pressed-1000',
      'released-0100',
      'released-0300',
    ],
    platforms: const <String>['macos'],
    notes: const <String>[_samePlatforms],
    parts: <Part>[Part.surface('container')],
    builder: _well,
  ),
  // The same well with the touch beside its center: the splash starts where
  // the pointer went down and moves to the center while it grows.
  Scene(
    id: 'ink/ink_well_offset',
    states: const <String>['pressed-0150', 'pressed-0300', 'released-0100'],
    platforms: const <String>['macos'],
    pressAt: const Offset(24, 16),
    notes: const <String>[
      'the touch goes down at (24, 16) from the top left corner of the well',
      _samePlatforms,
    ],
    parts: <Part>[Part.surface('container')],
    builder: _well,
  ),
];
