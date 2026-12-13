// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.13.0,
// https://github.com/flutter/packages): its FloatingActionButton.extended
// (floating_action_button.dart:238) with the Material 3 defaults
// (generated/fab_defaults_m3.g.dart) on its RawMaterialButton (button.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import QtQuick.Templates as T
import Material3

// The button for the main action of a page, which floats above its content: the source's
// FloatingActionButton.extended, an icon with a label, or a label alone.
//
// From Qt: text is the label, icon.name the icon by its name as Icon has it, 24 pixels and
// before the label; enabled, clicked() and pressAndHold() as with every button.
// foregroundColor and backgroundColor are bound to the defaults and an app overrides them
// by assigning. The state layer keeps the color of the defaults, as in the source
// (floating_action_button.dart:526-531). tooltip is the source's tooltip: a Tooltip with
// that message (floating_action_button.dart:622-624), which is the button's description.
//
// It is 56 high on every platform and as wide as its content with the padding: the source
// gives it neither the theme's visual density nor room for more lines
// (generated/fab_defaults_m3.g.dart:21, floating_action_button.dart:599-620). The control is
// the tap target and the background the container; they differ only where the theme pads tap
// targets and a label is so short that the container is narrower than that. In a button that
// is given less width than its content has, the content keeps its size and stands out on both
// sides (_ChildOverflowBox, floating_action_button.dart:682-737).
//
// A disabled button looks like an enabled one, the source says so itself
// (floating_action_button.dart:48-52): the colors stay and so does the elevation, which is
// the one at rest (disabledElevation ?? elevation, :538-542).
//
// Where it stands is the app's. The source's Scaffold puts it at endFloat
// (scaffold.dart:53-54): 16 from the edge at the end and 16 from the bottom
// (floating_action_button_location.dart:523-533, 565-587), each further in by the window's
// inset there. The bottom is the top edge of a bottom bar or of the on-screen keyboard where
// there is one; of the inset only what the bar does not cover is then left, and nothing above
// the keyboard (scaffold.dart:1183-1186, 3413-3417). A fixed SnackBar moves it up to 16 above
// the bar, whose height includes the inset; a floating SnackBar does not move it and is shown
// above it instead (scaffold.dart:1244-1248, 1339-1344). In a page that reaches to the window's
// edges:
//
//     FloatingActionButton {
//         anchors.right: parent.right
//         anchors.bottom: parent.bottom
//         anchors.rightMargin: 16 + parent.SafeArea.margins.right
//         anchors.bottomMargin: 16 + Math.max(parent.SafeArea.margins.bottom, snackBar.height)
//         icon.name: "add"
//         text: qsTr("Create")
//     }
//
// The height of a SnackBar is 0 while it is closed and grows as it enters, so the button rides
// on it. In a mirrored layout Qt puts the button on the left; the inset to add is then the left
// one. In a page that slides, the insets of its own item change on the way and the button with
// them; such a page takes the window's, Window.contentItem.SafeArea, as AppBar does. The Scaffold
// also never makes the button wider than itself (scaffold.dart:1273).
//
// Parts, read-only, for measuring and tests: background is the container, labelItem the
// line of the label and iconItem the square of the icon (null where there is none).
//
// Known deviations from the source: the focused state is the control's visualFocus, the
// focus the keyboard gave, where the source takes any focus (ink_well.dart:1200). Space shows
// the pressed state while it is held; Return and Enter click without a press image, where the
// source's InkWell starts a splash on ActivateIntent (ink_well.dart:924). The ripple is
// StateLayer's on every platform and lies over the highlight of the press, where the source
// paints it below: the two have different colors here, which makes a difference of at most 6
// of 255 inside the ripple.
// Not ported: the regular, the small and the large button, isExtended false and the change to
// it, heroTag, mini, shape, the colors of the states and the elevations as properties, the
// spacing, padding and text style as properties, the theme, clipBehavior,
// FloatingActionButtonLocation and its animator, and the way the Scaffold makes the button
// appear and turn. See also ButtonContainer.qml and ButtonContent.qml.
T.Button {
    id: control

    // The color of the label and the icon (fab_defaults_m3.g.dart:34)
    property color foregroundColor: control.Theme.colorScheme.onPrimaryContainer
    // The fill (fab_defaults_m3.g.dart:36)
    property color backgroundColor: control.Theme.colorScheme.primaryContainer

    // The message of the button's tooltip; empty: no tooltip
    property string tooltip

    // The parts, for measuring and tests
    readonly property Item labelItem: content.labelItem
    readonly property Item iconItem: content.iconItem

    implicitWidth: geometry.implicitWidth
    // extendedSizeConstraints, tight (fab_defaults_m3.g.dart:21)
    implicitHeight: 56
    leftInset: geometry.horizontalInset
    rightInset: geometry.horizontalInset
    leftPadding: geometry.leftPadding
    rightPadding: geometry.rightPadding
    // extendedTextStyle (fab_defaults_m3.g.dart:72)
    font: control.Theme.textTheme.labelLarge.font
    // The keyboard gives the focus, a tap or a click does not, as in the source
    // (button.dart:391-395). So a text field keeps it, and the on-screen keyboard stays. The
    // template takes it on every platform but macOS (Qt 6.11.3:
    // qquickabstractbutton.cpp:101-105).
    focusPolicy: Qt.TabFocus
    // A word still being composed is in a text field's text before clicked()
    // (textfield/composedtext.h)
    onReleased: ComposedText.commit()

    // Return and Enter click it as Space does, which comes from the template: the source's
    // ActivateIntent (flutter 3.47.9: widgets/app.dart:1265-1267, 1346-1348, chosen at
    // 1392-1403)
    Keys.onReturnPressed: control.click()
    Keys.onEnterPressed: control.click()

    ButtonGeometry {
        id: geometry

        control: control
        // extendedPadding: 20, and 16 before an icon (fab_defaults_m3.g.dart:69-70)
        paddingStart: control.icon.name !== "" ? 16 : 20
        paddingEnd: 20
        // RawMaterialButton's own default, which the source leaves (button.dart:70)
        densityAdjustment: Qt.point(0, 0)
    }

    contentItem: ButtonContent {
        id: content

        text: control.text
        font: control.font
        lineHeight: TextLeading.pixelLineHeight(control.font.pixelSize, control.Theme.textTheme.labelLarge.lineHeight)
        // the same while disabled (floating_action_button.dart:518-521, 552-556)
        color: control.foregroundColor
        iconName: control.icon.name
        // iconSize (fab_defaults_m3.g.dart:65)
        iconSize: 24
        // an IconTheme, which is not animated (button.dart:410-411)
        iconColorFades: false
        // extendedIconLabelSpacing (fab_defaults_m3.g.dart:22)
        spacing: 8
        mirrored: control.mirrored
        overflows: true
    }

    // The hover of a mouse, never that of a finger, on every platform; the control's own
    // hovered (and hoverEnabled) is not used. A disabled button has none.
    HoverSensor {
        id: sensor
    }

    // floating_action_button.dart:622-624
    AttachedTooltip {
        target: control
        message: control.tooltip
    }

    background: ButtonContainer {
        control: control
        hovered: sensor.hovered
        // fab_defaults_m3.g.dart:55-57
        radius: 16
        color: control.backgroundColor
        // hoverColor and focusColor (fab_defaults_m3.g.dart:40-42), whatever foregroundColor is
        overlayColor: control.Theme.colorScheme.onPrimaryContainer
        hoverOpacity: 0.08
        focusOpacity: 0.1
        // While pressed the highlight and the ripple have a color each, with their opacity in
        // the alpha: the source gives its button no highlightColor, so it is the theme's
        // (floating_action_button.dart:599-620, ink_well.dart:1076, theme_data.dart:595), and
        // splashColor is onPrimaryContainer at 0.1 (fab_defaults_m3.g.dart:38)
        pressedOverlayColor: control.Theme.dark ? "#40cccccc" : "#66bcbcbc"
        rippleColor: Qt.alpha(control.Theme.colorScheme.onPrimaryContainer, 0.1)
        pressedOpacity: 1
        // elevation, focusElevation and highlightElevation are 6, hoverElevation 8
        // (fab_defaults_m3.g.dart:13-16); a press counts before a hover (button.dart:332-348)
        elevation: sensor.hovered && !control.down ? 8 : 6
        // the theme's shadowColor (button.dart:387, theme_data.dart:563)
        shadowColor: "#000000"
    }
}
