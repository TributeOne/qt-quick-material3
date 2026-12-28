// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): its ElevatedButton (elevated_button.dart:88) with the
// Material 3 defaults (generated/elevated_button_defaults_m3.g.dart) and the Material 3
// Expressive defaults (generated/elevated_button_defaults_m3e.g.dart) on its
// ButtonStyleButton (button_style_button.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import QtQuick.Templates as T
import Material3

// A button with a fill close to the surface's and a shadow: the source's ElevatedButton, and
// with icon.name its ElevatedButton.icon.
//
// From Qt: text is the label (the source's child), icon.name the icon of the source's
// icon constructor, by its name as Icon has it, 18 pixels and before the label, or after
// it with iconAlignment; enabled, clicked() and pressAndHold() as with every button. The
// four paddings are the source's padding, bound to its defaults and changed by the visual
// density; an app may set them.
//
// The control is the tap target and the background the container: where the theme pads
// tap targets (Theme.tapTargetSize) the control is at least Theme.minInteractiveDimension
// high and wide and the container lies in its middle. A button that is given a size has a
// container of that size. The shadow reaches out of the container, and an item that clips
// its children has to leave room for it.
//
// The colors follow the source's styleFrom (elevated_button.dart:225-313): each is bound to
// the default and an app overrides it by assigning. The icon follows foregroundColor, and
// so does the state layer unless overlayColor is set.
//
// The elevation is 1, 3 under a mouse and 0 while the button is disabled; a press counts
// before a hover. It goes from one to the next over 200 ms (ButtonContainer.qml). A button
// that is disabled keeps its opaque fill for these 200 ms, until the shadow is gone, and only
// then has the translucent one (button_style_button.dart:535-561): the shadow would be seen
// through it.
//
// A label too long for the button wraps into lines and the button grows, as in the
// source; elide makes it one line with an ellipsis instead (see ButtonContent.qml).
//
// With Theme.styleVariant Theme.Material3Expressive the button has the source's Expressive
// defaults, chosen as there (elevated_button.dart:512-528). The references E are lines of
// generated/elevated_button_defaults_m3e.g.dart; what it shares with the other label buttons
// is in ExpressiveLabelButton (expressivelabelbutton.h).
// - sizeVariant, a value of ButtonSizeVariant, gives the minimum height, the padding at the
//   left and the right (the same with an icon, none above and below, and not scaled with the
//   text), the icon's size, the gap and the text style; shapeVariant, a value of
//   ButtonShapeVariant, the shape at rest. Both are the source's ButtonStyle.sizeVariant
//   and shapeVariant (button_style.dart:496, 521) and have no effect with Theme.Material3.
// - The density is the standard one and the tap target padded, whatever the theme has
//   (E:328, 331).
// - checkable and checked are the source's isSelected (button_style_button.dart:176), as
//   with an IconButton: a button that is not checkable is a plain button (isSelected: null),
//   a checkable one is a toggle button (elevated_button.dart:524), which looks like a plain
//   one until it is checked. A click selects it, which Qt's template does; the source
//   leaves that to the app. With Theme.Material3 a checkable button looks like a plain one
//   and is what Qt Quick Controls makes of it for assistive technology; with
//   Theme.Material3Expressive it is a button that is selected or not (ButtonToggle.qml).
// - The shape follows the state: pressed a rounded rectangle, selected the shape the other
//   variant has at rest (E:247-322). The container goes from one to the next over 200 ms, and
//   the shadow with it (ButtonContainer.qml).
// - The elevation is 1 under a mouse too (E:159-171), and the disabled fill is fainter (E:59).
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
// While a disabled button still has its opaque fill, the source ends the wait when anything
// builds the button anew, also something that changes no color; here only another fill or
// enabling the button does. Not ported: style
// (ButtonStyle) with the elevation, the shadow's color and the surface tint, the themes (the
// level is Theme.styleVariant, not that of an ElevatedButtonTheme), tooltips. See also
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
    // defaults (E:31, 34). Only with Theme.Material3Expressive.
    property int sizeVariant: ButtonSizeVariant.Small
    property int shapeVariant: ButtonShapeVariant.Round

    // The color of the label and the icon (elevated_button_defaults_m3.g.dart:40).
    // Expressive: the same (E:98, 109), of the selected toggle button onPrimary (E:86)
    property color foregroundColor: geometry.expressive && control.checkable && control.checked ? control.Theme.colorScheme.onPrimary : control.Theme.colorScheme.primary
    // The fill (elevated_button_defaults_m3.g.dart:31). Expressive: the same (E:65, 67), of
    // the selected toggle button primary (E:62)
    property color backgroundColor: geometry.expressive && control.checkable && control.checked ? control.Theme.colorScheme.primary : control.Theme.colorScheme.surfaceContainerLow
    // elevated_button_defaults_m3.g.dart:38; the same with Expressive (E:74)
    property color disabledForegroundColor: Qt.rgba(control.Theme.colorScheme.onSurface.r, control.Theme.colorScheme.onSurface.g, control.Theme.colorScheme.onSurface.b, 0.38)
    // elevated_button_defaults_m3.g.dart:29; Expressive: onSurface at 0.1 (E:59)
    property color disabledBackgroundColor: Qt.rgba(control.Theme.colorScheme.onSurface.r, control.Theme.colorScheme.onSurface.g, control.Theme.colorScheme.onSurface.b, geometry.expressive ? 0.1 : 0.12)

    // The color of the state layer, styleFrom's overlayColor (elevated_button.dart:258-268):
    // shown at 0.1 while pressed, 0.08 while hovered and 0.1 while focused, whatever its
    // own alpha; a fully transparent color switches the state layer off. Follows
    // foregroundColor.
    property color overlayColor: control.foregroundColor

    // How a label too long for the button is cut: Text.ElideNone, the default, wraps it
    // into lines and the button grows (the source's Text with its default soft wrap);
    // another value makes it one line with an ellipsis, Text.ElideRight the source's
    // TextOverflow.ellipsis (see ButtonContent.qml)
    property int elide: Text.ElideNone

    // Where the icon stands beside the label, the icon constructor's iconAlignment
    // (elevated_button.dart:136): ElevatedButton.Start, the default, before it,
    // ElevatedButton.End after it (elevated_button.dart:646-652). The paddings stay as they are.
    property int iconAlignment: ElevatedButton.Start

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
    // textStyle (elevated_button_defaults_m3.g.dart:22-23); Expressive: by the size (E:46-53)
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
        // elevated_button.dart:512, 517-518
        expressive: control.Theme.styleVariant === Theme.Material3Expressive
        // minimumSize (elevated_button_defaults_m3.g.dart:88-89); Expressive: 64 wide too, the
        // height by the size (E:184-190)
        minimumWidth: 64
        minimumHeight: geometry.expressive ? ExpressiveLabelButton.minimumHeight(control.sizeVariant) : 40
        // padding: 24 to the left and right, 12 at the text scale 2 and 6 at 3
        // (elevated_button.dart:593-605); with an icon 16, 8 and 4 at the start and 24, 12 and 6
        // at the end (elevated_button.dart:564-570). Expressive: by the size, the same with an
        // icon and at every text scale (E:174-181, elevated_button.dart:551-555)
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
        // iconSize (elevated_button_defaults_m3.g.dart:94); Expressive: by the size (E:196-202)
        iconSize: geometry.expressive ? ExpressiveLabelButton.iconSize(control.sizeVariant) : 18
        // Row.spacing (elevated_button.dart:634-639); Expressive: by the size, at every text
        // scale (E:37-43, elevated_button.dart:627-632)
        spacing: geometry.expressive ? ExpressiveLabelButton.iconLabelSpace(control.sizeVariant) : geometry.iconSpacing
        mirrored: control.mirrored
        iconAtEnd: control.iconAlignment === ElevatedButton.End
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
        // shape: a stadium (elevated_button_defaults_m3.g.dart:122), which the container has by
        // itself. Expressive: by the state and the variants (E:247-322); -1 says that the button has
        // not that level
        expressiveShape: geometry.expressive ? ExpressiveLabelButton.shape(control.shapeVariant, control.sizeVariant, control.down, control.checkable && control.checked) : -1
        hovered: sensor.hovered
        color: control.enabled ? control.backgroundColor : control.disabledBackgroundColor
        // The control's overlayColor, opaque, at the opacities of the defaults
        // (elevated_button_defaults_m3.g.dart:44-56) and of styleFrom
        // (elevated_button.dart:258-268)
        overlayColor: control.overlayColor.a > 0 ? Qt.rgba(control.overlayColor.r, control.overlayColor.g, control.overlayColor.b, 1) : "#00000000"
        pressedOpacity: 0.1
        hoverOpacity: 0.08
        focusOpacity: 0.1
        // elevation: 0 while disabled, 1 while pressed, 3 while hovered, else 1
        // (elevated_button_defaults_m3.g.dart:66-81); Expressive: 0 while disabled, else 1
        // (E:159-171)
        elevation: !control.enabled ? 0 : !geometry.expressive && !control.down && sensor.hovered ? 3 : 1
        // shadowColor (elevated_button_defaults_m3.g.dart:59; E:152)
        shadowColor: control.Theme.colorScheme.shadow

        // An opaque fill that becomes a translucent one waits until the shadow is gone
        ElevatedButtonFillWait on color {
            button: control
        }
    }
}
