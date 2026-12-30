# Decisions

This directory records the decisions that shape the project and the reasons behind them
(architecture decision records). Read it to understand why something is the way it is
before changing it.

| No. | Decision |
|---|---|
| [0001](0001-port-from-flutter-pinned.md) | Port from Flutter's Material library, at a pinned version | (superseded for Material 3 Expressive by 0032)
| [0002](0002-name-and-terminology.md) | Name and terminology |
| [0003](0003-controls-style-on-templates.md) | A Qt Quick Controls style on the templates, selected at run time, plus extra types |
| [0004](0004-license-bsd-3-clause.md) | License: BSD 3-Clause, with third-party parts under their own terms |
| [0005](0005-material-icons-font.md) | Icons: the Material Icons font |
| [0006](0006-colors-and-color-utilities.md) | Colors: the baseline schemes by default, seed schemes through a copy of material-color-utilities |
| [0007](0007-plain-gallery.md) | A plain gallery that uses this style |
| [0008](0008-shadow-model.md) | The shadow is the one of the renderer that draws the reference images |
| [0009](0009-text-in-whole-pixel-lines.md) | Text: the window carries the default style, lines are whole pixels, glyphs are placed by even leading |
| [0010](0010-theme-propagation-and-popups.md) | Theme is inherited through the item tree; popups follow their window and are items of it |
| [0011](0011-one-module-made-of-parts.md) | One QML module, its content contributed by parts |
| [0012](0012-sources-pinned-in-one-file.md) | The sources are pinned in one file; checks against the source are optional tests |
| [0013](0013-comparison-at-pixel-ratio-3.md) | The image comparison runs at the device pixel ratio 3 |
| [0014](0014-icon-fonts-from-material-design-icons.md) | Icons: the fonts of Material Design icons, each name drawn by the glyph that has the original's drawing |
| [0015](0015-extra-types-named-after-the-original.md) | Components are extra types named after the original's widgets, on Qt's templates; their parts are properties |
| [0016](0016-divider-thickness.md) | A divider is one logical pixel thick; only a thickness of 0 is a hairline |
| [0017](0017-popups-follow-their-parent.md) | A popup takes its theme from its parent item, before and after it opens |
| [0018](0018-english-default-strings.md) | The library carries the original's English texts, marked for translation |
| [0019](0019-counter-gallery-from-the-original.md) | A counter gallery built from the original, kept in sync with the gallery by a test |
| [0020](0020-gallery-scrolling-as-a-build-setting.md) | The gallery can scroll with the original's physics, as a build setting of its own |
| [0021](0021-each-page-has-its-app-bar-and-the-page-stack-is-a-build-setting.md) | Each gallery page has its own app bar, and the page stack follows the build setting of 0020 | (superseded for the style's `StackView` by 0036)
| [0022](0022-a-tool-may-make-a-menu-native.md) | A tool from outside may show a menu of this style as a native menu |
| [0023](0023-material-selection-parts-on-every-platform.md) | The selection parts of text are the Material ones on every platform | (superseded for iOS and macOS by 0024)
| [0024](0024-cupertino-selection-parts-on-ios-and-macos.md) | The selection parts of text on iOS and macOS are the source's Cupertino ones |
| [0025](0025-parts-the-source-lacks.md) | A part the source lacks comes from Material's Android library or its specification, with its origin named | (superseded for Material 3 Expressive by 0032)
| [0026](0026-text-scale.md) | The text scale is a Theme input that scales the text theme |
| [0027](0027-writable-density-and-tap-target-size.md) | The visual density and the tap target size can be set on Theme |
| [0028](0028-popups-hear-every-input-change.md) | A popup's Theme hears of every input change of its source, without a signal |
| [0029](0029-native-tracking.md) | Native tracking is an opt-in Theme input for Apple's system font |
| [0030](0030-native-line-height.md) | Native line height is an opt-in Theme input for Apple's system font |
| [0031](0031-parts-of-the-widgets-library.md) | A part of the framework's widgets library may enter when a Material part of the source needs it |
| [0032](0032-material-3-expressive-as-a-second-level.md) | Material 3 Expressive is a second level, switched on by the theme |
| [0033](0033-compose-parts-against-the-running-original.md) | A part from Compose is compared with the running original, step by step |
| [0034](0034-no-step-at-the-end-of-a-shape.md) | A button's shape does not step at the end of an interrupted way |
| [0035](0035-the-rest-of-the-component-library.md) | The rest of the component library enters before an app needs it |
| [0036](0036-a-stackview-with-the-page-transitions.md) | The style brings a StackView with the source's page transitions |
| [0038](0038-material-symbols-rounded-as-a-second-icon-set.md) | Material Symbols Rounded as a second set of icons |
| [0039](0039-seed-color-of-an-image-ported-from-dart.md) | The seed color of an image is ported from Dart |

## Adding a record

- One decision per file, named `NNNN-short-title.md` with the next free number.
- Sections: Context (the situation and the options), Decision, Consequences.
- A record is not rewritten when a decision changes. Add a new record and set the old
  one's status to `superseded by NNNN`.
