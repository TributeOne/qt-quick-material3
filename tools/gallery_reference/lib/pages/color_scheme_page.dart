// The counterpart of examples/gallery/pages/ColorSchemePage.qml.
//
// The color scheme in effect: one swatch per role with its name and value. The seed color
// chosen here holds for this page; the brightness comes from the app.
//
// The seed box is Qt's Basic ComboBox on the Qt page (the style has no ComboBox yet,
// docs/decisions/0007); here it is the closest control of the original, a DropdownButton,
// as on the start page. Without a seed the page has the theme's baseline scheme; with one
// it has ThemeData(colorSchemeSeed:), which the Qt side's Theme.colorSchemeSeed ports
// (theme_data.dart:531-538).

import 'package:material_ui/material_ui.dart';

import '../section.dart';
import '../values.dart';

class ColorSchemePage extends StatefulWidget {
  const ColorSchemePage({super.key});

  @override
  State<ColorSchemePage> createState() => _ColorSchemePageState();
}

// The roles of ColorScheme with the role their text is drawn in: the "on" color where
// the scheme has one, otherwise a role that is readable on it. shadow and scrim are
// black in every scheme and have no counterpart (null: their text is white).
const List<(String, String?)> _roles = <(String, String?)>[
  ('primary', 'onPrimary'),
  ('onPrimary', 'primary'),
  ('primaryContainer', 'onPrimaryContainer'),
  ('onPrimaryContainer', 'primaryContainer'),
  ('primaryFixed', 'onPrimaryFixed'),
  ('primaryFixedDim', 'onPrimaryFixedVariant'),
  ('onPrimaryFixed', 'primaryFixed'),
  ('onPrimaryFixedVariant', 'primaryFixedDim'),
  ('secondary', 'onSecondary'),
  ('onSecondary', 'secondary'),
  ('secondaryContainer', 'onSecondaryContainer'),
  ('onSecondaryContainer', 'secondaryContainer'),
  ('secondaryFixed', 'onSecondaryFixed'),
  ('secondaryFixedDim', 'onSecondaryFixedVariant'),
  ('onSecondaryFixed', 'secondaryFixed'),
  ('onSecondaryFixedVariant', 'secondaryFixedDim'),
  ('tertiary', 'onTertiary'),
  ('onTertiary', 'tertiary'),
  ('tertiaryContainer', 'onTertiaryContainer'),
  ('onTertiaryContainer', 'tertiaryContainer'),
  ('tertiaryFixed', 'onTertiaryFixed'),
  ('tertiaryFixedDim', 'onTertiaryFixedVariant'),
  ('onTertiaryFixed', 'tertiaryFixed'),
  ('onTertiaryFixedVariant', 'tertiaryFixedDim'),
  ('error', 'onError'),
  ('onError', 'error'),
  ('errorContainer', 'onErrorContainer'),
  ('onErrorContainer', 'errorContainer'),
  ('surface', 'onSurface'),
  ('onSurface', 'surface'),
  ('surfaceDim', 'onSurface'),
  ('surfaceBright', 'onSurface'),
  ('surfaceContainerLowest', 'onSurface'),
  ('surfaceContainerLow', 'onSurface'),
  ('surfaceContainer', 'onSurface'),
  ('surfaceContainerHigh', 'onSurface'),
  ('surfaceContainerHighest', 'onSurface'),
  ('onSurfaceVariant', 'surface'),
  ('outline', 'surface'),
  ('outlineVariant', 'onSurface'),
  ('shadow', null),
  ('scrim', null),
  ('inverseSurface', 'onInverseSurface'),
  ('onInverseSurface', 'inverseSurface'),
  ('inversePrimary', 'inverseSurface'),
  ('surfaceTint', 'onPrimary'),
];

// the first entry clears the seed: the baseline scheme
const List<Color?> _seeds = <Color?>[
  null,
  Color(0xff6750a4),
  Color(0xff4285f4),
  Color(0xffeb0057),
  Color(0xff00ab46),
  Color(0xff8b4513),
];

