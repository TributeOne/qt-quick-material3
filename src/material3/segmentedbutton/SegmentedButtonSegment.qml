// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.13.0,
// https://github.com/flutter/packages): the TextButton its SegmentedButton builds for each
// segment (segmented_button.dart:579-658) with the Material 3 defaults of the segmented
// button (generated/segmented_button_defaults_m3.g.dart) over those of TextButton
// (generated/text_button_defaults_m3.g.dart, text_button.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import QtQuick.Templates as T
import Material3

// The button of one segment of a SegmentedButton. Not for apps: SegmentedButton creates
// one for each ButtonSegment, gives it its size and place and its state, and reacts to its
// clicked(). The references SB and DEF below are segmented_button.dart and
// generated/segmented_button_defaults_m3.g.dart.
//
// The source makes each segment a TextButton (SB:630-645) with the style of the segmented
// button laid over that of TextButton (SB:550-574, 710-711). What follows from that:
// - The size is a TextButton's: at least 64 x 40, changed by the visual density, and the
//   tap target of the theme (text_button_defaults_m3.g.dart:69-70; SB:550-570 leaves the
//   style's minimumSize out). The paddings are 12 and 8 without an icon
//   (text_button.dart:465) and 12 at the start, 16 at the end with one (SB:604-614), and
//   shrink with the text scale as a TextButton's (text_button.dart:459-471, SB:600-614). The
//   SegmentedButton gives every segment the same size, so the segment is always given its
//   size.
// - The shape is a rectangle without rounded corners (SB:561). The SegmentedButton clips
//   its segments, all they draw, to the stadium inside its outline (SB:1082-1103): only the
//   outer ends are rounded, and nothing reaches the outline's stroke or the room of the tap
//   target above and below it. Here the container is that clipped area: the insets take it
//   in from the segment's box, by verticalInset above and below and by 1 at an outer end,
//   and the outer corners have the radius of half its height. The state layer and the
//   ripple are clipped with it. The label and the icon are not: a label of more lines than
//   the segment has room for reaches out of the container, and the SegmentedButton then
//   clips the segments to the stadium itself (SegmentedButton.qml). The ripple still grows
//   in the TextButton's whole box, the segment's box with the tap target: the
//   SegmentedButton gives its children that height
//   (segmented_button.dart:1055-1068), the tap target's padding hands it on to the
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
    // (SB:1082-1088)
    property real verticalInset: 0

    // The parts, for measuring and tests
    readonly property Item labelItem: content.labelItem
    readonly property Item iconItem: content.iconItem

    readonly property real cornerRadius: Math.max(0, control.height - control.topInset - control.bottomInset) / 2

    text: control.segment.label
    // SB:582-586: the check, or the segment's icon beside its label; a segment without a
    // label has its icon in the label's place (content.labelIconName)
    icon.name: control.selected && control.showSelectedIcon ? control.selectedIcon : control.text !== "" ? control.segment.iconName : ""
    // SB:643
    enabled: control.segment.enabled

    implicitWidth: geometry.implicitWidth
    implicitHeight: geometry.implicitHeight
    // The clip of SB:1085-1103: 1 in at the outer ends, the stroke's inset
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
    // Only iOS is told by Qt that a button is selected; macOS, Windows and Android say
    // whether it is checked, and that only of one that can be (Qt 6.11.3:
    // quiaccessibilityelement.mm:176, qcocoaaccessibility.mm:402-406,
    // qwindowsuiamainprovider.cpp:316-319, androidjniaccessibility.cpp:808-809). Both on iOS
    // would say it twice.
    Accessible.checkable: tellsChecked.checkable
    Accessible.checked: tellsChecked.checked
    // The template writes its own over them, which is false, when the button is made while
    // assistive technology is on, and when that is switched on later
    // (QQuickAbstractButton::accessibilityActiveChanged())
    Accessible.onCheckableChanged: tellsChecked.keep()
    Accessible.onCheckedChanged: tellsChecked.keep()

    QtObject {
        id: tellsChecked

        objectName: "tellsChecked"

        property bool checkable: Qt.platform.os !== "ios"
        readonly property bool checked: tellsChecked.checkable && control.selected

        onCheckableChanged: tellsChecked.keep()
        onCheckedChanged: tellsChecked.keep()

        function keep(): void {
            if (control.Accessible.checkable !== tellsChecked.checkable)
                control.Accessible.checkable = tellsChecked.checkable;
            if (control.Accessible.checked !== tellsChecked.checked)
                control.Accessible.checked = tellsChecked.checked;
        }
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
        // (text_button.dart:459-471); with an icon, the check or one beside a label, 12 at the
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
        // a rectangle (SB:561) rounded at the outer ends by the clip (SB:1085-1103)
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
