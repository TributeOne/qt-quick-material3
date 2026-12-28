// SPDX-License-Identifier: BSD-3-Clause
// Derived from Material's library for Jetpack Compose, Compose Material 3 1.5.0
// (https://developer.android.com/jetpack/androidx/releases/compose-material3): its
// ButtonGroup with its defaults and its overflow indicator
// (commonMain/androidx/compose/material3/ButtonGroup.kt) and the numbers of its tokens
// (commonMain/androidx/compose/material3/tokens/ButtonGroupSmallTokens.kt,
// commonMain/androidx/compose/material3/tokens/ConnectedButtonGroupSmallTokens.kt).
// Copyright 2024 The Android Open Source Project. Copyright 2025 The Android Open Source
// Project. Used under the Apache License, Version 2.0, see THIRD_PARTY_NOTICES.md. The Qt
// integration and all changes are part of this project (BSD-3-Clause, see LICENSE).

pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T
import Material3

// Buttons in a row that react to each other: the button group of Material 3 Expressive, from
// Compose Material 3, whose ButtonGroup it is (ButtonGroup.kt:129-176). The original, the
// Material library of Flutter, has none. It is the same in both levels of the style, since
// an app chooses it by name. Its name is not ButtonGroup, which is Qt Quick Controls' group
// of buttons of which one is checked (docs/decisions/0025, "Names").
//
//     MaterialButtonGroup {
//         FilledButton { text: qsTr("Reply") }
//         FilledButton { text: qsTr("Forward"); tonal: true }
//         IconButton { icon.name: "archive"; variant: IconButton.FilledTonal; tooltip: qsTr("Archive") }
//     }
//
// The children are any buttons of the style, or any items. Each is as wide as its implicit
// width and keeps its height; the group is as high as its highest child, and its children
// stand at its top, or as verticalAlignment says (Qt.AlignTop, Qt.AlignVCenter,
// Qt.AlignBottom; ButtonGroup.kt:134). What a child says of itself it says by the attached
// type ButtonGroupItem (buttongrouplayout.h): weight, animateWidth, compressionLimit,
// alignment. A child that does not grow gives its neighbors nothing unless it has a
// compressionLimit of its own (ButtonGroup.kt:920).
//
// - Standard: the children are 12 apart (spacing; tokens/ButtonGroupSmallTokens.kt:24-25).
//   A child that is pressed grows by expandedRatio of its width, 0.15 (ButtonGroup.kt:186),
//   and its neighbors give way, no more than their compressionLimit each: the first and the
//   last child take all of it from their one neighbor, a child between two takes half of it
//   from each (ButtonGroup.kt:718-769). The growth comes and goes by the fast spatial spring
//   of the motion scheme (ButtonGroup.kt:138; Theme.motionScheme, and the standard scheme
//   with Theme.Material3 where no scheme is set), and a child that is let go early still
//   grows to three quarters before it goes back (ButtonGroup.kt:1035-1037).
// - connected: the children are 2 apart (tokens/ConnectedButtonGroupSmallTokens.kt:25-26)
//   and have the shapes of a connected group: full corners at the two ends of the group and
//   corners of 8 between the buttons, of 4 while a button is pressed, and a checked button
//   is full all round (ButtonGroup.kt:196-275). A shape goes to the next by the same
//   spring. The buttons do not grow unless a child says so (ButtonGroupItem.animateWidth).
//   The buttons are checkable ones as a rule, FilledButton, OutlinedButton or ElevatedButton with
//   Theme.Material3Expressive, which then have the colors of a toggle button; that only one
//   of them is checked is Qt's autoExclusive or ButtonGroup.group.
// - A group that is given a width shows what fits into it. The rest is in the menu of an
//   indicator at its end, a filled IconButton with the icon more_vert and the tooltip "More
//   options" (ButtonGroup.kt:294-333; English for the app to translate, docs/decisions/0018):
//   an entry for each button that does not fit, which clicks the button
//   (ButtonGroup.kt:1131-1142, 1205-1216), named by its text, else by its Accessible.name,
//   else by its tooltip, as an IconButton is; a button without any of them gets a warning,
//   once. A child that is no button has no entry. The menu closes when other children are
//   left out while it is open, or none.
//   overflowItem is the indicator and menu its menu, both null until they are first needed;
//   visibleCount says how many children are shown.
// - In a mirrored layout (LayoutMirroring) the children begin on the right.
// - forceLayout() places the children at once (wrap/childlayout.h).
//
// Known deviations from the origin: the numbers are not rounded to whole device pixels
// (buttongroupmeasure.h). The way back of a child that is let go begins in the moment it is
// beyond three quarters of its way, where the origin looks once a frame and never in the
// frame of the release. A group whose children are all in the menu is as high as its
// indicator, where the origin's has no height then. The indicator is no wider than what is
// left for it (ButtonGroup.kt:711-713), so it ends with the group; the origin counts its full
// width for the row all the same and moves the whole row by half of what that is too much.
// An entry of the menu has the icon of its button with Theme.Material3Expressive only, as the
// style's MenuItem has icons with that level alone. Not ported:
// horizontalArrangement but for its spacing, a menu entry of an app's own for a child
// (customItem's menuContent), an overflow indicator of an app's own.
ButtonGroupLayout {
    id: root

    // The menu of what does not fit; null until it is first opened
    property Menu menu: null
    // Whether the warning of a button without a name has been given
    property bool warnedOfNoName: false

    // What an entry of the menu calls a button: its text, else its name for assistive
    // technology, else its tooltip, which name an IconButton
    function nameOf(button: T.AbstractButton): string {
        if (button === null)
            return "";
        if (button.text !== "")
            return button.text;
        if (button.Accessible.name !== "")
            return button.Accessible.name;
        const iconButton = button as IconButton;
        return iconButton !== null ? iconButton.tooltip : "";
    }

    function openMenu(): void {
        if (root.menu === null)
            root.menu = menuComponent.createObject(root.overflowItem) as Menu;
        // the entries of the moment, anew for every opening
        while (root.menu.count > 0)
            root.menu.removeItem(root.menu.itemAt(0));
        for (const item of root.overflowedItems) {
            const button = item as T.AbstractButton;
            if (button === null)
                continue;
            if (!root.warnedOfNoName && root.nameOf(button) === "") {
                root.warnedOfNoName = true;
                console.warn("MaterialButtonGroup: a button in the menu of what does not fit has no text, no Accessible.name and no tooltip; its entry is empty");
            }
            root.menu.addItem(entryComponent.createObject(root.menu.contentItem, {
                button: button
            }));
        }
        root.menu.open();
    }

    // ButtonGroupDefaults.HorizontalArrangement and ConnectedSpaceBetween
    // (ButtonGroup.kt:189-193)
    spacing: root.connected ? 2 : 12
    mirrored: root.LayoutMirroring.enabled
    // The entries are those of the moment the menu opened: when other children are left out,
    // or none, it closes
    onOverflowedItemsChanged: {
        if (root.menu !== null && root.menu.visible)
            root.menu.close();
    }
    onOverflowingChanged: {
        if (root.overflowing && root.overflowItem === null)
            root.overflowItem = indicatorComponent.createObject(root);
    }

    // ButtonGroupDefaults.OverflowIndicator (ButtonGroup.kt:294-333)
    Component {
        id: indicatorComponent

        IconButton {
            variant: IconButton.Filled
            icon.name: "more_vert" // Icons.Filled.MoreVert, ButtonGroup.kt:327
            // m3c_button_group_more_options (ButtonGroup.kt:304), also the name of the button
            tooltip: qsTr("More options")
            onClicked: root.openMenu()
        }
    }

    Component {
        id: menuComponent

        // DropdownMenu (ButtonGroup.kt:161-169): under the indicator
        Menu {
            y: parent ? (parent as Item).height : 0
        }
    }

    Component {
        id: entryComponent

        // DropdownMenuItem (ButtonGroup.kt:1133-1141, 1207-1215)
        MenuItem {
            id: entry

            required property T.AbstractButton button

            // a button that is gone leaves an empty entry until the menu opens again
            text: root.nameOf(entry.button)
            // drawn with Material 3 Expressive only (MenuItem.qml)
            icon.name: entry.button?.icon.name ?? ""
            enabled: entry.button !== null && entry.button.enabled
            onTriggered: {
                if (entry.button !== null)
                    entry.button.click();
            }
        }
    }
}
