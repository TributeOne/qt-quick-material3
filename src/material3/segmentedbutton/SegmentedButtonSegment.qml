// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the TextButton its SegmentedButton builds for each
// segment (segmented_button.dart:579-658) with the Material 3 defaults of the segmented
// button (generated/segmented_button_defaults_m3.g.dart) over those of TextButton
// (generated/text_button_defaults_m3.g.dart, text_button.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md.
// With Material 3 Expressive: which springs of the motion scheme move the label and the
// icons of a segment, from Material's library for Jetpack Compose, Compose Material 3 1.5.0
// (https://developer.android.com/jetpack/androidx/releases/compose-material3,
// commonMain/androidx/compose/material3/SegmentedButton.kt). Copyright 2023 The Android Open
// Source Project. Used under the Apache License, Version 2.0, see THIRD_PARTY_NOTICES.md. The
// Qt integration and all changes are part of this project (BSD-3-Clause, see LICENSE).

pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T
import Material3

// The button of one segment of a SegmentedButton. Not for apps: SegmentedButton creates
// one for each ButtonSegment, gives it its size and place and its state, and reacts to its
// clicked(). The references SB and DEF below are segmented_button.dart and
// generated/segmented_button_defaults_m3.g.dart.
//
// The source makes each segment a TextButton (SB:630-645) with the style of the segmented
// button laid over that of TextButton (SB:550-574, 710-716). What follows from that:
// - The size is a TextButton's: at least 64 x 40, changed by the visual density, and the
//   tap target of the theme (text_button_defaults_m3.g.dart:69-70; SB:550-570 leaves the
//   style's minimumSize out). The paddings are 12 and 8 without an icon
//   (text_button.dart:564) and 12 at the start, 16 at the end with one (SB:604-614), and
//   shrink with the text scale as a TextButton's (text_button.dart:558-570, SB:600-614). The
//   SegmentedButton gives every segment the same size, so the segment is always given its
//   size.
// - The shape is a rectangle without rounded corners (SB:561). The SegmentedButton clips
//   its segments, all they draw, to the stadium inside its outline (SB:1087-1108): only the
//   outer ends are rounded, and nothing reaches the outline's stroke or the room of the tap
//   target above and below it. Here the container is that clipped area: the insets take it
//   in from the segment's box, by verticalInset above and below and by 1 at an outer end,
//   and the outer corners have the radius of half its height. The state layer and the
//   ripple are clipped with it. The label and the icon are not: a label of more lines than
//   the segment has room for reaches out of the container, and the SegmentedButton then
//   clips the segments to the stadium itself (SegmentedButton.qml). The ripple still grows
//   in the TextButton's whole box, the segment's box with the tap target: the
//   SegmentedButton gives its children that height
//   (segmented_button.dart:1060-1073), the tap target's padding hands it on to the
//   InkWell (button_style_button.dart:725-731), and the ripple takes its target radius and
//   middle from the InkWell's box (ink_ripple.dart:43-53, 239-244).
// - The colors are those of DEF for the segment's states, selected included: the fill only
//   while selected and enabled, the label and the icon in the foreground color, which
//   changes over 200 ms while the fill changes at once (material.dart:471-475, 550;
//   button_style_button.dart:578-582).
// - The icon beside the label is the check while the segment is selected and the
//   SegmentedButton shows it, else the segment's own icon where it has a label
//   (SB:582-586), 18 pixels (DEF:82), 8 before the label (SB:621-627), less at a text scale
//   above 1 (SB:615-623).
// - A segment without a label has its own icon in the label's place (SB:580): the icon
//   alone in the middle, with the paddings 12 and 12 of a TextButton without an icon, since
//   it has none beside it (SB:584-585); selected with the check, the check, the gap and its
//   icon, with the paddings 12 and 16. The icon has the label's color and the size of an
//   icon (button_style_button.dart:578-582, DEF:82).
//
// The segment's tooltip is a Tooltip around the button (SB:647-648). For assistive
// technology it is the segment's description beside a label, and the name of a segment
// without one: the source has nothing else to name it by, and a tooltip is the label of an
// element without one on iOS (flutter 3.47.9: engine/src/flutter/shell/platform/darwin/ios/
// framework/Source/SemanticsObject.mm:528-530), as with an IconButton (IconButton.qml).
//
// Parts, read-only, for measuring and tests: background is the container (the clipped
// area), labelItem the lines of the label, or the icon in its place, and iconItem the square
// of the icon beside it (null where there is none). The segment itself is its tap target.
//
// Known deviations from the source: those of TextButton (see TextButton.qml).
//
// Material 3 Expressive (docs/decisions/0032). The source's segment has no form of that
// level, and its shape and sizes stay those of Material 3. Compose's segment moves its label
// aside by the fast spatial spring of the motion scheme when the check comes or goes
// (CSB:391, 428-454), lets the check grow from nothing at its lower left corner by that
// spring while it fades in by the default effects spring and takes it away at once
// (CSB:649-661), and fades a segment's own icon and the check into each other by the default
// effects spring (CSB:664-670). Here, when the segment's theme has that level at the moment
// its check comes or goes, with the numbers of Springs for Theme.motionScheme:
// - the label, or the icon in its place, goes from where it is shown to where the source
//   lays it out now, by the fast spatial spring: the distance left is a shift of the content
//   that the spring takes to 0, with the velocity it has. Nothing keeps it between the two
//   places.
// - the check has the scale of the fast spatial spring from 0 to 1, not below 0, about its
//   lower left corner, and the opacity of the default effects spring, between 0 and 1. A
//   check that goes is gone at once.
// - where a segment has its own icon beside its label, the one that goes stays where it is
//   and fades out while the one that comes fades in, by the default effects spring; one
//   that turns round on its way goes on from the opacity it has, from rest.
// - a change while a spring is on its way bends it, also when the theme has gone back to
//   Material 3 meanwhile: a way that began with springs ends with them.
// The places and sizes at the ends are the source's. A SegmentedButton without a width of
// its own changes the width of its segments at once when a check comes, as in the source;
// the label then moves by what is left of the way inside its segment. The springs are made
// with the first such change (SpringParts); a segment of Material 3 has none.
//
// Short references: CSB is compose material3: SegmentedButton.kt.
T.Button {
    id: control

    // The segment this button draws
    required property ButtonSegment segment

    // Whether the segment is selected: in the SegmentedButton's selected (SB:581)
    property bool selected: false

    // Whether the check is shown while selected (SB:575-577, 582), and its icon's name
    property bool showSelectedIcon: true
    property string selectedIcon: "check"

    // Whether the segment is at the left or the right end of the SegmentedButton, which
    // rounds its container there
    property bool leftEnd: false
    property bool rightEnd: false

    // What the container is taken in from the top and the bottom of the segment: half of
    // the SegmentedButton's padding of the tap target and the outline's stroke
    // (SB:1087-1093)
    property real verticalInset: 0

    // The parts, for measuring and tests
    readonly property Item labelItem: content.labelItem
    readonly property Item iconItem: content.iconItem
    // The icon that fades out while another one fades in, with Material 3 Expressive; null
    // while there is none
    property Icon outgoingIconItem: null

    // Material 3 Expressive (see above), not for apps: whether the check is shown; the
    // springs of the label's shift, of the check's scale and of the opacity of the icon
    // that comes, null until they are first needed; the name of the icon before the last
    // change; and whether the segment has been made
    property bool checkShown: false
    property SpringMotion shiftSpring: null
    property SpringMotion scaleSpring: null
    property SpringMotion fadeSpring: null
    property string iconBefore
    property bool made: false

    // Where the source lays out the label, or the icon in its place, in the segment
    function labelRestX(): real {
        const label = content.labelItem;
        return label === null ? 0 : label.mapToItem(control, 0, 0).x - content.labelShift;
    }

    // The label is laid out anew: it goes on from where it was shown (CSB:428-443)
    function shiftLabel(before: real) {
        const spring = control.shiftSpring;
        if (spring === null)
            return;
        const shift = before + spring.value - control.labelRestX();
        if (shift === 0 && !spring.running)
            return;
        const velocity = spring.velocity;
        spring.value = shift;
        spring.spring = Springs.spring(control.Theme.motionScheme, Springs.FastSpatial);
        spring.animateTo(0, velocity);
    }

    function dropOutgoingIcon() {
        if (control.outgoingIconItem !== null && !control.fadeSpring.running) {
            control.outgoingIconItem.destroy();
            control.outgoingIconItem = null;
        }
    }

    onSelectedChanged: control.checkChanged()
    onShowSelectedIconChanged: control.checkChanged()

    function checkChanged() {
        const shown = control.selected && control.showSelectedIcon;
        if (control.checkShown === shown)
            return;
        // The content is laid out by checkShown, so it is laid out anew while that is
        // written here: where the label was is asked before, and its shift is there before
        // this function returns. No picture shows the label at its new place first.
        const labelBefore = control.labelRestX();
        control.checkShown = shown;
        const before = control.iconBefore;
        control.iconBefore = control.checkShown ? control.selectedIcon : control.text !== "" ? control.segment.iconName : "";
        if (!control.made)
            return;
        const onTheWay = control.shiftSpring !== null && (control.shiftSpring.running || control.scaleSpring.running || control.fadeSpring.running);
        if (control.Theme.styleVariant !== Theme.Material3Expressive && !onTheWay)
            return;
        if (control.shiftSpring === null) {
            control.shiftSpring = SpringParts.motion.createObject(control) as SpringMotion;
            control.scaleSpring = SpringParts.motion.createObject(control) as SpringMotion;
            control.fadeSpring = SpringParts.motion.createObject(control) as SpringMotion;
            control.scaleSpring.value = 1;
            control.fadeSpring.value = 1;
            control.fadeSpring.finished.connect(control.dropOutgoingIcon);
        }
        const scale = control.scaleSpring;
        const fade = control.fadeSpring;
        const effects = Springs.spring(control.Theme.motionScheme, Springs.DefaultEffects);
        if (before !== "" && control.iconBefore !== "") {
            // Crossfade (CSB:664-670): the icon that goes stays, with what the other lacks
            const shown = Math.max(0, Math.min(1, fade.value));
            if (control.outgoingIconItem === null)
                control.outgoingIconItem = outgoingIcon.createObject(content) as Icon;
            control.outgoingIconItem.name = before;
            scale.value = 1;
            fade.value = 1 - shown;
            fade.spring = effects;
            fade.animateTo(1);
        } else {
            if (control.outgoingIconItem !== null) {
                control.outgoingIconItem.destroy();
                control.outgoingIconItem = null;
            }
            if (control.checkShown) {
                // fadeIn and scaleIn (CSB:653-659)
                scale.value = 0;
                scale.spring = Springs.spring(control.Theme.motionScheme, Springs.FastSpatial);
                scale.animateTo(1);
                fade.value = 0;
                fade.spring = effects;
                fade.animateTo(1);
            } else {
                // ExitTransition.None (CSB:652)
                scale.value = 1;
                fade.value = 1;
            }
            control.shiftLabel(labelBefore);
        }
    }
    Component.onCompleted: {
        control.checkShown = control.selected && control.showSelectedIcon;
        control.iconBefore = control.icon.name;
        control.made = true;
    }

    Component {
        id: outgoingIcon

        Icon {
            x: content.iconItem !== null ? content.iconItem.x : 0
            y: content.iconItem !== null ? content.iconItem.y : 0
            size: 18
            color: defaults.foregroundColor
            opacity: control.fadeSpring !== null ? 1 - Math.max(0, Math.min(1, control.fadeSpring.value)) : 0
        }
    }

    readonly property real cornerRadius: Math.max(0, control.height - control.topInset - control.bottomInset) / 2

    text: control.segment.label
    // SB:582-586: the check, or the segment's icon beside its label; a segment without a
    // label has its icon in the label's place (content.labelIconName)
    icon.name: control.checkShown ? control.selectedIcon : control.text !== "" ? control.segment.iconName : ""
    // SB:643
    enabled: control.segment.enabled

    implicitWidth: geometry.implicitWidth
    implicitHeight: geometry.implicitHeight
    // The clip of SB:1090-1108: 1 in at the outer ends, the stroke's inset
    // (flutter: painting/borders.dart:303, painting/stadium_border.dart:86-91)
    leftInset: control.leftEnd ? 1 : 0
    rightInset: control.rightEnd ? 1 : 0
    topInset: control.verticalInset
    bottomInset: control.verticalInset
    leftPadding: geometry.leftPadding
    rightPadding: geometry.rightPadding
    topPadding: geometry.topPadding
    bottomPadding: geometry.bottomPadding
    // textStyle (DEF:18)
    font: control.Theme.textTheme.labelLarge.font

    // A segment is a button that is selected or not, as the source's Semantics says
    // (SB:651-657), not a check box; see IconButton.qml for what the platforms make of it
    Accessible.role: Accessible.Button
    // The label, or the tooltip of a segment without one (see above)
    Accessible.name: control.text !== "" ? control.text : control.segment.tooltip
    Accessible.selected: control.selected
    // iOS alone is told by Qt that a button is selected, the other platforms that it is
    // checked, and the template writes its own over both, which is false
    // (accessibility/TellsChecked.qml)
    Accessible.checkable: tellsChecked.checkable
    Accessible.checked: tellsChecked.checked
    Accessible.onCheckableChanged: tellsChecked.keep(control.selected)
    Accessible.onCheckedChanged: tellsChecked.keep(control.selected)

    TellsChecked {
        id: tellsChecked

        objectName: "tellsChecked"
        control: control
        selected: control.selected
    }

    // The keyboard gives the focus, a tap or a click does not, as in the source
    // (segmented_button.dart:630). So a text field keeps it, and the on-screen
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

    QtObject {
        id: defaults

        readonly property colorScheme colors: control.Theme.colorScheme

        // foregroundColor (DEF:28-55), which the icon follows (button_style_button.dart:
        // 423-431: the theme's foregroundColor comes before TextButton's iconColor)
        readonly property color foregroundColor: !control.enabled ? Qt.rgba(defaults.colors.onSurface.r, defaults.colors.onSurface.g, defaults.colors.onSurface.b, 0.38) : control.selected ? defaults.colors.onSecondaryContainer : defaults.colors.onSurface
        // backgroundColor (DEF:19-27): none while disabled, also when selected
        readonly property color backgroundColor: control.enabled && control.selected ? defaults.colors.secondaryContainer : "#00000000"
        // overlayColor (DEF:56-79), shown at the opacities below
        readonly property color overlayColor: control.selected ? defaults.colors.onSecondaryContainer : defaults.colors.onSurface
    }

    ButtonGeometry {
        id: geometry

        control: control
        // minimumSize (text_button_defaults_m3.g.dart:69-70)
        minimumWidth: 64
        minimumHeight: 40
        // padding: 12 to the left and right, 8 above and below, scaled as a TextButton's
        // (text_button.dart:558-570); with an icon, the check or one beside a label, 12 at the
        // start and 16 at the end, 4 to the sides at the text scale 2 and 3 (SB:588, 600-614);
        // an icon in the label's place is no icon there
        paddingStart: control.icon.name !== "" ? geometry.scaledPadding(12, 4, 4) : geometry.scaledPadding(12, 8, 4)
        paddingEnd: control.icon.name !== "" ? geometry.scaledPadding(16, 4, 4) : geometry.scaledPadding(12, 8, 4)
        paddingTop: geometry.scaledPadding(8, 0, 0)
        paddingBottom: geometry.scaledPadding(8, 0, 0)
    }

    contentItem: ButtonContent {
        id: content

        text: control.text
        font: control.font
        lineHeight: control.Theme.textTheme.labelLarge.pixelLineHeightFor(control.font.pixelSize)
        color: defaults.foregroundColor
        iconName: control.icon.name
        // the child of a segment without a label (SB:580)
        labelIconName: control.text === "" ? control.segment.iconName : ""
        // iconSize (DEF:82)
        iconSize: 18
        // Row.spacing (SB:615-623)
        spacing: geometry.iconSpacing
        mirrored: control.mirrored
        // 0, 1 and 1; with Material 3 Expressive on their way (see above)
        labelShift: control.shiftSpring !== null ? control.shiftSpring.value : 0
        iconScale: control.scaleSpring !== null ? Math.max(0, control.scaleSpring.value) : 1
        // The check grows from the lower left corner of a box as high as the content, in
        // whose middle it lies (CSB:399, 415: the row is as high as its content and measures
        // the check's box with it; CSB:658: the corner): below the icon by half of what the
        // label's line is higher
        iconScaleDrop: Math.max(0, (content.labelHeight - content.iconSize) / 2)
        iconOpacity: control.fadeSpring !== null ? Math.max(0, Math.min(1, control.fadeSpring.value)) : 1
    }

    // The hover of a mouse, never that of a finger, on every platform; the control's own
    // hovered (and hoverEnabled) is not used
    HoverSensor {
        id: sensor
    }

    // The segment's tooltip around its button (SB:647-657): its description beside a label,
    // which is then the name; without one the tooltip is the name (see above)
    AttachedTooltip {
        target: control
        message: control.segment.tooltip
        excludeFromSemantics: control.text === ""
    }

    background: ButtonContainer {
        control: control
        hovered: sensor.hovered
        color: defaults.backgroundColor
        // the overlay color, at 0.1 pressed, 0.08 hovered and 0.1 focused (DEF:56-79)
        overlayColor: defaults.overlayColor
        pressedOpacity: 0.1
        hoverOpacity: 0.08
        focusOpacity: 0.1
        // the ripple in the segment's whole box, the container's insets around it
        rippleRect: Qt.rect(-control.leftInset, -control.topInset, control.width, control.height)
        // a rectangle (SB:561) rounded at the outer ends by the clip (SB:1090-1108)
        radius: 0
        topLeftRadius: control.leftEnd ? control.cornerRadius : 0
        bottomLeftRadius: control.leftEnd ? control.cornerRadius : 0
        topRightRadius: control.rightEnd ? control.cornerRadius : 0
        bottomRightRadius: control.rightEnd ? control.cornerRadius : 0
        // the source's fill and its clip are antialiased, also at a fractional edge
        // between two segments (flutter 3.47.9: engine/src/flutter/lib/ui/painting.dart:
        // 1381-1387)
        antialiasing: true
        // no elevation (DEF:81) and no side (text_button_defaults_m3.g.dart:99)
    }
}
