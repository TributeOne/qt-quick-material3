// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): its OutlinedButton (outlined_button.dart:95) with the
// Material 3 defaults (generated/outlined_button_defaults_m3.g.dart) and the Material 3
// Expressive defaults (generated/outlined_button_defaults_m3e.g.dart) on its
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
// (outlined_button.dart:230, 279). The side's width is not the app's to set: the outline is
// one logical pixel wide (flutter: painting/borders.dart:71), and with Expressive as wide as
// the size variant says.
//
// A label too long for the button wraps into lines and the button grows, as in the
// source; elide makes it one line with an ellipsis instead (see ButtonContent.qml).
//
// With Theme.styleVariant Theme.Material3Expressive the button has the source's Expressive
// defaults, chosen as there (outlined_button.dart:467-479). The references O are lines of
// generated/outlined_button_defaults_m3e.g.dart; what it shares with the other label buttons
// is in ExpressiveLabelButton (expressivelabelbutton.h).
// - sizeVariant, a value of ButtonSizeVariant, gives the minimum height, the padding at the
//   left and the right (the same with an icon, none above and below, and not scaled with the
//   text), the icon's size, the gap, the text style and the width of the outline;
//   shapeVariant, a value of ButtonShapeVariant, the shape at rest. Both are the source's
//   ButtonStyle.sizeVariant and shapeVariant (button_style.dart:496, 521) and have no effect
//   with Theme.Material3.
// - The density is the standard one and the tap target padded, whatever the theme has
//   (O:374, 377).
// - The label and the icon are onSurfaceVariant and the outline is outlineVariant, in every
//   state, focused and disabled too (O:74-113, 199-239).
// - checkable and checked are the source's isSelected (button_style_button.dart:176), as
//   with an IconButton: a button that is not checkable is a plain button (isSelected: null),
//   a checkable one is a toggle button (outlined_button.dart:478). Selected, it has a fill and
//   no outline (O:64-66, 201-203). A click selects it, which Qt's template does; the source
//   leaves that to the app. With Theme.Material3 a checkable button looks like a plain one
//   and is what Qt Quick Controls makes of it for assistive technology; with
//   Theme.Material3Expressive it is a button that is selected or not (ButtonToggle.qml).
// - The shape follows the state: pressed a rounded rectangle, selected the shape the other
//   variant has at rest (O:293-369). The container goes from one to the next over 200 ms
//   (ButtonContainer.qml).
//
// Parts, read-only, for measuring and tests: background is the container, labelItem the
// lines of the label and iconItem the square of the icon (null where there is none).
// contentItem is the room inside the paddings, in whose middle they stand.
//
// Known deviations from the source: the focused state is the control's visualFocus, the
// focus the keyboard gave, where the source takes any focus (ink_well.dart:1200); there
// a tap gives none, here a click can. Space shows the pressed state while it is held;
// Return and Enter click without a press image, where the source's InkWell starts a
// splash on ActivateIntent (ink_well.dart:924). The source also holds the pressed state for
// 100 ms then (ink_well.dart:902, 920-937), for Space as for Return and Enter, so its
// Expressive button goes towards the pressed shape for 100 ms and back; here Return and
// Enter show no pressed shape, and Space shows it for as long as it is held.
// That the app gave a backgroundColor is seen by
// its difference from the default of the state: an app that assigns the default's own color
// to a selected Expressive button has the default's disabled fill, where the source has the
// app's then (outlined_button.dart:245-251). The outline of a toggle button that is selected
// or deselected comes and goes by its color, at its full width, where the source also lets
// the width grow and shrink (ButtonContainer.qml). Not ported: style (ButtonStyle), the themes (the level is
// Theme.styleVariant, not that of an OutlinedButtonTheme), tooltips. See also
// ButtonContainer.qml and ButtonContent.qml.
T.Button {
    id: control

    // IconAlignment (button_style_button.dart:61-67)
    enum IconAlignment {
        Start,
        End
    }

    // ButtonStyle.sizeVariant and shapeVariant (button_style.dart:496, 521), values of
    // ButtonSizeVariant and ButtonShapeVariant; the defaults are those of the Expressive
    // defaults (O:31, 34). Only with Theme.Material3Expressive.
    property int sizeVariant: ButtonSizeVariant.Small
    property int shapeVariant: ButtonShapeVariant.Round

    // The color of the label and the icon (outlined_button_defaults_m3.g.dart:35).
    // Expressive: onSurfaceVariant, of the selected toggle button onInverseSurface (O:89,
    // 101, 112)
    property color foregroundColor: !geometry.expressive ? control.Theme.colorScheme.primary : control.checkable && control.checked ? control.Theme.colorScheme.onInverseSurface : control.Theme.colorScheme.onSurfaceVariant
    // The fill: none (outlined_button_defaults_m3.g.dart:27). Expressive: of the selected
    // toggle button inverseSurface (O:64-66), else none (O:68, 70)
    property color backgroundColor: geometry.expressive && control.checkable && control.checked ? control.Theme.colorScheme.inverseSurface : "#00000000"
    // outlined_button_defaults_m3.g.dart:33; the same with Expressive (O:77)
    property color disabledForegroundColor: Qt.rgba(control.Theme.colorScheme.onSurface.r, control.Theme.colorScheme.onSurface.g, control.Theme.colorScheme.onSurface.b, 0.38)
    // outlined_button.dart:249. Expressive: of the selected toggle button onSurface at 0.1
    // where the fill is the default's (O:59-61), else as above (O:62)
    property color disabledBackgroundColor: geometry.expressive && control.checkable && control.checked && Qt.colorEqual(control.backgroundColor, control.Theme.colorScheme.inverseSurface) ? Qt.rgba(control.Theme.colorScheme.onSurface.r, control.Theme.colorScheme.onSurface.g, control.Theme.colorScheme.onSurface.b, 0.1) : control.backgroundColor

    // The color of the state layer, styleFrom's overlayColor (outlined_button.dart:252-262):
    // shown at 0.1 while pressed, 0.08 while hovered and 0.1 while focused, whatever its
    // own alpha; a fully transparent color switches the state layer off. Follows
    // foregroundColor.
    property color overlayColor: control.foregroundColor

    // The color of the outline, styleFrom's side (outlined_button.dart:230, 279), bound to
    // the side of the defaults: faint while disabled, primary while focused, else outline
    // (outlined_button_defaults_m3.g.dart:100-109). Expressive: outlineVariant in every
    // state (O:211-238), none for the selected toggle button (O:201-203)
    property color sideColor: geometry.expressive ? (control.checkable && control.checked ? "#00000000" : control.Theme.colorScheme.outlineVariant) : !control.enabled ? Qt.rgba(control.Theme.colorScheme.onSurface.r, control.Theme.colorScheme.onSurface.g, control.Theme.colorScheme.onSurface.b, 0.12) : control.visualFocus ? control.Theme.colorScheme.primary : control.Theme.colorScheme.outline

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
    // textStyle (outlined_button_defaults_m3.g.dart:22-23); Expressive: by the size (O:46-53)
    font: geometry.expressive ? ExpressiveLabelButton.textStyle(control.Theme.textTheme, control.sizeVariant).font : control.Theme.textTheme.labelLarge.font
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
        // outlined_button.dart:467-469
        expressive: control.Theme.styleVariant === Theme.Material3Expressive
        // minimumSize (outlined_button_defaults_m3.g.dart:69-70); Expressive: 64 wide too,
        // the height by the size (O:187-193)
        minimumWidth: 64
        minimumHeight: geometry.expressive ? ExpressiveLabelButton.minimumHeight(control.sizeVariant) : 40
        // padding: 24 to the left and right, 12 at the text scale 2 and 6 at 3
        // (outlined_button.dart:532-543); with an icon 16, 8 and 4 at the start and 24, 12 and
        // 6 at the end (outlined_button.dart:512-517). Expressive: by the size, the same with
        // an icon and at every text scale (O:177-184, outlined_button.dart:476-477)
        paddingStart: geometry.expressive ? ExpressiveLabelButton.horizontalPadding(control.sizeVariant) : control.icon.name !== "" ? geometry.scaledPadding(16, 8, 4) : geometry.scaledPadding(24, 12, 6)
        paddingEnd: geometry.expressive ? ExpressiveLabelButton.horizontalPadding(control.sizeVariant) : geometry.scaledPadding(24, 12, 6)
    }

    contentItem: ButtonContent {
        id: content

        text: control.text
        font: control.font
        lineHeight: (geometry.expressive ? ExpressiveLabelButton.textStyle(control.Theme.textTheme, control.sizeVariant) : control.Theme.textTheme.labelLarge).pixelLineHeightFor(control.font.pixelSize)
        // foregroundColor, which the icon follows (button_style_button.dart:424-432)
        color: control.enabled ? control.foregroundColor : control.disabledForegroundColor
        iconName: control.icon.name
        // iconSize (outlined_button_defaults_m3.g.dart:75); Expressive: by the size
        // (O:242-248)
        iconSize: geometry.expressive ? ExpressiveLabelButton.iconSize(control.sizeVariant) : 18
        // Row.spacing (outlined_button.dart:572-577); Expressive: by the size, at every text
        // scale (O:37-43, outlined_button.dart:565-570)
        spacing: geometry.expressive ? ExpressiveLabelButton.iconLabelSpace(control.sizeVariant) : geometry.iconSpacing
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
        toggles: true
        // shape: a stadium (outlined_button_defaults_m3.g.dart:113), which the container has by itself.
        // Expressive: by the state and the variants (O:293-369); -1 says that the button has
        // not that level
        expressiveShape: geometry.expressive ? ExpressiveLabelButton.shape(control.shapeVariant, control.sizeVariant, control.down, control.checkable && control.checked) : -1
        hovered: sensor.hovered
        color: control.enabled ? control.backgroundColor : control.disabledBackgroundColor
        // The control's overlayColor, opaque, at the opacities of the defaults
        // (outlined_button_defaults_m3.g.dart:39-51) and of styleFrom
        // (outlined_button.dart:252-262)
        overlayColor: control.overlayColor.a > 0 ? Qt.rgba(control.overlayColor.r, control.overlayColor.g, control.overlayColor.b, 1) : "#00000000"
        pressedOpacity: 0.1
        hoverOpacity: 0.08
        focusOpacity: 0.1
        // side (outlined_button.dart:279); Expressive: as wide as the size says (O:204-210)
        outlineColor: control.sideColor
        outlineWidth: geometry.expressive ? ExpressiveLabelButton.outlineWidth(control.sizeVariant) : 1
        // no elevation (outlined_button_defaults_m3.g.dart:62)
    }
}
