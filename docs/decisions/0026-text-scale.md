# 0026. The text scale is a Theme input that scales the text theme

Status: accepted (2026-12-21)

Adds to [0009](0009-text-in-whole-pixel-lines.md) (lines in whole pixels) and
[0010](0010-theme-propagation-and-popups.md) (inherited inputs).

## Context

In the source an app's text is drawn with the `TextScaler` of its `MediaQuery`, which follows
the system's setting for larger text. A style keeps its numbers; only when a paragraph is laid
out is the font size multiplied (flutter 3.47.9: `painting/text_style.dart:1346-1350, :1419`),
and the line height, a multiple of the font size, grows with it. The letter spacing is passed on
unscaled. Some components limit the scale: the app bar's title to 1.34, the navigation bar's
labels to 1.3, with `TextScaler.clamp`.

The style had no text scale. Every component reads its styles from `Theme.textTheme`, so there
were two places a scale could go:

- Beside the text theme, applied by each component when it sets a font. Every component, and
  every app that reads a style, would have to multiply and round in the same way, and a style
  read without it would be unscaled.
- Into the text theme itself: the styles of `Theme.textTheme` carry the scale and their fonts
  and lines are already scaled. Everything that reads a style is scaled without a change.

Qt Quick has no text scale of its own and reports none of the system's. Qt has no font below
one pixel and none above 65535 pixels (`QFont::setPixelSize()`), where the source draws nothing
at the scale 0 and has no maximum.

## Decision

- `Theme.textScale` is an input of the theme like `Theme.platform`: set on an item or a window,
  inherited below it and by popups from their parent item, reset with `undefined`. Default 1. A
  value that is not finite or below 0 is refused with a warning (`TextScaler.linear` asserts a
  factor of at least 0, `painting/text_scaler.dart:79`), and so is one above 100,
  `Theme.maximumTextScale`, where the source has no maximum. The systems' largest settings lie
  far below it (iOS's largest accessibility size is 53 pixels where the default is 17, about
  3.1; Android allows 2), so an app keeps room for a zoom of its own, and at 100 the largest
  style, displayLarge's 57, is a font of 5700 pixels, well inside what `QFont` takes and an
  `int`.
- It scales `Theme.textTheme`. Each style carries its scale (`textScale`). `fontSize` stays the
  source's number; the font has the scaled size, rounded to whole pixels as every size since
  0009; `pixelLineHeight` is the scaled size before that rounding times the multiple, rounded as
  every line. The letter spacing is not scaled. At the scale 1 the styles are exactly those
  without a scale.
- The scaled size, `fontSize * textScale`, has a floor of one pixel and a ceiling of 65535
  pixels (`TextStyle.maximumPixelSize`, what `QFont` takes) for the font and the line alike, so
  that the two always fit together: at the scale 0 a style has a font of one pixel and a line
  of the multiple of that pixel (bodyLarge: 2), where the source draws nothing. A `fontSize`
  below one pixel at the scale 1 (`copyWith(0)`) now has that line too, where it had a line
  of 0. Lines of no height, which a multiple below 0.5 can still give a font of one pixel,
  all lie at the top of an editor.
- The spacing Apple's system font has of its own, which the styles take away, is the one for
  the size the font is drawn at: the scaled size.
- A control that draws with a style's font and multiple but lets an app give it another font
  takes its line from `pixelLineHeightFor(font.pixelSize)` on the style: the style's
  `pixelLineHeight` when the font has the style's size, otherwise the size times the multiple,
  rounded, as before. A font does not say which style it is from, so the size decides: a font
  of the style's size, whatever its family, has the style's line. This holds for `Label`
  (bodyMedium), the label buttons, `FloatingActionButton`, `MenuItem`, `SegmentedButton`'s
  segments and the chips (labelLarge), `TabButton` (titleSmall), `TextField`, `MultilineTextField` and
  `SearchBar` (bodyLarge), and `SelectableText` while its `lineHeight` is bodyMedium's
  multiple. The editors of `MultilineTextField` and `SelectableText` lay out their lines
  themselves and are given the style as well (`EditorLines.textStyle`).
- `copyWith(fontSize, ...)` takes the unscaled size, as `fontSize` is, and keeps the style's
  scale.
- A component that the source limits to a largest scale uses `clampTextScale(max)` or
  `clampTextScale(min, max)` on the style, the source's `TextScaler.clamp` of a linear scaler
  (`painting/text_scaler.dart:91-100`).
