// SPDX-License-Identifier: BSD-3-Clause
// Derived from Material's library for Jetpack Compose, Compose Material 3 1.5.0
// (https://developer.android.com/jetpack/androidx/releases/compose-material3): its
// ToggleFloatingActionButton with its defaults
// (commonMain/androidx/compose/material3/FloatingActionButtonMenu.kt) and the numbers of its
// tokens (commonMain/androidx/compose/material3/tokens/FabBaselineTokens.kt,
// FabMediumTokens.kt, FabLargeTokens.kt, FabMenuBaselineTokens.kt,
// FabPrimaryContainerTokens.kt, ElevationTokens.kt). Copyright 2024 The Android Open Source
// Project. Copyright 2021 The Android Open Source Project. Used under the Apache License,
// Version 2.0, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of
// this project (BSD-3-Clause, see LICENSE).

pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T
import Material3

// The button that opens and closes a FloatingActionButtonMenu: the toggle floating action
// button of Material 3 Expressive, from Compose Material 3, whose ToggleFloatingActionButton
// it is (FloatingActionButtonMenu.kt:444-575). The original, the Material library of
// Flutter, has none. It is a type of its own and no form of FloatingActionButton, which is
// the original's: the origin builds it of a box of its own, with other colors, no change of
// its elevation and a size that moves (docs/decisions/0025). It is the same in both levels
// of the style, since an app chooses it by name.
//
//     ToggleFloatingActionButton {
//         id: fab
//
//         icon.name: "add"
//         checkedIconName: "close"
//         text: qsTr("Toggle menu")
//     }
//
// - checked: a click checks it and unchecks it, as the template's checkable button does;
//   the origin tells its app of the click and is given the state (:446-447). A menu binds
//   its expanded to it.
// - checkedProgress, read-only: 0 while it is not checked, 1 while it is, and on its way
//   between them by the fast spatial spring of the motion scheme (:456-461; Theme.motionScheme,
//   and the standard scheme with Theme.Material3 where no scheme is set). It is kept in no
//   range: a spring that goes beyond its end takes the size, the corners and the icon with
//   it, as in the origin (:584-624). A new state on the way bends the motion without a stop.
// - sizeVariant: ToggleFloatingActionButton.Baseline, 56 wide and high with corners of 16
//   and an icon of 24, .Medium, 80 with corners of 20 and an icon of 28, or .Large, 96 with
//   corners of 28 and an icon of 36 (:713-729; containerSize(), containerSizeMedium() and
//   containerSizeLarge() with their corners and icons, :591-626). Checked, each is a circle
//   of 56 with an icon of 20 (:730-734; tokens/FabMenuBaselineTokens.kt:30-31, 39-40).
// - The control keeps the size of the unchecked button, and the container stands in it where
//   contentAlignment says, at the top and the end by default (:450, 517-518): Qt.AlignLeft is
//   the start and Qt.AlignRight the end, turned round in a mirrored layout, with
//   Qt.AlignHCenter, Qt.AlignTop, Qt.AlignVCenter and Qt.AlignBottom. A container that is
//   larger than the control, as a spring makes it on its way back, lies in the control's
//   middle (compose ui 1.12.0: layout/Placeable.kt:76-89). Only the container takes a press
//   (:548-553).
// - backgroundColor and checkedBackgroundColor: the fill, primaryContainer and primary
//   (:580-584); foregroundColor and checkedForegroundColor: the icon, onPrimaryContainer and
//   onPrimary (:611-615). Each pair is mixed by the progress.
// - icon.name is the icon, by its name as Icon has it, and checkedIconName the one it shows
//   beyond half of the progress, as the origin says its content typically does (:439-440);
//   without one the icon stays. The icon stands in the middle of the container (:557-562).
// - text is not shown: it is the name of the button for assistive technology, where the
//   origin's app describes its content.
// - The shadow is that of the elevation 6 in every state (:537, 735-736;
//   tokens/FabPrimaryContainerTokens.kt:25-26). A disabled button looks like an enabled one:
//   the origin has no disabled one.
//
// Parts, read-only, for measuring and tests: background is the container, iconItem the
// square of the icon.
//
// For assistive technology it is a button that is checked or not, told as TellsChecked
// tells it; the origin's is a toggleable without a role (:548-553).
//
// Known deviations from the origin: no number is rounded to whole device pixels (:556,
// 643). A way begins at the click, where the origin's begins with the frame after it. The
// colors are mixed channel by channel, as the original mixes colors, where Compose goes
// through the Oklab color space. The state layer is onSurface, the content color of a page:
// the origin's ripple takes the content color around the button, which the button does not
// set (:552). The ripple is StateLayer's and has the container's shape, where the origin's is
// a circle around the unchecked container (:520-526). The progress rests when the spring is
// nearer than a thousandth to its end (spring/springcontroller.h), where the origin's rests
// at its estimated duration. Not ported: a content that is no icon, the size, the corners
// and the colors as functions of the progress. The origin's function that is given its
// progress is private in this version (:504-516) and so nothing to port.
T.Button {
    id: control

    // containerSize(), containerSizeMedium(), containerSizeLarge() (:591-595)
    enum SizeVariant {
        Baseline,
        Medium,
        Large
    }

    property int sizeVariant: ToggleFloatingActionButton.Baseline
    // containerColor(initialColor, finalColor) (:580-584)
    property color backgroundColor: control.Theme.colorScheme.primaryContainer
    property color checkedBackgroundColor: control.Theme.colorScheme.primary
    // iconColor(initialColor, finalColor) (:611-615)
    property color foregroundColor: control.Theme.colorScheme.onPrimaryContainer
    property color checkedForegroundColor: control.Theme.colorScheme.onPrimary
    // The icon beyond half of the progress; empty: icon.name (:439-440)
    property string checkedIconName
    // contentAlignment (:450)
    property int contentAlignment: Qt.AlignTop | Qt.AlignRight

    readonly property real checkedProgress: motion.progress
    // Whether the progress is on its way, for the tests
    readonly property bool moving: motion.running
    readonly property Item iconItem: icon

    // FabInitialSize, FabMediumInitialSize, FabLargeInitialSize (:713-714, 719-720, 725-726;
    // tokens/FabBaselineTokens.kt:24-25, tokens/FabMediumTokens.kt:24-25,
    // tokens/FabLargeTokens.kt:24-25)
    readonly property real initialSize: control.sizeVariant === ToggleFloatingActionButton.Large ? 96 : control.sizeVariant === ToggleFloatingActionButton.Medium ? 80 : 56
    // FabInitialCornerRadius, FabMediumInitialCornerRadius, FabLargeInitialCornerRadius
    // (:715-716, 721-722, 727-728)
    readonly property real initialCornerRadius: control.sizeVariant === ToggleFloatingActionButton.Large ? 28 : control.sizeVariant === ToggleFloatingActionButton.Medium ? 20 : 16
    // FabInitialIconSize, FabMediumInitialIconSize, FabLargeInitialIconSize (:717-718,
    // 723-724, 729; tokens/FabBaselineTokens.kt:33-34, tokens/FabMediumTokens.kt:32-33)
    readonly property real initialIconSize: control.sizeVariant === ToggleFloatingActionButton.Large ? 36 : control.sizeVariant === ToggleFloatingActionButton.Medium ? 28 : 24
    // FabFinalSize, FabFinalCornerRadius and FabFinalIconSize (:730-734;
    // tokens/FabMenuBaselineTokens.kt:30-31, 39-40), each by the progress (:586-589,
    // 597-600, 617-620)
    readonly property real containerSize: control.mix(control.initialSize, 56, control.checkedProgress)
    readonly property real containerCornerRadius: control.mix(control.initialCornerRadius, 56 / 2, control.checkedProgress)
    readonly property real iconSize: control.mix(control.initialIconSize, 20, control.checkedProgress)
    // Where the container lies in the control (:517-518)
    readonly property bool atStart: (control.contentAlignment & Qt.AlignLeft) !== 0
    // A container that is larger than the control lies in its middle: the origin measures it
    // with the control's size as its most, and what is larger than that is placed by half of
    // what it is too large (compose ui 1.12.0: layout/Placeable.kt:76-89)
    readonly property real containerX: control.containerSize > control.width || (control.contentAlignment & Qt.AlignHCenter) !== 0 ? (control.width - control.containerSize) / 2 : control.atStart !== control.mirrored ? 0 : control.width - control.containerSize
    readonly property real containerY: control.containerSize > control.height || (control.contentAlignment & Qt.AlignVCenter) !== 0 ? (control.height - control.containerSize) / 2 : (control.contentAlignment & Qt.AlignBottom) !== 0 ? control.height - control.containerSize : 0

    // lerp (:588, 599, 619)
    function mix(from: real, to: real, progress: real): real {
        return from + (to - from) * progress;
    }

    // The color between two by the progress, each channel by itself and kept in its range
    function mixColor(from: color, to: color, progress: real): color {
        return Qt.rgba(Math.max(0, Math.min(1, control.mix(from.r, to.r, progress))), Math.max(0, Math.min(1, control.mix(from.g, to.g, progress))), Math.max(0, Math.min(1, control.mix(from.b, to.b, progress))), Math.max(0, Math.min(1, control.mix(from.a, to.a, progress))));
    }

    // Modifier.size(initialSize) (:517-518)
    implicitWidth: control.initialSize
    implicitHeight: control.initialSize
    leftInset: control.containerX
    topInset: control.containerY
    rightInset: control.width - control.containerX - control.containerSize
    bottomInset: control.height - control.containerY - control.containerSize
    padding: 0
    checkable: true
    // toggleable is on the container (:548-553)
    containmentMask: control.background
    // The keyboard gives the focus, a tap or a click does not, as with every button of the
    // style
    focusPolicy: Qt.TabFocus
    Accessible.role: Accessible.Button
    Accessible.selected: control.checked
    // checkable is not bound: the template writes its own over it when the control is made
    // and whenever assistive technology is switched on, and each time TellsChecked writes
    // what the platform is told (keep(), below), also when that changes
    Accessible.checked: tellsChecked.checked
    Accessible.onCheckableChanged: tellsChecked.keep(control.checked)
    Accessible.onCheckedChanged: tellsChecked.keep(control.checked)
    onReleased: ComposedText.commit()
    // Return and Enter click it as Space does, which comes from the template
    Keys.onReturnPressed: control.click()
    Keys.onEnterPressed: control.click()

    ToggleFabMotion {
        id: motion

        checked: control.checked
    }

    TellsChecked {
        id: tellsChecked

        control: control
        selected: control.checked
    }

    HoverSensor {
        id: sensor
    }

    contentItem: Item {
        // animateIcon (:637-655), in the middle of the container (:557-562)
        Icon {
            id: icon

            x: control.containerX + (control.containerSize - control.iconSize) / 2
            y: control.containerY + (control.containerSize - control.iconSize) / 2
            name: control.checkedIconName !== "" && control.checkedProgress > 0.5 ? control.checkedIconName : control.icon.name
            size: control.iconSize
            color: control.mixColor(control.foregroundColor, control.checkedForegroundColor, control.checkedProgress)
        }
    }

    background: ButtonContainer {
        control: control
        hovered: sensor.hovered
        // CornerRadius(containerCornerRadius(checkedProgress())) (:527-533, 541-546), no more
        // than half the side, as a rounded rectangle is drawn
        radius: Math.max(0, Math.min(control.containerCornerRadius, control.containerSize / 2))
        color: control.mixColor(control.backgroundColor, control.checkedBackgroundColor, control.checkedProgress)
        overlayColor: control.Theme.colorScheme.onSurface
        // FabShadowElevation (:537, 735-736; tokens/FabPrimaryContainerTokens.kt:25-26,
        // tokens/ElevationTokens.kt:33-34)
        elevation: 6
        shadowColor: control.Theme.colorScheme.shadow
    }
}
