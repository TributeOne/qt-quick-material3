// SPDX-License-Identifier: BSD-3-Clause
// Derived from Material's library for Jetpack Compose, Compose Material 3 1.5.0
// (https://developer.android.com/jetpack/androidx/releases/compose-material3): its
// FloatingActionButtonMenu (commonMain/androidx/compose/material3/
// FloatingActionButtonMenu.kt). Copyright 2024 The Android Open Source Project. Used under the
// Apache License, Version 2.0, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes
// are part of this project (BSD-3-Clause, see LICENSE).

import QtQuick
import Material3

// A floating action button that opens into a list of actions above it: the FAB menu of
// Material 3 Expressive, from Compose Material 3, whose FloatingActionButtonMenu it is
// (FloatingActionButtonMenu.kt:115-192). The original, the Material library of Flutter, has
// none. It is the same in both levels of the style, since an app chooses it by name.
//
//     FloatingActionButtonMenu {
//         anchors.right: parent.right
//         anchors.bottom: parent.bottom
//         expanded: fab.checked
//
//         button: ToggleFloatingActionButton {
//             id: fab
//
//             icon.name: "add"
//             checkedIconName: "close"
//             text: qsTr("Toggle menu")
//         }
//
//         FloatingActionButtonMenuItem {
//             text: qsTr("Reply")
//             icon.name: "reply"
//             onClicked: fab.checked = false
//         }
//         FloatingActionButtonMenuItem {
//             text: qsTr("Forward")
//             icon.name: "forward"
//             onClicked: fab.checked = false
//         }
//     }
//
// - expanded: whether the items are shown. They come one after the other, the one nearest to
//   the button first, and go the other way round (:253-261, 283; fabmenulayout.h,
//   fabmenustagger.h).
// - button: the button below the items, as a rule a ToggleFloatingActionButton, to whose
//   checked the menu's expanded is bound. The origin is given its state too (:117-118).
// - horizontalAlignment: Qt.AlignRight, the end, by default; Qt.AlignLeft, the start, or
//   Qt.AlignHCenter (:120). In a mirrored layout (LayoutMirroring) the sides are turned round.
// - The children are the items, as a rule FloatingActionButtonMenuItem; count says how many
//   there are, itemAt(i) is one of them and shownCount how many the stagger shows.
// - It is an item of the scene and no popup, as the origin's is a layout of the page that
//   stands where its app puts it, as a rule in the place of the floating action button
//   (:126-191): it has 16 at its sides and below its button (:127, 160), so it is anchored to
//   the edges of the page. A Popup of Qt Quick Controls would lie over the scene, take the
//   focus and close by itself at a press outside it and at Escape, none of which the origin
//   does.
// - The menu closes when the app says so: the origin has no scrim and never collapses by
//   itself. An app sets expanded, or the button's checked, to false where it wants that: in
//   the clicked() of an item, at Escape or the back key (Keys.onEscapePressed,
//   Keys.onBackPressed on the menu, which the keys of its button and its items reach), and
//   at a press on what lies behind the menu.
// - The keyboard: from the button, while the menu is expanded, Tab and Down lead to the first
//   item at the top (:138-152); Tab goes on through the items and from the last one to the
//   button, Shift+Tab the other way: the origin's focus goes in the order in which a layout
//   places (compose ui 1.12.0: focus/OneDimensionalFocusSearch.kt:221-224), and the menu
//   places its items before its button (:182, 188). button is the control that has the focus
//   itself: an item around a control never sees its Tab key.
// - An item that goes while it has the focus gives the focus to the button.
// - visible of an item stays the app's: an item that an app hides is no item, also while the
//   menu is collapsed. The menu does not hide an item by its visible; while an item is not
//   shown it is not a child of the menu (fabmenulayout.h). A Repeater may make the items.
// - Items that are higher than the room the menu is given are not scrolled and not cut: they
//   stand from the bottom upwards and beyond the menu's top, where they can still be clicked.
// - For assistive technology the menu is no element: its button and the items that are shown
//   are (:222-226, 665-711).
//
// Known deviations from the origin and what is not ported: see fabmenulayout.h. The arrow
// keys do not move the focus among the items, which the origin's focus system does for every
// layout.
FabMenuLayout {
    id: root

    mirrored: root.LayoutMirroring.enabled
}
