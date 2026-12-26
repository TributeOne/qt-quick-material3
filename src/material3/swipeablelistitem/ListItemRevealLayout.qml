// SPDX-License-Identifier: BSD-3-Clause
// Derived from Material's library for Android views, material-components-android 1.14.0
// (https://github.com/material-components/material-components-android): its
// ListItemRevealLayout and RevealableListItem (lib/java/com/google/android/material/
// listitem/ListItemRevealLayout.java, RevealableListItem.java).
// The copyright lines of the files it is derived from:
// Copyright 2025 The Android Open Source Project (mdc-android: listitem/ListItemRevealLayout.java,
//     RevealableListItem.java)
// Copyright (C) 2025 The Android Open Source Project (mdc-android: listitem/res/values/styles.xml)
// Copyright 2017 The Android Open Source Project (mdc-android: button/res/values/styles.xml,
//     button/res/values/dimens.xml)
// Used under the Apache License 2.0, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes
// are part of this project (BSD-3-Clause, see LICENSE).

pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import QtQuick.Templates as T
import Material3

// The buttons of one side of a SwipeableListItem, revealed when its content is swiped away
// from that side: the original's ListItemRevealLayout. Its children are the buttons, from
// left to right (from right to left with LayoutMirroring); the row lays it out, as wide as the
// content has moved.
//
//     startRevealLayout: ListItemRevealLayout {
//         primaryActionSwipeMode: ListItemRevealLayout.Indirect
//
//         IconButton {
//             implicitWidth: 64
//             Layout.leftMargin: 2
//             Layout.rightMargin: 2
//             variant: IconButton.Filled
//             icon.name: "play_arrow"
//         }
//     }
//
// - primaryActionSwipeMode: whether the content can be swiped all the way, which is the
//   primary action (SwipeableListItem.SwipePrimaryAction), and how (RevealableListItem.java:
//   42-53, default Disabled, ListItemRevealLayout.java:92-94):
//   - Disabled: the content goes no farther than the buttons' width, plus 16.
//   - Indirect: from closed the content stops at the buttons' width first; another swipe,
//     or one past the middle between that and the full width, is the primary action.
//   - Direct: a swipe goes straight to the primary action. For a side with one button, the
//     primary one (docs/components/List.md:299-304 of the original).
//   The primary action's button is the first child of the start side's layout and the last
//   of the end side's (ListItemRevealLayout.java:246-249).
// - leftPadding, rightPadding: room at the layout's edges, which counts for its width.
//
// The layout's width at rest is its intrinsicWidth: its visible children's implicitWidths,
// their Layout.leftMargin and Layout.rightMargin (of QtQuick.Layouts) and the paddings
// (ListItemRevealLayout.java:197-243). The layout sets the x and the width of each child as
// it is revealed (SwipeMotion.childPlaces), and its y and height: 4 from the layout's top and
// bottom, the insets the original's icon buttons keep there (SwipeMotion.childInset); in a row
// 68 high a button is 60 high. A size or a place that an app gives a child is replaced, as
// for the width. The icon of an IconButton child fades in as the original's MaterialButton
// icons do.
//
// The children lie on whole device pixels of the layout's screen (SwipeMotion.childPlaces): a
// written difference to the original, which floors each size on its own and leaves the
// remainder before the content (docs/components.md, "Swipeable list item").
//
// A child is drawn as wide and as high as the layout makes it: the layout sets the four
// insets of a child that is a control to 0. The original's theme overlay gives its buttons
// no insets at the sides (mdc-android: lib/java/com/google/android/material/listitem/res/
// values/styles.xml:56-60), and the 4 at the top and the bottom are already the space around
// the child. Without it a button of the style would take the inset of its tap target
// (ButtonGeometry.qml) at the one width, or height, at which the layout makes it as large as
// its implicit size, and draw its background smaller there; an IconButton of the default width
// on a platform with padded tap targets is also drawn 48 wide at rest, not 40.
//
// An IconButton child takes the original's icon size of an icon button, 20
// (SwipeMotion.childIconSize), when the layout is completed or the button is added later,
// unless its iconSize is no longer IconButton's default by then: an app that gives a
// size of its own keeps it. As with IconButton's colors, the app's size is seen by its
// difference from the default, so an app that wants 24 itself gets 20.
//
// With Theme.Material3Expressive the buttons have the shapes and the colors of that level.
// The original has no such level, so the measures are this layout's to say: an IconButton of
// the default size (sizeVariant small, iconButtonWidth standard) keeps what it measures here
// with Material 3, the icon of 20 and, where the theme does not pad tap targets, the width of
// its container, which the Expressive defaults would pad to 48: the layout gives such a
// button the theme's tap target (IconButton.paddedTapTarget). An implicitWidth the app gives
// a button holds in both levels. A button with another
// sizeVariant or iconButtonWidth is the app's and measures what that level gives it, its
// icon too. The icon's size is bound, not assigned, so it follows the level and the variant
// whichever the layout was made with.
//
// A layout that is not revealed is invisible, as the original's is INVISIBLE
// (ListItemRevealLayout.java:120-125): the row sets its visible to false. It is not drawn, takes
// no press, and its buttons are out of the Tab chain and out of what assistive technology finds,
// as nothing that is invisible is there (Qt 6.11.3: the state invisible, which macOS and iOS
// leave out). Accessible.ignored would not do: it leaves out the item itself and not what is in
// it, whose children take its place (qaccessiblequickitem.cpp, unignoredChildren()). An app sets
// nothing on its buttons for it.
//
// Which children count is said by their visible while the layout is revealed. An invisible
// layout makes its children invisible too, so while it is hidden the children count that were
// visible when it was last revealed, and any added since; before it was ever revealed, all of
// them. A button that an app hides or shows while its side is closed counts as it did until the
// side is revealed again.
Item {
    id: layout

    // RevealableListItem.java:42-53
    enum PrimaryActionSwipeMode {
        Disabled = 0,
        Indirect = 1,
        Direct = 2
    }

    property int primaryActionSwipeMode: ListItemRevealLayout.Disabled
    property real leftPadding: 0
    property real rightPadding: 0

    // The width of the layout at rest (ListItemRevealLayout.java:197-243)
    readonly property real intrinsicWidth: SwipeMotion.intrinsicWidth(arrangement.widths, arrangement.leftMargins, arrangement.rightMargins, layout.leftPadding, layout.rightPadding)

    // What the row sets, not for apps: the content's width, whether this is the layout of
    // the start side, and the direction
    property real fullWidth: 0
    property bool primaryFirst: true
    property bool mirrored: false

    // Puts the children where the original's onMeasure and onLayout put them
    function arrange() {
        const places = arrangement.places;
        const shown = arrangement.shown;
        for (let i = 0; i < shown.length && 3 * i + 2 < places.length; ++i) {
            const child = shown[i] as Item;
            const x = places[3 * i];
            const width = places[3 * i + 1];
            child.x = layout.mirrored ? layout.width - x - width : x;
            child.width = width;
            child.y = SwipeMotion.childInset;
            child.height = Math.max(0, layout.height - 2 * SwipeMotion.childInset);
            const control = child as T.Control;
            if (control) {
                control.leftInset = 0;
                control.rightInset = 0;
                control.topInset = 0;
                control.bottomInset = 0;
            }
            const button = child as IconButton;
            if (button && button.iconItem)
                button.iconItem.opacity = places[3 * i + 2];
        }
    }

    // Whether an IconButton has the default size of its level: with Material 3 every one,
    // with Material 3 Expressive the small one of the standard width (see above)
    function ofDefaultSize(button: IconButton): bool {
        return button.Theme.styleVariant !== Theme.Material3Expressive || (button.sizeVariant === ButtonSizeVariant.Small && button.iconButtonWidth === IconButtonWidthVariant.Standard);
    }

    // IconButton.iconSize's default for the button's level and size (IconButton.qml:
    // icon_button_defaults_m3.g.dart:91, expressiveiconbutton.h)
    function defaultIconSize(button: IconButton): real {
        return button.Theme.styleVariant === Theme.Material3Expressive ? ExpressiveIconButton.iconSize(button.sizeVariant) : arrangement.iconButtonDefault;
    }

    // By itself, since Qt compiles no function with another one in it
    function bindIconSize(button: IconButton): void {
        button.iconSize = Qt.binding(() => layout.ofDefaultSize(button) ? SwipeMotion.childIconSize : layout.defaultIconSize(button));
    }

    // The icon size of the IconButton children whose iconSize is still IconButton's default
    // (IconButton.qml); bindings of the app have their values only once the layout is
    // completed. It is bound in the default's place, so it goes on following the level and
    // the size variant.
    function sizeIcons() {
        if (!arrangement.completed)
            return;
        const children = layout.children;
        for (let i = 0; i < children.length; ++i) {
            const button = children[i] as IconButton;
            if (button === null)
                continue;
            if (button.iconSize === layout.defaultIconSize(button))
                layout.bindIconSize(button);
            if (arrangement.bound.indexOf(button) < 0) {
                arrangement.bound.push(button);
                layout.bindTapTarget(button);
            }
        }
    }

    // The tap target of an IconButton child of the default size is the theme's in both
    // levels, where the Expressive defaults pad it whatever the theme has: so such a button
    // has the implicit width it has with Material 3 (see above), on a desktop platform that
    // of its container. Bound on the button, which then measures itself; an implicit width
    // the app gives is not touched. By itself, since Qt compiles no function with another
    // one in it.
    function bindTapTarget(button: IconButton): void {
        button.paddedTapTarget = Qt.binding(() => button.Theme.tapTargetSize === Theme.Padded || !layout.ofDefaultSize(button));
    }

    onWidthChanged: layout.arrange()
    onHeightChanged: layout.arrange()
    onMirroredChanged: layout.arrange()
    onChildrenChanged: layout.sizeIcons()
    Component.onCompleted: {
        arrangement.completed = true;
        layout.sizeIcons();
    }

    QtObject {
        id: arrangement

        property bool completed: false
        // The IconButton children whose tap target the layout has bound
        property list<Item> bound: []
        // IconButton.iconSize's default (IconButton.qml, icon_button_defaults_m3.g.dart:91)
        readonly property real iconButtonDefault: 24

        // The children that were hidden when the layout was last revealed
        property list<Item> hidden: []
        // The children that count, in their order (see above)
        readonly property list<Item> shown: layout.visible ? layout.children.filter(child => child.visible) : layout.children.filter(child => arrangement.hidden.indexOf(child) < 0)
        readonly property list<real> widths: arrangement.shown.map(child => child.implicitWidth)
        readonly property list<real> leftMargins: arrangement.shown.map(child => child.Layout.leftMargin)
        readonly property list<real> rightMargins: arrangement.shown.map(child => child.Layout.rightMargin)
        readonly property int primaryIndex: layout.primaryFirst ? 0 : arrangement.shown.length - 1
        // The edges lie on whole device pixels of the layout's screen
        readonly property real pixelRatio: layout.Screen.devicePixelRatio > 0 ? layout.Screen.devicePixelRatio : 1
        readonly property list<real> places: SwipeMotion.childPlaces(arrangement.widths, arrangement.leftMargins, arrangement.rightMargins, layout.leftPadding, layout.rightPadding, arrangement.primaryIndex, layout.width, layout.fullWidth, layout.primaryActionSwipeMode, arrangement.pixelRatio)

        onPlacesChanged: layout.arrange()
        onShownChanged: {
            if (layout.visible)
                arrangement.hidden = layout.children.filter(child => !child.visible);
        }
    }
}
