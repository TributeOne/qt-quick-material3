// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.13.0,
// https://github.com/flutter/packages): its OutlinedButton (outlined_button.dart:95) with the
// Material 3 defaults (generated/outlined_button_defaults_m3.g.dart) on its
// ButtonStyleButton (button_style_button.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import QtQuick.Templates as T
import Material3

// A button with an outline and without a fill: the source's OutlinedButton, and with
// icon.name its OutlinedButton.icon. The outline is the color scheme's outline, primary
// while the button is focused, and faint while it is disabled, unless sideColor is set.
//
// From Qt: text is the label (the source's child), icon.name the icon of the source's
// icon constructor, by its name as Icon has it, 18 pixels and before the label, or after
// it with iconAlignment; enabled, clicked() and pressAndHold() as with every button. The four paddings are the source's
// padding, bound to its defaults and changed by the visual density; an app may set them.
//
// The control is the tap target and the background the container: where the theme pads
// tap targets (Theme.tapTargetSize) the control is at least Theme.minInteractiveDimension
// high and wide and the container lies in its middle. A button that is given a size has a
// container of that size.
//
// The colors follow the source's styleFrom (outlined_button.dart:212-262): each is bound to
// the default and an app overrides it by assigning. The icon follows foregroundColor, and
// so does the state layer unless overlayColor is set. A backgroundColor without a
// disabledBackgroundColor holds for the disabled button too (outlined_button.dart:249).
// sideColor is the color of styleFrom's side, the outline: bound to the defaults per
// state, and an assigned color holds in every state, focused and disabled included
// (outlined_button.dart:230, 279). The side's width is not ported: the outline is one
// logical pixel wide (flutter: painting/borders.dart:71).
//
// A label too long for the button wraps into lines and the button grows, as in the
// source; elide makes it one line with an ellipsis instead (see ButtonContent.qml).
//
// Parts, read-only, for measuring and tests: background is the container, labelItem the
// lines of the label and iconItem the square of the icon (null where there is none).
// contentItem is the room inside the paddings, in whose middle they stand.
//
// Known deviations from the source: the focused state is the control's visualFocus, the
// focus the keyboard gave, where the source takes any focus (ink_well.dart:1200); there
// a tap gives none, here a click can. Space shows the pressed state while it is held;
// Return and Enter click without a press image, where the source's InkWell starts a
// splash on ActivateIntent (ink_well.dart:924). Not ported: style (ButtonStyle), the themes,
// tooltips, the Expressive defaults. See also ButtonContainer.qml and
// ButtonContent.qml.
T.Button {
    id: control

    // IconAlignment (button_style_button.dart:61-67)
    enum IconAlignment {
        Start,
        End
    }

    // The color of the label and the icon (outlined_button_defaults_m3.g.dart:35)
    property color foregroundColor: control.Theme.colorScheme.primary
    // The fill: none (outlined_button_defaults_m3.g.dart:27)
    property color backgroundColor: "#00000000"
    // outlined_button_defaults_m3.g.dart:33
    property color disabledForegroundColor: Qt.rgba(control.Theme.colorScheme.onSurface.r, control.Theme.colorScheme.onSurface.g, control.Theme.colorScheme.onSurface.b, 0.38)
    // outlined_button.dart:249
    property color disabledBackgroundColor: control.backgroundColor

    // The color of the state layer, styleFrom's overlayColor (outlined_button.dart:252-262):
    // shown at 0.1 while pressed, 0.08 while hovered and 0.1 while focused, whatever its
    // own alpha; a fully transparent color switches the state layer off. Follows
    // foregroundColor.
    property color overlayColor: control.foregroundColor

    // The color of the outline, styleFrom's side (outlined_button.dart:230, 279), bound to
    // the side of the defaults: faint while disabled, primary while focused, else outline
    // (outlined_button_defaults_m3.g.dart:100-109)
    property color sideColor: !control.enabled ? Qt.rgba(control.Theme.colorScheme.onSurface.r, control.Theme.colorScheme.onSurface.g, control.Theme.colorScheme.onSurface.b, 0.12) : control.visualFocus ? control.Theme.colorScheme.primary : control.Theme.colorScheme.outline

    // How a label too long for the button is cut: Text.ElideNone, the default, wraps it
    // into lines and the button grows (the source's Text with its default soft wrap);
    // another value makes it one line with an ellipsis, Text.ElideRight the source's
    // TextOverflow.ellipsis (see ButtonContent.qml)
    property int elide: Text.ElideNone

    // Where the icon stands beside the label, the icon constructor's iconAlignment
    // (outlined_button.dart:140): OutlinedButton.Start, the default, before it, OutlinedButton.End after it
    // (outlined_button.dart:579-589). The paddings stay as they are.
    property int iconAlignment: OutlinedButton.Start

    // The parts, for measuring and tests
    readonly property Item labelItem: content.labelItem
    readonly property Item iconItem: content.iconItem

    implicitWidth: geometry.implicitWidth
    implicitHeight: geometry.implicitHeight
    leftInset: geometry.horizontalInset
    rightInset: geometry.horizontalInset
    topInset: geometry.verticalInset
    bottomInset: geometry.verticalInset
    leftPadding: geometry.leftPadding
    rightPadding: geometry.rightPadding
    topPadding: geometry.topPadding
    bottomPadding: geometry.bottomPadding
    // textStyle (outlined_button_defaults_m3.g.dart:22-23)
    font: control.Theme.textTheme.labelLarge.font
    // The keyboard gives the focus, a tap or a click does not, as in the source
    // (button_style_button.dart:582-590). So a text field keeps it, and the on-screen
    // keyboard stays. The template takes it on every platform but macOS (Qt 6.11.3:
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
        // minimumSize (outlined_button_defaults_m3.g.dart:69-70)
        minimumWidth: 64
        minimumHeight: 40
        // padding: 24 to the left and right, 12 at the text scale 2 and 6 at 3
        // (outlined_button.dart:532-543); with an icon 16, 8 and 4 at the start and 24, 12 and
        // 6 at the end (outlined_button.dart:512-517)
        paddingStart: control.icon.name !== "" ? geometry.scaledPadding(16, 8, 4) : geometry.scaledPadding(24, 12, 6)
        paddingEnd: geometry.scaledPadding(24, 12, 6)
    }

    contentItem: ButtonContent {
        id: content

        text: control.text
        font: control.font
        lineHeight: control.Theme.textTheme.labelLarge.pixelLineHeightFor(control.font.pixelSize)
        // foregroundColor, which the icon follows (button_style_button.dart:424-432)
        color: control.enabled ? control.foregroundColor : control.disabledForegroundColor
        iconName: control.icon.name
        // iconSize (outlined_button_defaults_m3.g.dart:75)
        iconSize: 18
        // Row.spacing (outlined_button.dart:572-577)
        spacing: geometry.iconSpacing
        mirrored: control.mirrored
        iconAtEnd: control.iconAlignment === OutlinedButton.End
        elide: control.elide
    }

    // The hover of a mouse, never that of a finger, on every platform; the control's own
    // hovered (and hoverEnabled) is not used
    HoverSensor {
        id: sensor
    }

    background: ButtonContainer {
        control: control
        hovered: sensor.hovered
        color: control.enabled ? control.backgroundColor : control.disabledBackgroundColor
        // The control's overlayColor, opaque, at the opacities of the defaults
        // (outlined_button_defaults_m3.g.dart:39-51) and of styleFrom
        // (outlined_button.dart:252-262)
        overlayColor: control.overlayColor.a > 0 ? Qt.rgba(control.overlayColor.r, control.overlayColor.g, control.overlayColor.b, 1) : "#00000000"
        pressedOpacity: 0.1
        hoverOpacity: 0.08
        focusOpacity: 0.1
        // side (outlined_button.dart:279)
        outlineColor: control.sideColor
        // no elevation (outlined_button_defaults_m3.g.dart:62)
    }
}
