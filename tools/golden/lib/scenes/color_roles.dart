// The color roles of the baseline scheme (ThemeData() without a seed) as
// swatches, one part per role. Covers every role of ColorScheme that is not
// deprecated (background, onBackground and surfaceVariant are left out).

import 'package:material_ui/material_ui.dart';

import '../scene.dart';

typedef _Role = (String name, Color Function(ColorScheme scheme) color);

const double _swatchWidth = 48;
const double _swatchHeight = 32;
const double _gap = 8;
const int _perRow = 4;

Scene _swatches(String name, List<_Role> roles) {
  final int rows = (roles.length / _perRow).ceil();
  return Scene(
    id: 'color_roles/$name',
    size: Size(240, rows * _swatchHeight + (rows - 1) * _gap + 32),
    platforms: const <String>['macos'],
    parts: <Part>[for (final _Role role in roles) Part.surface(role.$1)],
    builder: (SceneContext context) => SizedBox(
      width: _perRow * _swatchWidth + (_perRow - 1) * _gap,
      child: Wrap(
        spacing: _gap,
        runSpacing: _gap,
        children: <Widget>[
          for (final _Role role in roles)
            ColoredBox(
              key: partKey(role.$1),
              color: role.$2(context.colors),
              child: const SizedBox(width: _swatchWidth, height: _swatchHeight),
            ),
        ],
      ),
    ),
  );
}

final List<Scene> colorRoleScenes = <Scene>[
  _swatches('primary', <_Role>[
    ('primary', (ColorScheme s) => s.primary),
    ('on_primary', (ColorScheme s) => s.onPrimary),
    ('primary_container', (ColorScheme s) => s.primaryContainer),
    ('on_primary_container', (ColorScheme s) => s.onPrimaryContainer),
  ]),
  _swatches('secondary', <_Role>[
    ('secondary', (ColorScheme s) => s.secondary),
    ('on_secondary', (ColorScheme s) => s.onSecondary),
    ('secondary_container', (ColorScheme s) => s.secondaryContainer),
    ('on_secondary_container', (ColorScheme s) => s.onSecondaryContainer),
  ]),
  _swatches('tertiary', <_Role>[
    ('tertiary', (ColorScheme s) => s.tertiary),
    ('on_tertiary', (ColorScheme s) => s.onTertiary),
    ('tertiary_container', (ColorScheme s) => s.tertiaryContainer),
    ('on_tertiary_container', (ColorScheme s) => s.onTertiaryContainer),
  ]),
  _swatches('error', <_Role>[
    ('error', (ColorScheme s) => s.error),
    ('on_error', (ColorScheme s) => s.onError),
    ('error_container', (ColorScheme s) => s.errorContainer),
    ('on_error_container', (ColorScheme s) => s.onErrorContainer),
  ]),
  _swatches('surfaces', <_Role>[
    ('surface', (ColorScheme s) => s.surface),
    ('on_surface', (ColorScheme s) => s.onSurface),
    ('surface_dim', (ColorScheme s) => s.surfaceDim),
    ('surface_bright', (ColorScheme s) => s.surfaceBright),
    ('surface_container_lowest', (ColorScheme s) => s.surfaceContainerLowest),
    ('surface_container_low', (ColorScheme s) => s.surfaceContainerLow),
    ('surface_container', (ColorScheme s) => s.surfaceContainer),
    ('surface_container_high', (ColorScheme s) => s.surfaceContainerHigh),
    ('surface_container_highest', (ColorScheme s) => s.surfaceContainerHighest),
    ('on_surface_variant', (ColorScheme s) => s.onSurfaceVariant),
  ]),
  _swatches('outline_inverse', <_Role>[
    ('outline', (ColorScheme s) => s.outline),
    ('outline_variant', (ColorScheme s) => s.outlineVariant),
    ('shadow', (ColorScheme s) => s.shadow),
    ('scrim', (ColorScheme s) => s.scrim),
    ('inverse_surface', (ColorScheme s) => s.inverseSurface),
    ('on_inverse_surface', (ColorScheme s) => s.onInverseSurface),
    ('inverse_primary', (ColorScheme s) => s.inversePrimary),
    ('surface_tint', (ColorScheme s) => s.surfaceTint),
  ]),
  _swatches('fixed', <_Role>[
    ('primary_fixed', (ColorScheme s) => s.primaryFixed),
    ('primary_fixed_dim', (ColorScheme s) => s.primaryFixedDim),
    ('on_primary_fixed', (ColorScheme s) => s.onPrimaryFixed),
    ('on_primary_fixed_variant', (ColorScheme s) => s.onPrimaryFixedVariant),
    ('secondary_fixed', (ColorScheme s) => s.secondaryFixed),
    ('secondary_fixed_dim', (ColorScheme s) => s.secondaryFixedDim),
    ('on_secondary_fixed', (ColorScheme s) => s.onSecondaryFixed),
    (
      'on_secondary_fixed_variant',
      (ColorScheme s) => s.onSecondaryFixedVariant,
    ),
    ('tertiary_fixed', (ColorScheme s) => s.tertiaryFixed),
    ('tertiary_fixed_dim', (ColorScheme s) => s.tertiaryFixedDim),
    ('on_tertiary_fixed', (ColorScheme s) => s.onTertiaryFixed),
    ('on_tertiary_fixed_variant', (ColorScheme s) => s.onTertiaryFixedVariant),
  ]),
];
