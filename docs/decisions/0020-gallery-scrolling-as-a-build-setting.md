# 0020. The gallery can scroll with the original's physics, as a build setting

Status: accepted (2026-12-12)

## Context

The gallery and the counter gallery (decision 0019) are compared side by side on a phone.
The gallery's pages scroll with Qt Quick's `Flickable`, the counter gallery's with the
original's scroll physics: a different drag start, fling and bounce at the edges. Decision
0019 left page scrolling out of the comparison, but in use the difference is felt on every
page, and it gets in the way of judging the components.

The related project qt-native-extras has a `PlatformScroller` (its module
`NativeExtras.Physics`): a layer over a `Flickable` that scrolls it with a port of the
original's scroll physics and passes presses on to the content (`pressThrough`). Scrolling
is not part of this style, and the style takes no dependency on another project for it.
The gallery is plain (decision 0007): no switches at run time, nothing of its own in the
pages.

## Decision

- The gallery's build has the cache variable `MATERIAL3_GALLERY_NATIVEEXTRAS`, empty by
  default. Empty, the gallery is built as before and every page scrolls with its
  `Flickable`. Set to the source directory of qt-native-extras, the gallery adds that
  project with `add_subdirectory()` (its modules out of the build's `all`) and links its
  `NativeExtras::Physics`; then every `Flickable` of the gallery scrolls with a
  `PlatformScroller` in the `pressThrough` mode, with the physics of the platform. The
  project has no CMake package to find, so a source directory is the only form.
- A build setting, not a switch at run time, as decision 0007 has it for the gallery.
- One gallery type in between, `GalleryScrollers` (`examples/gallery/galleryscrollers.h`),
  from one of two sources chosen in CMake: `galleryscrollers_plain.cpp` does nothing,
  `galleryscrollers_nativeextras.cpp` gives the scrollers. `Main.qml` calls its `attach()`
  for the open page whenever it changes and once for the window's overlay, which it then
  follows as popups open. No QML file of the gallery imports the other project, the pages
  are unchanged, and qmllint sees the same API in both builds.
- The scrollers are made in C++ after a page exists: one per `Flickable` without one,
  inner ones first. A `Flickable` inside another one, and every `Slider`, `RangeSlider`,
  `Switch` and `Dial`, get `PlatformScroller.pressAtOnce`: a press there goes on at once
  instead of after the press timeout, so a control sees the touch before a vertical drag
  wins, and an inner list's own scroller takes the drag in its area, as the original's
  inner scrollable does.
- The list of a `Menu` (the style's `MenuEntries`) and a `Flickable` that is the
  `contentItem` of a `Container` (a `TabBar`, Qt's Basic `DialogButtonBox`) get no
  scroller and keep their `Flickable`'s scrolling. Both take every item that becomes a
  child of their `contentItem` as one more entry (Qt 6.11, `QQuickMenuPrivate` and
  `QQuickContainerPrivate::itemChildAdded`), and a `PlatformScroller` makes itself and its
  press catcher children of its target: the menu got two empty entries as tall as its
  list and grew to the window's height (seen on an iPhone, App Bar page).
- On iOS the gallery then asks for the display's high refresh rate through the toolkit
  (`ios/refreshrate_nativeextras.cpp`, `NativeExtras::setHighRefreshRateEnabled(true)`)
  instead of its own `ios/refreshrate.mm`, which is not compiled: one swap of
  `-[CADisplayLink addToRunLoop:forMode:]` in the process, and the toolkit knows the
  display links it reads. `main.cpp` calls `Gallery::requestHighRefreshRate()` in both
  builds; the `Info.plist` key is the same.
- The style module and its tests do not depend on qt-native-extras in any build.

## Consequences

- Only the gallery changes. An app that wants the original's scrolling uses
  qt-native-extras itself; this style does not offer it.
- To compare on a phone: configure with
  `-DMATERIAL3_GALLERY_NATIVEEXTRAS=<directory of qt-native-extras>`, for macOS or iOS as
  in the README. At its start the gallery then logs a line per `attach()` call with the
  number of scrollers it made (`GalleryScrollers: 1 scroller on AppBarPage`).
- A `PlatformScroller` sets its `Flickable`'s `interactive` to false. The gallery's header
  still reads `contentY`, which the scroller sets, so its scrolled-under color follows. A
  `BottomSheet` does not ask for `interactive`: a list with more content than room keeps
  the sheet's drag from itself, whoever scrolls it, and the handle moves the sheet.
- A `TabBarView` gets a `PageScroller`, the project's scroller for pages side by side, between
  the view and its `Flickable`, and a `RefreshIndicator` hears from the `PlatformScroller` of its
  list. Both are told what an app binds in QML (README.md). The lists of pages that a `Loader`
  makes late get their scrollers as they come.
- Not covered: a menu's list (above), other `Flickable`s that a page creates after it opened (a
  `Loader`, the rows of a list that hold a list), content added to a popup after it opened, and controls with a
  drag of their own other than the four above (`SwitchDelegate`, a `SwipeDelegate`).
  Scrolling is still not part of the image comparison.
