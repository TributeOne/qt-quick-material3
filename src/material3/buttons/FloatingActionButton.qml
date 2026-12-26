// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): its FloatingActionButton in its four forms, the
// unnamed constructor, .small, .large and .extended (floating_action_button.dart:119, 164,
// 207, 251), with the Material 3 defaults
// (generated/fab_defaults_m3.g.dart) on its RawMaterialButton (button.dart), and with the
// Material 3 Expressive defaults (generated/fab_defaults_m3e.g.dart) on its
// ButtonStyleButton (button_style_button.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import QtQuick.Templates as T
import Material3

// The button for the main action of a page, which floats above its content: the source's
// FloatingActionButton. type says which of its four it is, the source's
// _FloatingActionButtonType (floating_action_button.dart:39), which there the constructor
// chooses: FloatingActionButton.Extended, an icon with a label, or a label alone
// (FloatingActionButton.extended), and FloatingActionButton.Regular, .Small and .Large, a
// square with an icon in its middle (the unnamed constructor, FloatingActionButton.small and
// FloatingActionButton.large). The default is Extended, the one form this type had at first,
// where the source's unnamed constructor makes the regular one:
//
//     FloatingActionButton {
//         type: FloatingActionButton.Small
//         icon.name: "add"
//         tooltip: qsTr("Create")
//     }
//
// The regular button is 56 wide and high with corners of 16 and an icon of 24, the small
// one 40 with corners of 12 and an icon of 24, the large one 96 with corners of 28 and an
// icon of 36 (generated/fab_defaults_m3.g.dart:18-20, 45-66), in both levels
// (generated/fab_defaults_m3e.g.dart:89-127). They have no padding and no label: text is
// not shown and makes them no wider (floating_action_button.dart:152, 195, 238), and stays
// the name Qt tells assistive technology; without a text the tooltip is their name, which
// is all such a button says in the source (floating_action_button.dart:543-545), as it
// names an IconButton. A type that is none of the four numbers is the regular button.
// Neither level gives them the theme's visual density (button.dart:70; E:133). The tap
// target is the theme's in both (button.dart:420-437; E:136): where it is padded the small
// button is a control of 48 with its container of 40 in the middle, the only form below the
// minimum (theme_data.dart:170). Colors, state layers, elevations, the shadow and the look
// of a disabled button are those of the extended form in each level, described below.
//
// From Qt: text is the label, icon.name the icon by its name as Icon has it, 24 pixels (36
// in the large button) and before the label; enabled, clicked() and pressAndHold() as with
// every button. foregroundColor and backgroundColor are bound to the defaults and an app
// overrides them by assigning. The state layer keeps the color of the defaults, as in the
// source (floating_action_button.dart:635-640). tooltip is the source's tooltip: a Tooltip
// with that message (floating_action_button.dart:543-545), which is the button's
// description.
//
// The extended button is 56 high on every platform and as wide as its content with the
// padding: the source gives it neither the theme's visual density nor room for more lines
// (generated/fab_defaults_m3.g.dart:21, floating_action_button.dart:708-729). The control is
// the tap target and the background the container; they differ only where the theme pads tap
// targets and a label is so short that the container is narrower than that. In a button that
// is given less width than its content has, the content keeps its size and stands out on both
// sides (_ChildOverflowBox, floating_action_button.dart:934-989).
//
// A disabled button looks like an enabled one, the source says so itself
// (floating_action_button.dart:55-59): the colors stay and so does the elevation, which is
// the one at rest (disabledElevation ?? elevation, :647-651).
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
// With Theme.styleVariant Theme.Material3Expressive the button is what the source builds
// then (floating_action_button.dart:536-541, 553-608): a ButtonStyleButton with the
// Expressive defaults. The references E are lines of generated/fab_defaults_m3e.g.dart.
// - The padding is 16 at the start and at the end, with and without an icon (E:84-87), and
//   the label has the text style titleMedium (E:31-32).
// - The state layer is the foreground color, the app's too, at 0.1 while pressed, 0.08
//   while hovered and 0.1 while focused (E:48-61), and the press has no highlight of the
//   theme under its ripple (button_style_button.dart:594-595). The shadow has the color
//   scheme's shadow color (E:64). The icon's color follows a change over 200 ms as the
//   label's does (button_style_button.dart:578-582).
// - The same as with Material 3: 56 high (E:89-103) at the standard density (E:133), the
//   tap target of the theme (E:136), the icon of 24 (E:105-110) and the gap of 8 (E:28), the
//   rounded rectangle with corners of 16 in every state (E:124-126), the elevation 6 and 8
//   under a mouse, a press counting before a hover (E:71-81), and no look of its own for a
//   disabled button (E:35-45, 75).
// - The regular, the small and the large button have the sizes, the corners and the icons
//   they have with Material 3 (E:89-127) and no padding (E:85).
// The button has no sizeVariant and no shapeVariant: the source's Expressive floating action
// button has neither, its sizes are its four types.
//
// Parts, read-only, for measuring and tests: background is the container, labelItem the
// line of the label and iconItem the square of the icon (null where there is none).
//
// Known deviations from the source: the focused state is the control's visualFocus, the
// focus the keyboard gave, where the source takes any focus (ink_well.dart:1200). Space
// shows the pressed state while it is held; Return and Enter click without a press image,
// where the source's InkWell starts a splash on ActivateIntent (ink_well.dart:924). The
// ripple is StateLayer's on every platform. Not ported: a child that is no icon, isExtended
// false and the change to it, heroTag, mini (the small button by its older name,
// floating_action_button.dart:149-151), shape, the colors of the states and the elevations
// as properties, the spacing, padding and text style as properties, the theme (the level is
// Theme.styleVariant, not that of a FloatingActionButtonTheme), clipBehavior,
// FloatingActionButtonLocation and its animator, and the way the Scaffold makes the button
// appear and turn. See also ButtonContainer.qml and ButtonContent.qml.
T.Button {
    id: control

    // The source's _FloatingActionButtonType, in its order (floating_action_button.dart:39)
    enum Type {
        Regular,
        Small,
        Large,
        Extended
    }

    // The color of the label and the icon (fab_defaults_m3.g.dart:34)
    property color foregroundColor: control.Theme.colorScheme.onPrimaryContainer
    // The fill (fab_defaults_m3.g.dart:36)
    property color backgroundColor: control.Theme.colorScheme.primaryContainer

    // Which of the four it is: see above
    property int type: FloatingActionButton.Extended

    // The message of the button's tooltip; empty: no tooltip
    property string tooltip

    // The parts, for measuring and tests
    readonly property Item labelItem: content.labelItem
    readonly property Item iconItem: content.iconItem

    // The tooltip names a square button without a text (see above); the extended button
    // has its label, as the template gives it
    Accessible.name: control.text !== "" || control.type === FloatingActionButton.Extended ? control.text : control.tooltip

    implicitWidth: geometry.implicitWidth
    // extendedSizeConstraints, tight (fab_defaults_m3.g.dart:21); the others are squares
    // inside the tap target
    implicitHeight: geometry.extended ? 56 : geometry.implicitHeight
    leftInset: geometry.horizontalInset
    rightInset: geometry.horizontalInset
    topInset: geometry.extended ? 0 : geometry.verticalInset
    bottomInset: geometry.extended ? 0 : geometry.verticalInset
    leftPadding: geometry.leftPadding
    rightPadding: geometry.rightPadding
    // extendedTextStyle (fab_defaults_m3.g.dart:72); Expressive: textStyle (E:31-32)
    font: geometry.expressive ? control.Theme.textTheme.titleMedium.font : control.Theme.textTheme.labelLarge.font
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

        // floating_action_button.dart:562, 675-686
        readonly property bool extended: control.type === FloatingActionButton.Extended
        // sizeConstraints, smallSizeConstraints and largeSizeConstraints, tight
        // (fab_defaults_m3.g.dart:18-20); Expressive: minimumSize and maximumSize (E:89-102)
        readonly property real side: geometry.extended ? 0 : control.type === FloatingActionButton.Small ? 40 : control.type === FloatingActionButton.Large ? 96 : 56

        control: control
        minimumWidth: geometry.side
        minimumHeight: geometry.side
        // floating_action_button.dart:536-538
        expressive: control.Theme.styleVariant === Theme.Material3Expressive
        // tapTargetSize: the theme's in both levels (button.dart:420-437; E:136), where
        // the other buttons of the Expressive level have a padded one
        padded: control.Theme.tapTargetSize === Theme.Padded
        // extendedPadding: 20, and 16 before an icon (fab_defaults_m3.g.dart:69-70);
        // Expressive: padding, 16 at both ends (E:84-87). The others have none: the padding
        // is around the extended button's row only (floating_action_button.dart:689-705,
        // button.dart:69; E:85)
        paddingStart: !geometry.extended ? 0 : geometry.expressive || control.icon.name !== "" ? 16 : 20
        paddingEnd: !geometry.extended ? 0 : geometry.expressive ? 16 : 20
        // RawMaterialButton's own default, which the source leaves (button.dart:70);
        // Expressive: VisualDensity.standard (E:133)
        densityAdjustment: Qt.point(0, 0)
    }

    contentItem: ButtonContent {
        id: content

        // _extendedLabel, null but in the extended button (floating_action_button.dart:152,
        // 195, 238, 287)
        text: geometry.extended ? control.text : ""
        font: control.font
        lineHeight: (geometry.expressive ? control.Theme.textTheme.titleMedium : control.Theme.textTheme.labelLarge).pixelLineHeightFor(control.font.pixelSize)
        // the same while disabled (floating_action_button.dart:627-630, 661-665)
        color: control.foregroundColor
        iconName: control.icon.name
        // iconSize: 36 in the large button (fab_defaults_m3.g.dart:61-66; E:105-110)
        iconSize: control.type === FloatingActionButton.Large ? 36 : 24
        // an IconTheme, which is not animated (button.dart:410-411); Expressive: an
        // AnimatedTheme (button_style_button.dart:578-582)
        iconColorFades: geometry.expressive
        // extendedIconLabelSpacing (fab_defaults_m3.g.dart:22; E:28)
        spacing: 8
        mirrored: control.mirrored
        overflows: true
    }

    // The hover of a mouse, never that of a finger, on every platform; the control's own
    // hovered (and hoverEnabled) is not used. A disabled button has none.
    HoverSensor {
        id: sensor
    }

    // floating_action_button.dart:543-545
    AttachedTooltip {
        target: control
        message: control.tooltip
    }

    background: ButtonContainer {
        control: control
        hovered: sensor.hovered
        // 16, small 12, large 28 (fab_defaults_m3.g.dart:45-58); the same with Expressive, in
        // every state (E:113-127)
        radius: control.type === FloatingActionButton.Small ? 12 : control.type === FloatingActionButton.Large ? 28 : 16
        color: control.backgroundColor
        // hoverColor and focusColor (fab_defaults_m3.g.dart:40-42), whatever foregroundColor
        // is. Expressive: the foreground color, the app's too, with its alpha replaced
        // whatever it is, none included (E:50-59)
        overlayColor: geometry.expressive ? Qt.rgba(control.foregroundColor.r, control.foregroundColor.g, control.foregroundColor.b, 1) : control.Theme.colorScheme.onPrimaryContainer
        hoverOpacity: 0.08
        focusOpacity: 0.1
        // While pressed the highlight and the ripple have a color each, with their opacity in
        // the alpha: the source gives its button no highlightColor, so it is the theme's
        // (floating_action_button.dart:708-729, ink_well.dart:1076, theme_data.dart:597), and
        // splashColor is onPrimaryContainer at 0.1 (fab_defaults_m3.g.dart:38). Expressive:
        // no highlight (button_style_button.dart:595), and the ripple in the color above at
        // 0.1 (E:51-53)
        pressedOverlayColor: geometry.expressive ? overlayColor : control.Theme.dark ? "#40cccccc" : "#66bcbcbc"
        rippleColor: geometry.expressive ? overlayColor : Qt.alpha(control.Theme.colorScheme.onPrimaryContainer, 0.1)
        pressedOpacity: geometry.expressive ? 0.1 : 1
        // elevation, focusElevation and highlightElevation are 6, hoverElevation 8
        // (fab_defaults_m3.g.dart:13-16); a press counts before a hover (button.dart:332-348).
        // Expressive: the same numbers in the same order (E:71-81)
        elevation: sensor.hovered && !control.down ? 8 : 6
        // the theme's shadowColor (button.dart:387, theme_data.dart:565); Expressive: the
        // color scheme's (E:64)
        shadowColor: geometry.expressive ? control.Theme.colorScheme.shadow : "#000000"
    }
}
