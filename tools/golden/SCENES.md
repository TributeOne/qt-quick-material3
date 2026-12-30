# Scenes

What each reference under `reference/` shows, and where its numbers come from.
The general rules (states, time points, parts, fonts) are in
[README.md](README.md); this file goes through the components.

Sources are cited as file and line of the package `material_ui` 1.14.0, with
paths below its `lib/src/` (`generated/` is `lib/src/generated/`). Lines marked
"framework" are in the Flutter SDK 3.47.9 below
`packages/flutter/lib/src/`. "Measured" values are read from the measure files
and are in logical pixels.

Platforms: a scene lists `ios` and `macos` where the two differ, and `macos`
alone where a capture on `ios`, `macos` and `android` gave identical files
(`index.json` carries a note on those scenes). The difference between `ios`
and `macos` is always the same two theme values: the visual density (standard
on mobile, compact on desktop, `theme_data.dart:3409`) and the tap target size
(padded on mobile, shrink-wrapped on desktop, `theme_data.dart:480-490`).

## Foundation

### color_roles

Seven scenes of swatches (48 x 32), one part per role, light and dark, `macos`:
`primary`, `secondary`, `tertiary`, `error`, `surfaces`, `outline_inverse`,
`fixed`. Together they cover the 46 roles of `ColorScheme` that are not
deprecated (`color_scheme.dart`, constructor); `background`, `onBackground`
and `surfaceVariant` are left out. The colors are the baseline scheme of
`ThemeData()` without a seed.

### type_scale

Fifteen scenes, one per style, each the line "Hamburg 123" with the part
`label`; light, `body_large` also dark; `macos`. Sizes, weights, line heights
and letter spacing are those of `generated/typography_defaults_m3.g.dart`
(`englishLike`); only the weights 400 and 500 occur. The styles are read from
`Theme.of(context)`: the text theme of a bare `ThemeData` carries colors only.

### shapes

`shapes/scale`: seven boxes of 80 x 72 in `primaryContainer`. The package has
no public constants for the scale; each corner size is the literal its
component defaults use.

| Part | Corner | Used by |
|---|---|---|
| `none` | 0 | `material.dart:529` |
| `extra_small` | 4 | `generated/popup_menu_defaults_m3.g.dart:41` |
| `small` | 8 | `generated/chip_defaults_m3.g.dart:14` |
| `medium` | 12 | `generated/card_defaults_m3.g.dart:28` |
| `large` | 16 | `generated/drawer_defaults_m3.g.dart:32` |
| `extra_large` | 28 | `generated/dialog_defaults_m3.g.dart:15` |
| `full` | stadium | `generated/elevated_button_defaults_m3.g.dart:122` |

### elevation

Six scenes, `level_0` to `level_5`: one `Material` surface of 64 x 48 with a
corner of 12 at `[32, 32]` in a scene of 128 x 112, so the surface has 32 px
around it for its shadow. Part `surface`. Light and dark, `macos`. The
elevations 0, 1, 3, 6, 8, 12 are the steps of the package's level table
(`elevation_overlay.dart:163-170`).

| State | What it shows |
|---|---|
| `plain` | the default `Material`: surface color, the scheme's shadow color (`material.dart:460`), no surface tint (`surfaceTintColor` is null) |
| `tinted` | the scheme's `surfaceTint` is passed, which the package blends in with the opacities 0, 0.05, 0.08, 0.11, 0.12, 0.14 by level (`elevation_overlay.dart:164-169`) |

At level 0 the two states are the same picture, and the surface cannot be
told from the background.

The shadow is drawn by the engine for the pixel ratio 3, the ratio of all
references (see "Pixel ratio" in the README). Measured down the middle column
in light, it reaches 2.33, 6.67, 13.33, 17.67 and 26.67 px below the surface
at the levels 1 to 5 (in dark 1.67, 5, 10, 13.33 and 20.33), so no shadow
touches the scene's edge.

Shadows blur differently across renderers. Rendered with Impeller instead of
Skia (see "Renderer" in the README), the `plain` scenes show in light 0.01 %,
0.01 %, 0.02 %, 0.92 % and 1.46 % different pixels at the levels 1 to 5, and
none in dark. No tolerance is set for these scenes yet.

### ink

`ink/ink_well`: an `InkWell` on a 160 x 56 `Material` in `surfaceContainer`;
light and dark. The splash is `InkRipple` (`theme_data.dart:510-515`; on
android the package would use `InkSparkle`).

The `InkWell` gets an overlay color the way the package's M3 components give
one to theirs: resolved by state in the order pressed, hovered, focused with
the opacities 0.1, 0.08 and 0.1 (the structure of
`generated/text_button_defaults_m3.g.dart:39-51`), here of `onSurface`. A bare
`InkWell` would show the theme's legacy ink colors instead
(`theme_data.dart:563-564, 597-598`), which no M3 component uses.

How the overlay color is used (`ink_well.dart`):

- Each highlight has its own color, resolved with its own state alone: the
  pressed highlight with `pressed`, the focus highlight with `focused`, the
  hover highlight with `hovered` (lines 1418-1437). Highlights that are active
  together are painted one over the other; a hovered and focused well shows
  8 % and 10 % (the state `hovered_focused`).
- The splash takes the color resolved with all current states when it is
  created (lines 1132-1135) and while it is the current one (lines
  1440-1443). It is created by the pointer going down, so `pressed` decides:
  10 %. Once the pointer is lifted the splash is no longer the current one and
  keeps that color while it fades.
- While the pointer is held, the pressed highlight (10 %) and the splash
  (10 %) are both painted.

