# 0036. The style brings a StackView with the source's page transitions

Status: accepted (2026-12-30)

Carries out the page transitions that [0035](0035-the-rest-of-the-component-library.md) names.
Supersedes one sentence of
[0021](0021-each-page-has-its-app-bar-and-the-page-stack-is-a-build-setting.md), that the style
brings no page stack and no transition for `StackView`. The rest of 0021 stays in force.

## Context

In the source a page comes and goes with a transition that its theme chooses by the platform
(`page_transitions_theme.dart`). An app with this style has Basic's transition instead, or
takes the page stack of qt-native-extras. `StackView` also takes no press while its pages move
(Qt 6.11.3: `qquickstackview.cpp:1684`), which 0021 calls the largest difference in use.

The options were:

- A page stack type of our own, which an app has to use in place of Qt's.
- Plain `Transition`s on Qt's `StackView`. An operation that comes on the way begins its own
  from the start, so an interrupted push jumps, and no press arrives.
- Qt's `StackView` with a motion of our own: Qt's transitions only hold the pages for as long
  as they move, and tell the motion which pages they are.

A spike tried the third option with Qt 6.11.3 before this record.

## Decision

- The style brings `StackView` on `T.StackView`, as
  [0003](0003-controls-style-on-templates.md) asks. No new page stack type.
- Its property `pageTransition` chooses the transition. The default follows `Theme.platform`
  as in the source: fade forwards on Android, Cupertino on iOS and macOS, zoom elsewhere.
- The type gets the name `StackView` only when all three transitions are in. Until then it is
  `PageTransitionStack`, not for apps, which the tests and the scenes use: a `StackView` in the
  module is the style's for every app, and none is to get another transition than its
  platform's on the way there.
- The motion is ours. It handles interrupted operations as the source does; a push during a pop
  is laid down only after the original's series for it was measured.
- A `NumberAnimation` in the control gives the motion its time, linear, and nothing else. The
  curve, turning round and handing on of a value stay in our calculation, so that a test
  compares the numbers that are drawn. The reason is measured, in real time over 15 ends of
  push, pop and a push turned round: when Qt reported the end, 0 ms of the motion were left with
  it, and up to 41 ms with `MotionClock`, which runs in another timer than Qt's transitions.
- Where Qt's end comes before the motion's, as on a replace, the motion is finished in the same
  picture, not cut off.
- While the pages move, Qt's filter that swallows every press is off. A page that is popped
  takes no press; on a push and a replace nothing beside the incoming page does. The fault the
  filter was made for (QTBUG-50305) does not come back: a button that pushes in `onPressed`
  gets its release and its click, with mouse and touch.
- The swipe back on iOS and macOS comes last, with the source's rules only.
- Not ported: the predictive back of Android, since Qt does not report how far the gesture is;
  fade upwards and open upwards, which are no platform's default. Full-screen dialogs may come
  later.
- Material 3 Expressive makes no difference: neither the source nor Compose Material 3 has a
  page transition of its own for it.

## Consequences

- Until the type has its name, `StackView` stays the fallback style's, and nothing changes for
  an app. From then on every app with this style and a `StackView` gets the transition of its
  platform. One that assigns its own `Transition`s keeps them and has to assign all six.
- Giving the name is a commit of its own, which renames the file and its uses in the tests and
  the scenes.
- The gallery's `PageStack_plain.qml` uses this `StackView` once it has its name. For more than
  the source's rules, as nested stacks, the `PageNavigator` of qt-native-extras remains.
- The style relies on behavior of `StackView` that Qt does not document. A test for each such
  point fails when a later Qt changes it.
- A test in real time fails when hold and motion do not end together, also for a replace and for
  a motion turned round. The spike measured no replace in real time.
- A page or the whole stack that is deleted inside the call of `push()`, from
  `StackView.onActivating`, is among the first tests, before opacity and scale.
- The spike moved pages sideways, on a Mac without a window and with made touch events. It does
  not show opacity, scale, the scrim or any real device. Each needs its own proof.
- A `TapHandler` whose press pops its own page is cancelled, as it is with Qt's filter. This
  goes into `docs/known-differences.md`.
