# Known differences

Where the port differs from the original, and why.

## Known differences from the original

Each is stated where the code is, with its sources; the file is named here.

- **Letter spacing and glyph advances** are kept in 64ths of a pixel by Qt, and the rest
  is cut off: 0.4 becomes 25/64, 0.15 becomes 9/64, 0.1 becomes 6/64, and each glyph's
  advance loses up to 1/64. At 12 px a text is up to 0.33 % narrower ('Supporting text' in
  bodySmall: 87.406 against 87.697). What is sized by its label follows: a button with the
  label "Label" is 0.087 narrower, which moves the rounded ends of an outlined button's
  outline by a fraction of a pixel, and the outline's gap in an outlined `TextField` ends
  up to 0.06 device pixels earlier than in the original
  (`src/material3/typography/textstyle.h`).
- **Kerning in the system font of iOS and macOS** is that of its large shapes for all sizes
  in Qt; "Supporting text" is up to 0.3 % wider for it (`src/material3/typography/textstyle.h`).
- **Glyph positions:** the original's text engine puts half of the letter spacing before
  each glyph, Qt does not. Glyphs, and a text field's selection, start 0.25 further left
  for bodyLarge (`src/material3/textfield/TextField.qml`).
- **The place of the glyphs in a line** is computed from the line height in whole pixels,
  where the source computes it from the product before rounding: the baseline differs by
  at most 0.1 pixels in the fifteen styles (`textstyle.h`).
- **The emphasized text styles are always there.** In the source the emphasized styles of a
  `TextTheme` are null unless `ThemeData.typography` is made with `Typography.material2025`
  (`text_theme.dart:88-92`); here every `Theme.textTheme` has them, since the fifteen
  baseline styles of that typography are those of Material 3
  (`generated/typography_defaults_m3e.g.dart:12-160`,
  `generated/typography_defaults_m3.g.dart:12-160`). The source lets an app override a
  baseline style without its emphasized variant following (`theme_data.dart:1398-1406`);
  here an emphasized style always follows the theme's family, as with the source's
  `fontFamily`.
- **The text scale has a floor and a ceiling:** at `Theme.textScale` 0, and wherever a style's
  scaled size is below one pixel, the original draws nothing; Qt has no font below one pixel, so
  the style's font has one pixel and its line the multiple of that pixel, the two always fitting
  together. A scaled size above 65535 pixels, the most `QFont` takes, is drawn at 65535.
  `Theme.textScale` refuses a scale above 100 with a warning and keeps its value, as it does a
  negative one; the original has no maximum (`src/material3/typography/textstyle.h`,
  `src/material3/theme/theme.h`, decision 0026).
- **Native tracking:** with `Theme.nativeTracking` the system font of iOS and macOS is spaced
  as native apps space it, not as the original spaces it: 0.8 pixels narrower per glyph at 16
  pixels. Its known limit is the pinned optical size: the shapes stay the original's, those
  for 17 points on macOS and for 29 on iOS's seven large styles, where native text takes the
  shapes of its size. displayLarge on macOS is 421.55 pixels wide where native text is
  370.61. Without the input the original's spacing is drawn
  (`src/material3/typography/textstyle.h`, decision 0029).
- **Native line height:** with `Theme.nativeLineHeight` the lines of the system font of iOS
  and macOS are the font's own, not the multiples of Material 3: bodyLarge 19 pixels on macOS
  where the original has 24. They are rounded to whole pixels, as every line, where native text
  keeps the fraction (bodyMedium 16 where native text has 16.48). The controls whose height
  comes from their lines get lower with them: a text field on iOS 51 pixels instead of 56, a
  snack bar of one line 44 instead of 48, an alert dialog 8 lower; at large text scales also a
  button whose label is higher than its least height. The line is the system font's also
  for glyphs from another font, where native text takes the tallest font's line: Thai with
  stacked marks and emoji touch the next line (native Thai lines are 22 pixels at 16). Without
  the input the original's lines are drawn (`src/material3/typography/textstyle.h`,
  decision 0030).
- **A density of an unknown name:** `Theme.visualDensity: "tight"` is refused with a warning and
  the density stays, set or the platform's; the original has no names to get wrong, its named
  densities are constants (`src/material3/density/visualdensity.h`, decision 0027).
- **The ellipsis of a single line that is cut off** stands at the end of its letters, where the
  original puts it at the end of the layout: in a mirrored layout a Latin label or helper text of
  a text field ends in "..." at the right, the original's at the left, and a Hebrew one that is not
  mirrored the other way round. The original lays out the whole paragraph in the direction around
  it; Qt takes the paragraph's direction from its first letter, and a `Text` has no property for
  it (`src/material3/textfield/TextFieldDecoration.qml`).
- **A tab's text that does not fit** ends in an ellipsis; the original fades it out
  (`src/material3/tabs/TabButton.qml`).
- **The highlight of Latin lines in a mirrored `MultilineTextField`:** the lines between the first
  and the last one are highlighted from where the longest line begins, in the original each from
  its own begin (`src/material3/textfield/MultilineTextField.qml`).
- **The highlight at the end of a wrapped line** of a `MultilineTextField` reaches about 5 pixels
  further in the original, in a layout that is not mirrored; seen, and the cause not looked for.
- **`baselineOffset`** of a text that is aligned to the center or the bottom of its own
  item is Qt Quick's and leaves out what such a text is moved by (measured for
  `bodyMedium` in the system font of macOS: 1.5 and 3 pixels too high). The text is drawn
  where the source draws it; top-aligned text reports the baseline it has (`textstyle.h`).
- **Glyphs the font lacks** come from another font. The source lets such a run of text
  make its line higher; here the place of the glyphs is that of the font asked for
  (`textstyle.h`).
