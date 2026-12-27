// SPDX-License-Identifier: BSD-3-Clause
// Derived from Material's library for Jetpack Compose, Compose Material 3 1.5.0
// (https://developer.android.com/jetpack/androidx/releases/compose-material3): its
// FloatingActionButtonMenuItem (commonMain/androidx/compose/material3/
// FloatingActionButtonMenu.kt), the numbers of its tokens
// (commonMain/androidx/compose/material3/tokens/FabMenuBaselineTokens.kt) and what the
// surface it is made of does with its content and how large its Icon is
// (commonMain/androidx/compose/material3/Surface.kt, Icon.kt). Copyright 2024 The Android Open Source Project. Copyright 2021 The Android
// Open Source Project. Used under the Apache License, Version 2.0, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T
import Material3

// An item of a FloatingActionButtonMenu: a button with an icon and a label, from Compose
// Material 3, whose FloatingActionButtonMenuItem it is (FloatingActionButtonMenu.kt:330-414).
// It is declared in the menu, which places it and lets it come and go (fabmenulayout.h).
//
//     FloatingActionButtonMenuItem {
//         text: qsTr("Reply")
//         icon.name: "reply"
//         onClicked: ...
//     }
//
// - text is the label, in the text style titleMedium (:408), and icon.name the icon, by its
//   name as Icon has it, before the label and 8 from it (:402, 753-754). It is 24 pixels:
//   the origin's icon is its app's, as a rule an Icon, which is that large (Icon.kt:207-219);
//   the origin's code reads no token for it.
// - It is 56 high and at least 56 wide, with 24 before and after its content (:394-398,
//   743-752), and its shape is full (:378; tokens/FabMenuBaselineTokens.kt:51-52). It has no
//   shadow: the origin gives its surface none (:350-381).
// - backgroundColor is the fill, primaryContainer, and foregroundColor the color of the icon
//   and the label, onPrimaryContainer (:336-337); an app overrides them by assigning. The
//   state layer is the foreground color. A disabled item looks like an enabled one: the
//   origin has no disabled one.
// - While the menu makes it narrower than it is, its content keeps its size and stands at
//   the side of the menu's horizontalAlignment, and what does not fit is cut (:384-393).
// - While it comes and goes it fades as one picture (:374): it is drawn into a layer while its
//   opacity is between none and all, and never at rest. layer.enabled is bound for that; an
//   app that binds it otherwise has what it binds.
//
// Parts, read-only, for measuring and tests: background is the container, labelItem the line
// of the label and iconItem the square of the icon (null where there is none).
//
// Known deviations from the origin: the content of a narrower item is cut at the item's box,
// where the origin cuts at its round shape (Surface.kt:564); with a content of 24 high that
// differs by less than 2 pixels at a round end. The tap target is the item, where the origin
// asks none of it (:347-349), which is the same for an item of 56. Not ported: a content
// that is no label and no icon.
T.Button {
    id: control

    // contentColor and containerColor (:336-337)
    property color foregroundColor: control.Theme.colorScheme.onPrimaryContainer
    property color backgroundColor: control.Theme.colorScheme.primaryContainer

    readonly property Item labelItem: content.labelItem
    readonly property Item iconItem: content.iconItem

    // The menu it is in, which says where its content stands (:389-391)
    readonly property FabMenuLayout menu: control.parent as FabMenuLayout
    readonly property int alignment: control.menu !== null ? control.menu.effectiveHorizontalAlignment : control.mirrored ? Qt.AlignLeft : Qt.AlignRight
    // FabMenuItemContentPaddingStart and FabMenuItemContentPaddingEnd (:749-752;
    // tokens/FabMenuBaselineTokens.kt:60-64)
    readonly property real contentPadding: 24

    // sizeIn(minWidth = FabMenuItemMinWidth, minHeight = FabMenuItemHeight) (:394, 743-746;
    // tokens/FabMenuBaselineTokens.kt:48-49)
    implicitWidth: Math.max(56, content.implicitWidth + 2 * control.contentPadding)
    implicitHeight: Math.max(56, content.implicitHeight)
    padding: 0
    // the surface clips its content (:350-381; Surface.kt:564)
    clip: true
    // The origin places the item with a layer of its opacity (:374): the container and what
    // is in it fade as one picture, where the opacity of an item of Qt Quick is that of each
    // of its children, so that the container would show through the icon and the label. Only
    // while the menu lets it come or go: at rest it is drawn as it is, and so its text. The
    // item draws nothing outside its box, which it cuts at, so the layer cuts nothing more.
    layer.enabled: control.opacity > 0 && control.opacity < 1
    // MaterialTheme.typography.titleMedium (:408)
    font: control.Theme.textTheme.titleMedium.font
    // The keyboard gives the focus, a tap or a click does not, as with every button of the
    // style
    focusPolicy: Qt.TabFocus
    // The origin's surface is clickable and has no role (Surface.kt:202-262); a button here
    Accessible.role: Accessible.Button
    onReleased: ComposedText.commit()
    Keys.onReturnPressed: control.click()
    Keys.onEnterPressed: control.click()

    HoverSensor {
        id: sensor
    }

    contentItem: Item {
        // The row at its own width, where the alignment puts it in the item (:384-393)
        ButtonContent {
            id: content

            x: control.contentPadding + (control.alignment === Qt.AlignLeft ? 0 : control.alignment === Qt.AlignHCenter ? (control.width - control.implicitWidth) / 2 : control.width - control.implicitWidth)
            width: control.implicitWidth - 2 * control.contentPadding
            height: parent.height
            text: control.text
            font: control.font
            lineHeight: control.Theme.textTheme.titleMedium.pixelLineHeightFor(control.font.pixelSize)
            color: control.foregroundColor
            iconName: control.icon.name
            // the size of the origin's Icon, which its app puts here (Icon.kt:207-219)
            iconSize: 24
            // FabMenuItemContentSpacingHorizontal (:402, 753-754)
            spacing: 8
            mirrored: control.mirrored
            // one line: the item is as wide as its label
            elide: Text.ElideRight
            overflows: true
        }
    }

    background: ButtonContainer {
        control: control
        hovered: sensor.hovered
        color: control.backgroundColor
        overlayColor: control.foregroundColor
    }
}