- The controls clamp as the source does, each with `clampTextScale()` on its style, or, where
  the source clamps a subtree that holds other controls or an app's item, by setting the
  clamped `Theme.textScale` on the item that holds them (`MediaQuery.withClampedTextScaling`):
  - `AppBar`'s title at 1.34 (`app_bar.dart:46, 1117-1124`), the place of `titleContent` too, and
    the title under the toolbar of `SliverAppBar` (`app_bar.dart:2335-2336`);
  - `NavigationDestination`'s label at 1.3 (`navigation_bar.dart:33, 527-533`);
  - `MaterialBanner`'s text at 1.5, and its one action beside the text through the action
    bar's `Theme.textScale` (`banner.dart:28, 428-443`);
  - the text of `Slider`'s value indicator at 1.3, with the edge padding of a box wider than
    the window times that scale (`slider.dart:938-945`, `slider_parts.dart:893, 895`);
  - `CalendarDatePicker`'s title at 2, its days and the names of the weekdays at 2, or 1.5 where
    the window is wider than high (`calendar_date_picker.dart:62-69`), and the height of its rows
    at 3; the years are not clamped, their shapes and rows are at 3
    (`calendar_date_picker.dart:1640-1643, 1777-1787`).
  - `DatePickerDialog`'s size at 3; its date at 1.6, or 1.4 beside the button of the entry modes; the
    line above it at that and at most 1.6, or 1.4 in a wide window; its field at 2; its buttons at 3,
    or 1.6 in a wide window (`date_picker.dart:61-75, 652, 715, 788-795, 985-1015`).
  - `TimePicker`'s hour, minute and what stands between them not at all, its AM, PM and the numbers
    of its dial at 2 (`time_picker.dart:387-389, 521, 795, 1510`); the line of help is not clamped.
- What depends on the scale beyond the font, ported where the source has it:
  - the default paddings of `TextButton`, `FilledButton`, `OutlinedButton` and of
    `SegmentedButton`'s segments by `ButtonStyleButton.scaledPadding`
    (`button_style_button.dart:316-328`), with and without an icon, and the gap between the
    icon and the label, `lerpDouble(8, 4, clamp(scale, 1, 2) - 1)`, in `ButtonGeometry`
    (`fontSizeMultiplier`, `scaledPadding()`, `iconSpacing`). Paddings an app or another
    part sets (the buttons of the selection's toolbars) are not scaled, as in the source;
  - the padding to each side of a chip's label,
    `lerp(8, 4, clamp(scale(fontSize) / 14 - 1, 0, 1))`
    (`generated/filter_chip_defaults_m3.g.dart:111-119`), in `ChipLayout`
    (`labelPaddingFor()`). The slots of its avatar, with the check mark, and of its delete
    icon are squares of its line's height without code of their own (`chip.dart:1861-1862,
    1875-1877, 1931-1934`), and the strip of its delete button is measured with that padding
    and that slot (`chip.dart:2403-2409`); the icons in the slots keep their 18;
  - the paddings of the dialogs, `_scalePadding` (`dialog.dart:798-804, 1281-1289,
    1896-1901`): to the sides of the icon, the title and the content, and above the first
    of them, applied as `dialog.dart:827-833, 850-858, 881-889, 1294-1329` do;
  - the room for the floated label of a `TextField` with an underline,
    `textScaler.scale(4 + 0.75 * fontSize)` (`input_decorator.dart:2661-2664`);
  - `SnackBar` measures its action's label as drawn, so the overflow of the action
    follows the scale without code of its own (`snack_bar.dart:734-761`).
- A dense `ListTile`'s title and subtitle are the styles' `copyWith(13)` and `copyWith(12)`
  (`list_tile.dart:927-947`), scaled as any style. `SegmentedButton` measures the room for
  its tap target with the style's `fontSize`, not the scaled font
  (`segmented_button.dart:683-696`).
- Texts that set their own size follow the scale as a `Text` of the source does with the
  `MediaQuery`'s scaler (flutter 3.47.9: `widgets/text.dart:750`): `Tooltip` through
  `copyWith`, its line the copy's `pixelLineHeight`, the buttons of the selection's toolbars
  (material_ui and cupertino_ui) through `copyWith(size).font.pixelSize`. Icons keep their size (`widgets/icon.dart:267-273`).
  `FloatingActionButton` has no scaled padding in the source and none here.

## Consequences

- An app that follows the system's text size sets `Theme.textScale` on its window from what it
  reads of the platform; every component and every style read from `Theme.textTheme` follow.
  A font an app builds by itself, not from a style, is not scaled.
- A text theme is kept per scale: an app that animates the scale builds a theme per step.
- Components that the source clamps have to name their clamp; one that does not is scaled
  without a limit.
- The floor, the ceiling and the maximum are known differences from the source (README).
