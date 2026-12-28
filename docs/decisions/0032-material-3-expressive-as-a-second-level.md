# 0032. Material 3 Expressive is a second level, switched on by the theme

Status: accepted (2026-12-26); its checks of a part from Compose are added to by
[0033](0033-compose-parts-against-the-running-original.md); its sentence that the motion
scheme has no effect under `Theme.Material3` is corrected below

Supersedes, in the one point that Material 3 Expressive is excluded,
[0001](0001-port-from-flutter-pinned.md) ("Material 3 Expressive is not part of it") and
[0025](0025-parts-the-source-lacks.md) ("Material 3 Expressive stays outside, whatever the
origin"). Everything else of both stays in force.

## Context

Material 3 Expressive is the revision of Material 3 that moves its components with springs
in the place of durations and curves, and gives many of them other shapes, sizes and type. It
is not another design system: every component of it is a component of Material 3 in another
form, and a product chooses per screen or per part how much of it to use.

0001 kept it out, and 0025 repeated that for the further origins. At the time the source had
nothing of it. That changed:

- `material_ui` now has an enumeration `StyleVariant` with `material3` and
  `material3Expressive` (`theme_data.dart:201-215`), a `variant` on the themes of the first
  components (`icon_button_theme.dart:77`, `elevated_button_theme.dart:78`,
  `filled_button_theme.dart:78`, `outlined_button_theme.dart:78`, `text_button_theme.dart:78`,
  `floating_action_button_theme.dart:180`; found by `style_variant_lookup.dart:27-49`), their
  Expressive defaults (`generated/*_defaults_m3e.g.dart`), the spring tokens
  (`generated/motion_defaults_m3e.g.dart`) and a loading indicator. The source says of the
  variant that it is under development and that a component which opts in may change as
  more is added (`theme_data.dart:205-209`).
- Material's library for Jetpack Compose has Expressive in a stable release for far more
  components than the source has today.

The options were:

- Keep Expressive out. Then an app that wants an Expressive part designs it by itself, and
  this project ends where the first form of Material 3 ends although its source goes on.
- A second module or a fork for Expressive. Two copies of every component would have to be
  kept equal in everything that is not Expressive, and an app could not mix the levels.
- A second level inside this module, chosen where the theme is chosen, with what the
  components were as the default.

## Decision

Material 3 Expressive is part of the project, as a second level of every component.

- **Switchable by the theme.** `Theme.styleVariant` is `Theme.Material3` (the default) or
  `Theme.Material3Expressive`, named after the source's `StyleVariant`. It is an input of
  `Theme` as the others are: inherited through the item tree, set on any item or window,
  followed by popups. The source has the variant per kind of component, on each component
  theme; one inherited input of `Theme` is this port's form of that, since `Theme` can be
  set around any part of an app.
- **What exists stays the default.** With `Theme.Material3` a component is what it was before
  this record, value for value, so the image comparison and the tests of that level stay
  valid without a change.
- **Every component has both levels.** A component whose Expressive form is the same as its
  Material 3 form says so; none is left without an answer.
- **All of Expressive is in scope**, as an exception from the rule that nothing enters in
  advance: the level is built as a whole, component by component, and not only where an app
  asks.
- **Origin.** In this order:
  1. `material_ui` at the pinned version, wherever it has the Expressive part. It is ported
     as every other part is (0001), with file and line.
  2. Material's library for Jetpack Compose, Compose Material 3 (Apache License 2.0), for an
     Expressive part the source does not have. It is ported as 0025 ports from Material's
     Android library: from its source at a version pinned in `cmake/SourcePin.cmake`, each
     value with its file and line in a form of its own that names the library, the origin
     named in the file's header, in the README and in `THIRD_PARTY_NOTICES.md`. The pin, the
     form of the references and the notice enter with the first value taken from it.
  3. Nothing else. A third-party Flutter package is no origin, whatever it implements.

  Added 2026-12-28: where Compose gives the Expressive form of a component to another function
  than the plain one, the level alone still changes the component here. Compose's
  `DropdownMenu` looks the same with every theme, and its Expressive menu is what an app builds
  of `DropdownMenuPopup`, `DropdownMenuGroup` and the items made for them (`Menu.kt:208-307,
  386-828`). With `Theme.Material3Expressive` the style's `Menu` has the form of the latter,
  so the menus of an app change by the level alone, as its buttons do. What that form needs
  and an app's menu does not say is the port's choice, written in `Menu.qml`: entries without
  a `MenuGroup` are one group. The one new type, `MenuGroup`, works in both levels; with
  `Theme.Material3` it is the entries of one menu with the source's divider between two groups.
- **A part from Compose moves to the source** once the pin brings the source's own: the port
  from `material_ui` then replaces it, with the image comparison it makes possible.
- **Motion.** The springs are the source's `Springs`, as the singleton `Springs`: two sets of
  six, the standard and the expressive motion scheme. `Theme.motionScheme`
  (`Theme.StandardMotion`, `Theme.ExpressiveMotion`, the default) chooses the set for the
  components of `Theme.Material3Expressive`; it has no effect on the other level. The source
  has both sets and nothing that chooses between them. That the choice is a property of the
  theme is taken from Compose's motion schemes; no value comes from there. A spring is
  computed as the framework computes it (flutter: `physics/spring_simulation.dart`), in a part
  of its own, `spring`, and new tokens are singletons of their own: `Durations`, `Easings`
  and `Shapes` stay what the source's Material 3 has, which `tools/token_reference` compares
  in both directions.

  Corrected 2026-12-27: this bullet said the motion scheme has no effect on the other level.
  It acts in both levels for a component that Material 3 Expressive brought and that has no
  form without a spring: `MaterialButtonGroup` and `SplitButton`, from Compose Material 3,
  which ask `Springs::motionScheme()`. Every other component of `Theme.Material3` moves by
  durations and curves as before. For those two the default follows Compose's themes: with
  `Theme.Material3`, where no app has set `Theme.motionScheme`, the scheme is the standard
  one, as the plain `MaterialTheme` of Compose has it (`MaterialTheme.kt:178`), and with
  `Theme.Material3Expressive` the expressive one, the default of the property, as its
  `MaterialExpressiveTheme` has it (`MaterialTheme.kt:257`); a scheme that an app has set
  holds in both levels. The property itself keeps its one default.
- **Checks.**
  - The spring is checked by numbers: the port against values the original computes
    (`tools/spring_reference`), and the tokens against the source (`tokens/source`).
  - An Expressive part that the source has is checked as every ported part is, against
    images of the original, with scenes of its own beside those of the other level.
  - An Expressive part from Compose has no image of an original that this project can make.
    It is checked as 0025 checks: against the values of its origin, by measuring the items
    and their pixels, motion in stepped time.

    Corrected 2026-12-26: this bullet said such a part has no image of an original that this
    project can make. The original can be run with a stopped clock, and the motion of such a
    part is compared with it step by step
    ([0033](0033-compose-parts-against-the-running-original.md)); the checks against the
    values of its origin stay.

## Consequences

- The project follows the source into a part that the source itself calls unfinished. A move
  of the pin can change an Expressive component more than it changes the others, and the
  README says for each component which origin its Expressive form has.
- A component now reads the variant and carries two sets of defaults. Where they differ, the
  difference is in the component's file, each value with the line of its own origin.
- A third source, Compose, will be pinned and moved deliberately as the others are, from the
  change that brings its first value. Until then the project has no value from it.

  Corrected 2026-12-26: this bullet said the project has no value from Compose. That change
  is made: Compose Material 3 and the Compose libraries it inherits from are pinned in
  `cmake/SourcePin.cmake`, and which spring of the motion scheme moves which part of a
  component comes from there. The numbers of a spring are still the source's.
- Motion by springs has no duration. Tests of it step time and compare with the simulation,
  and a spring that is given another end on its way goes on with the velocity it has.
- The statements in the README and in `CONTRIBUTING.md` that Expressive is excluded are
  replaced by this rule.
