// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.13.0,
// https://github.com/flutter/packages): its IconButton (icon_button.dart:237) with the
// Material 3 defaults of its four kinds (generated/icon_button_defaults_m3.g.dart,
// generated/filled_icon_button_defaults_m3.g.dart,
// generated/filled_tonal_icon_button_defaults_m3.g.dart,
// generated/outlined_icon_button_defaults_m3.g.dart) on its ButtonStyleButton
// (button_style_button.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import QtQuick.Templates as T
import Material3

// A button that is an icon: the source's IconButton. variant chooses among its four
// constructors: IconButton.Standard (no container), IconButton.Filled,
// IconButton.FilledTonal and IconButton.Outlined.
//
// From Qt: icon.name is the icon, by its name as Icon has it; text is the name for
// assistive technology only and is not drawn (see tooltip); enabled, clicked() and
// pressAndHold() as with every button. checkable and checked are the source's isSelected:
// a button that is not checkable is a plain button (isSelected: null), a checkable one is
// a toggle button and has the toggle colors of its variant also while it is not checked
// (icon_button.dart:1011). selectedIcon is shown instead of the icon while the button is
// checkable and checked (icon_button.dart:821-822). The four paddings are the source's
// padding, 8 on each side; an app may set them.
//
// tooltip is the source's tooltip (icon_button.dart:570-574): a Tooltip with that message
// around the button (button_style_button.dart:602-603), which a mouse resting on the
// button or a long press of a finger shows (Tooltip.qml). It is also the button's name for
// assistive technology while text is empty, as in the source, where an icon button has no
// label but the tooltip; beside a text it is the description.
//
// The control is the tap target and the background the container: where the theme pads
// tap targets (Theme.tapTargetSize) the control is at least Theme.minInteractiveDimension
// high and wide and the container, 40 by 40, lies in its middle. The size does not follow
// Theme.visualDensity: the defaults have the standard density
// (icon_button_defaults_m3.g.dart:104). A button that is given a size has a container of
// that size.
//
// color and disabledColor are bound to the defaults of the variant and an app overrides
// them by assigning. An assigned color holds for every enabled state, selected too, and
// the state layer follows it at 0.1 while pressed, 0.08 while hovered and 0.1 while
// focused (icon_button.dart:739-748, 800). That the color was assigned is seen by its
// difference from the default: assigning the default's own color changes nothing.
//
// Parts, read-only, for measuring and tests: background is the container and iconItem the
// square of the icon (null without an icon). contentItem is the room inside the paddings,
// in whose middle the icon stands.
//
// Known deviations from the source: the focused state is the control's visualFocus, the
// focus the keyboard gave, where the source takes any focus (ink_well.dart:1200); there
// a tap gives none, here a click can. Space shows the pressed state while it is held;
// Return and Enter click without a press image, where the source's InkWell starts a
// splash on ActivateIntent (ink_well.dart:924). The tooltip is around the whole button,
// the tap target included, where the source's is around the container. Not ported: style
// (ButtonStyle), the themes (an ambient icon theme does not change the button),
// visualDensity, constraints, the Expressive defaults. See also ButtonContainer.qml and ButtonContent.qml.
T.Button {
    id: control

    // The source's four constructors (icon_button.dart:237, 271, 307, 343)
    enum Variant {
        Standard,
        Filled,
        FilledTonal,
        Outlined
    }

    property int variant: IconButton.Standard

    // The side of the icon's square (icon_button_defaults_m3.g.dart:91)
    property real iconSize: 24

    // The name of the icon of the checked toggle button; empty: the same icon
    property string selectedIcon

    // The message of the button's tooltip; empty: no tooltip (icon_button.dart:574)
    property string tooltip

    // The color of the icon: IconButton.color, and IconButton.disabledColor for the
    // disabled button (icon_button.dart:800-801)
    property color color: defaults.foregroundColor
    property color disabledColor: defaults.disabledForegroundColor

    // The foregroundColor of the source's IconButtonTheme around the button: what the color is
    // where the app gives none. Transparent: no theme. Set by the ListTile the button is in, and
    // not for apps.
    property color themeColor: "transparent"

    // The part, for measuring and tests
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

    // A toggle button is a button that is selected or not (icon_button.dart:1025), not a
    // check box, which Qt Quick Controls makes of every checkable button
    // (qquickabstractbutton.cpp, accessibleRole()). With the role of a button, iOS gives it
    // the traits of a button and, while checked, of a selected element; macOS gives it the
    // role of a button with the checked state as its value (the platform plugins'
    // quiaccessibilityelement.mm and qcocoaaccessibility.mm, Qt 6.11.3).
    Accessible.role: Accessible.Button
    Accessible.selected: control.checkable && control.checked
    // The tooltip names a button without text (see above)
    Accessible.name: control.text !== "" ? control.text : control.tooltip

    // The keyboard gives the focus, a tap or a click does not, as in the source
    // (icon_button.dart:879-883). So a text field keeps it, and the on-screen
    // keyboard stays. The template takes it on every platform but macOS (Qt 6.11.3:
    // qquickabstractbutton.cpp:101-105).
    focusPolicy: Qt.TabFocus
    // A word still being composed is in a text field's text before clicked() and toggled()
    // (textfield/composedtext.h)
    onReleased: ComposedText.commit()
    onPressedChanged: {
        if (!control.pressed && control.checkable)
            ComposedText.commit();
    }

    // Return and Enter click it as Space does, and toggle a checkable button, which comes from the template: the source's
    // ActivateIntent (flutter 3.47.9: widgets/app.dart:1265-1267, 1346-1348, chosen at
    // 1392-1403)
    Keys.onReturnPressed: control.click()
    Keys.onEnterPressed: control.click()

    // The defaults of the variant for the button's states. The references are lines of
    // the four files of generated defaults: S icon_button_defaults_m3.g.dart,
    // F filled_icon_button_defaults_m3.g.dart, T filled_tonal_icon_button_defaults_m3.g.dart,
    // O outlined_icon_button_defaults_m3.g.dart.
    QtObject {
        id: defaults

        readonly property colorScheme colors: control.Theme.colorScheme
        // toggleable (icon_button.dart:1011) and WidgetState.selected
        // (icon_button.dart:971, 981)
        readonly property bool toggleable: control.checkable
        readonly property bool selected: control.checkable && control.checked

        // foregroundColor of the enabled button: S 34-37, F 46-53, T 46-53, O 45-48
        readonly property color foregroundColor: {
            if (defaults.themed)
                return control.themeColor;
            switch (control.variant) {
            case IconButton.Filled:
                return defaults.selected ? defaults.colors.onPrimary : defaults.toggleable ? defaults.colors.primary : defaults.colors.onPrimary;
            case IconButton.FilledTonal:
                return defaults.selected ? defaults.colors.onSecondaryContainer : defaults.toggleable ? defaults.colors.onSurfaceVariant : defaults.colors.onSecondaryContainer;
            case IconButton.Outlined:
                return defaults.selected ? defaults.colors.onInverseSurface : defaults.colors.onSurfaceVariant;
            default:
                return defaults.selected ? defaults.colors.primary : defaults.colors.onSurfaceVariant;
            }
        }
        // The variants by these and not by IconButton.Filled in the four colors below that call
        // Qt.rgba(): Qt does not compile a binding that calls a function for a color (6.11.3,
        // `ninja all_aotstats` lists them), and in one that it interprets the name of a type is
        // looked up anew for every button, down to the module's files. That was a tenth of what
        // a button costs.
        readonly property bool filled: control.variant === IconButton.Filled
        readonly property bool tonal: control.variant === IconButton.FilledTonal
        readonly property bool outlined: control.variant === IconButton.Outlined

        // S 32, F 44, T 44, O 43
        readonly property color disabledForegroundColor: Qt.rgba(defaults.colors.onSurface.r, defaults.colors.onSurface.g, defaults.colors.onSurface.b, 0.38)

        // backgroundColor: S 26, F 27-37, T 27-37, O 27-36
        readonly property color backgroundColor: {
            if (!defaults.filled && !defaults.tonal && !(defaults.outlined && defaults.selected))
                return "#00000000";
            if (!control.enabled)
                return Qt.rgba(defaults.colors.onSurface.r, defaults.colors.onSurface.g, defaults.colors.onSurface.b, 0.12);
            if (defaults.outlined)
                return defaults.colors.inverseSurface;
            if (defaults.toggleable && !defaults.selected)
                return defaults.colors.surfaceContainerHighest;
            return defaults.filled ? defaults.colors.primary : defaults.colors.secondaryContainer;
        }

        // overlayColor while hovered and focused: S 43-63, F 59-91, T 59-91, O 54-74. It
        // is the foreground color in every case.
        readonly property color overlayColor: defaults.foregroundColor
        // overlayColor while pressed: the outlined button that is not selected has
        // onSurface (O 65-67), every other one the color above
        readonly property color pressedOverlayColor: control.variant === IconButton.Outlined && !defaults.selected ? defaults.colors.onSurface : defaults.overlayColor
        // The opacity while focused: 0.08 for the outlined button (O 61-63, 71-73), 0.1
        // for the others (S 50-52, 60-62)
        readonly property real focusOpacity: control.variant === IconButton.Outlined ? 0.08 : 0.1

        // side: the outlined button that is not selected (O 105-115), no other (S 94)
        readonly property color outlineColor: !defaults.outlined || defaults.selected ? "#00000000" : !control.enabled ? Qt.rgba(defaults.colors.onSurface.r, defaults.colors.onSurface.g, defaults.colors.onSurface.b, 0.12) : defaults.colors.outline

        // Whether the app gave the button a color of its own (see the top of the file)
        // or the theme around it did, which is shown in the same way (list_tile.dart:898-904 with
        // IconButton.styleFrom())
        readonly property bool themed: control.themeColor.a > 0
        readonly property bool ownColor: defaults.themed || !Qt.colorEqual(control.color, defaults.foregroundColor)
        readonly property color ownOverlayColor: control.color.a > 0 ? Qt.rgba(control.color.r, control.color.g, control.color.b, 1) : "#00000000"
    }

    ButtonGeometry {
        id: geometry

        control: control
        // minimumSize (icon_button_defaults_m3.g.dart:82-83)
        minimumWidth: 40
        minimumHeight: 40
        // padding (icon_button_defaults_m3.g.dart:78-79)
        paddingStart: 8
        paddingEnd: 8
        paddingTop: 8
        paddingBottom: 8
        // visualDensity: VisualDensity.standard (icon_button_defaults_m3.g.dart:104)
        densityAdjustment: Qt.point(0, 0)
    }

    contentItem: ButtonContent {
        id: content

        // icon_button.dart:820-823
        iconName: defaults.selected && control.selectedIcon !== "" ? control.selectedIcon : control.icon.name
        iconSize: control.iconSize
        // foregroundColor, which the icon follows (icon_button.dart:817-819)
        iconColor: control.enabled ? control.color : control.disabledColor
        mirrored: control.mirrored
    }

    // The hover of a mouse, never that of a finger, on every platform; the control's own
    // hovered (and hoverEnabled) is not used
    HoverSensor {
        id: sensor
    }

    // button_style_button.dart:602-603; the description only beside a text, which is then
    // the name (see above)
    AttachedTooltip {
        target: control
        message: control.tooltip
        excludeFromSemantics: control.text === ""
    }

    background: ButtonContainer {
        control: control
        hovered: sensor.hovered
        color: defaults.backgroundColor
        outlineColor: defaults.outlineColor
        overlayColor: defaults.ownColor ? defaults.ownOverlayColor : defaults.overlayColor
        pressedOverlayColor: defaults.ownColor ? defaults.ownOverlayColor : defaults.pressedOverlayColor
        // pressed and hovered: 0.1 and 0.08 in all four (icon_button_defaults_m3.g.dart:54-59)
        pressedOpacity: 0.1
        hoverOpacity: 0.08
        // an own color is shown at 0.1 while focused (icon_button.dart:747)
        focusOpacity: defaults.ownColor ? 0.1 : defaults.focusOpacity
        // no elevation (icon_button_defaults_m3.g.dart:67)
    }
}
