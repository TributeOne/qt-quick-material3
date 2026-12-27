// SPDX-License-Identifier: BSD-3-Clause
// Derived from Material's library for Jetpack Compose, Compose Material 3 1.5.0
// (https://developer.android.com/jetpack/androidx/releases/compose-material3): the
// StandardFloatingActionButton and the VibrantFloatingActionButton of its
// FloatingToolbarDefaults (commonMain/androidx/compose/material3/FloatingToolbar.kt),
// "Copyright 2024 The Android Open Source Project", with the shape of its floating action
// button (commonMain/androidx/compose/material3/FloatingActionButton.kt, "Copyright 2021 The
// Android Open Source Project"; commonMain/androidx/compose/material3/tokens/
// FabBaselineTokens.kt, "Copyright 2024 The Android Open Source Project") and its elevations
// (commonMain/androidx/compose/material3/tokens/ElevationTokens.kt, "Copyright 2021 The
// Android Open Source Project") and the size of its icon
// (commonMain/androidx/compose/material3/Icon.kt, "Copyright 2021 The Android Open Source
// Project") and the content colors of its color scheme
// (commonMain/androidx/compose/material3/ColorScheme.kt, "Copyright 2021 The Android Open
// Source Project"). Used under the Apache License, Version 2.0, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import QtQuick.Templates as T
import Material3

// The floating action button beside a floating toolbar, from Compose Material 3:
// FloatingToolbarDefaults.StandardFloatingActionButton and VibrantFloatingActionButton
// (FloatingToolbar.kt:839-911), one type for the two, which differ in their colors. It is
// what an app gives a HorizontalFloatingToolbar or a VerticalFloatingToolbar as its
// floatingActionButton; the toolbar sets its size, 56 beside an expanded toolbar and 80
// beside a collapsed one, and its place.
//
//     HorizontalFloatingToolbar {
//         floatingActionButton: FloatingToolbarFloatingActionButton {
//             icon.name: "add"
//             text: qsTr("Add")
//             onClicked: ...
//         }
//         ...
//     }
//
// - colors: FloatingToolbarFloatingActionButton.Standard or .Vibrant, the values of a
//   toolbar's colors: backgroundColor is primaryContainer or tertiaryContainer and
//   foregroundColor the content color of that (:844-845, 891-892, 1120-1122, 1137-1139).
//   Beside a toolbar it is the toolbar's colors, so that the standard button stands beside
//   the standard toolbar and the vibrant one beside the vibrant, as the origin's pairs of
//   colors are (:1108-1142); alone it is Standard. Each is a property an app may set.
// - It is no form of the style's FloatingActionButton, which is the original's, with the
//   original's elevations and sizes: this one fills the size it is given (:851, 898) and has
//   the elevation 3, and 6 under the mouse unless it is pressed (:855-861, 902-908;
//   tokens/ElevationTokens.kt:30-34). Its corners are 16 at every size
//   (FloatingActionButton.kt:1013-1014; tokens/FabBaselineTokens.kt:27-28).
// - icon.name is its icon, 24 in its middle (the size of the origin's Icon,
//   Icon.kt:207-219), and text its name for assistive technology, which is not drawn.
// - iconItem is the icon, background the container.
//
// Otherwise than in the origin: the content is an icon and not anything an app composes; the
// shadow is the style's ElevationShadow; a change of the elevation is not animated, where the
// origin's floating action button moves it in durations of its own. Under the mouse it has
// the elevation 6 unless it is pressed, also while it has the focus of the keyboard, as the
// style's FloatingActionButton decides; the origin takes the elevation of the interaction
// that came last, so 3 where the focus came after the mouse (FloatingActionButton.kt:
// 1322-1347, 1384-1391).
T.Button {
    id: control

    // The values of FloatingToolbarLayout.Colors
    enum Colors {
        Standard,
        Vibrant
    }

    // The toolbar it is the button of
    readonly property FloatingToolbarLayout toolbar: control.parent as FloatingToolbarLayout
    property int colors: control.toolbar !== null ? control.toolbar.colors : FloatingToolbarFloatingActionButton.Standard
    // fabContainerColor and fabContentColor of the two sets of colors (:1120-1122,
    // 1137-1139; ColorScheme.kt:1103-1105)
    property color backgroundColor: control.colors === FloatingToolbarFloatingActionButton.Vibrant ? control.Theme.colorScheme.tertiaryContainer : control.Theme.colorScheme.primaryContainer
    property color foregroundColor: control.colors === FloatingToolbarFloatingActionButton.Vibrant ? control.Theme.colorScheme.onTertiaryContainer : control.Theme.colorScheme.onPrimaryContainer

    readonly property Item iconItem: icon

    // FabSizeRange.start, where a toolbar does not size it (:1153;
    // tokens/FabBaselineTokens.kt:30-31)
    implicitWidth: 56
    implicitHeight: 56
    padding: 0
    // The keyboard gives the focus, a tap or a click does not, as with every button of the
    // style
    focusPolicy: Qt.TabFocus
    Accessible.role: Accessible.Button
    Accessible.name: control.text
    onReleased: ComposedText.commit()
    Keys.onReturnPressed: control.click()
    Keys.onEnterPressed: control.click()

    HoverSensor {
        id: sensor
    }

    contentItem: Item {
        Icon {
            id: icon

            x: (control.width - icon.size) / 2
            y: (control.height - icon.size) / 2
            name: control.icon.name
            size: 24
            color: control.foregroundColor
        }
    }

    background: ButtonContainer {
        control: control
        hovered: sensor.hovered
        // FloatingActionButtonDefaults.shape, CornerLarge (FloatingActionButton.kt:1013-1014;
        // tokens/FabBaselineTokens.kt:27-28)
        radius: 16
        color: control.backgroundColor
        overlayColor: control.foregroundColor
        // Level2, and Level3 while hovered; pressed and focused Level2 (:855-861, 902-908)
        elevation: sensor.hovered && !control.down ? 6 : 3
        shadowColor: control.Theme.colorScheme.shadow
    }
}
