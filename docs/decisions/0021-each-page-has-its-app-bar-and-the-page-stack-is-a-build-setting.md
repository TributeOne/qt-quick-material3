# 0021. Each gallery page has its own app bar, and the page stack follows the build setting

Status: accepted (2026-12-13); superseded for the style's `StackView` by
[0036](0036-a-stackview-with-the-page-transitions.md)

## Context

The gallery had one `AppBar` as the window's header and a `StackView` below it. When a page
opened, the bar stood still and only its text changed, and the two pages moved side by side
for 400 ms with the transition of Qt's Basic style. In the original a route is a whole
`Scaffold`: the bar belongs to the page and moves with it, the new page comes over the old
one, which moves by a third, in 500 ms, and both can be touched meanwhile by the rules of
the route (flutter 3.47.9: `cupertino/route.dart`, `widgets/routes.dart:1154-1157`).
`StackView` takes no press at all while it moves (Qt 6.11.3, `qquickstackview.cpp`), so the
first swipe after going back does nothing. Held beside the counter gallery this is the
largest difference left in use.

## Decision

- One entry of the stack is a `GalleryRoute`: an app bar and the page below it, on an opaque
  surface. This holds in every build.
- The stack is the type `PageStack`, from one of two sources chosen in CMake with the setting
  of decision 0020. `PageStack_plain.qml`, the default, is a `StackView` with Basic's
  transition. `PageStack_nativeextras.qml` uses the `PageNavigator` of qt-native-extras, a
  port of the original's routes with its transition and its back swipe. Both have the same
  interface, and it is the only QML file of the gallery that imports the other project.
- Each route calls `GalleryScrollers.attach()` for its page once it has its window.

## Consequences

- An app that wants the original's page transition uses qt-native-extras itself; the style
  brings no page stack and no transition for `StackView`.
- The pages under `pages/` are unchanged.
