// SPDX-License-Identifier: BSD-3-Clause
// Derived from Material's library for Jetpack Compose, Compose Material 3 1.5.0
// (https://developer.android.com/jetpack/androidx/releases/compose-material3): its
// SplitButtonLayout and the buttons of its SplitButtonDefaults
// (commonMain/androidx/compose/material3/SplitButton.kt). Copyright 2024 The Android Open
// Source Project. Used under the Apache License, Version 2.0, see THIRD_PARTY_NOTICES.md. The
// Qt integration and all changes are part of this project (BSD-3-Clause, see LICENSE).

pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T
import Material3

// A button with a second, smaller button at its end: the split button of Material 3
// Expressive, from Compose Material 3, whose SplitButtonLayout with a leading and a trailing
// button of SplitButtonDefaults it is (SplitButton.kt:120-201, 681-1313). The original, the
// Material library of Flutter, has none. It is the same in both levels of the style, since
// an app chooses it by name.
//
//     SplitButton {
//         text: qsTr("Send")
//         iconName: "send"
//         trailingIconName: "keyboard_arrow_down"
//         trailingText: qsTr("More ways to send")
//         checkable: true
//         onClicked: ...
//         onCheckedChanged: menu.visible = checked
//     }
//
// - text and iconName are the label and the icon of the leading button, which the origin
//   has as its content; clicked() is its click.
// - trailingIconName is the icon of the trailing button, by its name as Icon has it, and
//   trailingText its name for assistive technology, which is not drawn; trailingClicked() is
//   its click. The origin's is given its content by the app, as a rule an arrow down.
// - checkable makes the trailing button the origin's one with checked and onCheckedChange
//   (SplitButton.kt:872): a click checks it, and checked it is a circle with a layer of its
//   content color over it. The origin turns nothing round; an app that wants the arrow turned
//   gives another icon while checked.
// - variant: SplitButton.Filled, Tonal, Elevated or Outlined, the origin's four pairs of
//   buttons (SplitButton.kt:681, 761, 993, 1053, 1110, 1170, 1227, 1287).
// - sizeVariant, a value of ButtonSizeVariant: the height, the paddings, the icons, the text
//   style and the inner corners of a size, which the origin's app gives one by one with the
//   functions of SplitButtonDefaults for a height (SplitButton.kt:509-650); 40 high by
//   default.
// - spacing: between the two, 2 (SplitButton.kt:212).
// - The two are as high as the higher one and stand side by side from the start, the
//   trailing one at its own width and the leading one at its own or, in a SplitButton that is
//   narrower, at what is left (SplitButton.kt:146-199). The whole is at least 48 high and the
//   buttons lie in its middle (SplitButton.kt:145); each button takes the taps on itself.
// - The shapes: full corners outside, and between the two corners of 4, 4, 4, 8 and 12 by
//   the size, which are 8, 12, 12, 20 and 20 on the button that is pressed. They go from one
//   to the next by the default effects spring of Theme.motionScheme (SplitButton.kt:697, 777,
//   889; splitbuttonshape.h).
//
// Parts, read-only, for measuring and tests: leadingItem and trailingItem, the two buttons,
// each with its container as background; labelItem and leadingIconItem, the label and the
// icon of the leading button; trailingIconItem; checkedLayerItem, the layer of the checked
// trailing button (null until it is first checked).
//
// Known deviations from the origin: see SplitButtonPart.qml. The content of the two buttons
// is a label and icons, not any item. Not ported: the shapes, colors, elevation, border and
// paddings as arguments of each button.
Item {
    id: root

    // The origin's four pairs of buttons
    enum Variant {
        Filled,
        Tonal,
        Elevated,
        Outlined
    }

    property int variant: SplitButton.Filled
    property int sizeVariant: ButtonSizeVariant.Small
    property string text
    property string iconName
    property string trailingIconName
    property string trailingText
    property alias checkable: trailing.checkable
    property alias checked: trailing.checked
    // SplitButtonDefaults.Spacing (SplitButton.kt:212)
    property real spacing: 2

    readonly property Item leadingItem: leading
    readonly property Item trailingItem: trailing
    readonly property Item labelItem: leading.labelItem
    readonly property Item leadingIconItem: leading.iconItem
    readonly property Item trailingIconItem: trailing.iconItem
    readonly property Item checkedLayerItem: trailing.checkedLayerItem
    // Whether a shape is on its way, for the tests
    readonly property bool moving: leading.moving || trailing.moving

    // Both as high as the higher one (SplitButton.kt:157-159)
    readonly property real partHeight: Math.max(leading.implicitHeight, trailing.implicitHeight)
    readonly property bool mirrored: root.LayoutMirroring.enabled

    signal clicked
    signal trailingClicked

    implicitWidth: leading.implicitWidth + root.spacing + trailing.implicitWidth
    // minimumInteractiveComponentSize (SplitButton.kt:145)
    implicitHeight: Math.max(root.Theme.minInteractiveDimension, root.partHeight)

    SplitButtonPart {
        id: leading

        variant: root.variant
        sizeVariant: root.sizeVariant
        text: root.text
        icon.name: root.iconName
        LayoutMirroring.enabled: root.mirrored
        // what the trailing button leaves, and no more than it asks for (SplitButton.kt:173-179)
        width: Math.max(0, Math.min(leading.implicitWidth, root.width - trailing.width - root.spacing))
        height: root.partHeight
        x: root.mirrored ? root.width - leading.width : 0
        y: (root.height - root.partHeight) / 2
        onClicked: root.clicked()
    }

    SplitButtonPart {
        id: trailing

        trailing: true
        variant: root.variant
        sizeVariant: root.sizeVariant
        icon.name: root.trailingIconName
        description: root.trailingText
        LayoutMirroring.enabled: root.mirrored
        // measured first, with the width of the whole as its most (SplitButton.kt:161-171)
        width: Math.min(trailing.implicitWidth, Math.max(0, root.width))
        height: root.partHeight
        x: root.mirrored ? root.width - leading.width - root.spacing - trailing.width : leading.width + root.spacing
        y: (root.height - root.partHeight) / 2
        onClicked: root.trailingClicked()
    }
}