- **Only the text geometry for scripts like the Latin one** (the source's `englishLike`)
  is ported; its `dense` and `tall` sets are not, every language gets the same sizes
  (`src/material3/typography/typography.h`).
- **The ripple is the same on every platform**, the source's `InkRipple`, also on
  Android, where the source's default is `InkSparkle`
  (`src/material3/ink/StateLayer.qml`, `inkripple.h`).
- **At most four ripples** are drawn together, the newest four; the source keeps every
  ripple until it has faded (`src/material3/ink/inkfeatures.h`).
- **A disabled `StateLayer` is empty at once**, where the source lets a running ripple
  fade. Shapes other than rounded rectangles are not supported (`StateLayer.qml`).
- **Less motion:** no component asks whether the system is set to reduce motion, and all
  of them move as always. The source follows the platform's request to disable
  animations: one with a duration runs in 5 % of its time, mostly a single frame, and
  `fling()` starts 200 times as fast (flutter: `animation/animation_controller.dart:651,
  785`), while one that repeats and one that follows a simulation of its own go on as
  they are (`:739-741, 821-829`).
- **The shadow** is the one of the renderer the reference images are made with: Skia's
  shadow for a directional light, an ambient and a spot layer. The source's other
  renderer, Impeller, which draws on devices, uses another model and differs slightly
  ([decision 0008](decisions/0008-shadow-model.md),
  `src/material3/shadow/physicalshadow.h`). The shadow of a surface without rounded corners
  has a miter at its corners, where the original's is round.
- **The seed color of an image** (`ImageSeed`) is the original's for the same pixels, as its
  software renderer scales them; on a graphics card the original takes the neighbor of some
  pixels and can find another color. Qt's decoder can give other pixels for a JPEG file. An
  image more than 112 times as long as it is wide has a seed here and fails there. The type ends
  at the seed, reads no network, and keeps the last color while it loads the next image
  (`src/material3/color/imageseed.h`, `src/material3/color/imageseedcolor.cpp`, decision 0039).
- **`Icon`'s default color is not a role of the color scheme**: black at 87 % on a light
  theme (`#dd000000`) and white on a dark one, as the source sets it in Material 3 too
  (`theme_data.dart:622-624`, `constants.dart:63` and `:69`, cited in
  `src/material3/icons/Icon.qml`). A control sets the color its defaults name.
- **Accessibility of a dialog**: Qt makes an open dialog one element with the role of a
  dialog and its `title` as name, and `Accessible.name` or `Accessible.description` set on
  the dialog have no effect there. The content is a text element of its own, read after
  the title and before the buttons, not the dialog's description as in the source.
- **A press that moves** is a click as long as it ends on the button, however far the pointer went:
  the style's buttons take this from Qt's templates. In the original a move of more than 18 ends
  the tap, with a mouse too (flutter 3.47.9: `gestures/constants.dart:65`,
  `gestures/recognizer.dart:718-737`). Measured with the plain `T.Button` and `T.ItemDelegate` of
  Qt 6.11.3, 300 wide, pressed and moved sideways by 10, 19, 80 and 200, with a mouse and with a
  finger: a click each time. The original is read, not measured.
- **A checkable `IconButton`** is a button that is selected while it is checked, as in the
  source. Qt also reports it as checkable, so iOS reads its state as checked or unchecked
  besides the trait "selected", and macOS gives the button the value 1 or 0. That is the
  same in both levels. A click selects it, as every checkable button of Qt; the source's
  is selected by its app only.
- **The ripple of an `IconButton` that is a toggle button** follows the button's color
  while it runs with `Theme.Material3`; the source's keeps the color of the moment of the
  press in both levels (`ink_well.dart:1132-1135`). With `Theme.Material3Expressive` it keeps
  it here too, as the ripple of every button in its Expressive form does, the label buttons
  included.
- **An `IconButton` of Material 3 Expressive that is given exactly the width or the height of
  its tap target**, 48 for the default size, counts as not given a size in that direction,
  and draws its container of 40 in the middle, where the source's button that is given 48
  has a container of 48. The size is seen by its difference from the implicit one
  (`ButtonGeometry.qml`); with Material 3 that could happen only where the theme pads tap
  targets, with Expressive it happens on the desktop too. Any other size is the container's.
- **A change of `Theme.styleVariant` while a button is pressed** can end the ripple that
  runs: an outlined `IconButton` and a `FloatingActionButton` show their press in a state
  layer of its own with Material 3 and in the one of hover and focus with Expressive, and
  the press moves from one to the other.
- **The outline's color and the elevation at a change of the level** go to their new
  values over 200 ms, as in the source, while the shape, the sizes and the fill are those
  of the new level at once.
- **The outline of an outlined `IconButton` of Material 3 Expressive** that is selected or
  deselected comes and goes by its color, at its full width, as that of an `OutlinedButton`
  does.
- **The shape of a button of Material 3 Expressive that is interrupted on its way** goes on
  without a step, on purpose. A tap shorter than 200 ms that makes a round button square, by
  `shapeVariant` or by selecting it, or a press while the shape is changing, ends in the source
  with corners that jump by 4 in the default and the medium size
  (`painting/stadium_border.dart:357-362` of the framework); here they go straight to the new
  radius, in the same time and by the same curve
  ([decision 0034](decisions/0034-no-step-at-the-end-of-a-shape.md),
  `src/material3/buttons/buttonshapemotion.h`).
- **The width of an `IconButton` and its size and shape** are properties of the button
  (`iconButtonWidth`, `sizeVariant`, `shapeVariant`), not of an `IconButtonTheme` around it,
  so a component that holds icon buttons has them in the default size: the source's
  theme could give them another one.
- **A checkable `FilledButton`, `OutlinedButton` or `ElevatedButton`** is selected by a
  click, as every
  checkable button of Qt; the source's toggle button is selected by its app only. With
  `Theme.Material3Expressive` iOS is told that it is selected, the other platforms that it
  is checked. With `Theme.Material3`, and a checkable `TextButton` in both levels, it is what
  Qt Quick Controls makes of it, a check box for assistive technology when it is made
  checkable: the source's Material 3 buttons have no toggle form to see, and its
  `TextButton` cannot be a toggle button.
- **The toggle button of Material 3 Expressive is the original's**, a checkable `FilledButton`,
  `OutlinedButton` or `ElevatedButton`, also where Compose Material 3, which has it as a component of its own,
  does otherwise: its shape goes to the next over 200 ms and not by a spring, its disabled
  label is `onSurface` and not `onSurfaceVariant`, it has no more shadow under a mouse than at rest, it is at
  least 64 wide, and it is a button that is selected, not a check box. See "The toggle button
  of Material 3 Expressive" under [Components](components.md#components).
- **`MaterialButtonGroup`** is from Compose Material 3; what is otherwise than there is under
  [Button group](components.md#button-group): no rounding to whole device pixels, the moment
  a child that was let go early turns round, the default of `animateWidth`, the buttons'
  paddings, and what of the overflow is not ported. A checkable button in a connected group
  is at least 64 wide, as every toggle button of the style, where Compose's has no least
  width. The buttons of a connected group of which one is checked stay buttons that are
  selected; Compose's samples give them the role of a radio button.
- **`SplitButton`** is from Compose Material 3; what is otherwise than there is under
  [Split button](components.md#split-button): a label and icons in the place of any content,
  one size value, the times of the shadow and of the content's color, no rounding to whole
  device pixels. Its two buttons are enabled or disabled together, where each of Compose's
  has its own `enabled`. The shadow of the elevated kind is the style's `ElevationShadow`
  for Compose's elevations of 1 and 3, so the original's shadow and not Android's.
- **`FloatingActionButtonMenu`, `FloatingActionButtonMenuItem` and
  `ToggleFloatingActionButton`** are from Compose Material 3; what is otherwise than there
  is under [Floating action button menu](components.md#floating-action-button-menu): no
  rounding to whole device pixels but for the count of the stagger, which is the origin's
  arithmetic; a way that begins at the change; where a spring rests; the colors of the
  button mixed channel by channel and not through the Oklab color space; the state layer of
  the button in `onSurface` and its ripple in the container's shape; an item's content cut
  at its box; no arrow keys among the items; the focus goes to the button when the item that
  has it goes. That an item's width and opacity and the count
  keep their velocity when the menu is collapsed on its way rests on reasoning about the
  order in which Compose cancels, until the comparison with the running original confirms
  it. The menu does not scroll items that do not fit.
- **`HorizontalFloatingToolbar` and `VerticalFloatingToolbar`**, with
  `FloatingToolbarFloatingActionButton`, are from Compose Material 3; what is otherwise than
  there is under [Floating toolbars](components.md#floating-toolbars): no rounding to whole
  device pixels; a way that begins at the change; where a spring rests; the items do not
  take the toolbar's content color by themselves; a toolbar does not shrink a content for
  want of room; nothing is cut by the round shape of a toolbar without a button; it is not
  expanded by itself while assistive technology is in use and has no custom actions; the
  focus goes on to the next item when the content that has it goes; the colors of the
  button are the button's, which takes those that go with its toolbar's; beside a floating
  action button the content of a collapsed toolbar is not there for the keys and for
  assistive technology, the content is cut by a rectangle and not by the round shape, the
  toolbar's elevation is never below none, and its shadow and the button's are the style's
  `ElevationShadow` for Compose's elevations of 1, 3 and 6, so the original's shadow and not
  Android's; the button's elevation changes at once, and is 6 under the mouse also while the
  button has the focus, whatever came last.
  `FloatingToolbarVerticalNestedScroll` is an object that is told a `Flickable`, where the
  origin's is a modifier on what scrolls, and counts every change of `contentY` within the
  range that can be scrolled, in logical pixels, also one that an app makes. What happens
  at a new end on the way (the way out by the fast spatial spring also from a way in that
  had not ended, the way back by the spring of the stiffness 400, the velocity kept, the
  offset of a content whose way in turned) follows the lines of Compose's transitions and
  is to be confirmed by the comparison with the running original.
- **`FlexibleBottomAppBar`** is from Compose Material 3; what is otherwise than there is
  under [Flexible bottom app bar](components.md#flexible-bottom-app-bar): no rounding to
  whole device pixels; it is a tool bar for assistive technology, the role of Qt's template;
  the items do not take its content color by themselves; items that do not fit keep their
  sizes and go beyond the end; no scroll behavior.
- **`LinearWavyProgressIndicator` and `CircularWavyProgressIndicator`** are from Compose
  Material 3; what is otherwise than there is under
  [Wavy progress indicators](components.md#wavy-progress-indicators): a length along a curve
  is the curve's own and not that of the lines Android flattens it into, a difference of
  the order of half a device pixel by an estimate; a change of the amplitude that comes
  while the amplitude is on its way begins when that way has ended, where Compose takes it
  up only when its draw cache is next made anew (a change of the value, another function
  for the progress or the amplitude, another size, and once after an amplitude animation
  has begun), or never; the wave of the linear one stands while the line is flat, so it
  comes back where it stood; the strokes are two widths with round caps. Compose's circular
  indicator draws another `wavelength` only with the next thing that makes its draw cache
  anew, since its setter only starts the wave's animation again
  (`internal/CircularWavyProgressModifiers.kt:262-269`); here it is drawn at once. The wave
  of Compose's circular indicator with a value begins to move a frame or two after its
  amplitude rises (`internal/CircularWavyProgressModifiers.kt:346, 559, 626-631`); here it
  moves from the first step. A change of the amplitude begins with the change of the value
  itself, where Compose starts it from its drawing and shows its first step two frames
  later. Qt Quick Shapes' renderer for curves draws the cubic curves of
  the circular indicator as quadratic ones that approximate them. A linear indicator whose
  wavelength would need more than 10000 half waves is a flat line. They have no spring in
  either level, as in Compose.
- **The motion scheme of a theme that sets none:** `Theme.motionScheme` is
  `Theme.ExpressiveMotion` by default in both levels. Compose Material 3 gives its plain theme
  the standard scheme and only its expressive theme the expressive one. So a
  `MaterialButtonGroup`, a `SplitButton`, a `FloatingActionButtonMenu` with its button and
  a floating toolbar, which move by the scheme in both levels, have the
  standard scheme under `Theme.Material3` where no app has set `Theme.motionScheme`, though
  the property reads `Theme.ExpressiveMotion` there; a scheme that is set holds in both
  levels.
- **The pressed shape and the keyboard:** the source holds the pressed state of a button for
  100 ms when Space, Return or Enter activate it, so its Expressive button goes towards the
  pressed shape for 100 ms and back. Here Return and Enter click without a pressed state,
  and Space shows the pressed shape for as long as the key is held.
- **Another level while a button is there:** a change of `Theme.styleVariant` shows the shape
  of the new level at once, where the source's `Material` goes there over 200 ms. So a
  button that is made without a parent and given one later, which comes to its theme only
  then, does not move into its shape.
- **The first picture of a shape on its way** shows what the time since the press made of
  it, up to one picture's time, as every animation of Qt Quick that begins between two
  pictures; the source's shows the shape the way began with.
- **The shape of an Expressive button on its way:** the source moves the shape, the
  elevation and the outline of a button in one animation, which begins anew when any of the
  three changes; here each has its own, of the same duration and curve. With the defaults
  they differ only when an `OutlinedButton` that is a toggle button is selected or
  deselected while it is pressed and its shape is still on its way: the source begins the
  way of the shape anew, here it goes on. The outline of such a button comes and goes by
  its color, at its full width, where the source also lets the width grow and shrink.
- **The level of a button is `Theme.styleVariant`**, one inherited value for every kind of
  button, where the source has a variant on each kind's component theme; the size and the
  shape are properties of a button, not of a theme around it.
- **A fill the app gives a `TextButton` or an `OutlinedButton`** also holds while the button
  is disabled, as in the source. That the app gave one is seen by its difference from the
  default, so with Material 3 Expressive an app that assigns the default's own color has
  the disabled fill of the defaults.
- **The fill of a button that is disabled:** the source keeps an opaque fill until the
  elevation is 0 and shows the translucent one then. An `ElevatedButton` does the same. A
  `FilledButton`, which has an elevation under a mouse only, changes its fill at once. In the
  source anything that builds the button anew during these 200 ms ends the wait and shows the
  fill of that moment; here only another fill does (another theme or level, another color of
  the app).
- **CheckBox:** a mouse's hover shows on every platform. On ios and android the source
  shows it only after a key was pressed (or with a mouse connected from the start): its
  focus highlight mode, which the style does not have (`src/material3/checkbox/CheckBox.qml`).
- **The check mark of `CheckBox` and of the chips** is drawn as the filled outline of its
  stroke, which Qt's renderer for curves smooths at its ends as along its sides, where it
  would cut the ends of a stroke hard along the pixels; that is about 0.7 % more ink than
  the stroke.
- **What iOS is told:** Qt tells the value of a `CheckBox` and a `Switch`, 1 or 0, as the original
  does, and not that they are switches. A list tile is named there by its title and its subtitle,
  as the original's; an app that sets `Accessible.name` itself puts in what belongs to it, for a
  description is only a hint on iOS. On the other platforms the subtitle is the description.
- **The texts of a list tile** fade when the tile is selected or enabled, or no longer. The
  original fades them for every change of their color; here a change of the theme, the color
  scheme, `textColor` or `selectedColor` is shown at once and ends a fade that is on its way
  (possible later). A tile whose `title` or `subtitle` changes in the same step does not fade,
  because in a list that is another row; the original's fades. A row of a `ListView` with
  `reuseItems` that comes back with the same title and becomes the current one in the same step
  may fade once (`src/material3/listtile/listtiletexts.h`).
- **Card:** a press on the bare surface reaches also an item that lies behind the card without
  being around it; the original keeps it from that one. Another elevation, another radius and
  another outline (its color with the theme, or the line itself with `variant`) are shown at
  once, where the original takes 200 ms (`src/material3/card/Card.qml`).
- **Badge:** a press and the hover on it go to what is below it. The original's badge takes them
  from its child where it lies over it, so that one around an `IconButton` covers a corner of
  the button, and leaves them to what is around both. Qt Quick offers them to every item under
  the point: the badge could take them from all of these, a list or a card around it included,
  or from none. In a button the original's label becomes a part of the button's name, here it
  stays a text of its own for assistive technology: say it in the button's name. The label is a
  text, not any widget, and an empty one is no label. The original clips the label to the
  stadium, here nothing is clipped; it shows only where a badge without an item is given a size
  smaller than its label. An `alignment` that stays left or right in both layout directions
  cannot be given (`src/material3/badge/Badge.qml`).
- **CarouselView:** the items of a `model` have the padding, the surface and the ink of the
  others, where the original's `CarouselView.builder` and `CarouselView.weightedBuilder` leave all
  of it to the app: without them it is `padding: 0`, `radius: 0`, a transparent `backgroundColor`
  and `enableSplash: false`. An item that is a child cannot be seen twice, so an `infinite`
  carousel whose children do not fill it has an empty surface at the second place. While a finger
  scrolls it without `itemSnapping`, Qt's `Flickable` decides how it runs on. A finger on a
  carousel that is coming to rest holds it from its first move on, not from its touch. If it has
  come to rest by then, a finger that drags longer than about two frames goes on from there, since
  it would else jump back under the finger, where the original's goes on from the touch. If the
  app takes the item under a resting finger out of the view, with `animateToItem()` for example,
  that finger drags nothing until it is lifted and comes down again, where the original's drags
  on; a finger that drags already is not concerned. With `itemSnapping` a finger, a second one, a
  pen and two fingers on a touchpad differ from the original as on a `TabBarView`, and which
  finger is the carousel's and which a list's goes by the same rule.
  Two fingers on a touchpad pull the original's past its ends, a part of the way, and it comes
  back: in a quick swipe by up to 130 px with the platform macOS and 171 px with iOS, on any
  device. Such a carousel here stops at its ends under them, but only where the system tells of a
  scroll's phases: macOS does, an iPhone and an iPad do not. With either platform a finger on the
  screen pulls it past them.
  A carousel that is laid out
  anew under a finger, whether it rests on it or drags, is held in that drag between the ends its
  content had at the press, where the original keeps its place. That is read in `Flickable` (Qt
  6.11.3): with a larger `itemExtent`, in a wider view, or when `reverse` or a mirrored layout is
  taken back, the finger's next move brings a place beyond the old end back to it, on iOS and
  macOS part of the way; when `reverse` or a mirrored layout is turned on, the finger can pull it
  past its start, and it comes back after the lift. Measured is this, with items of 300 pixels:
  from the second one 110 back, `reverse` or the mirroring taken back, then 100 on, and it rests
  on the first item, where the original is back on the second. An `infinite` carousel that gets
  more or fewer items keeps the one that leads, where the original counts anew and shows others.
  The texts in an item are found by a screen reader beside the button that says them, where the
  original has one node. The corners are the only shape, and there is no color of the shadow, no
  curve for `animateToItem()`, no theme of its own (`CarouselViewTheme`) and no place kept beyond
  the life of the page (`PageStorageKey`). Qt Quick's software renderer cuts the items to
  rectangles. What is in an item ends on a whole pixel at its straight edges, where the original's
  fades over the pixel that is covered in part; the item's surface does
  (`src/material3/carousel/CarouselView.qml`).
- **CircleAvatar:** a chip does not stretch its avatar to its slot as the original's does: the
  avatar is bound to the size of the slot. In a `ListTile` a large one reaches out of the tile,
  where the original limits its height: above the radius 28, or 24 where the density is that of
  the desktops or the tile is `dense`, and 20 where both are. A child that is larger than the
  avatar reaches out of it too, where the original makes it smaller, and any text given as the
  child keeps its own font and color, where the original gives it `titleMedium` and the foreground
  color. An image is named by a URL, and the signal for one that cannot be loaded does not say
  why; it is decoded at its full size, as in the original, but nothing here does what an app
  reaches there with a `ResizeImage`. An animated GIF or WebP shows its first picture. While a
  translucent image fades over another one, a little more of the lower one is seen. An avatar in a
  delegate that a view with `reuseItems` takes for another row fades from the picture and the
  color of the row before. A radius that goes to or from a `maxRadius` without an end changes at
  once. Qt Quick's software renderer draws no image of it, only what lies below
  (`src/material3/circleavatar/CircleAvatar.qml`,
  `src/material3/circleavatar/CircleAvatarImages.qml`).
- **ExpansionTile:** `enabled: false` disables the content too, as Qt Quick's `enabled` does; the
  original's disables the header only. Whether the tile is open is told as text in the
  description, since Qt Quick's `Accessible` has no expanded state, and Android hears no text
  for what a tap does. When the content goes with the focus in it, the header gets the focus;
  in the original what had it before (`src/material3/expansiontile/ExpansionTile.qml`).
- **ExpansionPanelList:** a body narrower than its panel is made as wide as the panel, where the
  original centers it, and the width follows the list at once, where the original moves it as it
  moves the height. When `radio` is switched off the panels keep what they show. While a body
  fades out assistive technology still finds it. A body too high or too wide for one texture
  fades piece by piece. The focus of an item in the body goes to the arrow when the panel closes; in the
  original to what had it before. With `canTapOnHeader` a `Label` in a `Row` as header is told
  beside the button that is named after it, unless the app gives it `Accessible.ignored: true`.
  An item that an app adds to a body while it closes takes the pointer until the body is gone
  (`src/material3/expansionpanel/ExpansionPanelList.qml`).
- **ReorderableListView:** assistive technology is not told how to move a row. The original gives
  every row the actions "Move up", "Move to the end" and so on; Qt Quick's `Accessible` has a fixed
  set of actions and none with a name of an app's own, so they are the functions `moveToStart()`,
  `moveBefore()`, `moveAfter()` and `moveToEnd()`, which an app offers itself. The dragged row is
  the delegate itself and keeps its state. A row that comes into sight during a drag lies beside
  the gap from the beginning, in the original under it until the gap moves again. The list stops
  scrolling when the row is let go, not when it has landed, and does not scroll for a row longer
  than itself; it does scroll at its edges with `interactive: false`, where the original asks its
  scroll physics. The list is scrolled once right after the handler of `reorderItem`, so that the
  rows in sight stay where the drop left them: a `ListView` would else let them jump when a row is
  moved over the edge of the view, and go to its beginning when an array is replaced, a model is
  reset or one tells `layoutChanged()` without a hint. Not for an app that moves its rows later than
  in the handler or takes the row out and puts it in again, nor where the list has a transition for
  `move`. With one for `moveDisplaced` or `displaced` the rows in sight can still go by one row, or
  by two, where the `ListView` lets go of the dropped row: one that goes behind the last row it
  keeps, or before the first one in sight where the list does not have its rows from the beginning.
  With sections, whose headings the list makes anew with the move, they can be the height of a
  heading, or of two, from where the drop left them. An app that scrolls in the handler keeps that
  place, with one exception: where it makes all rows anew in one of these ways and scrolls to the
  beginning in the same handler, the list goes back to where it was, since a `ListView` is at its
  beginning by itself then and the two cannot be told apart. The original keeps what the app sets;
  here the app scrolls to the beginning later (`Qt.callLater()`). A drag also ends, with the row
  back in its place, when the model is replaced, also by one with as many rows (the original looks
  at the number only), when the number of rows or the index of the dragged one changes, when the
  list is hidden or disabled or its window is hidden, or when an app scrolls the list by more than a
  page at once, since a `ListView` makes all its rows anew then. It ends as well when the list is
  scrolled back over its header until the rows are further away than its `cacheBuffer` and one row,
  by the edge too: a `ListView` lets go of all of them there, and the original keeps the drag. The
  dragged row has a new size when that changes meanwhile; the original keeps the one from the start.
  A row without a size across the list, a width in a vertical one, has no handle of its own and is
  not dragged by a long press until it gets one, since a `ListView` does not say where it is; a
  `ReorderableDragStartListener` of the app in it drags it all the same. The transitions `move` and
  `moveDisplaced` of an app run after the drop. A finger drags a handle after 18 pixels also where
  nothing else waits for it, as in a horizontal list with room for all its rows, where the original
  begins at the press; in a `ReorderableDragStartListener` with an item in it that takes presses it
  is the drag distance of the platform (`QStyleHints`) instead of 18. Where a first finger has moved
  about 12 pixels when a second one lands, and both then rest, a `PinchHandler` around the list has
  the pointers and no row is lifted, while in the original one is (`scale.dart:677-682, 743-750`;
  read there, not measured). A `TapHandler` of the list itself, not in a row, still taps when a long
  press has lifted a row and is let go where it was before the handler's own time for a long press
  is over (`QStyleHints.mousePressAndHoldInterval`, or its `longPressThreshold`), where that is
  longer than 500 ms; in the original it has lost to the drag. A `TapHandler` in a row whose press
  ends with the drag sends `canceled` twice, as Qt does with every cancelled grab of a pressed
  `TapHandler`, also without a list; its `grabChanged` tells it once. The handle of a row that was
  dropped or put back can be pressed at once; in the original the row is an empty box until the next
  frame (`reorderable_list.dart:978-987, 1293-1296`), and a press before it drags nothing. During a
  drag no row between the old place of the dragged one and the view is released, since a `ListView`
  keeps all rows up to one that has to stay: after 100000 pixels with rows of 50 there are about
  2000 of them, until the row is let go. The original lets them go. The list goes over all of them
  in its layout, and a frame costs more the farther it was scrolled. Measured offscreen on a Mac,
  one with a held row takes about 0.5 ms after 1000 pixels, 1.3 after 20000 and 10 after 100000, the
  slowest there up to 20, against 0.4 without a drag; it was not measured on a phone. How often the
  part asks the list for its rows does not grow, with the way or the length of the list. The focus
  leaves the dragged row, so a text field in it ends its editing, and comes back when the row has
  landed. A row whose own place is out of the view is not drawn, also where the gap shifts it into
  the view: at the far edge a strip of up to the height of the dragged row is empty then. While the
  dragged row's own place is out of the view, it is drawn from a texture. That lies on whole pixels
  of the screen, up to half a pixel from where the row would be, cuts what reaches more than 32
  beyond the row, fades a row with an opacity of its own as a whole and not item by item, and is a
  little softer where a decorator scales the row. At the edges of text that Qt draws with the parts
  of a pixel (its default but for OpenGL ES) the colors differ by up to 27 of 255, since a texture
  has one alpha for red, green and blue. The highlight of the list stays in its place during a drag,
  and sections do not take part in one. `dragBoundary` is given to the list, which does not look for
  one around itself. Not ported: `onReorder`, which is deprecated, `itemExtent`,
  `itemExtentBuilder`, `prototypeItem`, `shrinkWrap`, `anchor`, `primary`, `scrollController`,
  `physics`, `dragStartBehavior`, `keyboardDismissBehavior`, `restorationId`, and `padding`, for
  which the margins of the `Flickable` are there along the list
  (`src/material3/reorderablelistview/ReorderableListView.qml`).
- **Stepper:** it does not scroll itself where it is vertical: it is as high as its content, for
  the `Flickable` of the page. A content is as wide as its room, where the original puts a
  narrower one in the middle of a vertical stepper. Whether the two buttons can be pressed is said
  with `continueEnabled` and `cancelEnabled`, where the original asks whether there is a callback.
  Colors of another theme are there at once. Of a `StepStyle` only the colors and the thickness of
  the connector are ported; `margin`, which the original takes and uses nowhere, is not
  (`src/material3/stepper/Stepper.qml`).
- **CalendarDatePicker, YearPicker:** a last date before the first counts as the first one and an
  `initialDate` outside of the range as no choice, where the original asserts; one that the
  predicate refuses is selected all the same. `reset()` tells a month that is another one by it.
  The years are one stop of the Tab key, with the arrow keys between them, where every year is a
  stop in the original. The arrow keys go on from the day that has the focus, also where an app or
  assistive technology gave it that; the original goes on from the last day of the keyboard, or
  from the selected one. The months are written as the control's `locale` writes them; there is no
  `calendarDelegate` and no vibration (`src/material3/datepicker/CalendarDatePicker.qml`,
  `YearPicker.qml`). A short stroke that is slow turns the month: one of 28 px at 42 px/s does here
  (the limit is 20 px/s, `src/material3/tabs/tabpages.cpp`), where the original needs 188 px/s on
  Android and 101 on iOS and macOS with steady moves of 16 ms: there a finger has thrown the pages
  only above 50 px/s, or 100 on iOS and macOS, and with more than 18 px among the last movements
  (flutter 3.47.9: `gestures/monodrag.dart:1006-1011`, `gestures/constants.dart:90`,
  `widgets/scroll_physics.dart:780`). When the pages change under a finger that rests on them, by
  an arrow button, the keys, `reset()`, another range, another width or the direction, the drag
  that follows does not go on from there: the pages jump back to where the finger came down, as a
  `Flickable` counts a drag from its press (Qt 6.11.3: `qquickflickable.cpp:1192, 1331`), or do not
  follow the finger; the original goes on from where they are (`widgets/scrollable.dart:869-880`).
  What is announced comes in front of the signal, where the original calls the app first
  (`calendar_date_picker.dart:393-412`, `:777-796`): an app that closes a dialog or leaves a page
  when it hears of the date or the month may have done away with the picker by then. Both come in
  one call in the original, so that nothing is lost there either.
- **DatePickerDialog, InputDatePickerFormField:** a day and a month have two digits in every
  language, as in the texts of the original itself (`material_localizations.dart:863-869`);
  flutter_localizations writes them as the language does, German as 5.1.2026 (flutter 3.47.9:
  `flutter_localizations/lib/src/material_localizations.dart:761`). The date in the header is Qt's
  long format without the year and with short names, so ja and ko have no brackets around the day of
  the week. Return in the field of the dialog goes on to Cancel when the key is let go, and at its
  press in the original, where a key that is held down then presses Cancel
  (`date_picker.dart:609-612`); in a wide window it goes on to Cancel too, and in the original to
  the button of the entry modes, as the Tab key does there, see below; on iOS and Android a hardware
  keyboard does what the on-screen one does, it takes the date and gives up the focus, where in the
  original Return goes on there too. The hint of the field has the order and the signs of the
  language and always the letters d, m and y, dd.mm.yyyy in German, where flutter_localizations has
  letters of its own, tt.mm.jjjj (flutter 3.47.9:
  `flutter_localizations/lib/src/l10n/generated_material_localizations.dart`, dateHelpText); an app
  sets another one with `fieldHintText`. In a wide window the Tab key comes to the button of the
  entry modes before the calendar or the field, as in a narrow one; in the original it comes to it
  after them, since the order is that of the places from top to bottom (`date_picker.dart:851-859`;
  flutter 3.47.9: `widgets/focus_traversal.dart:1636-1643`). OK without a date is `accepted()` with
  an invalid date (`src/material3/datepicker/DatePickerDialog.qml`, `InputDatePickerFormField.qml`).
- **TimePicker:** an extra type of its own, where the original has it inside its dialog only, and
  without the original's input form so far. So a tap on the hour or the minute that is chosen does
  nothing: the original waits 300 ms there for a second tap, which opens that form. `initialTime`
  counts when the picker is made and with `reset()`, as in `CalendarDatePicker`, where the
  original takes a new time over at once. The time is written as the control's `locale` writes it
  in all of Qt, and not by the original's own list of formats: of the 119 locales the original
  has, 58 look another way with Qt 6.11.3. 32 have AM and PM where the original has 24 hours (most
  of Spanish in Latin America, several languages of India), 4 have 24 hours where it has AM and PM
  (`zh`, `zh_Hans`, `th`, `sw`), 21 differ in the leading zero of the hour, and `si` has a dot. A
  separator that is none of the original's `:`, `.` and `h` is drawn as the language has it, with
  room for it. A person's own setting for 24 hours is as Qt gives it: for the locale of the system
  Qt asks the platform on macOS, iOS and Android, which was read in Qt's source and not measured.
  Beside a scroll view a finger and a pen drag the dial after 36 pixels, twice the usual distance,
  as in the original; for Android see "When a finger drags on Android". A third finger that comes
  after the first one was a tap, while a second one still rests, does nothing, where its tap
  begins the drag of the second one in the original. There is no vibration, and two fingers on a
  touchpad do not turn the dial. With Qt Quick's software renderer the number that is nearest
  under the selector has the color on it as a whole, where otherwise each number changes it at the
  selector's edge. Kept as the original has it: in a landscape picker from right to left AM and PM
  change places but not their corners, so the round ones meet in the middle and the square ones
  are outside (`time_picker.dart:704-722`); the line of help has the color and the size of a plain
  text, though the original's defaults name others (`src/material3/timepicker/TimePicker.qml`).
  With Material 3 Expressive, whose form is that of Compose Material 3, it goes on from the hour
  to the minutes at once, where Compose waits after a tap until the selector has gone to the hour
  and 100 ms more: here it is on the hour at once then, and goes by the spring only to a minute;
  it writes the time as the `locale` does, where Compose always has two digits for the hour and a
  ":"; its rings have the radii of Material 3, 100 and 72, where Compose has 101 and 69; the
  selector shows the small dot between two numbers, which Compose does not; and from right to left
  AM and PM below the numbers change sides, where Compose leaves AM left. The first three are the
  same in Compose's plain form, so they are nothing of that level.
- **DataTable:** a row is one stop of the keyboard, where in the original each of its cells is one.
  When the row with the focus goes, nobody has the focus, where the original gives it back to what
  had it before. An item of the app in a cell has its own font and color and not those of the
  table. The splash has the pressed color, whatever other states the row has at that moment. Qt
  6.11's `Accessible` has nothing for the place of a cell in its row and column, so a heading is
  not told with the cells below it. One color holds for all lines of `border`. There is no table
  theme, and headings do not fade when their text style changes
  (`src/material3/datatable/DataTable.qml`).
- **PaginatedDataTable:** the numbers of rows are offered by a `Menu` that opens over the button,
  where the original has the menu of its `DropdownButton`, which is not ported
  (docs/decisions/0035). In a layout from right to left "1–5 of 8" stays in the order of an English
  text, where the original turns it. An item of the app in the header has its own font and color. A
  choice changes `rowsPerPage` by itself, where in the original the app does it. A row that goes
  with its page, and a button of the footer that is disabled on the last page, leave the focus to
  nobody. The empty rows of a last page are not told to assistive technology, where the original
  tells a disabled check box for each in a table that has them. In a card without a width that is
  as wide as its header or its footer the table is as wide too. A sent upright wheel event with
  Shift does not move the table sideways, where the original turns the axis itself (flutter 3.47.9:
  `widgets/scrollable.dart:932-950`, `widgets/scroll_configuration.dart:154`; read, not measured).
  A real mouse was not tried on any system. Not ported: `DataTableTheme`, `controller`, `primary`,
  `dragStartBehavior`, `sortIconBuilder`, the deprecated `dataRowHeight`, and the page of a table
  that was closed, which is not kept: an app keeps `firstRowIndex`
  (`src/material3/datatable/PaginatedDataTable.qml`).
- **RadioButton:** what is said of `CheckBox` about the hover. In a group whose chosen button
  is disabled the Tab key stops at the first one that is not; the original seems to leave such
  a group out (read, not tried). Qt gives a tap on the chosen button a `clicked()`, where the
  original says nothing. A screen reader hears a radio button and whether it is checked, not
  its place in the group (`src/material3/radio/RadioButton.qml`, `radiochoice.h`).
- **TextField:** the counter of `maximumLength` and `suffixText` are not ported, nor is the
  floating cursor of the keyboard of iOS (a long press on the space bar), which
  Qt 6.11.3 does not report (its text input for iOS has none of UIKit's methods of a floating
  cursor, `qiostextresponder.mm`); UIKit moves the cursor then through Qt as with any selection.
  With `selectByMouse: false`, the original's `enableInteractiveSelection: false`, no gesture
  selects, but a finger held for less than 800 ms and a secondary click in a `MultilineTextField`
  give the field the focus, by Qt, unless `activeFocusOnPress` is false; the original's do not. The
  handles, the toolbar and the menu of `Theme.StyleControls`
  (also in `MultilineTextField` and `SelectableText`): words end where Qt's do, at punctuation
  too, where the original keeps "don't" one word; a change of the text or the selection that an
  app makes takes them away, the original keeps them; a
  drag of a handle begins after 18 pixels along one axis from the drawn handle, 36 beside it and
  2 from iOS's collapsed one, the original's after as many in any direction. Share is offered
  only with `Theme.selectionShare`, and the app shares. The magnifier shows the picture of the
  window's top item, or of the open popup, that holds the field, on the window's color: what lies
  outside of it is not in the lens, and in a popup the handles are in its picture and under it,
  where the original has them above and outside; the picture is scaled with a linear filter,
  and the shadow's blur is taken across its outline only. Look Up, Search Web and Live Text, which
  the original offers on iOS, and the buttons of the platform's text processing are not
  ported, but for Look Up in the system's menu of a tool (`Theme.selectionMenu`), which the
  system does; the original's Cupertino toolbar offers Look Up too. A drag of a handle and a
  long press bring the end they move into view as the original does, in the field and in the
  Flickables around it, at once and without `scrollPadding`, as far as the finger has gone; on
  iOS the text scrolls instead while the finger is held beyond what shows, as the native one
  does (decision 0024). Paste is offered when the clipboard has a text, asked at the original's moments:
  after Copy and Cut, when the toolbar shows, when the app is active again, and when Qt tells
  of a change. On iOS UIKit's pasteboard answers (`hasStrings`, as in the original), in the
  style's only code that talks to iOS directly (`src/material3/textfield/clipboardstatus.cpp`,
  through the Objective-C runtime): it never brings up iOS's question whether the app may
  paste, which reading the text does, and it works in an app that blocks the clipboard's
  signals, as the gallery does for QTBUG-149610. Elsewhere the field's own rule for Qt's
  `canPaste` answers, asked again at those moments, but of the clipboard's formats only, never
  of its content, which macOS asks the user about: Paste is offered for a text format whose text
  is empty, where Qt's `TextInput` does not offer it (the original asks `hasStrings`, a question
  for the format too). On Android the clip's description answers whether it has a text type, as
  in the original's engine, through Qt's JNI classes: the clip, which Android 12 and later tell
  the user of, is never read, nor is Qt's clipboard asked, which reads it. With
  `Theme.PlatformControls` nothing is asked. The toolbar stands at a secondary click
  only when that opened it; the original keeps the place of the last one for every later
  toolbar of the field. On iOS (decision 0024) the parts are the Cupertino ones; the system's edit menu and loupe
  come from a tool (`Theme.selectionMenu`, `Theme.selectionLoupe`), and the ported Cupertino
  toolbar and magnifier are the fallback without one: the magnifier shows the window's items
  but itself, each taken of the part under the lens, and its elliptical corners and its outer
  shadow are drawn by a shader that is close and not exact. It goes at once with a field that is
  destroyed, where the original's still takes its 150 ms out. The toolbar's labels are in the
  theme's font family; the original's
  name none and are in the system's font (`src/material3/textfield/TextSelectionHandles.qml`). The `prefixText` is an element of its own
  for assistive technology in the original, read before the field; here it is the first line of
  the field's name, while it shows as there. A focus an app gives with `forceActiveFocus`
  selects nothing; only the tab key selects all, on desktop platforms. With
  `selectAllOnFocus: true` it selects all as in the original, and so does `focus: true` in
  a window that is active already, where the original's `autofocus` selects nothing (flutter
  3.47.9: `widgets/editable_text.dart:3364-3371`). A focus that an app gives while the window is
  not active selects nothing, like every focus that comes with the window; the original gives it at
  once and selects (`widgets/focus_manager.dart:1868-1891`). So a popup in a window of its own that
  closes selects nothing in the field that gets the focus back.
  The floating cursor of a long press on iOS is as high as the line whatever `cursorHeight` is; the
  original's is as high as its cursor (`rendering/editable.dart:2554-2559`). A `text` that an app sets
  while the field has the focus is not selected on any platform, the cursor goes behind it; on
  the desktops the original selects it (flutter 3.47.9: `widgets/editable_text.dart:4918-4927,
  4961-4980`). In QML it often comes from a binding, in the middle of typing, and the next key
  would replace it (`TextField.qml`). A selection is gone once the tab key, a press or another
  field takes the focus, and the cursor stays where it was. The original keeps it unpainted: on
  Android and iOS the next focus paints it again, on macOS that focus selects all, however it is
  given. Another window that takes the focus leaves the selection, which comes back with the
  field's window; until then it is not painted, where the original's field on Android and iOS
  keeps the focus and goes on painting it.
- **MultilineTextField:** the text of a field that is higher than its lines begins at the top;
  the original puts a short one into the middle of an outlined field, unless
  `textAlignVertical` is `TextAlignVertical.top`. No `maxLength`, `textAlign` and `prefixText`.
  After a press of the mouse that was held for long without moving, a drag selects nothing, here
  and in `TextField` (Qt 6.11.3: `qquickpresshandler.cpp:65-82`). Page Up and Page Down go by
  the place of the cursor each time; the original remembers the one the first of them began at.
  `editor.contentWidth` is the width the text is wrapped at
  (`src/material3/textfield/MultilineTextField.qml`, `linelayout.h`). When the focus leaves, its
  selection does as `TextField`'s, but on macOS the next focus selects nothing here, and in the
  original it paints the old selection again.
- **SelectableText:** the highlight is as high as the letters and has gaps between the lines. The
  arrow keys with Shift select only with `selectByKeyboard: true`. A press beside it on something
  that takes no focus leaves the selection and the focus; the original's loses both, but for a
  finger on Android and iOS. Where the focus goes to another field the selection is gone in both,
  and the cursor stays where it was, while the original's is at the end of the text with the next
  focus. Another window takes the focus on Android and iOS too, as from `TextField`, but the
  selection stays painted as in the original.
- **SearchBar:** a focus or a `text` that an app gives it selects nothing, as in `TextField`, and
  a selection goes with the focus as there. A
  press beside the text, on a leading `Icon` or in the padding, places the
  cursor at the nearest end of the text, where the original's tap only gives the focus. While
  it is disabled the surface and its shadow fade as one picture and the text and the slots
  each over it, where the original fades the whole bar as one; a letter is mixed with the
  faded surface by about a quarter of the difference to what lies behind. A finger's press on
  the text gives the focus at its release, as in the style's `TextField`; on macOS the original
  gives it at once and shows the cursor while the finger is down. It keeps no width
  between `constraints.minWidth` and `maxWidth` of its own, and asks for `minWidth` where
  `maxWidth` is `Infinity`; an item in a slot higher than `maxHeight` keeps its height. A
  minimum above its maximum is taken as the original's release build takes it (its debug build
  asserts): the bar is `minHeight` high where its content is lower and `maxHeight` high
  otherwise, and asks for `minWidth`. The bar's own `activeFocusOnTab` is false: the text's
  stop of the Tab key is an item between the slots; set to true, it gives back Qt's own chain,
  the bar before its slots, and it cannot take the enabled bar out of the chain. At the end of
  the chain Tab in the text goes on to the window's first stop also in a window inside another
  one, where Qt's own step hands the focus to the parent window, for which Qt has no public
  way. No `SearchBarTheme`, shape or side as properties
  (`src/material3/searchbar/SearchBar.qml`).
- **SearchAnchor:** `viewTrailing` left empty has the button that clears, where the original takes
  it away for an empty list. A word that is still being composed in the bar does not open the
  view, only what is committed. A view opened while it closes turns round, where the original lays
  a second one over it. `closeView()` on a closed view only sets the text, where the original also
  takes the route on top away (`search_anchor.dart:651`). A `text` that the app sets while the view
  is open is not selected, the cursor goes behind it; on the desktops the original selects it
  (flutter 3.47.9, `widgets/editable_text.dart:4918-4927, 4961-4980`). In QML it often comes from
  a binding, in the middle of typing, and the next key would replace it. The text of
  `closeView()` is selected as in the original. Assistive technology is told of the bar below an
  open view, as of the page below every popup (see "The page below a dialog"). With
  `viewPadding` the content is as wide as the surface, where the original's is cut off at its end.
  Disabled, an item that is a control shows it by itself; only another one is drawn at 38 %. On
  iOS, Android and Fuchsia a docked view stays open when the height of the window changes alone:
  Qt may tell of it before it tells of the on-screen keyboard, whose coming and going closes
  nothing in the original either. An own `suggestions` model that changes in place scrolls as
  every `ListView` does; a new array or a new model keeps the place in the list.
  With Qt Quick's software renderer the list is cut to the rectangle of a docked view and not to
  its round corners. No `SearchViewTheme`, `surfaceTintColor`, and no shape but a radius
  (`src/material3/searchbar/SearchAnchor.qml`).
- **DropdownMenu:** Return leaves the field the focus, as the style's `TextField` does; while the
  menu is closed it is the field's too. `closeBehavior` `All` closes no more than `Self`: a menu
  around the `DropdownMenu` is closed by Qt already when this one opens (see MenuAnchor). Without
  entries nothing opens, as with every `MenuAnchor`. A width that the page gives, the original's
  `expandedInsets`, cannot be told from its `width`: labels too long for the field wrap in both,
  where the original's menu grows beyond the field in the first. Off iOS nothing tells assistive
  technology whether the menu is open: Qt Quick has no such state. No widget as a label, no style of
  an entry, `decorationBuilder`, `menuStyle` or theme, and one line in the field. No `DropdownMenuFormField`:
  it is the `DropdownMenu` in the original's `FormField`, and this style has no form; `errorText`
  shows what an app finds wrong (`src/material3/dropdownmenu/DropdownMenu.qml`).
- **Autocomplete:** options that are there at once show at once, not just before the next frame,
  and `optionsBuilder` is not asked when only the cursor moved. An answer that comes after an
  option was selected is dropped, where the original opens the list again over the choice, and one
  that comes while a press is on the options waits for its end. An item in the app's own options
  that takes the focus gives it back at once, by which a word that is being composed becomes text;
  in the original it gets no focus. Return selects and leaves the field the focus; `accepted()` of
  the field does not come for it, a repeat of a key held down selects nothing, and a Return while a
  word is being composed only ends that. A highlighted option far off the shown ones comes to the
  middle of the list, where the original goes to the list's end. For assistive technology the
  highlighted option is selected, as in the original, and tells of the change while the focus stays
  in the field; whether a screen reader speaks that change is the platform's affair and not checked
  on a device, and as in the original it is not announced. The two announcements are made on every
  platform, where the original asks whether it supports them. A rejected Promise is a warning and
  changes nothing. The list does not follow a field that is scaled or turned. The highlight, the
  keys and the hiding are not open to the app as the original's `Intent`s are
  (`src/material3/autocomplete/Autocomplete.qml`).
- **Switch:** an app that handles `onPressAndHold` gets no toggle from a press that was held
  that long, also when the thumb is dragged afterwards: the thumb goes back (Qt 6.11.3:
  `qquickabstractbutton.cpp:189`). A mouse's hover and the keyboard focus show the circle on
  every platform.
- **Slider:** a finger's press changes the value after 100 ms, at the release of a tap or when
  it went 18 pixels sideways, wherever the slider is. In the source it waits only where
  something else wants the finger, as in a list, and jumps at the press elsewhere; a mouse
  does that here too, and a stylus, which the source treats as a finger. A scroller of the app
  that holds a press back before it hands it on delays the slider by that time too, and one
  that takes a touch by itself has to respect `QQuickItem::keepTouchGrab()`. A value the app sets
  during a drag does not move the thumb; the source shows it until the next move. Assistive
  technology hears the value as a number, not as a percentage or as the label: Qt has no text
  for it (`src/material3/slider/Slider.qml`, `sliderinput.h`).
- **RangeSlider:** what is said of the `Slider`'s press, its scrollers and values that the app sets
  during a drag holds here too. With steps a value is always one of them; the original rounds a
  start value raised by a key to two decimals first, so it may stay, skip a step or not reach
  the end value. Two labels show as soon as one of them is set. Assistive technology gets each
  value as a number, not as a percentage, and the box of a thumb is the thumb, not 48 x 48. With
  `from` and `to` the same the app disables it, the original does so itself; with `from` above
  `to` the range runs the other way, as that of Qt's slider, which the original does not allow
  (`src/material3/slider/RangeSlider.qml`, `rangeslidermotion.h`, `rangesliderinput.h`).
- **TabBar:** a text that does not fit its tab ends in an ellipsis; the original fades it out.
  The arrow keys move the focus from tab to tab and stop at the last one. The place of a tab,
  "Tab 1 of 3", is its description for assistive technology, where the original adds it to the
  name. `position: TabBar.Footer` leaves the indicator at the bottom, and a disabled tab looks
  like the others; the original has neither. In a bar that scrolls, the chosen tab rests 52
  beyond the middle, as in the original (`src/material3/tabs/TabBar.qml`).
- **TabBarView:** a tap on a page that is on its way is heard by what lies there. If the app goes
  to another tab while a finger rests on something in the page that takes it, a button for
  example, that finger drags nothing once the page is out of the view, until it is lifted and
  comes down again, where the original's drags on; a finger that drags already is not concerned. A
  finger that takes the pages on the way to a tab that is not beside takes the indicator along at
  once. In a plain `Flickable` the pages come to rest on a curve and not with a spring, and they
  follow a finger only from its third move or so; which page they rest on goes by the finger. A
  slow finger brings the next page a little later than in the original where nothing else hears
  it. There the pages have it from its press on: of pages 300 wide the next one comes after 150
  pixels, on iOS and macOS after 153, 153 and 169 with steps of 1, 4 and 20 pixels. With a tap or
  a list that hears it too the original waits for 18 pixels, and the next page comes after 169,
  170 and 170 with those steps, on iOS and macOS after 172, 173 and 189. So it does here in both
  cases. With a list around the pages or in them a slanting finger can pull at the pages first
  that is the list's in the original: they go back as it lifts, and the list has not moved. So do
  the outer ones of pages in pages that a finger pulls at past the end of the inner ones. While
  the outer ones of pages in pages come to rest, a finger on the inner ones turns those, where the
  original's turns the outer ones alone. Where an app goes to another tab while a finger rests on
  the pages, a swipe of that finger lifted within about two frames does nothing more, where the
  original's can turn the page if something in the pages hears a tap or a list is around them. On
  Android the 18 pixels a finger may tremble are the original's default, not the distance the
  phone is set to. A swipe while the pages still come to rest has the velocity of its finger
  alone, where the original adds most of the velocity they had on iOS and macOS. With two fingers
  on them `Flickable` goes by the first one, where the original goes by the one that was pressed
  last, and on iOS and macOS by the one that moves further. As the first one lifts the pages start
  for the next one, and as the second one then moves they jump back to where they lay when the
  first one came down, which is what every `Flickable` does (Qt 6.11.3); the original goes on
  without a jump. After two fingers on a touchpad, on macOS, the momentum of the system still
  drags the pages, and they rest on the page nearest to where it ends; the original drops the
  momentum and turns one page by the velocity of the fingers. A pen does not drag them, as in
  every `Flickable` here that a mouse does not drag; the original's take one
  (`src/material3/tabs/TabBarView.qml`).
- **Pages that move under a finger that rests on them:** the original drags on from where they are
  seen, and so does `TabBarView`. In these cases the drag goes back to the place of the press, or
  towards it, as in every plain `Flickable`, which holds a drag between the ends it had at the
  press (Qt 6.11.3). Measured in a `Flickable` with pages 300 wide: with the last page shown and
  one more before it, by 300. With a view that grows from 300 to 400, by 500 on the last of six
  pages and by 400 on the one before it, and by 235 to 470 at the next step where it grows while
  the finger drags already. With the last page shown and one before it gone, by 300. After a turn
  of a mouse's wheel, which moves them by 72 under the finger, by those 72. Pages that a
  finger catches on their way go on under it until it drags, where the original holds them. If
  they have come to rest by then, the drag goes on from there, since they would else jump back
  under the finger. Read, not measured: caught at 735 on the way from 600 to 900, at rest, and
  then dragged 60 back, they rest on 900, and those of the original on 600
  (`src/material3/gesture/draggedplace.h`, `src/material3/tabs/tabpages.cpp`).
- **Pages that a finger pulls against their end:** `Flickable` counts a drag from the place of the
  press (Qt 6.11.3: `qquickflickable.cpp:1329-1344`), where the original adds up each move and
  drops what goes beyond the end (flutter 3.47.9: `widgets/scroll_physics.dart:850-893`). So a
  finger that goes against the end first and then back moves the pages only once it is back past
  its press and a further way, and one that has gone over the end in a drag has to bring that way
  back; the original's pages turn with the finger. Back from the end they first go 13 past the
  press with moves of 1, 20 with moves of 4, 36 with moves of 12 and 60 with moves of 20, since the
  drag threshold comes on top. Measured with moves of 20, at the first and the last page, also
  mirrored:
  - `CalendarDatePicker`: 120 against the end and 280 back leave the pages at 120, those of the
    original at 280; 80 away from the end, 160 to it and 160 away again leave them at 40, the
    original's at 160. That is where the pages stop at their ends. On iOS and macOS they go beyond,
    by half of the finger's way, where the original's go 0.52 of it on iOS and 0.26 on macOS, and
    less the further they are (`widgets/scroll_physics.dart:704-752`): 200 against the end are 80
    beyond it here, 76 on iOS and 48 on macOS there. They go back on `Flickable`'s own curve and
    not by a spring, as every list here.
- **When a finger drags on Android:** a part with a drag of its own begins it after 18 pixels of a
  finger on every platform, which is the original's default, and beside the drawn handle of a
  selected text after 36. On Android the original takes the distance the system tells, 8 in
  Android's own sources where the maker of the device sets no other, and twice that where it is 36
  here, so a drag begins later here than there. This is read in the sources and not measured on a
  device (`src/material3/gesture/VerticalDrag.qml`).
- **Which finger is the pages' and which a list's:** Qt begins a drag at its own distance, 10
  pixels on macOS, where this was measured, and the original at 18, so some fingers on a
  `TabBarView` belong to another one than in the original. A slanting finger is the list's that
  lies around the pages where its first move has gone 10 pixels along the pages and 17 along the
  list, and the list's around the pages or in them where that is 9 and 11 and the finger then goes
  on along the pages: the list scrolls and the page stays, where the original turns the page. A tap
  that trembles by 14 pixels along the pages is a drag that brings them back, and what lies under
  the finger is not clicked (`src/material3/gesture/fingerway.h`).
- **Lists that run on with `Flickable`'s own momentum**, a plain `ListView` among them: a swipe so
  quick that the `Flickable` hears of only one move of it does not move them. With 60 frames a
  second that is one lifted within 25 to 33 ms, where the original's list runs on by 30 to 120
  pixels on iOS and macOS, and by up to 2200, on every platform, when the screen tells of the
  finger 120 times a second. After one of 16 ms what lies under the finger is tapped, where the
  original taps only when the screen tells of the finger 60 times a second. The window hands on
  one move a frame, and a `Flickable` drags from the second one on (Qt 6.11.3). `TabBarView`, and
  `CarouselView` with `itemSnapping`, have such a swipe (`src/material3/gesture/latedrag.h`).
- **Scroll views in one another that go the same way, under a touchpad:** where the inner one is
  at its end the outer one goes on with the rest of the scroll, for a `Flickable` takes only a
  step that leaves it between its ends (Qt 6.11.3: `qquickflickable.cpp:1905-1906`). The
  original's outer one stays where it is, 0 px. With a `ListView` whose `boundsBehavior` is
  `StopAtBounds` in it, and exactly as far with a `CarouselView` that snaps, it went on by 30 to
  240 px in those of the measured cases in which it moved. A `ListView` as it is, and a
  `CarouselView` without `itemSnapping`, let it go as far in swipes of updates alone, 30 to 190
  px, but only by 60 px instead of 240 in one whose last 180 px are the system's momentum: a
  `Flickable` that is still moving takes that (`qquickflickable.cpp:1728-1729`), and one that was
  pulled past its end is, while one that stops there has not moved. All that is where the system
  tells of a scroll's phases, as macOS does.
- **RefreshIndicator:** over a plain `Flickable` the pull is the way of the content, half of the
  finger's, also on Android. Without `noSpinner`, `adaptive` and `triggerMode`
  (`src/material3/refreshindicator/RefreshIndicator.qml`).
- **AnimatedIcon:** takes the color and the size of an `IconButton` it is the `animatedIcon` of;
  in other places, a `ListTile` or a `FilterChip` for example, it has its own until the app
  gives it others, where the original's takes them from the icon theme around it. In an
  `IconButton` the original's icon is any widget, here a name or an `AnimatedIcon`, and that is
  an item, which is in one place: given to a second button it moves there. Without
  `textDirection`: the direction is the layout's. The original's icon is made of paths that lie
  over each other, so a translucent color, a disabled button's among them, is darker across
  the middle of the triangle, there as here. The edges are those of Qt's renderer for curves,
  which gets the straight ones as lines, with six digits behind the point.
- **LoadingIndicator:** without `indeterminate: true` it shows the value 0, a circle, as Qt's
  `ProgressBar` has a value; the original's indicator without arguments is indeterminate. An
  indicator that is hidden stands still and goes on from where it stood when it is seen
  again; the original's, hidden by what stops its ticker, counts the time on and is drawn
  where it would have been. For assistive
  technology the value is Qt's, the number between `from` and `to`; the original tells whole
  percents between 0 and 100, and its role of a spinner is Qt's `Indicator`. The edge of the
  shape is that of Qt's renderer for curves. Its points are handed to that renderer with six
  digits behind the point, a millionth of a pixel. A list of `polygons` with one shape, or
  with a number that is no shape, gives the default shapes and a warning, where the
  original asserts.
- **MaterialShape, and the shapes in C++:** what the original throws an `ArgumentError` for
  (a polygon of two vertices, a star whose inner radius is not below its radius, a morph of
  a shape without a size) prints a warning here and gives the shape of no size, or a morph
  without curves: the module has no exceptions. The item's `color` is the decoration's; a
  stroke along the outline, the border's `side`, is not drawn.
- **ScrollIndicator:** the original shortens its bar by all of the window's insets, also where the
  list does not reach under them; here it is by the part that lies over the bar
  (`src/material3/scrollbar/ScrollIndicator.qml`).
- **ScrollBar:** on iOS the phone gives no tick when the thumb is taken, for which Qt has no public
  way; a drag of the thumb stops at the ends of the list and does not fling it, where the original
  goes past the end and on. `interactive: false` holds on iOS too. A program that writes
  `contentY` during a drag is overruled by the next move; in the original a jump ends the drag.
  A finger beside the bar takes the thumb only near it; the original pages after 100 ms where one
  is held beside the track, on the desktop (`src/material3/scrollbar/ScrollBar.qml`,
  `scrollbarinput.h`).
- **A press outside a text field** takes the focus from it, as in the original: with a mouse or
  a stylus, and on a desktop with a finger too. The original's `TextFieldTapRegion`, for buttons
  that belong to a field, is not ported: set the field's `releaseFocusOnPressOutside` to false.
  The focus goes to the focus scope around the field: a dialog or a bottom sheet closes with
  Escape as before, and a `Page` or a `FocusScope` goes on hearing keys with `Keys`. An `Item`
  that does so around a field hears none after such a press. A control of the style does not
  take the focus itself. An app that wants that sets `focusPolicy: Qt.StrongFocus`.
- **A word that is still being composed** (Japanese or Chinese, most words on Android) is in
  the original's text already; Qt keeps it apart in `preeditText`. So that `clicked()` and
  `toggled()` find the whole `text`, a control of the style ends the composing when it is
  released: the word stays as it is, and its suggestions go. On the controls that toggle, a
  scroll that begins there ends it too. A `MouseArea`, a `TapHandler` or a `Shortcut` of the
  app that reads a field's text calls `InputMethod.commit()` first. On iOS a tap or
  a long press on such a word, or right behind it, ends the composing: the word becomes text and
  the cursor goes where the same finger puts it in a finished text, while the original goes on
  composing after a tap in the word (flutter 3.47.9: `widgets/editable_text.dart:349-352`). A
  field that an app builds on Qt's `TextInput` itself, or on the template of
  `QtQuick.Templates`, loses the word with either, and has a word twice whose `textEdited()`
  moves the focus on (measured with Qt 6.11.3 in the simulator of iOS 17.5). An app that changes
  a field's `inputMethodHints` while a word is composed there loses the word on iOS, whose
  keyboard is made anew.
- **Keeping the line in view:** moving only the cursor or the selection scrolls nothing; the
  original's field follows the user there (flutter: `widgets/editable_text.dart:5147`), and
  Qt does not tell the user's move from the program's. A read-only field scrolls nothing;
  the original's does while the keyboard comes up. No more room for the handle of a selection
  on Android. A drag goes on when the user types meanwhile. In a `Flickable` that gets lower
  while the keyboard is up the line is brought into view once more
  (`src/material3/reveal/caretreveal.h`). The line shows between the `topMargin` and the
  `bottomMargin` of a `Flickable`, which stand for what lies over it: at the top the original
  does so for a pinned sliver, such as a pinned `SliverAppBar` (flutter:
  `rendering/viewport.dart:1193`), but not for the padding of a scrolled view, so in a body
  behind an app bar (`extendBodyBehindAppBar`) its field can stop under the bar
  (`src/material3/reveal/reveal.cpp`). Of a `SliverAppBar` the part that stays counts, as in the
  original, and not the margin: under what a floating bar shows beyond that the line can stop. In
  a view no higher than the part that stays that counts as nothing, where the original takes it
  off all the same.
- **AppBar:** in a toolbar lower than 48 an `IconButton` keeps its height of 48 with
  `Theme.Padded` and is cut to the bar, where the original's constraints make it as high as
  the bar; what is drawn and takes taps is the same part of it. A negative `toolbarHeight` is
  0 (`src/material3/appbar/AppBar.qml`). With Material 3 Expressive its fill is mixed channel by
  channel on its way, where Compose mixes in the Oklab color space.
- **SliverAppBar:** no sliver but a bar over the top margin of one `Flickable`, so it is the first
  thing in its list, and there is no second one before it. No `bottom`; focus in it does not bring
  it back into view. A row that a `ListView` brings into view by the keyboard may lie under a bar
  that stays: the list needs `preferredHighlightBegin` for it. Lists that scroll
  sideways or upwards have no such bar. For the Tab key and for assistive technology the
  bar comes after the rows of its list, not before them: who goes on from item to item with a
  screen reader meets the rows first and the bar's back button, title and actions after the last
  of them. Qt takes the order of the drawing, and before the rows the bar would lie below them, or
  with a `z` over the list's scroll bar as well. A bar that is out of sight is not met at all. A
  bar that gets another height ends the fling of its list, where the original's goes on: Qt stops
  a `Flickable` whose place is set. How fast a list goes on after a lift is the `Flickable`'s in
  any case, the mean of its last three movements where the original fits a curve to the last 100
  ms. Under a floating bar with `snap` a finger that rested for more than 40 ms before its lift
  flings nothing, as in the original; without one the `Flickable` flings after a rest of less than
  100 ms, mostly as far as after none. In a `ListView` with `SnapOneItem` the list then goes to the
  closer item, where Qt by itself leans to the next one by the finger's last speed. How long it
  rested the bar counts by the times of the input events, on purpose: the original, like the
  style's `TabBarView`, asks the program's clock (flutter:
  `gestures/velocity_tracker.dart:142`, 151-154, 181). A program that stood still for 60 ms before
  the lift took a moving finger for a rested one that way, and in a capture, where a rest of
  160 ms took the program 12 to 26 ms, a rested one for a moving one.
  A list with `pixelAligned` may end a movement by a whole pixel against the way of the finger, and
  a bar that snaps then goes that way: without it the step is below a pixel and is not taken for one.
  A `ListView` whose rows are not all as high counts its content anew on the way back (`originY`).
  A floating bar takes only the way of the finger for a way, so it comes in by as much as the finger
  goes. The original takes such a correction for scrolling as well and can show the whole bar or hide it at once
  (flutter: `rendering/sliver_persistent_header.dart:654-683`); here the bar would jump under the
  finger with each new count.
  A finger that comes down on a flung list holds a bar that would snap until it is lifted. A
  bar with `snap` goes on the way the finger went, as the original's; Compose's goes to the closer
  end. The original's assertions are not checked. A
  bar that goes away fades its title and the icons of the buttons directly in `leading` and
  `actions`, nothing that lies deeper, and does so with assistive technology on too
  (`src/material3/appbar/SliverAppBar.qml`).
- **FlexibleSpaceBar:** no blur in a stretch, and its title is a text, always a heading. In a bar
  whose heights are the same it is collapsed. One that belongs to the page and outlives its bar
  keeps the size it had in it, and so does its `background` that outlives it; one that an app
  takes away has its own back (`src/material3/appbar/FlexibleSpaceBar.qml`).
- **Dialog:** a fade that is turned around begins anew. While it fades,
  what its content draws outside of the surface is not seen.
  Above the keyboard and in the middle of the safe area it is drawn moved, and its `x`
  and `y` stay those of the middle of the window. An app's own footer, such as a `RowLayout`, gets no padding from
  the style.
- **SimpleDialog:** the arrow keys do nothing until a row has the focus (Tab). No scroll bar of
  its own on the desktop.
- **Menu:** `popup()` with an item moves the menu so the item lies at the point (Qt);
  `PopupMenuButton` never passes one. An entry with `visible: false` can still become
  current by the arrow keys: give it `enabled: false` as well. Arrow keys do not wrap.
  `menu.currentIndex` is not updated when entries are inserted in front of the current
  one. No expanded state for the button. An entry's `background` and `contentItem` are null
  until its menu opens for the first time, as a tab's `background` is until its first hover,
  focus or press: to have none, assign an empty `Item`, not null. With
  `Theme.Material3Expressive`: the menu closes when a checkable entry is chosen, where a Compose
  app closes it itself; it scrolls when it does not fit, and of a group partly out of it the
  part that is seen has the group's corners, while an entry that is cut there is cut straight:
  the fill of a selected one reaches a little beyond the rounded corner of the surface; while it fades a selected entry shows a little of
  what is below the menu, at most a quarter of the difference between the group's surface and
  the page; a text that breaks into lines leaves what is at the end its room, where Compose's
  text takes it; its place is the original's, not Compose's. A `Repeater` that makes items again
  once a menu has been open puts them behind its first entry (Qt 6.11.3, in any menu).
- **Submenus, MenuAnchor:** a click or a tap on an entry with a submenu goes into that, to its
  first entry; the original opens it and leaves the focus on the entry, and closes one that is
  open. An entry that comes to be under a resting mouse, as a menu opens or scrolls, is the
  current one, and its submenu opens; the original waits for the mouse to move. The menus do not
  close when what the anchor is in scrolls or the window changes its size, but go with the anchor;
  not with one that is moved by its `transform`. With `consumeOutsideTap` a press on the anchor
  closes the menu and does not click; the original clicks. A menu is at most as high as the safe
  area above a keyboard, less twice its `reservedPadding`, and scrolls; the original takes that off
  the whole window, and a longer menu goes on below the safe area. `reservedPadding` is one number
  for all sides, on the `Menu`. Nothing tells assistive technology that an entry's submenu is open:
  Qt Quick has no such state for an item. Of an entry's shortcut the names of modifiers and keys are
  English. Not ported: `animated`, a `hoverOpenDelay` other than zero,
  `tristate`, `isError`, `toggleable`, `submenuIcon`, `crossAxisUnconstrained`,
  `layerLink`, the styles.
  A `MenuAnchor` in an entry of a menu closes that menu when it opens its own, where the original
  leaves it open: Qt's `Menu` closes every other one of the window when one opens that is no submenu
  (Qt 6.11.3: `qquickmenu.cpp`, `setVisible()`).
- **MenuBar:** on macOS Qt shows it in the bar of the system (`Qt::AA_DontUseNativeMenuBar`
  turns that off). Up closes the open menu, where the original goes to its last entry. While no
  menu is open and the keys are in the bar, Left and Right stop at a disabled item too. A mouse
  opens the menu when it goes down, where the original waits until it lifts within 18 px. A press
  on another item closes the open menu at once, also when the finger then moves away and lifts
  beside it; the original's stays open. A finger that has moved more than 18 px chooses nothing
  here, unlike on the style's buttons ("A press that moves", above). The line below the letter of
  an accelerator while Alt is held is not ported.
- **SnackBar:** it sits in the window's overlay, above other
  popups; the overflow rule uses the parent's width; no navigation bar or
  floating-button handling; its buttons are not in the window's Tab order (once focused,
  Tab and Backtab lead back out); no swipe to dismiss; the floating margin always takes
  presses.
- **SnackBarMessenger:** it shows its bar in one item, where the original shows one in every
  `Scaffold` below it, and its time runs on while another page or a dialog covers it.
  `clearSnackBars()` tells of the messages it drops, with the reason `Remove`; the original never
  does. No `snackBarAnimationStyle` and no material banners
  (`src/material3/snackbar/SnackBarMessenger.qml`).
- **MaterialBanner:** only the form that a page has in it. The one the `ScaffoldMessenger` shows,
  with its motion and its announcement, is not ported, nor are the paddings and
  `forceActionsBelow` (`src/material3/materialbanner/MaterialBanner.qml`).
- **SegmentedButton:** a label higher than the room between a segment's paddings stays centred
  and is cut only at the stadium inside the outline; the original's text shrinks to that room,
  starts at its top and is cut at its bottom (`button_style_button.dart:563-568`; flutter:
  `rendering/paragraph.dart:972, 985-987, 1056`). The cut at the stadium runs through an offscreen
  layer, and only while a label or an icon reaches out of the stadium; the original clips every
  segment always (`segmented_button.dart:1087-1108`;
  `src/material3/segmentedbutton/SegmentedButton.qml`).
- **FilterChip and the other chips:** a label that does not fit ends in an ellipsis, where
  the original fades it
  out (`chip.dart:1427`). An avatar that is given or taken away while the chip is shown
  appears and goes at once, where the original fades it over 150 ms (`chip.dart:1434-1438`);
  its room opens and closes as in the original. The scrim under the check mark of a disabled
  chip with an avatar covers the avatar's whole circle, where the original's covers only what
  the avatar painted (`chip.dart:2156-2158, 2198-2204`). A chip that is wider than its
  container, one narrower than the padded tap target or one that was given more width,
  takes a press beside the container too, the original only above and below
  (`chip.dart:1550-1571`). A tap toggles the chip itself; set `checkable: false` to decide
  in `clicked()` as the original's `onSelected` does. The splash of a chip with a `tooltip`
  begins with the press of a finger, where the original's begins 100 ms later or with the
  lift, since its tap competes with the tooltip's long press (as `NavigationDestination`
  has it). A `Chip`, and an `InputChip` that takes no tap, lets a press through to what lies
  behind it, where the original's keeps it; such an `InputChip` is a text for assistive
  technology, where the original says a button that is not enabled. An `ActionChip` says
  nothing of a selection, where the original says that it is not selected. Of a chip that
  takes no tap Qt tells assistive technology that it can have the focus, as of every
  text, where the original says that it cannot; no key and no tap focuses it here either
  (`src/material3/chip/RawChip.qml`, `src/material3/chip/PassiveChip.qml`,
  `src/material3/chip/ChipContent.qml`).
  The delete button: for assistive technology it is as large as the strip that takes its
  taps, the last 28 inside the chip's padding with the padding after them, as high as the
  chip, where the original gives it a square of 48, or 40 with shrunk tap targets, changed
  by the density, around the icon (`chip.dart:1276-1285, 2455-2462`), and its tooltip is
  around that strip, where the original's is around the icon. `deleteIcon` is an icon's
  name and no widget, and there is no `deleteIconColor`. A delete button that is taken away
  is gone at once and takes no tap while its icon fades out. An icon that comes back while
  it fades out goes on from where it is, where the original begins a new one beside the old.
  With a mouse on the delete button of a chip that has a `tooltip`, both tooltips are
  hovered, where the original shows the delete button's alone. On iOS, Qt's bridge lists
  the children of an element before the element, so VoiceOver may read the "Delete" of a
  chip before the chip; not yet checked on a device. The radius of its splash is
  14.4, also where the app gave the chip other paddings, which the original adds
  (`chip.dart:1293`; `src/material3/chip/ChipDeleteButton.qml`,
  `src/material3/chip/ChipDeleteInk.qml`).
  A chip without a `text` has no label and no room for one, where the original keeps the
  label's padding around an empty label (`chip.dart:1946-1948`): its container is a square
  as high as the original's, with the avatar in its middle, in both directions, and a
  selected one shows the check mark there without growing, also without an avatar
  (`chip.dart:1864-1868`); its padding adds nothing to the square's width. One that can be
  deleted is no square: its avatar and its delete icon lie side by side between the paddings,
  without the label's room. When it becomes deletable it changes to that form in one step
  where the two differ. With an avatar there is no step at the default paddings and density;
  with horizontal paddings of 12 it goes from 38 to 46 wide and the avatar from 9 to 13; at
  the density -8 from 34 to 38 and more. Without an avatar it is narrower than its square for
  a moment while the delete icon's room opens; open, it is 38 wide at the defaults, of which
  the delete button's strip takes about 18 by the original's own rule, 8 + 0.499 x 20
  (`chip.dart:2403-2413`; `src/material3/chip/chiplayout.h`).
- **FloatingActionButton:** its `type` is `FloatingActionButton.Extended` unless an app says
  otherwise, where the source's unnamed constructor makes the regular button: the extended
  form was the only one at first, and an app that has one keeps it. The regular, the small
  and the large button take an icon by its name, not any child. Not ported: `isExtended`
  false, `mini` (the small button by its older name), hero, shape, colors and elevations of
  the states as properties, and nothing of the `Scaffold`'s places, their animation and the
  way the button appears (`FloatingActionButton.qml`).
- **BottomAppBar:** no notch, floating action button, elevation, shadow, tint or clip. It
  takes every press that its items do not. Behind the on-screen keyboard it keeps the
  lower inset, which the source's bar loses there (`BottomAppBar.qml`).
- **NavigationBar:** destinations are icons by name and a text, not any widget; no
  `animationDuration`, elevation, shadow, tint, indicator shape, overlay color, label style
  or padding, and no theme. Behind the on-screen keyboard the bar keeps the lower inset, which
  is the source's `maintainBottomViewPadding: true`, not its default (`NavigationBar.qml`,
  `NavigationDestination.qml`).
