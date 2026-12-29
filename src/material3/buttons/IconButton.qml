// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): its IconButton (icon_button.dart:237) with the
// Material 3 defaults of its four kinds (generated/icon_button_defaults_m3.g.dart,
// generated/filled_icon_button_defaults_m3.g.dart,
// generated/filled_tonal_icon_button_defaults_m3.g.dart,
// generated/outlined_icon_button_defaults_m3.g.dart) and their Material 3 Expressive defaults
// (generated/icon_button_defaults_m3e.g.dart, generated/filled_icon_button_defaults_m3e.g.dart,
// generated/filled_tonal_icon_button_defaults_m3e.g.dart,
// generated/outlined_icon_button_defaults_m3e.g.dart) on its ButtonStyleButton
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
// checkable and checked (icon_button.dart:821-822). animatedIcon, an AnimatedIcon, stands in
// the place of the icon of icon.name. The four paddings are the source's padding, 8 on each
// side; an app may set them.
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
// With Theme.styleVariant Theme.Material3Expressive the button has the source's Expressive
// defaults, chosen as there (icon_button.dart:789, 1146-1183). The references ES, EF, ET and
// EO are lines of the four files of generated Expressive defaults, in the order above; what
// the four share is in ExpressiveIconButton (expressiveiconbutton.h).
// - sizeVariant, a value of ButtonSizeVariant, gives the container's height, the paddings
//   and the icon's size; iconButtonWidth, a value of IconButtonWidthVariant, the padding at
//   the left and the right and so the container's width; shapeVariant, a value of
//   ButtonShapeVariant, the shape at rest. They are the source's ButtonStyle.sizeVariant,
//   iconButtonWidth and shapeVariant (button_style.dart:496, 508, 521) and have no effect
//   with Theme.Material3.
// - The density is the standard one, as with Material 3, and the tap target is padded,
//   whatever the theme has (ES:267, 270).
// - A toggle button has other colors than with Material 3, and the outlined kind an outline
//   in outlineVariant, as wide as the size says, in every state but selected (EO:272-299);
//   its state layer is the icon's color at 0.1 while pressed and while focused (EO:71-94).
// - The shape follows the state: pressed a rounded rectangle, selected the shape the other
//   variant has at rest (ES:183-259). The container goes from one to the next over 200 ms
//   (ButtonContainer.qml), and the ripple keeps the color it began with (ButtonInk.qml).
// - checkable and checked are isSelected as with Material 3, and assistive technology is
//   told the same in both levels (icon_button.dart:1025).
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
// (ButtonStyle), the themes (an ambient icon theme does not change the button, and the level
// is Theme.styleVariant, not that of an IconButtonTheme), visualDensity, constraints. See
// also ButtonContainer.qml and ButtonContent.qml.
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

    // ButtonStyle.sizeVariant, iconButtonWidth and shapeVariant (button_style.dart:496, 508,
    // 521), values of ButtonSizeVariant, IconButtonWidthVariant and ButtonShapeVariant; the
    // defaults are those of the Expressive defaults (ES:35, 38, 41). Only with
    // Theme.Material3Expressive.
    property int sizeVariant: ButtonSizeVariant.Small
    property int iconButtonWidth: IconButtonWidthVariant.Standard
    property int shapeVariant: ButtonShapeVariant.Round

    // The side of the icon's square (icon_button_defaults_m3.g.dart:91); Expressive: by the
    // size (ES:174-180)
    property real iconSize: geometry.expressive ? ExpressiveIconButton.iconSize(control.sizeVariant) : 24

    // The name of the icon of the checked toggle button; empty: the same icon
    property string selectedIcon

    // An AnimatedIcon in the place of the icon of icon.name, null for none: the source's icon is
    // any widget (icon_button.dart:444, 820-823), and one that moves cannot be a name. It gets
    // the button's color, at every moment of a change, and its iconSize, unless it has its own,
    // and is where that icon would be. The button takes the item over: it puts it into the
    // square of the icon, which gives it its parent, x and y, and what those were is not given
    // back. Taken out, it has no parent, and so it is while selectedIcon is shown. One icon is
    // for one button: given to a second one it moves there, and the first shows none until its
    // animatedIcon is set anew.
    property AnimatedIcon animatedIcon: null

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

    // Whether the tap target is padded, ButtonStyle.tapTargetSize: the theme's with Material
    // 3, padded with Material 3 Expressive (ButtonGeometry.qml). Set by the
    // ListItemRevealLayout the button is in, which is not the source's and keeps the theme's
    // in both levels, and not for apps. An alias, so that a button carries nothing for it.
    property alias paddedTapTarget: geometry.padded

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

    // An icon declared in the button is there before the button's own bindings are. What asks for
    // checked then evaluates its binding too early: in what a Repeater or a ListView makes it does
    // not find the ids of the file around, unless that file has ComponentBehavior: Bound, and
    // never asks again. So the icon is taken once it is made, which is when the bindings are
    // there.
    onAnimatedIconChanged: {
        const item = control.animatedIcon;
        if (item !== null && !item.completed)
            item.completedChanged.connect(defaults.takeAnimatedIcon);
        else
            defaults.takeAnimatedIcon();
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

        // The bindings that an animated icon needs are made here, with the first one, so that a
        // button without one has none of them. They ask for animatedIcon and hold for whatever it
        // becomes, null too.
        function takeAnimatedIcon(): void {
            const place = content;
            const item = control.animatedIcon;
            place.iconName = Qt.binding(() => defaults.selected && control.selectedIcon !== "" ? control.selectedIcon : control.animatedIcon !== null ? "" : control.icon.name);
            place.hasIcon = Qt.binding(() => place.iconName !== "" || control.animatedIcon !== null);
            if (item === null)
                return;
            // in the square of the Icon that would draw the named one, whose color and size it takes
            // (AnimatedIcon.themeIcon), and in its middle, between pixels too; let go of when another
            // one comes or selectedIcon is shown
            item.parent = Qt.binding(() => control.animatedIcon === item && place.iconName === "" ? place.iconItem : null);
            item.x = Qt.binding(() => item.parent !== null && item.parent === place.iconItem ? (place.iconItem.width - item.width) / 2 : 0);
            item.y = Qt.binding(() => item.parent !== null && item.parent === place.iconItem ? (place.iconItem.height - item.height) / 2 : 0);
        }

        readonly property colorScheme colors: control.Theme.colorScheme
        // toggleable (icon_button.dart:1011) and WidgetState.selected
        // (icon_button.dart:971, 981)
        readonly property bool toggleable: control.checkable
        readonly property bool selected: control.checkable && control.checked

        // foregroundColor of the enabled button: S 34-37, F 46-53, T 46-53, O 45-48.
        // Expressive: the toggle button of the filled kind that is not selected is
        // onSurfaceVariant (EF:64-70), the tonal kind onSecondary while selected and
        // onSecondaryContainer else (ET:64-70); the other two as in Material 3 (ES:53-56,
        // EO:64-67)
        readonly property color foregroundColor: {
            if (defaults.themed)
                return control.themeColor;
            switch (control.variant) {
            case IconButton.Filled:
                return defaults.selected ? defaults.colors.onPrimary : defaults.toggleable ? (geometry.expressive ? defaults.colors.onSurfaceVariant : defaults.colors.primary) : defaults.colors.onPrimary;
            case IconButton.FilledTonal:
                if (geometry.expressive)
                    return defaults.selected ? defaults.colors.onSecondary : defaults.colors.onSecondaryContainer;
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

        // backgroundColor: S 26, F 27-37, T 27-37, O 27-36. Expressive: the disabled fill is
        // onSurface at 0.1 (EF:46-48, ET:46-48, EO:46-49); the filled kind's toggle button
        // that is not selected is surfaceContainer (EF:49-55), the tonal kind secondary
        // while selected and secondaryContainer else (ET:49-55); the other two as in
        // Material 3 (ES:44-45, EO:52-55)
        readonly property color backgroundColor: {
            if (!defaults.filled && !defaults.tonal && !(defaults.outlined && defaults.selected))
                return "#00000000";
            if (!control.enabled)
                return Qt.rgba(defaults.colors.onSurface.r, defaults.colors.onSurface.g, defaults.colors.onSurface.b, geometry.expressive ? 0.1 : 0.12);
            if (defaults.outlined)
                return defaults.colors.inverseSurface;
            if (geometry.expressive) {
                if (defaults.filled)
                    return defaults.toggleable && !defaults.selected ? defaults.colors.surfaceContainer : defaults.colors.primary;
                return defaults.selected ? defaults.colors.secondary : defaults.colors.secondaryContainer;
            }
            if (defaults.toggleable && !defaults.selected)
                return defaults.colors.surfaceContainerHighest;
            return defaults.filled ? defaults.colors.primary : defaults.colors.secondaryContainer;
        }

        // overlayColor while hovered and focused: S 43-63, F 59-91, T 59-91, O 54-74. It
        // is the foreground color in every case, with Expressive too (ES:60-84, EF:74-108,
        // ET:74-108, EO:71-94).
        readonly property color overlayColor: defaults.foregroundColor
        // overlayColor while pressed: the outlined button that is not selected has
        // onSurface (O 65-67), every other one the color above. Expressive: the color above
        // in all four (EO:84-86)
        readonly property color pressedOverlayColor: !geometry.expressive && control.variant === IconButton.Outlined && !defaults.selected ? defaults.colors.onSurface : defaults.overlayColor
        // The opacity while focused: 0.08 for the outlined button (O 61-63, 71-73), 0.1
        // for the others (S 50-52, 60-62). Expressive: 0.1 in all four (EO:80-82, 90-92)
        readonly property real focusOpacity: !geometry.expressive && control.variant === IconButton.Outlined ? 0.08 : 0.1

        // side: the outlined button that is not selected (O 105-115), no other (S 94).
        // Expressive: outlineVariant, for the disabled button too (EO:272-299)
        readonly property color outlineColor: !defaults.outlined || defaults.selected ? "#00000000" : geometry.expressive ? defaults.colors.outlineVariant : !control.enabled ? Qt.rgba(defaults.colors.onSurface.r, defaults.colors.onSurface.g, defaults.colors.onSurface.b, 0.12) : defaults.colors.outline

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
        // icon_button.dart:789, 1146-1183
        expressive: control.Theme.styleVariant === Theme.Material3Expressive
        // minimumSize (icon_button_defaults_m3.g.dart:82-83); Expressive: by the size and
        // the width (ES:142-168)
        minimumWidth: geometry.expressive ? ExpressiveIconButton.minimumWidth(control.sizeVariant, control.iconButtonWidth) : 40
        minimumHeight: geometry.expressive ? ExpressiveIconButton.minimumHeight(control.sizeVariant) : 40
        // padding (icon_button_defaults_m3.g.dart:78-79); Expressive: by the size, and at
        // the left and the right by the width too (ES:98-140)
        paddingStart: geometry.expressive ? ExpressiveIconButton.horizontalPadding(control.sizeVariant, control.iconButtonWidth) : 8
        paddingEnd: geometry.expressive ? ExpressiveIconButton.horizontalPadding(control.sizeVariant, control.iconButtonWidth) : 8
        paddingTop: geometry.expressive ? ExpressiveIconButton.verticalPadding(control.sizeVariant) : 8
        paddingBottom: geometry.expressive ? ExpressiveIconButton.verticalPadding(control.sizeVariant) : 8
        // visualDensity: VisualDensity.standard (icon_button_defaults_m3.g.dart:104; ES:267)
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
        // shape: a stadium (icon_button_defaults_m3.g.dart:96-97), which the container has by
        // itself. Expressive: by the state and the variants (ES:183-259); -1 says that the
        // button has not that level
        expressiveShape: geometry.expressive ? ExpressiveIconButton.shape(control.shapeVariant, control.sizeVariant, control.down, defaults.selected) : -1
        hovered: sensor.hovered
        color: defaults.backgroundColor
        outlineColor: defaults.outlineColor
        // Expressive: as wide as the size says (EO:280-286)
        outlineWidth: geometry.expressive ? ExpressiveIconButton.outlineWidth(control.sizeVariant) : 1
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
