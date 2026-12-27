// SPDX-License-Identifier: BSD-3-Clause
// Derived from Material's library for Jetpack Compose, Compose Material 3 1.5.0
// (https://developer.android.com/jetpack/androidx/releases/compose-material3): the leading
// and the trailing button of its split button in their four kinds
// (commonMain/androidx/compose/material3/SplitButton.kt) with the colors, the elevations and
// the outline of its buttons (commonMain/androidx/compose/material3/Button.kt and the tokens
// they read, commonMain/androidx/compose/material3/tokens/FilledButtonTokens.kt,
// FilledTonalButtonTokens.kt, ElevatedButtonTokens.kt, OutlinedButtonTokens.kt,
// ElevationTokens.kt). Copyright 2024 The Android Open Source Project. Copyright 2021 The
// Android Open Source Project. Used under the Apache License, Version 2.0, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T
import Material3

// One of the two buttons of a SplitButton, and nothing an app uses: the origin's
// SplitButtonDefaults.LeadingButton and TrailingButton with their tonal, outlined and elevated
// kinds (SplitButton.kt:681-729, 761-836, 872-962, 993-1313), made of what the buttons of the
// style are made of (ButtonGeometry, ButtonContainer, ButtonContent). The references B are
// lines of Button.kt.
//
// - It is at least 48 wide (SplitButton.kt:397, 418) and as high as its size says, with the
//   paddings of its size at the left and the right and none above and below; the container
//   fills it. The room around the two that makes a tap target of 48 is the SplitButton's
//   (SplitButton.kt:128-145).
// - The colors and the shadow are those of the origin's buttons: filled primary and
//   onPrimary (B:1222-1233), tonal secondaryContainer and onSecondaryContainer
//   (B:1317-1328), elevated surfaceContainerLow and primary (B:1269-1280), outlined no fill,
//   onSurfaceVariant and an outline of 1 in outlineVariant (B:1364-1373, 1528-1539).
//   Disabled, the fill is onSurface at 0.1, tonal at 0.12, and the content onSurfaceVariant at
//   0.38, tonal onSurface at 0.38; the disabled outline is outlineVariant at 0.1. The shadow
//   is that of the elevation 1 under a mouse and none otherwise, of an elevated button 1 and
//   3 under a mouse, of an outlined one none (B:1435-1440, 1462-1467, 1492-1497;
//   tokens/ElevationTokens.kt). Of the hover, the focus and the press the one that came last
//   decides (B:1709-1746); the focused and the pressed button have the elevation of rest.
// - The state layer is the content color at the style's opacities, as the origin's ripple
//   has them.
// - The shape is that of SplitButtonShape (splitbuttonshape.h), which the corners of the
//   container are bound to, so nothing else moves them (ButtonContainer.qml).
// - The trailing button: its content is moved by the optical offset of its shape
//   (SplitButton.kt:804-828), which the origin keeps within the paddings; the largest
//   offset there is, 6.16 in the largest size, is less than the smallest padding, 13, so
//   nothing is kept here; checked, it has a layer of its
//   content color at 0.1 over it, in its shape (SplitButton.kt:421, 902-911), made when it is
//   first checked. It is a button that is selected or not for assistive technology, as an
//   IconButton of the style is, where Qt Quick Controls would make it a check box.
//
// Known deviations from the origin: the shadow goes to that of another state over the 200 ms
// of the style's container, where the origin has durations of its own for each change; the
// label and the icon take the color of another state over 200 ms (ButtonContent.qml), where
// the origin has it at once; the optical offset is not rounded to whole device pixels.
T.Button {
    id: control

    // A value of SplitButton.Variant, which SplitButtonDefaults has under the same names
    required property int variant
    // A value of ButtonSizeVariant
    required property int sizeVariant
    // Whether it is the trailing button
    property bool trailing: false
    // The name of the trailing button for assistive technology; the leading one has its text
    property string description

    // The parts
    readonly property Item labelItem: content.labelItem
    readonly property Item iconItem: content.iconItem
    // The layer of the checked trailing button; null until it is first checked
    property Rectangle checkedLayerItem: null
    readonly property bool moving: shape.running

    readonly property colorScheme colors: control.Theme.colorScheme
    // contentColor and disabledContentColor (B:1227, 1231-1233, 1274, 1278-1280, 1322,
    // 1326-1328, 1369, 1371-1373)
    readonly property color foregroundColor: {
        switch (control.variant) {
        case SplitButtonDefaults.Tonal:
            return control.colors.onSecondaryContainer;
        case SplitButtonDefaults.Elevated:
            return control.colors.primary;
        case SplitButtonDefaults.Outlined:
            return control.colors.onSurfaceVariant;
        default:
            return control.colors.onPrimary;
        }
    }
    readonly property color disabledForegroundColor: control.variant === SplitButtonDefaults.Tonal ? Qt.rgba(control.colors.onSurface.r, control.colors.onSurface.g, control.colors.onSurface.b, 0.38) : Qt.rgba(control.colors.onSurfaceVariant.r, control.colors.onSurfaceVariant.g, control.colors.onSurfaceVariant.b, 0.38)
    // containerColor and disabledContainerColor (B:1226, 1228-1230, 1273, 1275-1277, 1321,
    // 1323-1325, 1368, 1370)
    readonly property color backgroundColor: {
        switch (control.variant) {
        case SplitButtonDefaults.Tonal:
            return control.colors.secondaryContainer;
        case SplitButtonDefaults.Elevated:
            return control.colors.surfaceContainerLow;
        case SplitButtonDefaults.Outlined:
            return "#00000000";
        default:
            return control.colors.primary;
        }
    }
    readonly property color disabledBackgroundColor: control.variant === SplitButtonDefaults.Outlined ? "#00000000" : Qt.rgba(control.colors.onSurface.r, control.colors.onSurface.g, control.colors.onSurface.b, control.variant === SplitButtonDefaults.Tonal ? 0.12 : 0.1)
    readonly property color contentColor: control.enabled ? control.foregroundColor : control.disabledForegroundColor
    // defaultElevation and hoveredElevation; pressed and focused it is that of rest
    // (B:1435-1440, 1462-1467, 1492-1497)
    readonly property real restElevation: control.variant === SplitButtonDefaults.Elevated ? 1 : 0
    readonly property real hoveredElevation: control.variant === SplitButtonDefaults.Elevated ? 3 : control.variant === SplitButtonDefaults.Outlined ? 0 : 1

    // The order in which the hover, the focus and the press came, 0 while there is none: the
    // last of them decides the elevation (B:1709-1746)
    property int interactions: 0
    property int hoverOrder: 0
    property int focusOrder: 0
    property int pressOrder: 0

    function orderOf(active: bool): int {
        return active ? ++control.interactions : 0;
    }

    function makeCheckedLayer(): void {
        if (control.checkedLayerItem === null && control.trailing && control.checkable && control.checked)
            control.checkedLayerItem = checkedLayer.createObject(control.background) as Rectangle;
    }

    implicitWidth: geometry.implicitWidth
    implicitHeight: geometry.implicitHeight
    leftPadding: geometry.leftPadding
    rightPadding: geometry.rightPadding
    topPadding: 0
    bottomPadding: 0
    // ButtonDefaults.textStyleFor (B:1640-1650)
    font: SplitButtonDefaults.textStyle(control.Theme.textTheme, control.sizeVariant).font
    // Role.Button (SplitButton.kt:704, 786, 912); see above for the checkable one
    Accessible.role: Accessible.Button
    Accessible.selected: control.checkable && control.checked
    Accessible.name: control.text !== "" ? control.text : control.description
    // The keyboard gives the focus, a tap or a click does not, as with every button of the
    // style
    focusPolicy: Qt.TabFocus
    onReleased: ComposedText.commit()
    onDownChanged: control.pressOrder = control.orderOf(control.down)
    onVisualFocusChanged: control.focusOrder = control.orderOf(control.visualFocus)
    onCheckedChanged: control.makeCheckedLayer()
    onCheckableChanged: control.makeCheckedLayer()
    Component.onCompleted: control.makeCheckedLayer()
    Keys.onReturnPressed: control.click()
    Keys.onEnterPressed: control.click()

    ButtonGeometry {
        id: geometry

        control: control
        // the standard density, as the origin has no other; the tap target is the SplitButton's
        expressive: true
        padded: false
        // LeadingButtonMinWidth and TrailingButtonMinWidth (SplitButton.kt:397, 418)
        minimumWidth: 48
        minimumHeight: SplitButtonDefaults.containerHeight(control.sizeVariant)
        paddingStart: control.trailing ? SplitButtonDefaults.trailingPadding(control.sizeVariant) : SplitButtonDefaults.leadingStartPadding(control.sizeVariant)
        paddingEnd: control.trailing ? SplitButtonDefaults.trailingPadding(control.sizeVariant) : SplitButtonDefaults.leadingEndPadding(control.sizeVariant)
    }

    SplitButtonShape {
        id: shape

        trailing: control.trailing
        innerCorner: SplitButtonDefaults.innerCorner(control.sizeVariant)
        pressedInnerCorner: SplitButtonDefaults.pressedInnerCorner(control.sizeVariant)
        pressed: control.down
        checked: control.checkable && control.checked
        mirrored: control.mirrored
        width: control.width
        height: control.height
    }

    contentItem: ButtonContent {
        id: content

        text: control.text
        font: control.font
        lineHeight: SplitButtonDefaults.textStyle(control.Theme.textTheme, control.sizeVariant).pixelLineHeightFor(control.font.pixelSize)
        color: control.contentColor
        iconName: control.icon.name
        // leadingButtonIconSizeFor and trailingButtonIconSizeFor (SplitButton.kt:629-650)
        iconSize: control.trailing ? SplitButtonDefaults.trailingIconSize(control.sizeVariant) : SplitButtonDefaults.leadingIconSize(control.sizeVariant)
        spacing: SplitButtonDefaults.iconSpacing(control.sizeVariant)
        mirrored: control.mirrored

        // horizontalCenterOptically (SplitButton.kt:804-828, 930-954): towards the end by the
        // offset of the shape
        transform: Translate {
            x: control.trailing ? (control.mirrored ? -1 : 1) * shape.opticalOffset : 0
        }
    }

    HoverSensor {
        id: sensor

        onHoveredChanged: control.hoverOrder = control.orderOf(sensor.hovered)
    }

    background: ButtonContainer {
        control: control
        topLeftRadius: shape.topLeftRadius
        topRightRadius: shape.topRightRadius
        bottomLeftRadius: shape.bottomLeftRadius
        bottomRightRadius: shape.bottomRightRadius
        hovered: sensor.hovered
        color: control.enabled ? control.backgroundColor : control.disabledBackgroundColor
        // outlinedButtonBorder (B:1528-1539): 1 wide, outlineVariant, at 0.1 when disabled
        outlineColor: control.variant !== SplitButtonDefaults.Outlined ? "#00000000" : Qt.rgba(control.colors.outlineVariant.r, control.colors.outlineVariant.g, control.colors.outlineVariant.b, control.enabled ? 1 : 0.1)
        outlineWidth: 1
        overlayColor: control.foregroundColor
        elevation: !control.enabled ? 0 : control.hoverOrder > control.pressOrder && control.hoverOrder > control.focusOrder ? control.hoveredElevation : control.restElevation
        shadowColor: control.colors.shadow
    }

    Component {
        id: checkedLayer

        // drawOutline(color = contentColor, alpha = TrailingButtonStateLayerAlpha)
        // (SplitButton.kt:421, 902-911)
        Rectangle {
            anchors.fill: parent
            topLeftRadius: shape.topLeftRadius
            topRightRadius: shape.topRightRadius
            bottomLeftRadius: shape.bottomLeftRadius
            bottomRightRadius: shape.bottomRightRadius
            color: Qt.rgba(control.contentColor.r, control.contentColor.g, control.contentColor.b, control.contentColor.a * 0.1)
            visible: control.checkable && control.checked
        }
    }
}