| State | What it shows | Center pixel, light / dark |
|---|---|---|
| `enabled` | the bare surface | `#f3edf7` / `#211f26` |
| `hovered` | the hover highlight, 8 %; fades in over 50 ms (`ink_well.dart:1039`) | `#e2dde6` / `#302e35` |
| `focused` | the focus highlight, 10 %; fades in over 50 ms like the hover highlight (`ink_well.dart:1037-1039`; the 200 ms of line 1036 are the pressed highlight's) | `#ddd8e1` / `#35333a` |
| `hovered_focused` | keyboard focus and the mouse on the center, both settled: the focus highlight, 10 %, and the hover highlight, 8 %, one over the other | `#cec9d2` / `#434148` |
| `pressed-0050` | ripple of radius 27.5, still fading in (75 ms, `ink_ripple.dart:20`); the pressed highlight is a quarter of the way in (200 ms, `ink_highlight.dart:15`) | `#e0dae3` / `#333138` |
| `pressed-0150` | ripple of radius 37.5 | `#cfcad3` / `#424047` |
| `pressed-0300` | ripple of radius 59, highlight complete | `#c9c5cd` / `#47454c` |
| `pressed-1000` | ripple at its full radius, covering the box: while the pointer is held the radius takes 1 s (`ink_ripple.dart:19`) | `#c9c5cd` / `#47454c` |
| `released-0100` | 100 ms after the pointer was lifted (it was held 200 ms): the radius finishes within 225 ms (`ink_ripple.dart:21, 200`), the highlight fades out | `#d3ced7` / `#3e3c43` |
| `released-0300` | the ripple fades out: 375 ms in all, its alpha only in the last 150 ms (`ink_ripple.dart:22, 26, 193-195`) | `#e8e2ec` / `#2b2930` |

The radius runs from 30 % of the target radius to the target radius plus 5 px
with `Curves.ease` (`ink_ripple.dart:158, 192`). The target radius is half the
diagonal of the well (`ink_ripple.dart:49-52`), 84.76 here; the radii in the
table are measured on the center row and agree with that rule (27.55, 37.36,
58.45).

`ink/ink_well_offset`: the same well, with the touch going down at (24, 16)
from the well's top left corner instead of its center (80, 28). States
`pressed-0150`, `pressed-0300`, `released-0100`; light and dark; part
`container`.

- The ripple is centered on the point of the touch when it is created
  (`ink_ripple.dart:138`) and moves from there to the center of the well on a
  straight line, by the same eased fraction of the way the radius has grown
  (`ink_ripple.dart:239-244`: a linear interpolation between the two points
  at `Curves.ease` of the radius controller's value).
- The radius does not depend on where the touch went down: the target radius
  is computed from the size of the well alone (`ink_ripple.dart:43-53`), so
  the radii are those of `ink/ink_well` at the same time points.
- The ripple is clipped to the box of the well (`ink_ripple.dart:37-38, 254`).
  At `pressed-0150` it reaches the left and the top edge but not the center
  of the well, which shows the pressed highlight alone.

| State | Center of the ripple, from the well's top left | Radius | By the rule | Center pixel of the well, light / dark |
|---|---|---|---|---|
| `pressed-0150` | (34.34, 18.20) | 37.29 | (34.39, 18.23), 37.36 | `#e3dde7` / `#302d35` |
| `pressed-0300` | (52.84, 22.21) | 58.54 | (52.75, 22.16), 58.45 | `#c9c5cd` / `#47454c` |
| `released-0100` | (75.53, 26.94) | 83.74 | (75.12, 26.95), 84.15 | `#d3ced7` / `#3e3c43` |

Center and radius are measured by fitting a circle to the edge of the ripple
in the light picture; the dark picture gives the same values within 0.02.
The same fit on `ink/ink_well` gives the radii 37.29 and 58.54 around the
center of the well. The eased fractions behind the rule's values are 0.1855
at 150 ms and 0.5133 at 300 ms. In `released-0100` the controller stands at
0.2 when the pointer is lifted and runs the remaining 0.8 in that share of
the 225 ms, 180 ms (`ink_ripple.dart:199-201`; framework
`animation/animation_controller.dart:661-666`), so it is at 0.644 after
100 ms, eased 0.9128. The ripple is then a flat arc inside the well, which
the fit follows less closely.

### icon

`icon/common`: twelve Material Icons at the default size of 24, one part each,
light and dark. `icon/sizes`: one icon at 18, 24, 36 and 48. An icon part is
the box of the glyph, a square of the icon's size.

### animated_icon

`animated_icon/play_pause` (light and dark): `AnimatedIcons.play_pause` at 32
and the progress 0, 0.25, 0.5, 0.75 and 1, in the color of the theme's icons;
`animated_icon/translucent`: the same in black at 38 %, where the third of its
three paths shows over the middle of the triangle at 0. An icon part is the
box of the icon, `progress_<percent>`. The numbers of the paths are compared
apart from the pictures, by `tools/animated_icons`.

## Buttons

### text_button, filled_button, filled_tonal_button, outlined_button, elevated_button

Per component: `label` (states `enabled`, `hovered`, `focused`, `pressed-0150`,
`disabled`; light and dark), `icon` (the `.icon` constructor; `enabled`,
`disabled`; light) and `icon_end` (the same with `IconAlignment.end`,
`button_style_button.dart:61-67`: the label, then the icon; the paddings and
the sizes are those of `icon`). `filled_tonal_button` is `FilledButton.tonal`.
Platforms `ios` and `macos`.

Parts: `container` is the button's `Material`, `label`, `icon` (18 px,
`generated/filled_button_defaults_m3.g.dart:94`), `tap_target` the outer box.

| Measured | ios | macos |
|---|---|---|
| container height | 40 | 32 |
| tap target height | 48 | 32 (the container's rect) |
| text button, label "Label": container width | 64 (the minimum) | 58.618 |
| filled button: container width | 82.618 | 82.618 |

The minimum size is 64 x 40 (`generated/filled_button_defaults_m3.g.dart:88-89`,
`generated/text_button_defaults_m3.g.dart:69-70`); density and tap target size
come from the theme (`generated/filled_button_defaults_m3.g.dart:128, 131`).
On `macos` the compact density takes 8 px off the height and 8 px off the
minimum width, and nothing pads the tap target
(`button_style_button.dart:610-617`).

The elevated button measures as the filled one. Its elevation is 1, 3 while
hovered and 0 while disabled
(`generated/elevated_button_defaults_m3.g.dart:66-81`); the shadow lies outside
of `container`.

The package also carries Material 3 Expressive defaults for these buttons
(`generated/*_defaults_m3e.g.dart`, chosen in `filled_button.dart:553-556`,
`text_button.dart:490-492`, `outlined_button.dart:467-469` and
`elevated_button.dart:512-528`). They are off by
default. The scenes below switch them on, and no other scene uses them.

#### Material 3 Expressive: expressive_label, expressive_sizes, expressive_icon, expressive_square, expressive_selected

Per component, the button below its component theme of the variant
`StyleVariant.material3Expressive` (`FilledButtonTheme` for both filled buttons,
`TextButtonTheme`, `OutlinedButtonTheme`, `ElevatedButtonTheme`), which is all that differs from the
scenes above; the size and the shape are `ButtonStyle.sizeVariant` and
`shapeVariant` of the button's own style (`button_style.dart:496, 521`).

| Scene | What | Captures |
|---|---|---|
| `expressive_label` | the default size and shape, small and round; states `enabled`, `hovered`, `focused`, `pressed-0150`, `disabled` | `ios`, light and dark |
| `expressive_sizes` | the five sizes below each other, 8 apart, 320 x 448 | `ios` and `macos`, light |
| `expressive_icon` | the same with the `.icon` constructor | `ios`, light |
| `expressive_square` | `ButtonShapeVariant.square`, small; states `enabled`, `pressed-0150` | `ios`, light |
| `expressive_selected` | a toggle button: `enabled` is `isSelected: false`, `selected` is `isSelected: true`. Not for `text_button`, which has no `isSelected` (`text_button.dart:105-124`) | `ios`, light and dark |

Parts: `container`, `label`, `tap_target` as above. The two scenes of the sizes
have them per size, `container_<size>`, `label_<size>`, `tap_target_<size>` and
in `expressive_icon` also `icon_<size>`, for `xsmall`, `small`, `medium`, `large`
and `xlarge`.

The lines below are those of `generated/filled_button_defaults_m3e.g.dart`; the
other four files have the same values in their own lines.

| Measured, by size | xsmall | small | medium | large | xlarge |
|---|---|---|---|---|---|
| container height (minimum size, lines 184-190) | 32 | 40 | 56 | 96 | 136 |
| tap target height | 48 | 48 | 56 | 96 | 136 |
| padding left and right (lines 174-181) | 12 | 16 | 24 | 48 | 64 |
| label "Label": width x line height (text style, lines 46-53) | 34.618 x 20 | 34.618 x 20 | 39.742 x 24 | 57.973 x 32 | 77.297 x 40 |
| container width | 64 (the minimum) | 66.618 | 87.742 | 153.973 | 205.297 |
| icon (lines 196-202) and its gap to the label (lines 37-43) | 20, 4 | 20, 8 | 24, 8 | 32, 12 | 40, 16 |
| container width with the icon | 82.618 | 94.618 | 119.742 | 197.973 | 261.297 |

- Density and tap target size are the defaults' own, `VisualDensity.standard` and
  `MaterialTapTargetSize.padded` (lines 328, 331), not the theme's: the picture
  and the parts of `expressive_sizes` are the same on `ios` and `macos`, byte for
  byte, and both are kept to show it. The other scenes name `ios` only.
- The padding is the same with an icon and does not follow the text scale
  (`filled_button.dart:563-564`), and there is none above and below.
- Shape (lines 247-323): at rest a stadium, with `ButtonShapeVariant.square` a
  rounded rectangle of 12, 12, 16, 28, 28 by the size; pressed a rounded
  rectangle of 8, 8, 12, 16, 16; the selected toggle button has the shape the
  other variant has at rest. The `Material` goes from one shape to the next
  over 200 ms along `Curves.fastOutSlowIn` (`material.dart:544`,
  `constants.dart:39`), so `pressed-0150` is on the way: the corner of
  `expressive_label` is 8.485 there (from 20 to 8), that of
  `expressive_square` 8.162 (from 12 to 8); see `tools/shape_reference` for the
  numbers at other times. The ink is clipped to the pressed shape from the
  first moment (`button_style_button.dart:596`).
- Colors: the disabled container is `onSurface` at 10 % (line 59), also that of
  the text button (`generated/text_button_defaults_m3e.g.dart:57`), which has
  none in Material 3. The filled button has no elevation under the mouse
  (lines 159-171). The outlined button's label is `onSurfaceVariant` and its
  side `outlineVariant` in every state, focused and disabled too
  (`generated/outlined_button_defaults_m3e.g.dart:74-113, 199-239`), 1 wide up
  to medium, 2 for large and 3 for xlarge (lines 204-210). The elevated button
  has the elevation 1 in every state but disabled
  (`generated/elevated_button_defaults_m3e.g.dart:159-171`).
- The toggle button (`expressive_selected`): not selected, the filled button
  is `surfaceContainer` with `onSurfaceVariant` (lines 65, 98), the tonal one
  as the plain one, the outlined and the elevated one too; selected, `primary`
  with `onPrimary`, the elevated one too
  (`generated/elevated_button_defaults_m3e.g.dart:62, 86`), tonal `secondary` with `onSecondary`
  (`generated/filled_tonal_button_defaults_m3e.g.dart:62, 86`), outlined
  `inverseSurface` with `onInverseSurface` and no side
  (`generated/outlined_button_defaults_m3e.g.dart:64-66, 89, 201-203`), each a
  rounded rectangle of 12.

### icon_button

`standard` (light and dark; also the state `selected`), `filled`,
`filled_tonal`, `outlined` (light); states as above; `ios` and `macos`.
Parts `container`, `icon`, `tap_target`.

- Container 40 x 40 on both platforms (minimum size,
  `generated/icon_button_defaults_m3.g.dart:82-83`), icon 24 (line 91); tap
  target 48 x 48 on `ios`, the container's rect on `macos`.
- `selected` is a toggle button (`isSelected: true`) showing its
  `selectedIcon`. In every other state `isSelected` is null: a plain button,
  not an unselected toggle.
- The outlined button uses the same overlay for hover and focus, 8 % of
  `onSurfaceVariant` (`generated/outlined_icon_button_defaults_m3.g.dart:68-72`),
  so those two pictures have the same fill.

The package also carries Material 3 Expressive defaults for the four
(`generated/icon_button_defaults_m3e.g.dart`,
`filled_icon_button_defaults_m3e.g.dart`,
`filled_tonal_icon_button_defaults_m3e.g.dart`,
`outlined_icon_button_defaults_m3e.g.dart`, chosen in
`icon_button.dart:789, 1146-1183`). They are off by default. The scenes below
switch them on, and no other scene uses them.

#### Material 3 Expressive: expressive_<kind>, expressive_<kind>_sizes, expressive_<kind>_square, expressive_<kind>_selected, expressive_<kind>_selected_states, expressive_<kind>_unselected

Per kind (`standard`, `filled`, `filled_tonal`, `outlined`), the button below an
`IconButtonTheme` of the variant `StyleVariant.material3Expressive`, which is
all that differs from the scenes above; the size, the width and the shape are
`ButtonStyle.sizeVariant`, `iconButtonWidth` and `shapeVariant` of the button's
own style (`button_style.dart:496, 508, 521`).

| Scene | What | Captures |
|---|---|---|
| `expressive_<kind>` | the default size, width and shape: small, standard, round; a plain button (`isSelected: null`); states `enabled`, `hovered`, `focused`, `pressed-0150`, `disabled` | `ios`, light and dark |
| `expressive_<kind>_sizes` | the five sizes below each other, 8 apart, each row with the widths narrow, standard and wide beside each other, 8 apart; 480 x 448 | `ios` and `macos`, light |
| `expressive_<kind>_square` | `ButtonShapeVariant.square`, small; states `enabled`, `pressed-0150` | `ios`, light |
| `expressive_<kind>_selected` | a toggle button with a `selectedIcon`: `enabled` is `isSelected: false`, `selected` is `isSelected: true`, `disabled` is the selected one without `onPressed` | `ios`, light and dark |

| `expressive_<kind>_selected_states` | the selected toggle button under the pointer: states `hovered`, `pressed-0150`. A scene of its own, since a state names what the pointer does | `ios`, light |
| `expressive_<kind>_unselected` | the toggle button that is not selected (`isSelected: false`) without `onPressed`: state `disabled` | `ios`, light |

Parts: `container`, `icon`, `tap_target` as above. The scene of the sizes has
them per button, `container_<size>_<width>`, `icon_<size>_<width>`,
`tap_target_<size>_<width>`, for `xsmall`, `small`, `medium`, `large`, `xlarge`
and `narrow`, `standard`, `wide`.

The lines below are those of `generated/icon_button_defaults_m3e.g.dart`; the
other three files have the same values in their own lines.

| Measured, by size | xsmall | small | medium | large | xlarge |
|---|---|---|---|---|---|
| container, narrow (minimum size, lines 142-168) | 28 x 32 | 32 x 40 | 48 x 56 | 64 x 96 | 104 x 136 |
| container, standard | 32 x 32 | 40 x 40 | 56 x 56 | 96 x 96 | 136 x 136 |
| container, wide | 40 x 32 | 52 x 40 | 72 x 56 | 128 x 96 | 184 x 136 |
| tap target, narrow | 48 x 48 | 48 x 48 | 48 x 56 | 64 x 96 | 104 x 136 |
| tap target, standard | 48 x 48 | 48 x 48 | 56 x 56 | 96 x 96 | 136 x 136 |
| tap target, wide | 48 x 48 | 52 x 48 | 72 x 56 | 128 x 96 | 184 x 136 |
| padding left and right: narrow, standard, wide (lines 98-140) | 4, 6, 10 | 4, 8, 14 | 12, 16, 24 | 16, 32, 48 | 32, 48, 72 |
| padding above and below | 6 | 8 | 16 | 32 | 48 |
| icon (lines 174-180) | 20 | 24 | 24 | 32 | 40 |

- Density and tap target size are the defaults' own, `VisualDensity.standard` and
  `MaterialTapTargetSize.padded` (lines 267, 270), not the theme's: the picture
  and the parts of `expressive_<kind>_sizes` are the same on `ios` and `macos`,
  byte for byte, and both are kept to show it. The other scenes name `ios` only.
- Shape (lines 183-259): the shapes of the label buttons' Expressive form. At
  rest a stadium, with `ButtonShapeVariant.square` a rounded rectangle of 12,
  12, 16, 28, 28 by the size; pressed a rounded rectangle of 8, 8, 12, 16, 16;
  the selected toggle button has the shape the other variant has at rest.
  `pressed-0150` is on the way, as that of the label buttons: the corner of
  `expressive_<kind>` is 8.485 there (from 20 to 8), that of
  `expressive_<kind>_square` 8.162 (from 12 to 8).
- Colors of the plain button: as in Material 3, but the disabled fill of the
  filled kinds, `onSurface` at 10 %
  (`generated/filled_icon_button_defaults_m3e.g.dart:46-48`), and the outlined
  kind: its side is `outlineVariant` in every state, disabled too, and its
  overlay 10 % of `onSurfaceVariant` while pressed and while focused
  (`generated/outlined_icon_button_defaults_m3e.g.dart:71-94, 272-299`), so
  `focused` and `hovered` differ, which they do not in Material 3.
- The toggle button (`expressive_<kind>_selected`): not selected, the standard
  kind is as the plain one, the filled kind `surfaceContainer` with
  `onSurfaceVariant` (`generated/filled_icon_button_defaults_m3e.g.dart:52-54,
  67-69`), the tonal and the outlined kind as the plain one; selected,
  `primary` as the icon's color, filled `primary` with `onPrimary`, tonal
  `secondary` with `onSecondary`
  (`generated/filled_tonal_icon_button_defaults_m3e.g.dart:49-51, 64-66`),
  outlined `inverseSurface` with `onInverseSurface` and no side
  (`generated/outlined_icon_button_defaults_m3e.g.dart:52-54, 64-66, 274-276`),
  each a rounded rectangle of 12 showing the selected icon. The selected one
  disabled keeps that shape, with the fill `onSurface` at 10 %, for the outlined
  kind too (lines 46-49 there), and none for the standard kind.
- `expressive_<kind>_selected_states`: the overlay is the selected icon's
  color, 8 % hovered and 10 % pressed (`primary` for the standard kind,
  `generated/icon_button_defaults_m3e.g.dart:62-72`); `pressed-0150` is on the
  way from the rounded rectangle of 12 to that of 8, at 8.162, with the ink
  clipped to the pressed shape.
- `expressive_<kind>_unselected`: disabled, the toggle button that is not
  selected is a stadium with the icon in `onSurface` at 38 %; the filled and
  the tonal kind have the fill `onSurface` at 10 %, the outlined kind its side
  in `outlineVariant` and no fill
  (`generated/outlined_icon_button_defaults_m3e.g.dart:46-50, 277-288`).

### floating_action_button

`FloatingActionButton.extended`: `label` (the label alone) and `icon` (an icon
before it), both in the states `enabled`, `hovered`, `focused`, `pressed-0150`
and `disabled`, light and dark, `ios` and `macos`. Parts `container`, `label`,
`icon`, `tap_target`.

- 56 high on both platforms (`generated/fab_defaults_m3.g.dart:21`): the theme's
  density does not reach it (`floating_action_button.dart:708-729`). Padding 20,
  16 before an icon (lines 69-70), icon 24 (line 65), 8 between icon and label
  (line 22), corners 16 (lines 55-57). The tap target is the container's rect.
- Elevation 6, hovered 8 (lines 13-16). `disabled` looks like `enabled`
  (`floating_action_button.dart:55-59, 647-651`).
- `pressed-0150` has two colors: the theme's highlight (`theme_data.dart:597`),
  since the button names none (`ink_well.dart:1076`), and the splash in
  `onPrimaryContainer` (line 38).

#### Material 3 Expressive: expressive_label, expressive_icon

The same two below a `FloatingActionButtonTheme` of the variant
`StyleVariant.material3Expressive`, with which the button is built on a
`ButtonStyleButton` with the defaults of `generated/fab_defaults_m3e.g.dart`
(`floating_action_button.dart:536-541, 553-608`); the lines below are that
file's. The same states, light and dark, `ios` only. No other scene uses the
variant.

- 56 high (lines 89-103), padding 16 at both ends, with an icon too (lines
  84-87), icon 24 (lines 105-110), 8 between icon and label (line 28), corners
  16 in every state (lines 124-126). The label is `titleMedium` (lines 31-32):
  "Label" is 39.742 x 24, so the container is 71.742 wide, 103.742 with the
  icon. The tap target is the container's rect.
- Elevation 6, hovered 8, pressed 6 (lines 71-81), the shadow in the scheme's
  `shadow` (line 64). `disabled` looks like `enabled` (lines 35-45, 75).
- The overlay is `onPrimaryContainer` at 8 % hovered and 10 % focused and
  pressed (lines 48-61); `pressed-0150` has that one color, with no highlight
  under the splash (`button_style_button.dart:594-595`).

#### The regular, the small and the large button: regular, small, large

The button of the unnamed constructor, of `FloatingActionButton.small` and of
`FloatingActionButton.large` (`floating_action_button.dart:119, 164, 207`),
each with the icon `add` as its child, in the same states, light and dark,
`ios` and `macos`. Parts `container`, `icon`, `tap_target`. The scenes of the
large button are 160 x 144, the others 160 x 96. The lines below are those of
`generated/fab_defaults_m3.g.dart`.

- `regular`: 56 x 56 (line 18), corners 16 (lines 46-48), icon 24 (line 62) in
  the middle. `small`: 40 x 40 (line 19), corners 12 (lines 49-51), icon 24
  (line 63). `large`: 96 x 96 (line 20), corners 28 (lines 52-54), icon 36
  (line 64). No padding (`button.dart:69`), and no density: the sizes are the
  same on `macos` (`button.dart:70`).
- The tap target is the container's rect, except for `small` on `ios`: the
  theme pads tap targets there, so it is 48 x 48 with the container in its
  middle (`button.dart:420-437`); on `macos` it is the container's 40 x 40.
- Elevations, colors and `pressed-0150` as in `label` and `icon` above.

#### Material 3 Expressive: expressive_regular, expressive_small, expressive_large

The same three below a `FloatingActionButtonTheme` of the variant
`StyleVariant.material3Expressive`; the same states, light and dark, `ios`
only. The lines below are those of `generated/fab_defaults_m3e.g.dart`.

- The sizes of Material 3: 56, 40 and 96 as the minimum and the maximum size
  (lines 89-102), corners 16, 12 and 28 in every state (lines 113-127), icons
  24, 24 and 36 (lines 105-110), no padding (line 85). The tap target is the
  theme's (line 136): `expressive_small` is 48 x 48 around its container of
  40 x 40.
- Elevations, the shadow's color and the overlay as in `expressive_label` and
  `expressive_icon` above.

### segmented_button

`SegmentedButton<int>` with three segments, single selection; `ios` and
`macos`. `label` ("Day", "Week", "Month", the second selected; states
`enabled`, `hovered`, `focused`, `pressed-0150`, `disabled`; light and dark)
with the interactive states on the first segment, which is not selected;
`selected` (the same button; `hovered`, `focused`, `pressed-0150`; light) with
them on the second one, which is; `icon` (an icon before each label,
`calendar_view_day`, `calendar_view_week`, `calendar_view_month`; `enabled`,
`disabled`; light), where the selected segment shows the check in place of its
icon; `stretched` ("All", "Bookmarked", "On this device", the first selected;
the button in a `SizedBox` 320 wide; `enabled`; light).

Parts: `container` (the outline's stadium), `segment_0..2` (the `Material` of
each segment's `TextButton`), `label_0..2`, `check` (the selected segment's
check) or `icon_0..2`, `tap_target` (the button's box). Disabled is
`onSelectionChanged: null`, which disables every segment
(`segmented_button.dart:467, 643`).

- Each segment is a `TextButton` (`segmented_button.dart:630-645`) with the
  defaults of `generated/segmented_button_defaults_m3.g.dart` over those of
  `TextButton`; its shape is a plain rectangle (line 561) and its minimum size
  TextButton's 64 x 40 (`generated/text_button_defaults_m3.g.dart:69-70`; the
  segmented style's own `minimumSize` is left out, lines 550-570). Paddings 12
  and 8 (`text_button.dart:564`), with an icon or the check 12 and 16
  (`segmented_button.dart:604-614`); icon 18 (defaults line 82), 8 before the
  label (line 623).
- All segments are as wide as the widest and as high as the tallest
  (`segmented_button.dart:975-995`); a width given to the button is split
  equally (lines 980-987). The render object gives each segment tight
  constraints (lines 1064-1073), so a segment's `Material` is as high as the
  whole button, tap target included; what it paints is clipped to the stadium
  inside the outline's stroke (lines 1090-1108).
- The outline is a `StadiumBorder` of `outline` (defaults lines 83-89),
  `onSurface` at 0.12 when disabled, painted into the button's box less the
  tap target's padding: 40 high in a box of 48 on `ios`, 32 on `macos`
  (lines 683-703, 1087-1089). Dividers of 1 in the same color lie centered on
  the boundaries, as high as the outline (lines 1142-1150).
- Colors (defaults lines 19-79): the selected segment `secondaryContainer`
  with `onSecondaryContainer`, the others no fill with `onSurface`, the overlay
  the foreground at 0.1 pressed, 0.08 hovered and 0.1 focused; disabled no
  fill, also when selected, and `onSurface` at 0.38.

| Measured | ios | macos |
|---|---|---|
| button height (tap target) | 48 | 32 |
| container (outline) height | 40, 4 below the top | 32 |

### filter_chip

`FilterChip` with the label "Albums", 160 x 80; `ios` and
`macos`. `label` (not selected) and `selected` (selected, with the check mark):
states `enabled`, `hovered`, `focused`, `pressed-0150`, `disabled`; light and
dark. `select` (light): the chip is selected (`selecting-0060`,
`selecting-0120`) or deselected (`deselecting-0030`) right after its first
frame. `avatar` (`Icon(Icons.album)` as the avatar; light and dark): `enabled`
(not selected) and `selected`. `delete` (a chip with `onDeleted`; light and
dark): `enabled` and `disabled`. `delete_button` (the same chip, the pointer
and the focus on its delete icon, without the delete button's tooltip; light
and dark): `hovered`, `focused`, `pressed-0150`. `elevated`
(`FilterChip.elevated`; light and dark): `enabled`, `selected` and `disabled`;
its values are those of `choice_chip/elevated` below.

Parts: `container` (the chip's `Material`, `chip.dart:1385`), `label`, `avatar`
(the glyph of the avatar's icon, 18), `checkmark` (the square the check mark is
painted in, computed: it has no box of its own), `tap_target` (the chip's outer
box). `checkmark` is a part of `selected`, of every state of `select` and of
the state `selected` of `avatar`. `delete_icon` (the glyph of the delete icon,
18) is a part of `delete` and `delete_button`. Disabled is `onSelected: null`
(`filter_chip.dart:250`); the disabled chip of `delete` keeps `onDeleted`.

- The chip is a `RawChip` with the defaults of
  `generated/filter_chip_defaults_m3.g.dart` (`filter_chip.dart:255-302`): a
  rounded rectangle of 8 (line 13), padding 8 (line 100), the label in
  `labelLarge` with 8 to each side (lines 35, 111-119).
- The render object is as high as its content, 20, the label's line, since the
  32 of `_kChipHeight` less the padding is 16 (`chip.dart:38, 1931-1934`), with
  half of the density's vertical adjustment and the padding: 36, or 32 with the
  compact density (lines 1947-1956). The `Material` is 1 larger on every side:
  the chip paints its fill and its side with an `Ink` (lines 1413-1417), which
  pads its child by the width of the shape's side
  (`ink_decoration.dart:263-270, 321-324`; framework:
  `painting/shape_decoration.dart:178`, `painting/borders.dart:303, 666`), also
  where the side is transparent, as on a selected chip. So the label is 17 from
  the left and 9 from the top of the container, 7 on `macos`.
- Where the theme pads tap targets the chip's outer box is at least 48 by 48
  with the density's adjustment, the `Material` in its middle (lines
  1468-1483).
- The slot of the avatar is a square of the content's height, 20 (lines
  1861-1862). A selected chip that shows its check mark has it without an
  avatar too: the chip is 20 wider (lines 1864-1868). The check mark is painted
  in three quarters of the slot, an eighth in (lines 2166-2171): 15, at 11.5 in
  the container. An icon as the avatar is 18 (defaults, line 96), in the slot's
  middle. Over an avatar the check mark is painted on a scrim, `#191919` at
  0x60 of 0xff, in the slot's circle (lines 51, 2152-2165).
- Colors (defaults, lines 35-97): the label `onSurfaceVariant`, the side
  `outlineVariant` and no fill; selected the fill `secondaryContainer`, a
  transparent side, the label and the check mark `onSecondaryContainer`; an
  avatar's icon `primary`, selected `onSecondaryContainer`. Disabled: the
  label, the check mark and the icon `onSurface` through a layer of 0x61 of
  0xff (`chip.dart:41, 2089-2101`), the side `onSurface` at 0.12, selected no
  side and a fill of `onSurface` at 0.12. The `Material` below the fill is
  opaque, in the theme's `canvasColor`, `surface` (`material.dart:452-455`,
  `theme_data.dart:548`). The side is painted twice, by the `Ink` and by the
  `Material` over all it holds (`material.dart:203, 943-949`), so a translucent
  side is denser than its color says.
- The ink is the theme's: the chip's `InkWell` is given no color
  (`chip.dart:1392-1409`), so hovered is black at 0.04, focused at 0.12, and
  the press a highlight `#bcbcbc` at 0x66 with a splash `#c8c8c8` at 0x66, in
  dark white and `#cccccc` at 0x40 (`theme_data.dart:563-564, 597-598`). The
  splash begins on the chip's middle line wherever the touch is
  (`chip.dart:1550-1571`).
- `select`: the selection runs 195 ms and the avatar's drawer 150 ms, along
  `Curves.fastOutSlowIn` (`chip.dart:44, 47, 1042-1062`). The slot opens with
  the drawer: 12.267 of its 20 after 60 ms and 19.506 after 120 ms, and the
  check mark's strokes are drawn in the selection's last 150 ms (lines 45,
  1050, 2131-2148). On the way back the slot closes within the first 100 of the
  selection's 195 as shares of the drawer's 150 ms (still 17.667 after 30 ms)
  and the whole check mark fades within 50 ms (lines 46, 48, 1051, 1060,
  2113-2125). The fill, the label's color and the `Ink`'s side change at once
  (lines 1153-1175), the `Material`'s side over 75 ms (lines 980, 1389): at
  `selecting-0060` a rest of it is still around the selected chip.
- `delete`: a chip with `onDeleted` has a delete icon, `Icons.clear` at 18
  (`filter_chip.dart:261`), in the middle of a slot like the avatar's after the
  label's padding (`chip.dart:1875-1882, 2047-2049`): the chip is 20 wider, the
  icon 74.56 from the container's left. Its color is `onSurfaceVariant`,
  selected `onSecondaryContainer`, disabled `onSurface` through the layer of
  0x61 of 0xff (defaults, lines 76-80; `chip.dart:2225-2249`).
- `delete_button`: the delete icon is a button of its own, an `InkWell` with a
  `CircleBorder` (`chip.dart:1291-1297`), and a tap in the last 28 of the width
  inside the padding, or in the padding after them, at any height, is its tap
  (lines 1886-1909, 2377-2414). Its highlights are circles in its box, the
  icon's 18, in the theme's colors as the chip's; its splash has a radius of
  0.45 of 32 and is not held in that box (lines 1293-1295, 2343-2374). The chip
  around it stays hovered under the pointer, and shows the focus while the
  delete button has it, since its `InkWell` has the focus of all that is in it
  (`ink_well.dart:1194-1203`): `hovered` is 0.04 on the chip and 0.04 more in
  the circle, `focused` 0.12 and 0.12 more. The chip shows no press
  (`ink_well.dart:1205-1210`). The tap of the delete button competes with the
  tap of the chip, so its tap down comes at the recognizer's deadline, 100 ms
  after the touch (framework: `gestures/tap.dart:212, 343-345`,
  `gestures/constants.dart:14`; the scene's `pressDelay`): `pressed-0150` is 50
  ms of the highlight, a quarter of `#bcbcbc` at 0x66, and of the splash. The
  scene has an empty `deleteButtonTooltipMessage`, which is no tooltip
  (`tooltip.dart:545-547`): the "Delete" of the default
  (`material_localizations.dart:1086`) would lie over the hovered picture.

| Measured | ios | macos |
|---|---|---|
| chip height (tap target) | 48 | 34 |
| container | 38 high, 5 below the top | 34 high |
| container width | 82.561, selected or with an avatar 102.561 | the same |
| label | 48.561 x 20, 17 from the container's left (37 after the slot), 9 from its top | 7 from its top |
| check mark | 15 x 15, 11.5 from the container's left and top | 9.5 from its top |
| avatar's icon | 18 x 18, 10 from the container's left and top | 8 from its top |
| container width with a delete icon | 102.561 | the same |
| delete icon | 18 x 18, 74.56 from the container's left, 10 from its top | 8 from its top |

### chip, action_chip, choice_chip, input_chip

The other chips, each with the label "Albums", 160 x 80; `ios` and `macos`; light
and dark. They are the `RawChip` of `filter_chip` with other defaults, so sizes,
places, ink and parts are the ones described there.

- `chip`: `Chip`. `label`, `avatar` (`Icon(Icons.album)`) and `delete`
  (`onDeleted`): `enabled`. `delete_button` (the pointer and the focus on the
  delete icon, without its tooltip): `hovered`, `focused`, `pressed-0150`. The
  delete icon is `Icons.cancel` (`chip.dart:52, 879`). A `Chip` takes no tap
  (`tapEnabled` false, `chip.dart:767`), so its `InkWell` is inactive: under a
  hovered or focused delete button the chip shows nothing
  (`ink_well.dart:1180-1191, 1379-1384`), and the delete button's tap has no
  rival, so its tap down comes with the touch (framework:
  `gestures/arena.dart:254-276`): `pressed-0150` is 150 ms of the splash.
  Colors: `generated/chip_defaults_m3.g.dart:23-50`, those of a filter chip that
  is not selected.
- `action_chip`: `ActionChip`. `label` and `elevated` (`ActionChip.elevated`):
  `enabled`, `hovered`, `focused`, `pressed-0150`, `disabled`. `avatar`:
  `enabled`, `disabled`. The label is `onSurface`
  (`generated/action_chip_defaults_m3.g.dart:34-35`). Elevated: the elevation 1,
  disabled 0, the fill `surfaceContainerLow`, disabled `onSurface` at 0.12, no
  side (lines 24-63).
- `choice_chip`: `ChoiceChip`. `label`, `selected`, `elevated` and
  `elevated_selected` (`ChoiceChip.elevated`), each in the five states. The
  defaults (`choice_chip.dart:281-396`) are the filter chip's, value for value.
- `input_chip`: `InputChip` with `onSelected`. `label` and `selected` in the five
  states, `avatar` (`enabled`, `selected`) and `delete` (`enabled`, `selected`,
  `disabled`). Disabled is `isEnabled: false`, which keeps `onDeleted`. The
  check mark and an avatar's icon are `primary` when selected and the avatar's
  icon `onSurfaceVariant` when not
  (`generated/input_chip_defaults_m3.g.dart:54-59, 75-83`), and there is no
  elevation, also not under a press (line 13; `chip.dart:1332-1333`).

## list_tile

Scenes 360 wide, the tile over the full width; `ios` and `macos`.
`one_line` (states `enabled`, `hovered`, `focused`, `pressed-0150`,
`disabled`, `selected`; light and dark), `two_line`, `three_line`,
`leading_trailing` (an icon on each side), `labels` (a text on each side, in
`labelSmall`; states `enabled`, `disabled`, `selected`), `switch` (a `SwitchListTile`, off
as `enabled`, on as `selected`), `checkbox` and `checkbox_leading` (a
`CheckboxListTile`, off as `enabled`, on as `selected`; the check box at the
end, and at the start with `contentPadding: EdgeInsets.zero`); those seven
light only. `selecting` (state `selecting-0100`, light): a tile of two lines 100 ms
after it was selected.

Parts: `container` (the tile), `title`, `subtitle`, `leading`, `trailing`.

| Measured | ios | macos |
|---|---|---|
| height, one / two / three lines | 56 / 72 / 88 | 48 / 64 / 80 |
| title x with a leading icon | 56 | 52 |

The heights are 56, 72 and 88 plus the density adjustment
(`list_tile.dart:1499-1506`); the content padding is 16 at the start and 24 at
the end (`generated/list_tile_defaults_m3.g.dart:13`). The title's text box is
as wide as the room between leading and trailing (320 without icons), not as
wide as the word. A selected tile has no fill in Material 3; only the color of
its title changes. The texts go over to it in 200 ms, linearly
(`list_tile.dart:933-937, 949-953`, `constants.dart:39`), so `selecting` shows
both half of the way from their own colors to `primary`. In `switch`, `trailing` is the box of the `Switch`
including its own tap target padding (60 x 40). In `checkbox`, `trailing`
(`leading` in `checkbox_leading`) is the box of the `Checkbox`, 40 x 40 on
both platforms: the tile asks for the shrink-wrapped tap target size
(`checkbox_list_tile.dart:561`) and the check box's density is the standard
one (`generated/checkbox_defaults_m3.g.dart:130`). The affinity: the default
`platform` is the end (`checkbox_list_tile.dart:597-602`). Without content
padding the check box starts at 0 and the title at 56 (`ios`) or 52
(`macos`).

## reorderable_list_view

`ReorderableListView` with four rows of three heights (56, 72, 48, 64), 300 x 256. `vertical` (on
`ios` without handles, on `macos` with them; light and dark), `mirrored` (right to left, `macos`,
light), `horizontal` (280 x 120, three rows, `macos`, light): lists at rest. `lifted` and `dragged`
(state `held`, `ios` and `macos`, light and dark): the second row is held in its place, or 110
below it, once the shadow and the rows have come to rest.

Parts: `row_<i>`, `text_<i>`, `handle_<i>` (not on `ios`), `proxy` (the `Material` behind the
dragged row).

- The lists take no drags (`NeverScrollableScrollPhysics`): a list that takes them holds a press
  back for 100 ms.
- The rows are boxes of the color scheme with a text and no list tiles, so the scenes measure the
  list.
- The way of the rows and of the dropped one is in no scene; the part's tests have it.

## expansion_panel

`ExpansionPanelList` 328 wide, 16 from the edges, with list tiles as headers ("First",
"Second", "Third") and bodies ("Body", "Supporting text"); `ios` and `macos`. `closed` (states
`enabled` and `pressed-0150`, the arrow of the second panel; light and dark), `open` (the second
panel open; light and dark), `header_tap` (one panel with `canTapOnHeader`; `enabled`,
`pressed-0150`, `focused`; light and dark), `moving` (`opening-0100` and `closing-0100`, 100 ms
after the second panel began; light).

Parts, by the index of the panel: `slice_<i>` (its material with the dividers), `header_<i>`
(the `ListTile`), `title_<i>`, `arrow_<i>` (its glyph, on its way the box around it), and in `open` `body` and
`body_title`.

- A divider is 0.5 at the end of a slice and 0.5 at the start of the next, and has its room
  (`mergeable_material.dart:554-574`): closed panels are 49 apart with headers of 48.
- An open panel has 16 before and after it and 16 above and below its header
  (`expansion_panel.dart:20-22, 203`).

## expansion_tile

`ExpansionTile` 360 wide with a leading icon, the title "Title", the subtitle
"Supporting text" and two list tiles as children; `ios` and `macos`. `closed`
(states `enabled`, `pressed-0150`, `disabled`; light and dark), `open` (made
open; light and dark), `moving` (`opening-0100` and `closing-0100`, 100 ms
after it began; light), `in_card` (the last of three rows in a `Card`, without
a subtitle and with dense rows; closed as `enabled`, open as `expanded`; light
and dark).

Parts: `container` (the tile), `header` (its `ListTile`), `title`,
`subtitle`, `leading`, `arrow`, `row_0`, `row_1` (the titles of the content),
and in `in_card` `card`, the card's surface.

- The tile is 2 higher than its list tile and its content, which lie one below
  its top: the padding of its border (`expansion_tile.dart:750`), also while
  the border is transparent. The border is in the theme's `dividerColor`
  (lines 853-856), the color scheme's `outline` (`theme_data.dart:551`).
- Both texts are `onSurface`, the icons `onSurfaceVariant` closed and `primary`
  open (`generated/expansion_tile_defaults_m3.g.dart:18-27`).
- 200 ms (line 29): the height, the arrow's half turn and the icons' color along
  `easeIn`, the border along `easeOut` (lines 530-532), in both directions.
  The content stands in the middle of what is shown of it (framework
  `widgets/expansible.dart:466-468`).

## stepper

`Stepper` with `Step`, on `ios` and `macos`. `vertical` (360 wide; five steps, one in each state,
the second is the current one; `enabled` and `pressed-0150` with the press on the third),
`horizontal` (420 x 232, three steps; `enabled`, `pressed-0150` on the second, `disabled` without
the callbacks of the two buttons), `horizontal_labels` (labels below the first and the last icon),
all in light and dark; `moving` (`opening-0100`, 100 ms after the current step went from the
first to the second; light).

Parts: `container` (the whole), `header` (the surface of a horizontal one), `circle_<i>`, `check`,
`edit`, `number`, `error` (what is in the icons; the triangle is no part), `title_<i>`,
`subtitle_<i>`, `label_<i>`, `content`, `continue_button`, `cancel_button` and their texts (`continue_text`,
`cancel_text`; in `vertical` those of the current step, the source has the two for every one).

- The list of `vertical` takes no drags (`NeverScrollableScrollPhysics`): the part is no scroller,
  and a list that takes them holds a press back for 100 ms.
- The icons, the errors and the disabled texts are no colors of the color scheme but constants
  (`stepper.dart:117-123`).
- A step whose state changes shows its new icon at once; only a second change in a row fades
  (`stepper.dart:592-612`). No scene shows that; the part's tests do.

## date_picker

`CalendarDatePicker` and `YearPicker`, on `ios` and `macos`, in light and dark but `turning`.
`month` (360 x 388; January 2016, six weeks, with the 15th selected, the 3rd as today, the 1st and
the days from the 28th on out of the range): `enabled` and `pressed-0150` on the 20th.
`landscape` (420 x 346), the same in a scene that is wider than it is high. `selected_today`, one
day as both. `turning` (light), 100 ms after a tap on the arrow to the next month. `years`
(360 x 388), the list of years, `enabled` and `pressed-0150` on 2017. `short_years` (328 x 336), a
`YearPicker` of three years, which the source fills up to 18.

Parts: `container` (the whole), `title`, `arrow`, `previous`, `next`, `weekday_<i>`, `day_<i>` (the
circle of a day), `label_<i>` (its number), `year_<i>` (the shape of a year), `year_label_<i>`;
in `turning` `going` and `coming`, a day of each month.

- The rows are 48 high, 42 in the wide scene (`calendar_date_picker.dart:35-42`), and always seven,
  whatever the month has.
- Neither picker has a fill: what is behind it is the scene's.
- The press on a year begins 100 ms late: its tap competes with the drag of the list
  (`kPressTimeout`). That on the day of `month` begins at once: its range is one month, and pages
  that cannot scroll do not compete.

`dialog` (400 x 640), `dialog_wide` (560 x 400, light) and `dialog_rtl` (400 x 640, light): a
`DatePickerDialog` with the calendar of `month`, opened and settled. `dialog_input` (360 x 400),
`enabled` and `error`, after OK with the text 2/30/2016; `dialog_input_wide` (560 x 240, light);
`dialog_large` (700 x 720, light), at a text scale of 2. `dialog_switching` (400 x 640, light), 50, 100
and 150 ms after the button that changes from the calendar to the field, with a frame at 0 ms before
them: the field asks for the focus only after the first frame that has it (flutter 3.47.9:
`widgets/editable_text.dart:3364-3371`), and without that frame its focused look would begin at the
time of the picture.

Parts: `container` (the surface), `help`, `date`, `mode` (the icon), `action_<i>` and
`action_label_<i>` (Cancel and OK), those of `month`, and `field` (the outline), `label`, `input`,
`selection`, `cursor`, `supporting`. The date is selected in every state with the field but `error`, so
only that one can have a cursor, and has it on `ios`: on `macos` the tap on OK takes the focus (the
rule: `search_anchor`).

- The line below the header lies in it, and the one beside it in a wide scene right of it: both have
  a room of 0 (`date_picker.dart:843, 854`).

## time_picker

The picker of the source's `TimePickerDialog`: the scenes build that dialog and show the part of it
that is no padding and no button, on the dialog's color. On `ios` only, portrait 310 x 420 and
landscape 524 x 294; light, and dark where a color shows that no other dark scene shows.
`hour` (7:15; dark too): `enabled`, and `hovered`, `focused` and `pressed-0150` on the minute.
`period` (dark too), the same three on PM. `minute` (7:23, the minute chosen; dark too), the
selector between two numbers with its dot; `minute_label` (7:15), on a number. `pm` (19:15).
`hour_24` and `hour_24_inner` (7:15 and 19:15 with 24 hours; dark too). `landscape`,
`landscape_24`. `a_h_mm`, `a_h_mm_landscape` (AM and PM first), `dot`, `french_canadian`: formats of
a language. `rtl`, `rtl_landscape`. `text_scale_2` (310 x 466). `narrow` (240 x 420). `turning`
(50, 100 and 150 ms after a tap on the 3) and `turning_24` (100 ms, from the inner ring): on to the
minutes. `dragged`: a finger between two hours.

Parts: `help`, `hour`, `minute`, `am`, `pm` (their Materials) and `hour_text`, `minute_text`,
`am_text`, `pm_text`, `separator`, `dial` (the circle), `selector`, `dial_<i>` (the numbers, in the
order the source draws them).

- On `macos` the dialog leaves the picker 4 less height, since its buttons are compact, and what is
  centered in it stands 2 higher.
- The press on the minute and on PM begins at once. That on the control that is chosen begins 100 ms
  late, since a double tap competes there; no scene shows it.

## checkbox

`unchecked` (value false) and `checked` (value true): states `enabled`,
`focused`, `pressed-0150`, `disabled` and `error` (`isError`), light and
dark; `unchecked_hovered` and `checked_hovered`: the same check boxes in the
state `hovered`, light and dark, `macos` only; `indeterminate` (tristate,
value null): `enabled`, `disabled`, light. Scenes 96 x 80, `ios` and `macos`
unless said otherwise.

Why `hovered` is not captured on `ios`: the source's `Checkbox` shows the
hover of a mouse only in the traditional focus highlight mode (framework
`widgets/actions.dart:1270-1280, 1333-1334`, used through
`widgets/toggleable.dart:378-385`). The detector reads the mode once after
its first frame (`actions.dart:1255-1261`) and again only when the mode
changes. On `ios` the mode starts as touch unless a mouse is connected at
that moment (`widgets/focus_manager.dart:2373-2393`); a touch keeps it there,
only a key event makes it traditional, and mouse events never change it
(lines 2191-2238). The harness adds its mouse after the first frame, so the
`ios` pictures of `hovered` were those of `enabled`: a moment of the mode's
history, not a property of the check box. The port keeps a mouse's hover on
every platform (a known deviation in `CheckBox.qml`). Only the toggleables
(`Checkbox`, and `Switch`, `Radio`, `Slider` when they are compared hovered)
depend on the mode; an `InkWell`'s hover does not (`ink_well.dart:1379-1395`),
so the buttons, list tiles and menus keep `hovered` on `ios`.

Parts: `tap_target` is the `Checkbox` itself, 48 x 48 on `ios` and 40 x 40 on
`macos` (the tap target size of the theme, `checkbox.dart:549-559`,
`generated/checkbox_defaults_m3.g.dart:127`; density standard, line 130).
`box` is the painted box of 18 (`checkbox.dart:438`), which the painter draws
in the middle of that box (`checkbox.dart:873`) without a widget of its own:
the scene takes the middle 18 x 18.

- Box: radius 2 (`generated/checkbox_defaults_m3.g.dart:133-134`); side 2 in
  `onSurfaceVariant`, `onSurface` while hovered or focused, `error` with an
  error, `onSurface` at 0.38 when disabled, none when checked (lines 19-44).
  Fill `primary`, `error`, or `onSurface` at 0.38 when disabled (lines
  47-62); check mark and dash `onPrimary`, `onError`, `surface` when disabled
  (lines 66-82), a stroke of 2 (`checkbox.dart:687, 818-866`).
- Reaction: a circle of radius 20 (line 124) around the middle, below the
  box: hovered and focused at once (framework `widgets/toggleable.dart:640-642`),
  pressed after 100 ms of growth (`toggleable.dart:106, 162-163`), so
  `pressed-0150` shows the full circle. Overlay colors lines 85-121: checked
  hovered `primary` 0.08, focused `primary` 0.1, pressed `onSurface` 0.1;
  unchecked hovered `onSurface` 0.08, focused `onSurface` 0.1, pressed
  `primary` 0.1; with an error `error` at 0.08 / 0.1.
- A press does not change the value; the tap does, at the release
  (`toggleable.dart:228-259`).

## radio

`off` and `on` (chosen in its `RadioGroup`): states `enabled`, `focused`,
`pressed-0150` and `disabled`, `off` also `released-0050` and `released-0150`,
light and dark; `off_hovered` and `on_hovered`: the state `hovered`, `macos`
only, for the reason given under checkbox. Scenes 96 x 80. `tile` and
`tile_trailing`, a `RadioListTile` with the radio button at the start (the
default) and at the end: `enabled`, `selected` (chosen) and `pressed-0150`,
light, 360 x 88. `ios` and `macos` unless said otherwise.

Parts: `tap_target` is the `Radio` itself, 48 x 48 on `ios` and 32 x 32 on
`macos`: shrink-wrapped to 40 and 8 less for the density of the theme
(`radio.dart:713-723`, `generated/radio_defaults_m3.g.dart:83`), which a check
box does not take. `ring` is the painted circle of 18 in its middle, the radius 8
and half the stroke of 2 (`radio.dart:33, 725-741`). In the tiles `container`,
`title` and `leading` or `trailing`, the box of the `Radio`: 40 x 40 on `ios`,
32 x 32 on `macos`.

- `released-<ms>`: the pointer was held 200 ms, then the value changes: the dot
  grows to its radius of 4.5 in 200 ms along `Curves.easeIn` while the circle of
  the reaction, of radius 20, shrinks in 100 ms.
- Colors: `generated/radio_defaults_m3.g.dart:18-77`, the overlay colors those
  of a check box.

## switch

`off` (value false at the start) and `on` (value true): states `enabled`,
`focused`, `disabled`, `pressed-0050`, `pressed-0150`, `pressed-0250`,
`released-0030`, `released-0080`, `released-0150`, `toggle-0020`, `toggle-0060`
and `toggle-0190`; `off_hovered` and `on_hovered`: the state `hovered`, `macos`
only, for the reason given under checkbox. Light and dark, `ios` and `macos`
unless said otherwise. Scenes 96 x 80.

Parts: `tap_target` is the `Switch` itself, 60 x 48 on `ios` and 60 x 40 on
`macos` (`switch.dart:582-591`); `track` is the painted track of 52 x 32 in its
middle (`switch.dart:1687-1692`,
`generated/switch_defaults_m3.g.dart:210, 213`). The painter draws both track
and thumb without widgets of their own, so the thumb is no part: the pixels
show it.

- `pressed-<ms>`: the reaction begins with the tap's `onTapDown`, 100 ms after
  the press, because the tap competes with the switch's drag (framework
  `gestures/tap.dart:212, 343-354`, `gestures/constants.dart:14`).
  `pressed-0050` is therefore `enabled`, `pressed-0150` the middle of the
  100 ms of growth (`switch.dart:772`), `pressed-0250` the settled press: a
  thumb of 28 and a circle of radius 20 around it, below the thumb.
- `released-<ms>`: the pointer was held 200 ms, so the thumb is at 28 when it is
  lifted, and the value changes. The thumb starts from that size
  (`switch.dart:1501-1534`) and the circle shrinks within 100 ms, during which
  the thumb keeps its pressed colors (`switch.dart:1595-1640`). No time point
  lies at the end of these 100 ms: there the picture turns on whether the last
  moment still counts.
- `toggle-<ms>`: the value changes right after the first frame, as it does when
  an app sets it. 300 ms (`generated/switch_defaults_m3.g.dart:221`): the
  position along `Curves.easeOutBack`, flipped on the way back
  (`switch.dart:774-784`), the colors along `easeOut`, back `easeIn`
  (`switch.dart:1131-1135`), the size over 34 x 22 at 33 ms
  (`switch.dart:1550-1591`). At 190 ms the thumb is at its farthest, 1.7 px
  beyond the end.
- Colors: `generated/switch_defaults_m3.g.dart:17-123`.

## slider

`start` (value 0), `middle` (0.4), `end` (1), `secondary` (0.4 with a secondary
value of 0.7), `discrete` (0.4 in ten divisions, with its value in percent as the
label) and `hovered` (0.5, `macos` only, for the reason given under checkbox).
Light and dark, `ios` and `macos` unless said otherwise. Scenes 280 x 120, the
slider 240 wide. All have `enabled` and `disabled`; `middle` and `discrete` also
`focused` and `pressed-0250`, `middle` `disabling-0040`, `discrete`
`change-0040`.

Parts: `tap_target` is the `Slider` itself, 240 x 48; `track` is the way of its
track, 192 x 4 (`slider_parts.dart:224-259`). Everything is drawn by one painter,
so the thumb, the overlay, the tick marks and the value indicator are no parts:
the pixels show them.

- `pressed-<ms>`: the press is in the middle, so the value becomes 0.5. Without a
  rival for the touch the original's slider takes it at the press, the port after
  100 ms, as the original does in a list. Only a settled press is compared: the
  overlay of radius 24 and, in `discrete`, the value indicator.
- There is no `released-<ms>`: the pointer is lifted after 200 ms, the very moment
  at which the port's overlay has just grown.
- `change-<ms>`: the value is set to 1 right after the first frame. A discrete
  slider takes 75 ms along `Curves.easeInOut` (`slider.dart:1255-1265`).
- `disabling-<ms>`: the colors change in 75 ms along `Curves.easeInOut`
  (`slider.dart:591, 1176`).
- Colors: `slider.dart:2188-2253`.

## range_slider

`range` (from 0.2 to 0.7), `overlap` (0.4 to 0.45, the thumbs on each other),
`discrete` (0.2 to 0.7 in ten divisions, with the values in percent as labels),
`labels_overlap` (0.3 to 0.6 in ten divisions, only `pressed-0250`: the value
indicators lie on each other) and `hovered` (0.5 to 0.9, `macos` only, for the
reason given under checkbox). Light and dark, `ios` and `macos` unless said
otherwise. Scenes 280 x 120, those with labels 280 x 140, the slider 240 wide.
`range`, `overlap` and `discrete` have `enabled` and `disabled`; `range` and
`discrete` also `focused` (the start thumb) and `pressed-0250`, `range`
`disabling-0040`, `discrete` `change-0040`.

Parts: `tap_target` is the `RangeSlider` itself, 240 x 48; `track` is the way of
its track, 192 x 4 (`range_slider_parts.dart:415-458`); `label_start` and
`label_end` (`pressed-0250` of the scenes with labels) are the lines in the value
indicators, computed as their painter places them
(`slider_value_indicator_shape.dart:445-495`). The rest is drawn by one painter and
compared by its pixels.

- `pressed-<ms>`: the press is in the middle, where the end thumb is the nearer
  one, so the end value becomes 0.5 (`range_slider.dart:717-754`). What is said of
  the press and the release of the slider holds here too.
- `change-<ms>`: the values are set to 0.4 and 1 right after the first frame.
- `disabling-<ms>`: as in the slider's `middle`.
- Colors: `range_slider.dart:2274-2346`.

## tabs

`TabBar` with three texts, the first one chosen, 360 wide; `ios` and `macos`.
`primary` and `secondary` (`TabBar.secondary`): states `enabled`, `hovered`,
`focused`, `pressed-0150`, `released-0050`, `released-0120` and `released-0220`,
light and dark, on the last tab, which is not chosen. `primary_chosen`:
`hovered`, `focused`, `pressed-0150`, light, on the first one, which is.
`icons`: a tab with icon and text, one with an icon, one with a text (the bar is
74 high then). `scrollable`: eight tabs of their own widths, the fourth chosen.

Parts: `container` (the bar's box), `tab_<i>` (the `InkWell` of a tab, its tap
target), `label_<i>`, `icon_<i>`, and `indicator` in the settled states. The
painter draws the indicator without a widget of its own, so its box is computed
from the label or the tab as the painter does (`tabs.dart:609-648`).

- Heights 46 and 72 with the weight 2 of the indicator below
  (`tabs.dart:32-33, 1064, 2184`); the indicator is 3 high in a primary bar and 2
  in a secondary one (`generated/tabs_defaults_m3.g.dart:76-81, 155`).
- `released-<ms>`: the tap chooses the last tab, and 300 ms along `Curves.ease`
  begin (`constants.dart:51`, `tab_controller.dart:272`): the primary indicator
  stretches on its way (`tabs.dart:702-781`), the secondary one goes over the tab
  between (`tabs.dart:681-689`), and the two labels change their colors. The
  ripple of the tap fades out meanwhile.
- `pages` (state `halfway`, light): a `TabBarView` below the bar, dragged by half
  of its width by a finger that stays down. The index is still the first tab's
  (`tabs.dart:2571-2577`); indicator and colors are halfway. Parts `page_0` and
  `page_1`, the lines of the two pages that are seen.
- `scrollable`: the first tab begins 52 after the start, which the offset of the
  chosen one leaves out (`tabs.dart:1892-1908, 2235-2237`): it rests 52 beyond the
  middle.

## card

`Card`, the elevated one unless a scene says otherwise.
`box` (around an empty box of 160 x 72; light and
dark), `raised` (the same with `secondaryContainer`, elevation 6, radius 28 and
margin 12; light and dark) and `rows` (360 wide with two list tiles; `enabled`, and the first one
`hovered` and `pressed-0150`; light); `ios` and `macos`. Parts `card` (with the
margin), `container` (the `Material` inside it), `title_0`, `title_1`.

- Margin 4, elevation 1, `surfaceContainerLow`, the scheme's `shadow`, radius 12
  (`generated/card_defaults_m3.g.dart:12-28`).
- Nothing is clipped (line 12): the ink of the first row covers the card's
  upper corners.
- `filled` and `outlined` (the other two kinds around the box of `box`; light and dark) and
  `outlined_rows` (an outlined card with the tiles and the states of `rows`; light and dark):
  elevation 0; `surfaceContainerHighest` (`generated/filled_card_defaults_m3.g.dart:12-28`);
  `surface` with a side of 1 in `outlineVariant`
  (`generated/outlined_card_defaults_m3.g.dart:12-29`), painted over the ink of the tiles
  (`material.dart:943-949`).

## badge

`Badge` on icons. `icon` (the small one, one with "3", one with the count 1000; light and dark)
and `mirrored` (the same from right to left; light and dark), `placed` (three other alignments,
the middle and an offset of its own; light), `own` (colors, sizes, a text style and a padding of
its own, and a badge without a child; light and dark); `macos`. `icon_button` (around the icon in
an `IconButton`; `enabled`, `hovered`; light and dark; `ios` and `macos`). Parts `box_<n>` (the
badge, as large as its child), `container_<n>` (the dot or the stadium), `label_<n>`,
`icon_<n>`, `tap_target`.

- Dot 6, stadium 16, padding 4 at the sides, top end, `error` with `onError`, `labelSmall`
  (`generated/badge_defaults_m3.g.dart:13-30`).
- The place (`badge.dart:234-253, 350-367`): in x as if the badge were a square of its least
  size, so "999+" grows to the right in both directions; the offset (4, -4), from right to left
  (-4, -4), and 8 more in y hold for a badge with a label only.

## carousel

`CarouselView` with six items, a color and a line in each. `uncontained` (`itemExtent` 150,
`shrinkExtent` 60), `weighted` (weights 1, 6, 1), `weights` (3, 2, 1, not `consumeMaxWeight`),
`rtl` (3, 2, 1 from the right) and `vertical` (1, 2, 1), each `enabled` and `scrolled`, between two
items; `ink` (the first item `hovered`, `focused` and `pressed-0150`); `surface` (a color, the
elevation 3, the radius 12 and a padding of 12 below items without a ground); `elevation` (6,
`enabled` and `scrolled` by more than two items: each shadow falls on the item before); light and
dark; `macos`. Parts `item_<n>` (the `Material` of the item, inside its padding) and `label_<n>`, each
where the scene holds all of it.

- Padding 4, radius 28, `surface`, elevation 0 (`carousel.dart:632-639`); the ink is `onSurface` at
  8 % and 10 % (lines 645-655) and lies over the item (lines 660-673). A finger's press counts
  after 100 ms, for the item is in a scrollable: the ripple of `pressed-0150` is 50 ms old.
- The first and the last item that are seen are shorter, down to `shrinkExtent`, and slide out
  from there (lines 881-922); by weights each item is on its way from one length to the next one
  (lines 1099-1208).

## circle_avatar

`CircleAvatar`. `text` (initials, an icon, the radius 28 and the radius 10; light and dark),
`colors` (a background color, a foreground color and both; light and dark), `images` (a
background image below the initials, a foreground image over both, a background image in a box of
60 x 40, a high image with the radius 24; light and dark) and `change` (`changing-0100`: 100 ms
into a change of the radius from 16 to 30 and of the color; light and dark); `macos`. `list_tile`
(as `leading`) and `chip` (as the avatar of a `FilterChip`; light and dark; `ios` and `macos`).
Parts `container_<n>` (the whole avatar), `label_<n>`, `icon_<n>`, `title`, `chip`, `label`.

- Radius 20 (`circle_avatar.dart:184-205`), `primaryContainer` with `onPrimaryContainer`, each
  also where only the other one is given (lines 211-218), `titleMedium` (line 214).
- The line of 24 does not fit into the circle of 20: it is cut to 20 from its top on.
- An image covers the whole box from its middle and is cut to the circle of the shorter side
  (`painting/box_decoration.dart:548-551`); the ends in purple show in the box of 60 x 40 only
  where the circle reaches them, which is nowhere.
- `change`: 200 ms, linear, so half of both (line 239).
- The slot of a chip's avatar makes it 20 (`chip.dart:1861-1863`).

## data_table

`DataTable`, 8 from the edges, on `ios` and `macos`. `plain` (three columns, two that sort, the
second numeric; two edit icons and a placeholder; light and dark), `mirrored` (the same from
right to left; light), `selectable` (four rows, two selected and one of the others that cannot be;
`enabled`, `hovered` and `pressed-0150` on the first row, `focused` on its check box's cell, which
colors the row; light and dark), `flexible` (wider than its content, so that the only text column
grows, with lines of 2 below the rows and colors of rows and heading; light and dark), `border` (a
grid of 2 with rounded corners, with margins and heights of its own; light and dark), `narrow`
(less room than the texts want, rows that grow with them; light), `alignment` (a column for each
of four alignments and four kinds of width; light) and `moving` (`appearing-0075` and
`turning-0075`, 75 ms after the arrow began to come or to turn; light).

Parts: `container` (the table), `heading_<column>` and `cell_<row>_<column>` (the texts), `arrow`,
`edit_<i>`, `check_all` and `check_<row>` (the boxes of the check boxes).

- The widths of the columns are those of the texts and not whole numbers.
- The arrow stands 1.5 above the middle of the heading (`data_table.dart:1503`).
- A row's hover and focus are below its own color and without a fade
  (`data_table.dart:871-877`).

## paginated_data_table

`PaginatedDataTable` of eight rows, three on a page, as wide as the scene, on `ios` and `macos`.
`plain` (the second page with a header, an action, the choice of the rows per page and all four
buttons; light and dark), `mirrored` (the same from right to left; light), `selected` (two rows
selected, one of them on the page; light and dark), `last_page` (two rows without the empty one;
light), `empty_row` (the same with it and without a header; light), `narrow` (narrower than the
table and the footer, which both scroll; light).

Parts: `container` (the surface of the card), `title`, `action`, `heading_<column>`,
`cell_<row>_<column>`, `per_page`, `value`, `drop`, `info`, `first`, `previous`, `next`, `last`.

- The header over a selection has a color that is no role of the scheme (`theme_data.dart:582`), and
  its corners reach out of the card's.
- The icons of the header and the footer are drawn at 54 % (`paginated_data_table.dart:658, 716`),
  the arrow beside the number of rows is not.

## divider

`horizontal` (light and dark), `indented` (indent 16, end indent 24),
`vertical`; `macos`. The part `line` is the painted line, the decorated box
inside the divider's larger layout box (`divider.dart:150-164`): 1 px thick,
in `outlineVariant` (`generated/divider_defaults_m3.g.dart:17`).

## scrollbar

`list`: the bar over a list of 100 x 200 with a content of 600, which stays
(`thumbVisibility`), at 100 (`enabled`), 20 before its start (`past_start`) and 30
behind its end (`past_end`); `ios`, `macos` and `android`, light and dark. The part
`thumb` is the rectangle the painter draws (framework `widgets/scrollbar.dart:430-468,
572-650`). `ios` is the `CupertinoScrollbar` of the package `cupertino_ui` 1.1.8
(`scrollbar.dart:16-33`): 3 thick, 3 from the edge and the ends, shorter past an end.
`macos` 8 thick and 2 from the edge, `android` 4 thick at the edge, without round
corners (`scrollbar.dart:12-16, 326-385`). `horizontal`: the same at the lower edge.

`hover` (`mouse`, `macos`): a mouse on the thumb once the bar is there, in the color of a hover
(`scrollbar.dart:288-292`). `track` (`enabled`, `mouse`; `macos`): `trackVisibility`,
with the part `track`; under the mouse the thumb is 12 thick
(`scrollbar.dart:296-337`).

## text_field

Three families, each 280 wide, on `ios` and `macos`:

- `plain`: the package's default decoration, an underline without a fill
  (`InputDecoration.filled` defaults to false, `input_decorator.dart:3014`).
- `filled`: `InputDecoration(filled: true)`.
- `outlined`: `InputDecoration(border: OutlineInputBorder())`.

Per family: the base scene (states `enabled`, `hovered`, `focused`,
`disabled`, `error`;
light and dark; empty with the label "Label"), `_text` (with the text "Input
text"; `enabled`, `focused`), `_helper` (helper text), `_icons` (prefix and
suffix icon); those three light only. `_prefix` has the `prefixText` "$ "
(`enabled`, where it does not show, and `focused`; light).

Parts: `container` (the box the fill and the border are painted in; it ends
above the supporting text), `label`, `input` (the editable line),
`supporting` (helper, or the error text in `error`), `prefix` (the text
before the input, also while it is transparent), `prefix_icon`,
`suffix_icon`, `indicator`, `selection` where a selection is painted and `cursor`
where a cursor is (the rule: `search_anchor`).

- `indicator` is the underline as a rect at the bottom of the container, 1 px
  high, 2 px when focused (`input_border.dart`, `UnderlineInputBorder.paint`);
  for `outlined` it is the outline as one rect, equal to the container.
- Container height 56 on `ios`, 48 on `macos`; the slot of a prefix or suffix
  icon is 48 or 40 wide, the glyph 24.
- Focused, the label floats: it is scaled to 0.75
  (`input_decorator.dart:44`; measured 12 px line instead of 16, and its
  baseline 10.102 below its top instead of 13.469) over 167 ms
  with `Curves.fastOutSlowIn` (lines 42-43). The references show the settled
  state. In `outlined` the floated label sits in a gap of the outline.
- The cursor is 2 px wide (`text_field.dart:312`) and captured fully opaque,
  the start of its blink cycle. It is the part `cursor`: in `focused`, but not
  beside the selection of `_text` on `macos`.
- Focus comes from the tab key. With text in the field the platforms differ
  (framework `widgets/editable_text.dart:2120-2126`, read from the platform
  itself, not from the theme): `macos` selects the whole text and the capture
  has the part `selection`; `ios` puts the cursor at the end.

`hovered`: the mouse rests on the center of the field, which has no focus.
The parts are those of `enabled` with the same rects; only colors change,
and they are the same on `ios` and `macos`.

- Which border side a field gets is decided in
  `input_decorator.dart:2312-2324`: a filled field takes
  `activeIndicatorBorder`, every other one `outlineBorder`, also `plain` with
  its underline.
- `plain` and `outlined`: the underline or outline stays 1 px wide and
  changes from `outline` to `onSurface`
  (`generated/input_decorator_defaults_m3.g.dart:85-88`). Nothing is filled:
  without `filled` the hover color is transparent
  (`input_decorator.dart:2184-2189`).
- `filled`: the indicator stays 1 px high and changes from `onSurfaceVariant`
  to `onSurface` (`generated/input_decorator_defaults_m3.g.dart:62-65`). The
  fill stays `surfaceContainerHighest` (line 41) and the hover color is
  blended over it (`input_decorator.dart:139, 2188`): the theme's
  `hoverColor`, black in light and white in dark at 4 %
  (`theme_data.dart:564`), faded in over 15 ms (`input_decorator.dart:207`).
- The label keeps its color, `onSurfaceVariant`
  (`generated/input_decorator_defaults_m3.g.dart:134-137`).
- For the border side and the label, focus takes precedence over hover
  (`generated/input_decorator_defaults_m3.g.dart:18-23`). No reference shows
  a field that is focused and hovered.

| Measured, light / dark | `enabled` | `hovered` |
|---|---|---|
| `plain`, `outlined`: indicator | `#79747e` / `#938f99` | `#1d1b20` / `#e6e0e9` |
| `plain`, `outlined`: inside the container | `#fef7ff` / `#141218` (the scene's surface) | the same |
| `filled`: indicator | `#49454f` / `#cac4d0` | `#1d1b20` / `#e6e0e9` |
| `filled`: fill | `#e6e0e9` / `#36343b` | `#ddd7e0` / `#3e3c43` |

## multiline_text_field

`TextField`s of more than one line, 280 wide, on `ios` and `macos`, light.

- `page` (`enabled`, `focused`, `error`) and `page_text` (`enabled`): `expands`
  in a box 180 high, outlined, `textAlignVertical: TextAlignVertical.top`, the
  hint "One thought per line", in `page_text` a text of 20 lines, which shows
  from its begin.
- `lines` (`enabled`, `focused`): three lines of text in a field with the label
  "Label" and `maxLines: 4`. Focused, a selection from the first into the third
  line.

Parts as in `text_field`; `input` is the editable, as high as the lines of it
that show (the hint's line where the field is empty), with the baseline of the
first line. `hint` is the hint's text.

- The tab key selects nothing in these fields (framework
  `widgets/editable_text.dart:4968`): `selection` is what the controller has.
- A highlighted line that is selected beyond its end reaches as far as the
  longest line of the text (`BoxWidthStyle.max`, framework
  `widgets/editable_text.dart:2110`).

## selectable_text

`lines`: a `SelectableText` 240 wide that wraps, titleLarge in the size 24
with the height 1.4, so that a line is 34 high (33.6 rounded); light and
dark; `ios` and `macos`. Part `text`, the editable.

## search_anchor

The search view of `SearchAnchor.bar` and of a `SearchAnchor` with an `IconButton`, with the hint
"Search" and three `ListTile`s as suggestions. `docked` (the bar 16 from the edges of a window of
400 x 480; `macos`; light and dark), `icon` (the button 16 from the lower right corner; `macos`;
light) and `full_screen` (the bar in a window of 360 x 480; `ios` and `android`; light and dark).
States `open` (at rest), `text` (the text "Input text", with the button that clears it),
`open-<ms>` and `closing-<ms>`, time points of the 600 ms (`search_anchor.dart:41`). Parts
`container` (the view's `Material`), `back`, `input`, `cursor`, `hint`, `clear`,
`title_<i>` and at rest `divider`. On its way the texts and icons are parts too: their places are
compared, and their glyphs are kept out of the pixel comparison, since the reference renderer
rounds a glyph's baseline to a whole device pixel (see `bottom_sheet`). `docked.open-0050` and `docked.closing-0150`, too low
for all rows, have no `title_<i>`. `icon.open-0100` has no `title_2`: the third row is below the
lower edge of the scene there, and a part has to be in it.

- Docked it is as wide as the bar and two thirds of the window high (lines 850-859), 368 x 320; over
  the button 360 wide, the least width, and moved into the window (lines 861-878).
- The header is 56 high docked and 72 in full screen (`generated/search_view_defaults_m3.g.dart:18`),
  the line below it `outline` and 1 high (line 52 there, `search_anchor.dart:1218`).
- `open-<ms>`: the rectangle along `easeInOutCubicEmphasized` (lines 907-911), the whole in the
  first half (line 44), what is in it from 1/6 to 2/6 of the curve (line 45).
- `closing-<ms>` begins at the open view; the anchor comes back in 150 ms (line 43).
- The text is not selected when the view takes the focus, on macOS neither: the cursor is behind
  it, since the controller has no valid selection yet; a valid selection or place of the cursor
  stays (`search_anchor.dart:1267`; framework `packages/flutter/lib/src/widgets/editable_text.dart`,
  lines 3364-3371 and 4961-4980).
- A cursor is a part of its own, `cursor`, since it lies in the rectangle of `input`, which the
  pixel comparison leaves out, and only where it is painted: `debugDeterministicCursor`
  (`tools/golden/lib/capture.dart`) keeps `showCursor` true also while the cursor's color is
  transparent (flutter 3.47.9: `widgets/editable_text.dart:4806-4815`), as in a field without the
  focus. So `closing-<ms>` has none: the header has lost the focus with the first frame of the
  way back (`widgets/routes.dart:1221`).

## search_bar

`SearchBar`, the pill bar alone, in a scene of 400 x 96; `ios` and `macos`.
`hint` (the hint "Search" with `Icons.search` as leading; states `enabled`,
`hovered`, `focused`, `pressed-0150`, `disabled`; light and dark),
`edge_press` (the same bar pressed in the padding above the text's line,
`pressAt` 200, 6; `pressed-0150`; light), `plain`
(the hint alone; `enabled`; light), `slots` (the text "Input text", an
`IconButton` with `menu` as leading and two with `close` and `more_vert` as
trailing; `enabled`, `focused`; light). Parts `container` (the bar's
`Material`), `input` (the editable line), `hint`, `leading`, `trailing_0`,
`trailing_1` (the icons), `selection` where a selection is painted and `cursor`
where a cursor is (the rule: `search_anchor`), but for `hint` at `pressed-0150`.

- The bar is as wide as the scene: its row takes the width up to the
  constraints' 800 (`generated/search_bar_defaults_m3.g.dart:67-68`; framework
  `widgets/basic.dart:5311`), and 56 high (line 68).
- `surfaceContainerHigh` (line 19), elevation 6 with the scheme's `shadow`
  (lines 22, 25), no tint (line 29), a stadium (line 50).
- 8 from the bar's start, the leading item, 8, the text, 8, the trailing
  items, 8 from the end: the padding of 8 (line 54) is given around the row
  and around the text (`search_anchor.dart:1922`, `:1929`). Without leading
  the text begins at 16.
- The text and the hint are `bodyLarge`, in `onSurface` and
  `onSurfaceVariant` (lines 56-64), one line of 24 in the vertical middle:
  the field is dense without a border or a content padding
  (`search_anchor.dart:1949-1955`), so it is as high as its line at either
  density (`input_decorator.dart:1137-1149`, `:1163-1170`), and the row
  centers it (framework `widgets/basic.dart:5312`).
- Leading icons are `onSurface`, trailing ones `onSurfaceVariant`
  (`search_anchor.dart:1878-1891`).
- `hovered`: `onSurface` at 8 % over the surface, also with the mouse on the
  text (lines 37-38). A press on the text's line is the `TextField`'s, which
  takes it from the InkWell around it: `hint` at `pressed-0150` shows no ink,
  on `ios` the same picture as `enabled`, on `macos` with the field focused
  and its cursor at the start. That cursor is in the picture and no part:
  the style's bar shows none there, since a finger's press on the text gives
  the focus at its release (`docs/known-differences.md`, **SearchBar**).
  A press beside the line is the InkWell's:
  `edge_press` shows `onSurface` at 10 % with the ripple (lines 34-35),
  clipped to the stadium (`search_anchor.dart:1919`). `focused` shows no highlight (line 41): the
  InkWell takes no focus (`search_anchor.dart:1910`), the tab key reaches
  the `TextField` inside (`focusTarget`), and only its cursor shows. With
  text, macos selects it all and has the part `selection`, as in
  `text_field`.
- `disabled`: the whole bar at 38 % (`search_anchor.dart:51`, `:1896-1897`),
  the text colors unchanged.

## alert_dialog

Opened with `showDialog`, captured settled, in a scene of 360 x 320.
`actions` (title, content, two text buttons; light and dark; `ios`, `macos`),
`plain` (title and content; `macos`), `icon` (with an icon above the title;
`ios`, `macos`), `fading` (as `actions` with a filled second button, on its way
in: `open-0030`, `open-0075`; light and dark). Parts `container`, `icon`,
`title`, `content`, `action_0`, `action_1` (the buttons' painted boxes). The
barrier is in the picture only.

- Width: the dialog keeps 40 px to each side (`dialog.dart:35`) and is at
  least 280 wide (`dialog.dart:278`), so in a 360 wide scene it is exactly
  280.
- It fades in over 150 ms with `Curves.easeOut` (`dialog.dart:1857, 1869`);
  there is no scaling (`dialog.dart:1371-1378`). The whole dialog fades as one
  picture (`dialog.dart:1883-1886`): in `fading` the page shows through the
  filled button as much as through the surface.
- Corner 28 and elevation 6 (`generated/dialog_defaults_m3.g.dart:14-15`).
- The platforms differ by the buttons only: 40 high on `ios`, 32 on `macos`,
  which makes the container 188 against 172 high in `actions`.

## autocomplete

`Autocomplete` with its default field, which has the focus, 328 wide and 16 from the edges; `ios`
and `macos`, light and dark. `down` (360 x 304, eight options below the field; `open`,
`option_hovered` with a mouse pointer on the second), `up` (360 x
220, two options above a field at the lower edge; `open`).

Parts: `field`, `container` (the `Material` of the list), `option_<i>` (the `InkWell` of an option)
and `label_<i>`, its text.

- The list is a `Material` without a radius in the theme's canvas color, `surface`, at the elevation
  4 (`autocomplete.dart:246-247`), 200 high at most (`:98`), and a row 52: the line of `bodyMedium`
  in a padding of 16 (`:334`).
- The first option is the highlighted one: `focusColor`, 12 % black or white, over the ink (`:333`).

## dropdown_menu

`DropdownMenu` with the label "Label"; `ios` and `macos`, light and dark. `field` (320 x 112, closed and
in the middle; `enabled`, `focused`, `disabled`, `error`), `open` (320 x 304, 16 from the upper left
corner, four entries of which the second is that of the text and the last disabled; `open`,
`item_hovered` with a mouse pointer on the third, `marked_hovered` with one on the second), `icons` (320 x 256, an icon in the field, one before
the first entry and one behind the third; `enabled`, `open`), `rtl` (the same, open, right to left)
`filtered` (320 x 208, after a "g" with `enableFilter`; `open`), `scrolled` (320 x 240, `menuHeight` 150,
after an "f" that the sixth of eight entries has; `open`), `wrapped` (320 x 240, 160 wide, with a label of
two lines; `open`) and `select_only` (320 x 112; `focused`).

Parts: `container` and `indicator` (the box of the field's border), `label`, `input`, `prefix_icon`,
`arrow` (the icon of the button at the end), `supporting` and `cursor` (the rule: `search_anchor`);
`menu` (the `Material` of the menu), `item_<i>` (that of an entry), `label_<i>` and `icon_<i>`.

- As wide as the widest entry with its paddings of 12 and 12 and a gap of 4, the button with 4 on both
  sides and 16, or 40 with an icon in the field, and at least 112 (`dropdown_menu.dart:63, 1720-1744`):
  the button has 56 on `ios` and 48 on `macos`, which are the heights of the field too.
- The highlighted entry has 12 % of `onSurface` as its ground (`:1058-1060`).
- An entry is 48 high on both platforms: the menu has the standard density (`:1814`).
- The labels begin where the field's text does, beside its icon at 52 on `ios` and at 44 on `macos`
  (`:1002-1015`, `:1123-1131`). An entry's icon begins at 12, where the field's does on `ios`; that is at 8
  on `macos`.
- The mouse on the highlighted entry adds 10 % of `onSurface`, on every other 8 % (`:1053-1066`).
- In `field` the focus comes from the Tab key with `requestFocusOnTap: true`, without which the field
  of `ios` takes none (`:906-914`).

## simple_dialog

Opened with `showDialog`, captured settled, in a scene of 400 x 320. `options`
(two `SimpleDialogOption`s; light and dark) and `radios` (two `RadioListTile`s;
light); `ios` and `macos`. Parts `container`, `title`, `row_0` and `row_1` (the
boxes of the rows), `text_0` and `text_1` (their lines). The barrier is in the
picture only.

- Title 24 from the left, the top and the right (`dialog.dart:1152`), the rows
  12 below it and 16 above the lower edge (`dialog.dart:1155`).
- Width in steps of 56 (`dialog.dart:1339`), at least 280.

## bottom_sheet

Opened with `showModalBottomSheet(showDragHandle: true)` in a scene of
360 x 480, content a `Column` of three `ListTile`s with an icon each. `rows`
(light and dark; `ios`, `macos`) has the states `enabled` (settled) and the
time points `open-0050`, `open-0100`, `open-0200`. Parts `container` (the
sheet's Material), `drag_handle` (the decorated bar of the handle, settled
only), `label_0` to `label_2` (the titles) and `icon_0` to `icon_2` (the
leading icons). At a time point the titles and icons are parts where they
lie wholly inside the scene by then: row 0 from `open-0050`, row 1 from
`open-0100`, row 2 at `open-0200`, on both platforms. That keeps their glyphs
out of the pixel comparison while the sheet rises: the renderer of the
reference rounds a glyph's baseline to a whole device pixel (framework
`engine/src/flutter/impeller/entity/contents/text_contents.cc:170-178,
222-225`), Qt Quick draws it at the fractional place the animation gives, so
the glyphs' edges differ by up to half a device pixel at a time point. The
scrim is in the picture only.

- The sheet is as wide as the scene (at most 640,
  `generated/bottom_sheet_defaults_m3.g.dart:18`) and lies on its bottom
  edge (`bottom_sheet.dart:653-655`). Upper corners 28
  (`generated/bottom_sheet_defaults_m3.g.dart:15-17`), color
  `surfaceContainerLow` (line 25), no shadow (a transparent shadow color,
  line 31).
- The drag handle is 32 x 4 in `onSurfaceVariant`
  (`generated/bottom_sheet_defaults_m3.g.dart:37-40`), radius 2, in the
  middle of a 48 x 48 box at the top (`bottom_sheet.dart:495-512`): its top
  is 22 below the sheet's. The content begins 48 below the sheet's top
  (`bottom_sheet.dart:429-438`).
- Height: 48 and the tiles, 56 each on `ios` and 48 on `macos`, so 216 and
  192; below the largest height of 9/16 of the scene, 270
  (`bottom_sheet.dart:34, 643-651`).
- Opening: 250 ms (`bottom_sheet.dart:29`) along `Easing.legacyDecelerate`
  (lines 31, 721-725). Computed top of the container, 480 less the height
  times the curved value (0.5, 0.755372 and 0.977712 at 50, 100 and 200 ms):

| State | Top on `macos` | Top on `ios` |
|---|---|---|
| `open-0050` | 384 | 372 |
| `open-0100` | 334.968 | 316.840 |
| `open-0200` | 292.279 | 268.814 |
| `enabled` | 288 | 264 |

- The scrim, the color scheme's scrim at 32 %
  (`generated/bottom_sheet_defaults_m3.g.dart:34`, `bottom_sheet.dart:
  1432-1437`), fades in along `Curves.ease` over the same 250 ms
  (`bottom_sheet.dart:1264-1270`; framework `widgets/routes.dart:1869`).

## standard_bottom_sheet

The `bottomSheet` of a `Scaffold` over the whole scene of 360 x 560, a
`DraggableScrollableSheet(expand: false)` with a `ListView` of three
`ListTile`s with an icon each. `draggable` (light and dark; `ios`, `macos`)
has the states `low` (the size 0.1) and `high` (the size 0.7). Parts
`container` (the sheet's Material), `label_0` to `label_2` (the titles) and
`icon_0` to `icon_2` (the leading icons); in `low` only the first row is
measured.

- The Scaffold gives the sheet the body's room, here the scene, lets it be as
  high as it asks for and puts it in the middle of the bottom edge
  (`scaffold.dart:1250-1261`). The sheet is as wide as the scene (at most 640,
  `generated/bottom_sheet_defaults_m3.g.dart:18`).
- The `DraggableScrollableSheet` asks for its size times the room (framework
  `widgets/draggable_scrollable_sheet.dart:716-721`): 56 in `low`, 392 in
  `high`, so the container's top is 504 and 168.
- Upper corners 28 (`generated/bottom_sheet_defaults_m3.g.dart:15-17`), color
  `surfaceContainerLow` (line 25), no shadow (line 31). No drag handle: the
  persistent sheet has `enableDrag` false (`scaffold.dart:2701`), without
  which the theme's `showDragHandle` does not count
  (`bottom_sheet.dart:392-393`).
- Nothing moves: the persistent sheet's controller stands at 1.0
  (`scaffold.dart:2527-2528`).
- The tiles are 56 high on `ios` and 48 on `macos`. In `low` on `macos` the
  upper 8 of the second row are inside the sheet, above its title and icon,
  which begin 12 below the row's top; the list cuts the rest.

## popup_menu

`PopupMenuButton` with three items, the third disabled, in a scene of
240 x 240 with the button at the top left. `menu` (light and dark) has the
states `enabled` (the closed button), `open`, `item_hovered` (open, mouse on
the second item) and the time points `open-0050`, `open-0100`, `open-0150`,
`open-0250`. `divider` (state `open`) has a `PopupMenuDivider` before the
third item. `ios` and `macos`.

Parts: `button`, `container` (the menu surface), `item_0..2`, `label_0..2`,
`divider`. At a time point only `button` and `container` are measured.

- The button's default icon is `Icons.adaptive.more`: three horizontal dots on
  `ios` and `macos`, vertical ones elsewhere (`icons.dart:21`).
- The menu opens over the button (`popup_menu.dart:1696`); it is at least 112
  wide (two steps of 56, lines 48-49) and an item is 48 high.
- Opening (`popup_menu.dart`): 300 ms (line 44), linear (line 998). With n
  entries and `unit = 1 / (n + 1.5)` (line 741), on the route's 0..1 time:
  the surface fades in over the first third (line 768); its width grows over
  `[0, unit]` and its height over `[0, unit * n]` (lines 769-770); entry i
  fades in over `[(i + 1) * unit, (i + 2.5) * unit]` (lines 723-725).

| State | Measured container (w x h) | Surface opacity |
|---|---|---|
| `open-0050` | 84 x 40 | 0.5 |
| `open-0100` | 112 x 80 | 1 |
| `open-0150` | 112 x 120 | 1 |
| `open-0250` | 112 x 160 | 1; the last entry is half faded in |
| `open` | 112 x 160 | 1 |

The container's top left corner stays where it is while it grows.

`long` (light and dark, `ios` and `macos`): the same button 16 from the left
and 200 from the top of a scene of 240 x 400, with a menu of twelve items,
higher than the room below the button. The route lays the menu out at its
size of the moment in every frame (the `Align` with `heightFactor`,
`popup_menu.dart:809-813`, in a `CustomSingleChildLayout`; flutter:
`rendering/shifted_box.dart:1513-1524`) and keeps that size 8 inside the
window (lines 908-925). So the menu begins at the button's top, grows
downwards and is pushed up once its height no longer fits below. Its full
height is the window's less 2 x 8 (lines 859-864), 384, and it scrolls; the
height grows over `[0, 12 / 13.5]` of the time, 1.44 px per ms.

Parts `button`, `container` and `label_0` to `label_11` (the lines of the
items 1 to 12). A label is a part where it lies wholly inside the scene and
the surface; each of them has faded in fully by then (lines 723-725). That
keeps their glyphs out of the pixel comparison, as in `bottom_sheet`: the
renderer of the reference rounds a glyph's baseline to a whole device pixel
(framework `engine/src/flutter/impeller/entity/contents/text_contents.cc:
170-178, 222-225`), Qt Quick draws it at the fractional place the moving menu
gives.

| State | Measured container (x, y, w x h) | Labels |
|---|---|---|
| `open-0050` | 16, 200, 112 x 72 | `label_0` |
| `open-0100` | 16, 200, 112 x 144 | `label_0..2` |
| `open-0150` | 16, 176, 112 x 216 | `label_0..3` |
| `open-0200` | 16, 104, 112 x 288 | `label_0..5` |
| `open-0250` | 16, 32, 112 x 360 | `label_0..6` |
| `open` | 16, 8, 112 x 384 | `label_0..7` |
| `scrolled` | 16, 8, 112 x 384 | `label_4..11` |

`scrolled` is the settled menu scrolled to its end: the scene jumps the
menu's `Scrollable` to its `maxScrollExtent`, 12 x 48 + 16 - 384 = 208. The
menu's padding of 8 is inside what scrolls (the `SingleChildScrollView` with
`menuPadding`, `popup_menu.dart:784-787`; flutter:
`widgets/single_child_scroll_view.dart:250-252`), so the last item ends 8
above the surface's bottom, and the items above reach up to the surface's top
edge, where the viewport clips them.

## menu_anchor

`MenuAnchor` with a box of 80 x 40 at the top left of a scene of 400 x 320 and its menu:
a `MenuItemButton` with an icon and a shortcut, a `CheckboxMenuButton`, a
`RadioMenuButton`, a `SubmenuButton` and a disabled `MenuItemButton` with a trailing icon.
States: `open`; `item_hovered`, a mouse on the second entry; `submenu`, a mouse on the entry
with the submenu. Light and dark, `ios` and `macos`.

Parts: `container` and `sub_container`, the surfaces; `item_<name>` and `sub_item`, the
entries; `label_<name>`, `sub_label` and `shortcut`, the lines; `icon`, `arrow`, `trailing`.

- An entry is 48 high on `ios` and 40 on `macos`, by the density, with 12 and 8 at its sides and
  between its parts (`menu_anchor.dart:3337-3340`, `generated/menu_defaults_m3.g.dart:130-132,
  178-210`). The menu is as wide as its widest entry.
- An entry under a mouse has the focus too (`requestFocusOnHover`), so the overlays of both lie
  on it, each 0.08 of onSurface: that of the focus is resolved from all states of the moment it
  comes, where a mouse goes before the focus, and keeps its alpha (`ink_well.dart:1070-1095`,
  `ink_highlight.dart:61, 130`). A focus that comes by a key has 0.1.
- The submenu opens at once. It is beside the menu, its first entry level with its button.
  A button asks for the focus when the mouse moves on it and not when it comes to be there, so
  the scene moves it by 1.
- The labels are in an `Align`: an entry stretches its child to the room between its icons.

## menu_bar

`MenuBar` with three `SubmenuButton`s, the last one without entries and so disabled, at the top
left of a scene of 320 x 200. States: `enabled`, and `open` with the first menu open by a
click of a mouse that has gone away.
Light and dark, `ios` and `macos`. Both components are in `lib/scenes/menu_anchor.dart`.

Parts: `bar`, `item_<name>`, `label_<name>`, and in `open` `container` and `label_new`, the
menu's surface and the line of its first entry.

- The item of an open menu has the focus (`menu_anchor.dart:2354-2362`). The original shows it
  until a finger or a stylus is used, and again after a key; on iOS and Android it starts hidden
  while no mouse is connected. So the scene clicks with a mouse. The overlay is 0.08 of onSurface, since the mouse was over the item when it came.
- The bar has 4 at each side (`generated/menu_defaults_m3.g.dart:42-46`) and is as high as its
  items. The menu begins at the lower start corner of its item.

## snack_bar

In a `Scaffold` of 360 x 160, shown through the `ScaffoldMessenger`. The
scene is the Scaffold, except `floating`, which has 16 px of air below it
(360 x 176): the floating bar keeps 10 px to the Scaffold's bottom edge, less
than its shadow reaches.
`text` (light and dark; `macos`; states `enabled`, `open-0100`, `open-0175`),
`action` and `close_icon` (`ios`, `macos`), `floating` (`macos`), and `second`
(`macos`), the bar of `text` as the second message, after one with an action, a
close icon and the other behavior was removed at once. Parts
`container`, `label`, `action` (the painted box of the action's button),
`close_icon` (the glyph).

- Default behavior is fixed (`generated/snackbar_defaults_m3.g.dart:52`): the
  bar spans the width and is 48 high. `floating` is inset by 15 px to the
  left and right (line 55) and has rounded corners (lines 48-49).
- Entrance (`snack_bar.dart`): 250 ms (line 30). Which transition runs
  depends on the behavior (lines 871-896).
  - The fixed bar, which `text`, `action` and `close_icon` show, grows in
    height with `Curves.fastOutSlowIn` (`_snackBarHeightCurve`, lines 32 and
    596) and does not fade: its content is fully opaque from the first frame.
    The bar is the child of an `Align` with
    `alignment: AlignmentDirectional.topStart` and the curve's value as
    `heightFactor` (lines 889-892), inside a `ClipRect` (line 901). The
    Scaffold puts that box of 48 times the value on its bottom edge
    (`scaffold.dart:1360`). So the bar always has its full height of 48 and
    is laid out from the top of the growing box: its top edge rises from the
    Scaffold's bottom edge, and what does not fit yet is cut off at the
    bottom.
  - The floating bar grows with `Curves.easeInOutQuart`
    (`_snackBarM3HeightCurve`, lines 33 and 605) in an `Align` with
    `alignment: Alignment.bottomLeft` (line 883), so it is its bottom end
    that shows first, and it fades in over
    `Interval(0.4, 0.6, curve: Curves.easeInCirc)` (`_snackBarM3FadeInCurve`,
    lines 36 and 598, 878-879), between 100 and 150 ms.
- Measured top of the container: 130.558 at `open-0100`, 114.966 at
  `open-0175`, 112 settled. These are the values of `Curves.fastOutSlowIn`:
  computed as the framework computes the cubic, 160 - 48 x value gives
  130.558 (value 0.613374) and 114.966 (value 0.938200).
  `Curves.easeInOutQuart` would give 149.585 and 115.337.
- The pictures of the time points show that: at `open-0100` the upper 29.442
  px of the bar are in the picture, with the label opaque at its settled
  distance of 14 px from the bar's top and cut off at the Scaffold's bottom
  edge. At a time point a part is the rect inside the scene.
- No reference shows the entrance of the floating bar: `floating` has the
  settled state only.
- The bar stays 4000 ms (line 31), counted from the end of the entrance
  (`scaffold.dart:675-677`); the settled capture is taken before that.

## material_banner

`MaterialBanner` at the top of a scene of 360 x 200, the form without an
animation. `single` (one action; light and dark), `actions` (a leading icon, a
text of two lines and two actions), `column` (two actions that do not fit side
by side) and `raised` (elevation 1); the last three light; `ios` and `macos`.
Parts `container`, `icon`, `label`, `action_0`, `action_1` (the buttons'
painted boxes) and `action_label_0`, `action_label_1`, their texts.

- One action stands beside the text with a padding of 16 and 2
  (`banner.dart:310`), more below it (line 311), in a box at least 52 high.
- The line at the lower edge is a `Divider` without a height (line 393): it is
  drawn inside the container, in its lowest 1. An elevation has none, and keeps
  10 below the container (line 337).

## app_bar

`AppBar` over the whole scene, 360 x 56. `title` (the title "Title" alone;
light and dark; `ios` and `android`), `leading_actions` (a `BackButton` as
leading, the title, an `IconButton` with `bookmark_border` and a
`PopupMenuButton` with its default icon; light; `ios` and `android`),
`scrolled_under` (the bar of `title`, scrolled under; light and dark;
`android`). Parts `container`, `title`, and in `leading_actions` the icons
`leading`, `action_0`, `action_1`.

- The bar is 56 high, `kToolbarHeight` (`app_bar.dart:951-952`,
  `constants.dart:30`); the defaults' `toolbarHeight` 64
  (`generated/app_bar_defaults_m3.g.dart:16`) is not read. Fill `surface`
  (line 25), no shadow (line 31).
- The title is `titleLarge` in `onSurface` (lines 46, 28), one line with an
  ellipsis (`app_bar.dart:1110-1115`), in the vertical middle. It is centered
  on `ios` with fewer than two actions, 16 from the start on `android`
  (`app_bar.dart:807-819`); in `leading_actions` it starts 16 after the
  56-wide leading slot on both (`app_bar.dart:45`; framework
  `widgets/navigation_toolbar.dart:39, 138`).
- The back icon is `arrow_back_ios_new_rounded` on `ios` and `arrow_back` on
  `android` (`action_buttons.dart:138-147`), in `onSurface`
  (`generated/app_bar_defaults_m3.g.dart:37`), centered in the leading slot
  (`app_bar.dart:1071`). The actions' icons are `onSurfaceVariant` (line 40);
  the menu button's default icon is `Icons.adaptive.more` (`icons.dart:21`).
- Scrolled under, the fill is `surfaceContainer` with the scheme's
  `surfaceTint` at the elevation 3 (`app_bar.dart:961-982, 1262-1269`;
  `generated/app_bar_defaults_m3.g.dart:14`), which is 8 %
  (`elevation_overlay.dart:166`). The scene sets the state through
  `FlexibleSpaceBar.createSettings(isScrolledUnder: true)`, which the bar
  reads before its scroll listener (`app_bar.dart:941-945`); the Qt scene sets
  `scrolledUnder`.

## sliver_app_bar

`SliverAppBar`, `.medium` and `.large` over a scroll view of 360 x 200 whose content is a block in
`primaryContainer`; light and dark; `android`, and `ios` for `medium_collapsed` and
`large_expanded`. `medium_expanded`, `medium_on_the_way` (scrolled by 20), `medium_collapsed` (by
100), `large_expanded`, `large_on_the_way` (by 44), `large_collapsed` (by 100), `large_long_title`,
`large_rtl` and `small_going` (the small bar, scrolled by 14, 360 x 120). Parts `container` (not in
`small_going`, whose bar reaches out of the scene), `expanded_title` (the title under the toolbar, its whole line also where it is cut), `title` (the
one in the toolbar).

- Heights 112 and 152, collapsed 64 (`generated/app_bar_defaults_m3.g.dart:64-65, 85-86`).
- The title under the toolbar: `headlineSmall` and `headlineMedium` (lines 71, 92), 16 from the
  start, 20 and 28 from the lower edge (lines 74, 95), less where it does not fit
  (`app_bar.dart:2469-2473`): 32 and 20 are 4 more than the 48 of the medium bar, so 16.
- Collapsed, with content under it: `surfaceContainer`, and the title in the toolbar.
- `small_going`: a quarter of the toolbar is gone, so its title has the opacity of
  `Interval(0.25, 1.0, curve: Curves.fastOutSlowIn)` at 0.75 (`app_bar.dart:1013-1018`).

## flexible_space_bar

`FlexibleSpaceBar` in the settings of a bar 200 high that collapses to 56, over `surface`, 360 x
240; light and dark; `android`, and `ios`, where the title is centered, for `expanded` and `half`.
`expanded`, `half` (128 high), `rtl` (the same from right to left), `fading` (84), `pin` and `none` (the other two collapse modes at
128), `collapsed` (56) and `stretched` (240 high, with `zoomBackground` and `fadeTitle`). Parts
`mark` (a line at the middle of the background, a block in `tertiaryContainer`) and, in `expanded`
and `stretched`, `background` (elsewhere it reaches out of the scene). The title is no
part: it is drawn scaled, and a text is measured as its line without the scale; it is compared in
the picture.

- The background goes up by a quarter of the way (`flexible_space_bar.dart:224-226`) and fades out
  over the last 56 (lines 249-258).
- The title is 1.5 times as large when expanded (line 97), from its lower start corner, or its
  lower middle (lines 208-216); 72 from the start and 16 from the lower edge (lines 330-335).

## bottom_app_bar

`BottomAppBar` as the `bottomNavigationBar` of a `Scaffold`, over the whole
scene. `buttons` (two `IconButton`s in a `Row`; 360 x 80; light and dark),
`column` (an icon above the text "Queue" in the middle; 360 x 80; light),
`inset` (the bar of `buttons` with the window's insets 34 at the bottom and 20
at the left; 360 x 114; light); `ios` and `macos`. Parts `container`, `icon_0`,
`icon_1`, and in `column` `icon_0` and `label`.

- 80 high (`generated/bottom_app_bar_defaults_m3.g.dart:14`) with the padding
  of 12 and 16 inside (`bottom_app_bar.dart:222-233`): the child is 56 high.
  Fill `surfaceContainer` (line 22), neither a shadow nor a tint at the
  elevation 3 (lines 13, 25, 28).
- The `SafeArea` lies around the 80 (`bottom_app_bar.dart:238`), the fill
  reaches to the edge. The `Scaffold` takes the inset at the top away only
  (`scaffold.dart:3350-3361`).
- The text of `column` is `bodyMedium`, which the bar's `Material` hands on
  (`material.dart:471-472`).

## drawer

A `Drawer` with three `ListTile`s in a `ListView`, as the `drawer` (`start`, light and dark)
or the `endDrawer` (`end`) of a `Scaffold`, opened by the API in a scene of 400 x 480; `ios`
and `macos`. Settled and at the time points `open-0050`, `open-0100` and `open-0200`. Parts
`container` (the drawer's Material), `label_0` to `label_2` and `icon_0` to `icon_2`, the last
two settled and at `open-0200`. The scrim is in the picture only.

- 304 wide (`drawer.dart:65, 302`) and as high as the scene, 16 round at the free side
  (`generated/drawer_defaults_m3.g.dart:31-42`), `surfaceContainerLow` (line 17), no shadow
  and no tint (lines 23, 26).
- Opening is `AnimationController.fling` (`drawer.dart:680-684`): a critically damped spring
  of mass 1 and stiffness 500 from 0 to 1.01, with 1 a second at the start, cut at 1
  (framework `animation/animation_controller.dart:40-45, 780-790, 860`). The share that is out
  is so 0.326990 at 50 ms, 0.671365 at 100 ms and 0.949152 at 200 ms; at 296 ms the way ends.
- The scrim is the color scheme's at 32 % (line 20) times that share (`drawer.dart:757-759`).

## navigation_drawer

`NavigationDrawer` with a headline, "Songs" (chosen), "Search", "Queue", a `Divider` and
"Settings", which is disabled, in a scene of 400 x 480; `ios` and `macos`, light and dark.
`modal` is the `drawer` of a `Scaffold`, opened by the API and settled. `destinations` is the
widget by itself at the left, with the states driven on "Search". Parts
`container`, `headline`, `tile_0` to `tile_3` (the `InkWell`s), `icon_`, `label_` and
`indicator` (settled only).

- A tile is 56 high with 12 at both sides (`navigation_drawer.dart:77, 415-423`,
  `generated/navigation_drawer_defaults_m3.g.dart:14`), so 280 wide; the indicator of 336 x 56
  (line 16) has no more room than that. In it 16, the icon of 24, 12, the label
  (`navigation_drawer.dart:403-410`).
- `pressed-0150` counts from the touch: the tap waits 100 ms for the drags of the list and of
  the drawer (framework `gestures/constants.dart:14`), so the ripple is 50 ms old.
- `released-<ms>`: the indicators run 500 ms (`navigation_drawer.dart:170`), as those of
  `navigation_bar`; the one that was chosen is drawn for 100 ms.

## navigation_bar

`NavigationBar` with three destinations ("Songs", "Search", "Queue", icons
`library_music`, `search`, `queue_music`), the first one chosen, as the
`bottomNavigationBar` of a `Scaffold`, at the bottom of the scene; `ios` and
`macos`. `destinations` (360 x 160, room above the bar for the tooltip; light
and dark): states `enabled`, `hovered`, `focused`, `pressed-0150`,
`released-0050`, `released-0120` and `released-0250` on the last destination,
which is not chosen. `only_selected` (`labelBehavior: onlyShowSelected`;
360 x 80; light): `enabled`, `released-0100`, `released-0250` on the last one.
`no_labels` (`alwaysHide`; light), `disabled` (the second destination
disabled; light and dark) and `inset` (the window's insets 34 at the bottom and
20 at the left; 360 x 114; light): `enabled`.

Parts: `container` (the bar's box), `destination_<i>` (the box of a
destination, its tap target), `icon_<i>`, `label_<i>` (not in `no_labels`),
and `indicator`, the `Ink` of the chosen destination's indicator, in the
settled states (in `only_selected` in `enabled` only).

- 80 high (`generated/navigation_bar_defaults_m3.g.dart:13`), fill
  `surfaceContainer` (line 23), neither a shadow nor a tint at the elevation
  3 (lines 14, 26, 29). The destinations are `Expanded` in a `Row`
  (`navigation_bar.dart:320-352`): 120 wide each.
- In a destination the icon box is the indicator's 64 x 32
  (`navigation_bar.dart:31-32, 480-501`) with the icon of 24 in its middle,
  the label in `labelMedium` 4 below it (lines 54, 66 of the defaults); with
  the labels shown both together are in the middle of the 80, without them the
  icon box alone (`navigation_bar.dart:1125-1160`).
- Colors: indicator `secondaryContainer`, icon `onSecondaryContainer` while
  chosen, else `onSurfaceVariant`; label `onSurface` while chosen, else
  `onSurfaceVariant`; disabled `onSurfaceVariant` at 0.38 (defaults, lines
  32-63).
- The ink is in the icon box, clipped to the stadium
  (`navigation_bar.dart:645-666`), with the theme's hover and focus colors and
  `splashColor` (`ink_well.dart:1076-1078, 1130-1133`,
  `theme_data.dart:563-564, 598`); no highlight while pressed (line 653).
  The splash of the touch begins 100 ms after it went down (`pressDelay`):
  the tap competes with the tooltip's long press until the deadline
  `kPressTimeout` (framework: `widgets/raw_tooltip.dart:632-650`,
  `gestures/constants.dart:14`), so `pressed-0150` shows a ripple 50 ms old.
- `hovered` shows the tooltip "Queue" 42 above the destination's middle
  (`navigation_bar.dart:1076-1082`).
- `released-<ms>`: the tap chooses the last destination; both selections run
  500 ms (`navigation_bar.dart:329`). The new indicator is 0.4 of its width
  at the start and grows along `Curves.easeInOutCubicEmphasized` (lines
  863-870); the old one shrinks the same way and is drawn only for the 100 ms
  of its fade (lines 887-906: the fade's opacity does not reach the `Ink`,
  which paints on the bar's `Material`; it only decides whether it is
  painted). In `only_selected` the labels fade and move with the selection,
  the old one along the flipped curve (lines 995-1007).
- `inset`: the `SafeArea` lies around the 80 (`navigation_bar.dart:312`), the
  fill reaches to the edge, the destinations share the 340 beside the inset.

## navigation_rail

`NavigationRail` with the three destinations of `navigation_bar`, the first one chosen, at the
left of a `Scaffold`'s body and as high as the scene; `ios` and `macos`. `icons` (120 x 160; light
and dark): `enabled`, `hovered`, `focused`, `pressed-0100`, `released-0020`, `released-0060` and
`released-0120` on the last destination, which is not chosen. `labels` (`labelType: all`; 120 x
220; light and dark): `enabled`, `pressed-0100`. `selected_label` (`selected`; 120 x 180; light):
`enabled`, `released-0050`, `released-0120`. `extended` (280 x 160; light and dark): `enabled`,
`hovered`, `pressed-0100`. `extending` (280 x 200; light): the time since a tap on a leading box of
56 x 40 that extends the rail, `released-0050`, `released-0100`, `released-0150`. `disabled`
(`all`, the second destination disabled; light and dark), `no_indicator` (`all`, `useIndicator:
false`; 120 x 200; light; also `pressed-0100`), `slots` (a leading box of 56 x 40, a trailing one of
40 x 24 with `trailingAtBottom`, `groupAlignment: 0`, elevation 3; 120 x 320; light and dark),
`mirrored` (`extended` from right to left; light; also `pressed-0100`) and `inset` (the window's
insets 20, 24, 10 and 34 at the left, top, right and bottom; 140 x 220; light).

Parts: `container` (the rail's box), `destination_<i>` (the box of a destination, its tap target),
`icon_<i>`, `label_<i>` (where the labels are shown), `indicator`, the `Ink` of the first
destination's indicator, in the settled states and in `extending`, `leading` and `trailing`.

- 80 wide, 256 extended (`generated/navigation_rail_defaults_m3.g.dart:17-18`), fill `surface` (line
  26), 8 free at the top (`navigation_rail.dart:588, 1209`).
- A destination without a label: 6, the indicator's 56 x 32, 6 (`navigation_rail.dart:27-28,
  767-794, 1211`). With one below it: the indicator, 4, the label in `labelMedium`, 12, and 8 at
  each side of it (lines 920-965, 1206-1211). Extended: the label from the 80 on (lines 807-848).
- Colors: icon `onSecondaryContainer` while chosen, else `onSurfaceVariant`; the label
  `onSurface`; both `onSurface` at 0.38 while disabled (defaults, lines 28-46;
  `navigation_rail.dart:742-753`).
- The ink is in 56 x 32, in the middle of the destination or beside a label at the icon, clipped
  to the stadium, or not rounded without an indicator (`navigation_rail.dart:1038-1052`). Hover is
  `primary` at 0.04, the splash at 0.12 (lines 969-975); the focus and the highlight of the press
  are the theme's (`ink_well.dart:1076-1077`, `theme_data.dart:563, 597`). It begins with the
  press: no tooltip competes with the tap.
- `released-<ms>`: both selections run 200 ms (`navigation_rail.dart:618`, `theme.dart:20`), the
  indicators as in `navigation_bar`. In `selected_label` the label opens along `Curves.easeInOut`
  and fades in an interval of the selection (lines 849-916). In `extending` the width and the label
  go along `Curves.easeInOut` (lines 632, 808-843).
- `inset`: the `SafeArea` takes the left inset from left to right, not the right one (lines
  583-585).

## tooltip

`Tooltip` with the message "Settings" around a box of 40 x 40 (the size of an
icon button) in the horizontal middle of a scene of 240 x 120, shown with
`TooltipState.ensureTooltipVisible` when the scene starts and captured
settled. `below` (the box 16 from the top) and `above` (the box 16 from the
bottom); light and dark; `ios` and `macos`. Parts `target` (the box),
`container` (the tooltip's decorated box), `label` (the line of the
message).

- No Material 3 defaults exist for the tooltip; its look is chosen by the
  theme's brightness and platform (`tooltip.dart:492-581`): the fill is
  `Colors.grey[700]` at 90 % in light and `Colors.white` at 90 % in dark
  (`withOpacity(0.9)`, alpha 230), radius 4; the message is `bodyMedium` in
  white (light) or black (dark), 12 on `macos` and 14 on `ios`
  (lines 510-515); the padding is 8 x 4 on `macos` and 16 x 4 on `ios`
  (lines 499-508); the box is at least 24 high on `macos` and 32 on `ios`
  (lines 492-497), with the line in the middle (`Center`, lines 672-676).
  Here the platform changes more than the two theme values named above.
- The line is the font size times `bodyMedium`'s multiple 20/14, rounded:
  17 on `macos`, 20 on `ios`. So the container is 25 high on `macos` (17 + 8)
  and 32 on `ios` (20 + 8 is less than the minimum), as wide as the line plus
  16 or 32.
- Place (`tooltip.dart:517-538`; framework `painting/geometry.dart:41-67`):
  24 from the center of the target (line 426), below where it fits with 10
  to the scene's bottom edge, else above (`preferBelow` true, line 427),
  centered on the target. `below`: the target's center is at y 36, the
  container's top at 60. `above`: the center is at y 84; below there is no
  room (84 + 24 + 25 > 110), so the container's bottom is at 60, its top at
  35 on `macos` and 28 on `ios`.
- It fades in over 150 ms on `Curves.fastOutSlowIn` (framework
  `widgets/raw_tooltip.dart:26-30`); `ensureTooltipVisible` sets no timer, so
  it stays (lines 771-789). No time point is captured.

## linear_progress, circular_progress

Per kind: `determinate_25`, `determinate_50` (light and dark),
`determinate_100`, and `indeterminate` with four time points; `macos`.

Both default to the 2023 look: `year2023` falls back to true
(`progress_indicator.dart:609, 1162`). No track gap, no stop indicator.

Linear, 200 wide in the scenes:

- A bar 4 px high (`progress_indicator.dart:1600`), the track in
  `secondaryContainer` (line 1597), the indicator in `primary` (line 1594).
- Parts: `track` is the whole bar; `indicator` the bar from 0 to the value.
- Indeterminate: one cycle of 1800 ms (line 25), repeated; two lines whose
  ends move as fractions of the width (lines 191-210):

| | From (ms) | To (ms) | Curve |
|---|---|---|---|
| line 1 head | 0 | 750 | `Cubic(0.2, 0.0, 0.8, 1.0)` |
| line 1 tail | 333 | 1083 | `Cubic(0.4, 0.0, 1.0, 1.0)` |
| line 2 head | 1000 | 1567 | `Cubic(0.0, 0.0, 0.65, 1.0)` |
| line 2 tail | 1267 | 1800 | `Cubic(0.10, 0.0, 0.45, 1.0)` |

  States `indeterminate-0300`, `-0700` (line 1, part `indicator`) and `-1200`,
  `-1500` (line 2, part `indicator_2`). A line that is not painted at a time
  point is not listed.

Circular:

- A box of 36 x 36 (`progress_indicator.dart:1584`) with a stroke of 4
  (line 1578) centered on its edge (line 1581); no track is painted (the 2023
  defaults name no track color).
- The part `indicator` is the bounding square of the full circle with its
  stroke, 40 x 40, whatever part of the circle is painted.
- Indeterminate: head and tail of the arc each run a cycle of 1333 ms, the
  head in its first half and the tail in its second, both with
  `Curves.fastOutSlowIn` (lines 1092-1097); the arc rotates once per 2222 ms
  (lines 1099-1101). The controller as a whole runs 1333 * 2222 ms (line 28).
  States `indeterminate-0200`, `-0500`, `-0800`, `-1100`.

## loading_indicator

`determinate_0`, `determinate_50` (light and dark), `determinate_100`,
`contained_determinate_50` (light and dark), `indeterminate` with five time
points and `contained_indeterminate` with one; `macos`. A box of 96 x 96 with
the indicator in its middle.

The loading indicator of Material 3 Expressive. It has one set of defaults,
whatever the variant of the theme (`loading_indicator.dart:513-515`), so there
are no scenes of a second level.

- A box of 48 x 48
  (`generated/loading_indicator_defaults_m3e.g.dart:20`), the shape in
  `primary` (line 17). Contained: a container below it, a `StadiumBorder`
  (line 29) in `primaryContainer` (line 38), a circle at this size, and the
  shape in `onPrimaryContainer` (line 35).
- The part `indicator` is the active indicator: the square in the middle that
  the shape is drawn in, 38 of the 48 of the shorter side (line 24,
  `loading_indicator.dart:587-592`), whatever shape is drawn in it. Nothing in
  the widget has that box; it is computed from the box of the painter. The
  shape is smaller than it: the shapes are scaled by one factor so that each
  stays in the square however it is turned
  (`loading_indicator.dart:374-377, 477-498`). The part `container` is the box
  of the decoration, in the contained scenes only.
- Determinate (`loading_indicator.dart:313-326`): from the circle, turned by
  half the angle between two of its vertices (lines 262-270), to the soft
  burst, with half a turn against the clock over the range. At 0 the circle,
  at 0.5 halfway and a quarter turn, at 1 the soft burst.
- Indeterminate (`loading_indicator.dart:330-347`): to the next of seven
  shapes (lines 244-254) every 650 ms (line 33) by a spring of the mass 1, the
  stiffness 200 and the damping ratio 0.6 (lines 46-52), which carries a morph
  beyond its end shape and back; a quarter turn with each morph and one turn
  in 4666 ms besides (line 37).
  States `indeterminate-0100` (on the way from the soft burst to the cookie of
  nine sides), `-0325` (beyond the cookie), `-0650` (the cookie, at the start
  of the second morph), `-1000` (near the pentagon) and `-3000` (in the fifth
  morph, from the sunny to the cookie of four sides). Contained: `-0325`.

The numbers of the shapes and of the motion are compared apart from the
pictures, by `tools/polygon_reference`.

## refresh_indicator

`pulled`: a finger has pulled a list of 400 by 30, 67 and 100 % of the way, which
is a quarter of the list's height (`refresh_indicator.dart:23`); the list has the
clamping physics on every platform, so that the way is the finger's. `turning`:
the circle alone, 300 and 900 ms after its value 0.5 became none, as it does
when the refresh begins (line 637). Light and dark for `pulled`, light for
`turning`; `ios` and `macos`. Part `circle`, the Material of 41 without its margin
of 4; at 30 % the upper edge cuts it off, and it is no part.

- The circle comes from the upper edge, clipped, to its place 40 below it
  (`refresh_indicator.dart:207, 703-716`) at two thirds of the way, and by half
  of 89 further at its end (line 397).
- The arc grows with the value between 0.1 and 0.33 and has an arrow head of twice
  the stroke's 2.5 (`progress_indicator.dart:1284-1310, 1389, 1424-1430`); its
  opacity is whole at two thirds (`refresh_indicator.dart:450-456`). Turning, it
  has no head and goes on from the arc it had.

## text_selection

The Material text selection of the package on a text field with the text
"Lorem ipsum dolor".

The scenes with the toolbar above the text, the handles and the magnifier are
rendered with the platform `android`, where the package uses its Material
selection controls; the port shows them on `ios` as well
(`text_field.dart:1630-1633, 1668-1671`;
`adaptive_text_selection_toolbar.dart:313-322`; `magnifier.dart:52-61`).
`desktop_toolbar` is rendered with the platform `linux`, where the package
uses its Material desktop toolbar; the port shows this menu on `macos`,
because the package gives `macos` only its Cupertino toolbar
(`adaptive_text_selection_toolbar.dart:329-334`). The two `cupertino_*`
scenes are rendered with the platform `ios`, where the package takes the
Cupertino handles and magnifier of `cupertino_ui`, which the port shows on
`ios` (decision 0024).

| Scene | Reached by | Parts |
|---|---|---|
| `toolbar_collapsed` (light, dark) | a tap at the end of "ipsum", then a tap on the cursor's handle; text on the clipboard | `container`, `button_0..1`, `label_0..1` |
| `toolbar_collapsed_empty_clipboard` | the same with an empty clipboard | `container`, `button_0`, `label_0` |
| `toolbar_selection` (light, dark) | a long press on "ipsum" | `container`, `button_0..4`, `label_0..4`, `selection` |
| `toolbar_overflow` | the same in a scene of 280 | `container`, `button_0..3`, `label_0..3`, `overflow`, `selection` |
| `handles_collapsed` (light, dark) | a tap at the end of "ipsum" | `handle`, `input` |
| `handles_selection` (light, dark) | a long press on "ipsum"; the toolbar it shows is put away | `handle_start`, `handle_end`, `selection`, `input` |
| `magnifier` | the cursor's handle dragged 48 px to the left, pointer down | `container`, `lens_text`, `handle` |
| `desktop_toolbar` (light, dark) | a double click on "ipsum", then a secondary click | `container`, `button_0..3`, `label_0..3`, `selection` |
| `cupertino_handles_selection` (ios) | a double tap on "ipsum"; the toolbar it shows is put away | `selection`, `input` |
| `cupertino_magnifier` (ios) | the cursor's handle, drawn as nothing on ios, dragged 48 px to the left, pointer down, 200 ms after the last step | `container`, `input` |

In `cupertino_handles_selection` the handles are no parts: the port's knobs
are the native 16.7, not the 12 of `cupertino_ui` (`text_selection.dart:17-19`;
decision 0024), and they have the cursor's color, the field's primary, as
UIKit tints them, not `CupertinoColors.systemBlue`; the scene's tolerance lets
their pixels through with that reason (`max_ratio` 0.01). A long press would give a cursor in an editable
field on ios, so the word is selected by a double tap. The magnifier's
`container` is the lens of `CupertinoMagnifier`, 80 by 47.5, without its
shadow (`magnifier.dart:253-330`).

Which buttons appear is decided by the framework
(`widgets/editable_text.dart`): the order is cut, copy, paste, share, select
all (lines 2167-2178). Cut and copy need a selection (2649-2662), paste needs
text on the clipboard (2665-2669), select all needs text that is not already
selected entirely and is never offered on macos (2684-2697), share exists on
android and ios only (2721-2732). So: a cursor gives Paste and Select all, or
Select all alone with an empty clipboard; a selected word gives Cut, Copy,
Paste, Share, Select all on `android` and Cut, Copy, Paste, Select all on
`linux`.

Toolbar (`text_selection_toolbar.dart`,
`text_selection_toolbar_text_button.dart`):

- 44 high, 8 px above the line and at least 8 px from the scene's edges
  (lines 24-25, 89); stadium shape, elevation 1 (lines 776-779).
- Its color is white in light and `0xff424242` in dark as long as the
  scheme's surface is the default one, else the scheme's surface (lines
  753-766); the labels are black or white by the same rule (button file,
  lines 141-160).
- Buttons are rectangular, at least 48 x 48, with 14.5 px of padding at the
  toolbar's ends and 9.5 px between them, weight 400 (button file, lines
  45-46, 178-186). Measured widths: Cut 48, Copy 50.5, Paste 54.581, Share
  54.656, Select all 80.314; all five 288.052.
- Where they do not fit, the rest waits behind a "more" button 48 wide; the
  change of size when that opens is animated over 140 ms (line 184). In the
  280 wide scene four buttons and the "more" button remain.
- The labels are set in Roboto by the scene, not by the theme: the buttons
  set a text style without a font family, which the theme's font family does
  not reach, so an app shows them in the system's default font (Roboto on
  android). See "Font" in the README.

Handles (`text_selection.dart`):

- A box of 22 (line 17) painted as a circle with a square over one quarter
  (lines 290-306) in `primary` (lines 82-83), rotated by 90 degrees for the
  start handle, 45 for the collapsed one and not at all for the end handle
  (lines 93-104).
- The parts are the bounds of the painted drop: 22 x 26.556 collapsed,
  22 x 22 at the start and the end of a selection. The box that takes the
  pointer is at least 48 (framework `widgets/text_selection.dart:2084-2087`).
  `input` is the editable line, as in `text_field`.

Magnifier (`magnifier.dart`): a lens of 77.37 x 37.9 (line 365) with a corner
radius of 40 (line 374), magnifying 1.25 times (line 375) the point 22 px
below it (line 372), under a film of ARGB(8, 158, 158, 158) and with a shadow
of blur 1.5, offset (0, 2), spread 0.75, ARGB(25, 0, 0, 0) (lines 347-355).
It appears once the drag of a handle has begun (framework
`widgets/text_selection.dart:747-753`), without a fade; only a jump to another
line is animated, over 70 ms (line 68). A drag that is pressed on the painted
drop, as in this scene, begins after kTouchSlop, 18 px (framework
`gestures/constants.dart:65`): the handle's tap gives up there and its pan
wins as the last one in the arena (`gestures/recognizer.dart:651-652,
726-727`, `gestures/arena.dart:251-255`, `gestures/monodrag.dart:738-745`). The part `container` is the lens without the
shadow. `lens_text` is the magnified line in it, so that the comparison checks
the glyph edges by their cover instead of pixel by pixel: as wide as the lens,
1.25 times the line height high and centred in the lens, its baseline the
line's baseline magnified 1.25 times about the lens centre. The handles stay
outside the lens on `android`: the magnifier lies under them
(`magnifier.dart:44-45`; framework `widgets/text_selection.dart:1199-1203`).
`TextMagnifier.adaptiveMagnifierConfiguration` is a static field whose
`shouldDisplayHandlesInMagnifier` the first capture that reads it fixes to its
platform; the scenes make it again for theirs, so an earlier `ios` scene does
not put the handles into this lens.

Toolbar and handles fade in and out over 150 ms (framework
`widgets/text_selection.dart:1588`).

Desktop toolbar (`desktop_text_selection_toolbar.dart`,
`desktop_text_selection_toolbar_button.dart`): 222 wide (line 17), corner 7
and elevation 1 (lines 53, 55), at least 8 px from the edges (line 16), on
the default `Material` color. Buttons span the width, with a minimum height
of 36 (button file, line 78) that the compact density of `linux` reduces to
the measured 28, a padding of 20, 0, 20, 3 (line 21) and labels of 14 px
with a letter spacing of -0.15 (lines 14-19), black at 87 % in light and
white in dark (lines 44-45).

## wrap

`lines`: four text buttons in a `Wrap` 260 wide with `spacing` 8 and
`runSpacing` 4; light; `ios` and `macos`. Parts `label_0` to `label_3`.