Color _roleColor(ColorScheme scheme, String name) {
  return switch (name) {
    'primary' => scheme.primary,
    'onPrimary' => scheme.onPrimary,
    'primaryContainer' => scheme.primaryContainer,
    'onPrimaryContainer' => scheme.onPrimaryContainer,
    'primaryFixed' => scheme.primaryFixed,
    'primaryFixedDim' => scheme.primaryFixedDim,
    'onPrimaryFixed' => scheme.onPrimaryFixed,
    'onPrimaryFixedVariant' => scheme.onPrimaryFixedVariant,
    'secondary' => scheme.secondary,
    'onSecondary' => scheme.onSecondary,
    'secondaryContainer' => scheme.secondaryContainer,
    'onSecondaryContainer' => scheme.onSecondaryContainer,
    'secondaryFixed' => scheme.secondaryFixed,
    'secondaryFixedDim' => scheme.secondaryFixedDim,
    'onSecondaryFixed' => scheme.onSecondaryFixed,
    'onSecondaryFixedVariant' => scheme.onSecondaryFixedVariant,
    'tertiary' => scheme.tertiary,
    'onTertiary' => scheme.onTertiary,
    'tertiaryContainer' => scheme.tertiaryContainer,
    'onTertiaryContainer' => scheme.onTertiaryContainer,
    'tertiaryFixed' => scheme.tertiaryFixed,
    'tertiaryFixedDim' => scheme.tertiaryFixedDim,
    'onTertiaryFixed' => scheme.onTertiaryFixed,
    'onTertiaryFixedVariant' => scheme.onTertiaryFixedVariant,
    'error' => scheme.error,
    'onError' => scheme.onError,
    'errorContainer' => scheme.errorContainer,
    'onErrorContainer' => scheme.onErrorContainer,
    'surface' => scheme.surface,
    'onSurface' => scheme.onSurface,
    'surfaceDim' => scheme.surfaceDim,
    'surfaceBright' => scheme.surfaceBright,
    'surfaceContainerLowest' => scheme.surfaceContainerLowest,
    'surfaceContainerLow' => scheme.surfaceContainerLow,
    'surfaceContainer' => scheme.surfaceContainer,
    'surfaceContainerHigh' => scheme.surfaceContainerHigh,
    'surfaceContainerHighest' => scheme.surfaceContainerHighest,
    'onSurfaceVariant' => scheme.onSurfaceVariant,
    'outline' => scheme.outline,
    'outlineVariant' => scheme.outlineVariant,
    'shadow' => scheme.shadow,
    'scrim' => scheme.scrim,
    'inverseSurface' => scheme.inverseSurface,
    'onInverseSurface' => scheme.onInverseSurface,
    'inversePrimary' => scheme.inversePrimary,
    'surfaceTint' => scheme.surfaceTint,
    _ => throw ArgumentError.value(name, 'name', 'not a role'),
  };
}

class _ColorSchemePageState extends State<ColorSchemePage> {
  int _seedIndex = 0;

  @override
  Widget build(BuildContext context) {
    final ThemeData appTheme = Theme.of(context);
    final Color? seed = _seeds[_seedIndex];
    // The seed holds for this page only, as Theme.colorSchemeSeed on the Qt page's root
    final ThemeData theme = seed == null
        ? appTheme
        : ThemeData(
            platform: appTheme.platform,
            brightness: appTheme.brightness,
            colorSchemeSeed: seed,
          );
    return Theme(
      data: theme,
      child: Builder(
        builder: (BuildContext context) => _content(Theme.of(context)),
      ),
    );
  }

  Widget _content(ThemeData theme) {
    final ColorScheme scheme = theme.colorScheme;
    final List<Widget> swatches = <Widget>[
      for (final (String role, String? textRole) in _roles)
        _Swatch(
          role: role,
          color: _roleColor(scheme, role),
          textColor: textRole == null
              ? const Color(0xffffffff)
              : _roleColor(scheme, textRole),
          borderColor: scheme.outlineVariant,
        ),
    ];
    // The background stays the app's, as the Qt page's window keeps its own scheme
    return PageColumn(
      spacing: 12,
      children: <Widget>[
        Row(
          spacing: 12,
          children: <Widget>[
            const PageText('Seed color'),
            Expanded(
              child: DropdownButton<int>(
                isExpanded: true,
                value: _seedIndex,
                items: <DropdownMenuItem<int>>[
                  for (int i = 0; i < _seeds.length; ++i)
                    DropdownMenuItem<int>(
                      value: i,
                      child: Text(
                        _seeds[i] == null
                            ? 'None (baseline scheme)'
                            : qmlColor(_seeds[i]!),
                      ),
                    ),
                ],
                onChanged: (int? index) {
                  if (index != null) {
                    setState(() => _seedIndex = index);
                  }
                },
              ),
            ),
          ],
        ),
        PageText(
          scheme.brightness == Brightness.dark
              ? 'brightness: Dark'
              : 'brightness: Light',
        ),
        // A grid of two columns, 8 apart in both directions
        Column(
          spacing: 8,
          children: <Widget>[
            for (int i = 0; i < swatches.length; i += 2)
              Row(
                spacing: 8,
                children: <Widget>[
                  Expanded(child: swatches[i]),
                  Expanded(
                    child: i + 1 < swatches.length
                        ? swatches[i + 1]
                        : const SizedBox.shrink(),
                  ),
                ],
              ),
          ],
        ),
      ],
    );
  }
}

/// A swatch: 56 high, a border of 1 in outlineVariant, the role's name and its
/// value in 12 pixels, 8 from the edges.
class _Swatch extends StatelessWidget {
  const _Swatch({
    required this.role,
    required this.color,
    required this.textColor,
    required this.borderColor,
  });

  final String role;
  final Color color;
  final Color textColor;
  final Color borderColor;

  @override
  Widget build(BuildContext context) {
    return Container(
      height: 56,
      padding: const EdgeInsets.all(8),
      alignment: AlignmentDirectional.centerStart,
      decoration: BoxDecoration(
        color: color,
        border: Border.all(color: borderColor),
      ),
      child: Text(
        '$role\n${qmlColor(color)}',
        overflow: TextOverflow.ellipsis,
        style: TextStyle(color: textColor, fontSize: 12),
      ),
    );
  }
}