- **NavigationRail:** destinations are icons by name and a text, not any widget, and have no
  indicator color or shape of their own, which the source has and never reads
  (`navigation_rail.dart:550-551`); no label styles, icon themes, indicator shape and no theme.
  Its elevation changes at once, where the source's shadow takes 200 ms. A rail that is
  `extended` with labels below the icons shows them below, where the source asserts. A
  destination's `padding` of 0 is the source's null, which is 8 at the sides with the labels
  below the icons; `horizontalPadding: 0` is none. The rail takes a press that nothing in it
  takes. One that is narrower than its destinations makes them narrower, and their labels wrap.
  The arrow keys stop at the last destination, where the source's go on to what lies there.
  Return and Enter choose without a picture of the press, which the source holds for 100 ms. The
  desktop's scrollbar of a rail that scrolls is the app's to attach (`flickable`), and Android's
  stretch beyond the end is not there. A change of the destinations' order ends a choice under
  way at once, where the source's controllers stay with their index and run on; the extension
  goes on. A model that only moves rows needs `forceLayout()`; without it the next choice is
  shown at once, without its animation, since the late layout applies the move then
  (`NavigationRail.qml`, `NavigationRailDestination.qml`).
- **The on-screen keyboard:** by default `ViewInsets.bottom` takes the keyboard's height
  from Qt and assumes it docked at the screen's lower edge; it changes when Qt reports
  the keyboard, not frame by frame with the keyboard's animation as in the source, so what
  follows it animates itself (`Dialog` in the source's 100 ms). An app can assign the
  value frame by frame itself. On iOS Qt also scrolls the
  whole window so that the cursor is above the keyboard; that is Qt's and is not handled
  by the style (`src/material3/viewinsets/viewinsets.h`).
- **The page below a dialog, a sheet or a menu** stays in what assistive technology is told;
  the source hides it (flutter 3.47.9: `widgets/modal_barrier.dart:264`). Qt has no way to leave
  it out: `modal` only stops input (6.11.3).
- **Springs with Material 3 Expressive, against Compose Material 3,** from which only the
  choice of a spring for a part comes: the numbers are the original's `Springs`, computed by
  the original's simulation, which is done when the value is within 0.001 of its end and
  slower than 0.001 a second, where Compose's springs end at a threshold of what is seen;
  a way can therefore end some milliseconds earlier or later than Compose's. Compose places
  and sizes in whole pixels of the screen, here the numbers are the spring's. A level or a
  scheme that changes while something is on its way holds from the next way on.
  - `Switch`: the colors, the reactions, the size of a pressed thumb (28, grown in 100 ms;
    Compose's is 28 at once) and the drag are the original's; Compose's switch cannot be
    dragged.
  - `FilterChip`, `ChoiceChip` and `InputChip`: Compose's selectable chip has no check mark
    of its own (an app gives it a
    leading icon while it is selected), so the fade of the leading room is on the original's
    check mark, which is still drawn in its 195 ms, and on the avatar. Compose has a second
    form of its filter chip, its elevated filter chip and its input chip (those with
    `ChipShapes`), which it marks as the Expressive one: its shape changes by the
    fast spatial spring when it is pressed or selected, its two rooms open and close by that
    spring, and what is in them fades in and out by the default effects spring. Its springs
    carry a note in Compose's source that they are to be replaced, and its shapes are no
    motion; here the springs are those of the form without them, and the shapes are
    not ported.
  - `NavigationBar`: the indicator grows from 0.4 of its width, the original's least, where
    Compose's grows from none; the colors go through the original's color arithmetic, where
    Compose's go through the Oklab color space; the indicator fades, where the original's is
    never translucent. The springs are those of Compose's `NavigationBar`. The bar that
    Compose marks as the Expressive one is another component, `ShortNavigationBar`, with
    other sizes and places and the default spatial spring for its indicator; it is not
    ported.
  - `NavigationRail`: the indicator grows from 0.4 of its width, the original's least, where
    Compose's grows from none, and its colors and its fade are as with `NavigationBar`. With
    `NavigationRail.Selected` the label's height, its distance and the places below follow the
    size's progress, as the original's layout has them, where Compose moves the icon within an
    item of a fixed height. Compose's component has no wide form: the way between the rail's two
    widths is the original's 200 ms. The rail that Compose marks as the Expressive one,
    `WideNavigationRail`, is another component and is not ported.
  - `BottomSheet`: the sheet's spring counts the share of the sheet above the edge, where
    Compose's counts pixels, so it rests within a thousandth of the sheet's height; where a
    drag settles is the original's rule (700 px/s, or below the half), where Compose has a
    distance of 56 and a velocity of 125; the scrim of a dragged sheet goes below the half
    for the same reason. Where that rule and Compose's fling disagree (a sheet below its
    half that is thrown upwards closes here), the spring gets no velocity. A sheet takes no
    drag while it opens, also one that is opened again while it closes, which Compose's
    takes. A sheet that is thrown down is closed, and lets the pointer through, when it has
    reached the edge and its scrim has gone, where Compose dismisses the sheet at the edge
    and the scrim with it. A sheet whose level changes while the pointer holds it has no
    velocity at that release. Compose's partially expanded sheet and its predictive back are not
    ported.
  - `StandardBottomSheet` and `DraggableScrollableSheet` move as with Material 3: the sheet
    is the framework's widget with its own physics, and Compose's sheet of a scaffold
    (springs for showing, hiding and settling) would replace those. `SideSheet` is from
    Material's Android library, and Compose Material 3 has no side sheet.
  - `CheckBox`: Compose bends the check into the dash; here the one is drawn back and the
    other drawn. Compose's box does not shrink on its way, and its colors go through the
    Oklab color space. The mark is drawn in the original's two strokes, each over half of
    the spring's way, so at the half it stands at the corner of the check, where Compose's,
    drawn by the length of its path, is already on the long stroke.
  - `RadioButton`: Compose draws its dot smaller by half the ring's stroke; the radii are the
    original's. So on the same spring Compose's dot is seen later and gone earlier.
  - `TabBar`: Compose's indicator does not follow the pages under a finger, and its tab row
    has no pages; a scroll that is begun anew on its way begins from rest, as in Compose,
    where the indicator keeps its velocity.
  - `SnackBar`, `Tooltip`: not scaled (see above). `Menu`: Qt takes no opening of a menu
    while it closes (6.11.3), so only a `SnackBar` and a `Tooltip` turn round from closing.
    A menu's `closed()` comes when nothing of it is seen, which can be before Compose's
    menu is gone. The container of a selected entry goes to its color through sRGB, where
    Compose goes through the Oklab color space, and its state layer has the color of the new
    state at once. A `SnackBar`
    does not swing beyond its place, since its box is never higher than the bar.
  - `SearchAnchor`: an anchor that is no `SearchBar`, which Compose does not have, begins with a
    field of 56 in its middle. A docked view stays in the window, above the on-screen keyboard and
    the safe area: where `viewConstraints.minHeight` (240, Compose's minimum too) does not fit
    below the anchor, the field moves up until it does, as the docked view of Material 3 does,
    and the list is as high as there is room. That is this style's own: Compose leaves its popup
    where the bar is and lets it go over the edge of the window. The view does not follow the
    finger of Android's predictive back gesture and closes when it is over.
  - `TextField`: a color that changes on its way goes on from the color shown and from rest,
    where Compose's keeps a velocity; Compose's label also changes its text style on the way,
    the original's is scaled. The hint, also a `SearchBar`'s, has Compose's opacities, so a
    field with the focus that is emptied has its hint back at once, where the original's
    fades in within its 20 ms. A label that the expressive spring takes beyond one of its
    places is carried on there, as Compose's is from the top edge of its field
    (`TextFieldImpl.kt:1153`). But Compose's filled field grows by the label's height times
    what the spring is below its end (`TextFieldImpl.kt:1079`), where the port's keeps its
    height: in a field that is centered or lies on its bottom edge Compose's label so seems
    to hold its place while the port's is carried below its rest; from the field's top edge
    both are at the same place. The label lies where the original has it and is scaled by
    the original's 0.75, so its places and sizes are not Compose's, and Compose places it on
    whole pixels. The underline is drawn as wide as its spring while that moves, also
    beyond 2.
  - `SegmentedButton`: the label moves by 11, the difference of the original's two layouts
    (its paddings are 12 and 16 beside the check), where Compose's moves by 13, half of the
    icon and the gap, in whole pixels. The check grows from the lower left corner of a box
    as high as the label's line, as Compose's does.
  - `BottomSheet`: a drag begins after the original's slop, 1 with a mouse and 18 with a
    finger (`gesture/VerticalDrag.qml`), not after Compose's touch slop, so the sheet can be
    some pixels elsewhere when it is let go. The velocity of the release is Compose's fit
    over the press and what the pointer did since (`gesture/composevelocity.h`); on a
    device Compose also fits the samples the system batched between two events, which Qt
    does not hand on. A sheet below its half that is swiped upwards closes, by the
    original's rule (`bottom_sheet.dart:330-345`), where Compose opens it.
- **BottomSheet:** as wide as the room whatever its content; the velocity at the end of a
  drag is fitted as the original fits it (with Material 3 Expressive as Compose does), in
  single precision and from Qt's events, without the samples a platform batches between
  two of them; it closes where material_ui asks a `PopScope` first; no
  coupling with a `DraggableScrollableSheet` inside it, no shape, elevation or animation
  style (`BottomSheet.qml`).
- **StandardBottomSheet:** as wide as the room whatever its content; the page gives it its
  room, where the source's `Scaffold` lays it out itself. Only the persistent sheet,
  `Scaffold.bottomSheet`: no `showBottomSheet` (the sheet that slides in and is dragged
  away), no scrim over the body and no shrinking floating action button above 70 %, no
  reset of the sheet on "back", no keyboard inset, no elevation, of the shape only the
  `radius` of the upper corners, and of the constraints only `maxWidth`
  (`StandardBottomSheet.qml`).
- **DraggableScrollableSheet:** the sheet and a list inside it are not coupled: the source
  moves the sheet through the list's scroll position, grows it to its largest size and then
  scrolls the list; here a drag that begins on a `Flickable` that can scroll is the list's at
  every size, and any other drag on the sheet moves it. Without `snap` the sheet stays where
  the drag ends, where the source lets it coast. Two fingers on a touchpad drag it only on
  macOS, where Qt tells the phases of the scroll; when they lift in the move, the first event
  of the system's momentum still moves the sheet, since Qt does not tell it from a move of
  the fingers. The velocity at a release is that of Android's tracker, not the source's
  estimate for iOS and macOS. A finger drags after 18 px on every device, where the source
  takes the touch slop that Android tells. No `DraggableScrollableActuator`, no
  notifications (`sizeChanged()` instead), no `shouldCloseOnMinExtent`
  (`src/material3/draggablescrollablesheet/DraggableScrollableSheet.qml`).
- **Drawer:** built on Qt's `Popup`, not on its `Drawer`, whose drag thresholds cannot be set
  and which goes no further than open. Each drawer is a popup of its own: opening one does not
  close another that is open, as the source's `Scaffold` does with its two. A drag from the
  edge shows the popup when it begins, so `opened()` comes then; `isDrawerOpen` follows the
  half as the source's `onDrawerChanged`, in every drag. A drag that goes more up or down than
  sideways begins after 18 px sideways also with a mouse, where the source's begins after 1. One
  that first goes up or down over a list at its end, and then further sideways than that, still
  moves the drawer, where the source's list keeps it. A second finger ends a drag, and the drawer
  goes on as if it was let go; the source's goes on until the last finger is lifted
  (`DrawerDrag.qml`). The scrim has no name for assistive
  technology; the content is not cut at the round corners; no `DrawerHeader` and no
  `UserAccountsDrawerHeader`, no `DrawerTheme`, no drawer that is open from the start. The
  content stays while the drawer is closed and keeps its state, where the source builds it
  anew for every opening; the list of a `NavigationDrawer` begins at its top again. With
  Material 3 Expressive only `open()` and `close()` move by Compose's springs; a drawer let go
  by a drag has the source's rule (365 px/s, or the half) and its fling, where Compose has
  thresholds of its own and no spring either. Beyond open the surface still begins at the
  window's edge, whatever the drawer's width, as Compose means it to
  (`NavigationDrawer.kt:906-907`): its own leaves a gap there with a drawer narrower than 360
  (`src/material3/drawer/Drawer.qml`).
- **NavigationDrawer:** destinations are icons by name and a text, not any widget; a label
  that is too long ends in an ellipsis, where the source's runs out of the tile; the ink of a
  mouse begins at once, where the source's waits 100 ms on the platforms on which the drawer
  is dragged; the arrow keys go from destination to destination; the desktop's scrollbar of the
  list is the app's to attach (`flickable`); no `indicatorShape`, no `tilePadding` of each side by
  itself and no `NavigationDrawerTheme`
  (`src/material3/navigationdrawer/NavigationDrawer.qml`, `NavigationDrawerDestination.qml`).
- **SideSheet** (against mdc-android, its origin): the scrim follows the sheet's progress,
  since neither origin says how it fades (Android's window manager dims the window); the
  modal sheet slides its whole way, its width and its margin, where Android translates the
  window by its width, so that a detached sheet leaves nothing showing; the drag begins
  after the style's slops, more than 1 px with a mouse and 18 px with a finger, as the
  bottom sheet's, where the library's drag helper takes Android's 8 dp for every pointer;
  the velocity at the release is Android's `VelocityTracker`'s from the events' times, as the
  swipeable list item's (`gesture/pointervelocity.h`), and the library's threshold of 500 device
  pixels a second is taken at the density 3.0, as the swipeable list item's, 500 / 3, about 167
  logical pixels a second (decision 0025); a press on a sliding sheet stops it only once it
  becomes a drag; the site gives no place above or below the header's elements, so the
  header begins at the top; the site's actions do not add up (16 above, a 40 high button
  and 24 below are 80, not their 72), so the bar keeps 72 with 16 above the buttons and the
  24 is not used; no divider, no callbacks beyond
  `sheetState` and `progress`, no predictive back (`src/material3/sidesheet/SideSheet.qml`).
- **Tooltip:** not moved while shown when an ancestor of the target moves; a finger on a
  disabled target is also seen where another item covers the target, and is watched by an
  item without an area in an ancestor: Qt's layouts, positioners and containers are passed
  over, types made of them too, but a layout an app writes itself gets one more child while
  a target in it is disabled (not with `triggerMode: Tooltip.Manual`); the press of a button
  below a long press is canceled when the finger is lifted, not when the long press is
  recognized; nested tooltips both show for the mouse; no rich message, decoration, text
  style, constraints, theme or haptic feedback (`src/material3/tooltip/Tooltip.qml`).
- **Few texts of the library:** it carries the source's English texts, marked for
  translation, only where a part needs a name or a tooltip: "Back" and "Close" of
  `BackButton` and `CloseButton`, "Show menu" of `PopupMenuButton`, "Delete" of the delete
  button of a chip, "Dismiss" of the
  bottom sheet's drag handle, "Expanded", "Collapsed", "double tap to collapse" and "double tap
  to expand" of `ExpansionTile`, "Expand" and "Collapse" of `ExpansionPanel`, "Continue" and "Cancel" of `Stepper`,
  "Previous month", "Next month", "Today" and "Selected" of `CalendarDatePicker`, with "Today" once
  more in the context `DatePickerDay` and "Select year", "Expanded" and "Collapsed" in the context
  `DatePickerModeButton`, where a translation has to give them too,
  "Select date", "Cancel", "OK", "Enter Date", "Invalid format.", "Out of range.", "Switch to
  calendar" and "Switch to input" of `DatePickerDialog`, with "Enter Date", "Invalid format."
  and "Out of range." once more in the context `InputDatePickerFormField`,
  "Select time" of `TimePicker` and "Select hours" and "Select minutes" in the context
  `TimePickerNumber`,
  "Rows per page:", "1–5 of 8", "of about", "1 item selected", "2 items selected" and the tooltips
  "First page", "Previous page", "Next page" and "Last page" of `PaginatedDataTable`,
  "Search results found" and "No results found", which `Autocomplete` announces (docs/decisions/0018). "Expanded" and
  "Collapsed" are once more in the context `DropdownMenu`. The source's "Popup menu", the
  "Dismiss" of the dialog's and the menu's barrier and the snack bar's "Close" are not
  added yet. An app sets `Accessible.name` or `text` where it needs them; the snack bar's
  close icon is named through the button that `closeIconItem` lies in.
- **No `draggedOpacity`** in `StateLayers` and **no `Shapes.largeTop`**: the Material 3
  code of the pinned source uses neither (`src/material3/state/statelayers.h`,
  `src/material3/shape/shapes.h`).
