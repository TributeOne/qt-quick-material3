// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): its NavigationRailDestination (navigation_rail.dart:
// 1131) with what its NavigationRail builds of it (navigation_rail.dart:530-562, 651-1105), the
// Material 3 defaults (generated/navigation_rail_defaults_m3.g.dart) and the colors its
// InkResponse takes from the theme (ink_well.dart, theme_data.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md.
// With Material 3 Expressive: what of a destination fades and what changes its color on a
// way (the indicator, the label, the color of the icon), from Material's library for Jetpack
// Compose, Compose Material 3 1.5.0
// (https://developer.android.com/jetpack/androidx/releases/compose-material3,
// commonMain/androidx/compose/material3/NavigationRail.kt), see navigationmotion.h. Copyright
// 2021 The Android Open Source Project. Used under the Apache License, Version 2.0, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import QtQuick.Templates as T
import Material3

// One destination of a NavigationRail: the source's NavigationRailDestination, an extra type of
// this style (docs/decisions/0015) on the template TabButton, as NavigationDestination is. The
// references NR and DEF below are navigation_rail.dart and
// generated/navigation_rail_defaults_m3.g.dart.
//
// From Qt: text is the label (NR:1186), icon.name the icon, by its name as Icon has it (NR:1160);
// checked is whether it is the chosen destination; enabled is the source's disabled turned
// round (NR:1192), clicked() and toggled() as with every button. selectedIcon is the name of the
// icon while it is chosen; empty, the same icon (NR:1145, 536-538).
//
// The layout: the icon box, the indicator's 56 x 32 (NR:27-28, 1095-1100) with the icon of 24
// (DEF:40, 45) in its middle, the 24 of the icon alone where the rail has no indicator, and the
// label in labelMedium (DEF:30, 35), whose text scale the source does not clamp here:
// - NavigationRail.None (NR:767-807): 6 above and below the icon box (NR:769-770, 1211), as
//   wide as the rail's minWidth. While the rail is extended (NR:807-848) at least as wide as the
//   place between minWidth and minExtendedWidth, with the label beside the icon box, from
//   minWidth on, in the middle of the height: it has its share of its width, and of 8 after it,
//   and fades in over the first quarter of the way.
// - NavigationRail.All (NR:920-965): the label 4 below the icon box (NR:1210) and 12 below it
//   (NR:1211), in the middle of the width, which is at least minWidth and that of the label
//   with 8 at each side (NR:948, 1206).
// - NavigationRail.Selected (NR:849-919): the same for the chosen one. Where it is not chosen the
//   label is transparent and has no height, nor the 4 above it, but keeps its width. Between the
//   two both go together with the choice (navigationmotion.h).
// What is cut off is cut at the destination's box within its paddings (NR:822, 889).
//
// padding (NR:1189) is around that. The source's null stands for 0, and for 8 at the left and
// the right with the labels shown below; so does a padding of 0 here. An app that wants none
// there sets horizontalPadding to 0.
//
// The indicator is a stadium in the rail's indicatorColor behind the icon of the chosen
// destination. When the choice changes it grows in its width from 0.4 of it, from its middle, in
// 200 ms, and shrinks the same way back; it is drawn until 100 ms after the choice left it
// (navigationmotion.h, NavigationIcon.qml).
//
// The colors: the icon onSecondaryContainer while chosen (DEF:45), else onSurfaceVariant (DEF:40);
// the label onSurface (DEF:30, 35); both onSurface at 0.38 while disabled (NR:742-753). They
// change at once when the choice does (NR:542-547).
//
// The ink (NR:968-1055): a tap anywhere on the destination is its press, but the ink is in the
// 56 x 32 of the icon box only, clipped to the indicator's stadium, or to that rectangle where
// the rail has no indicator (customBorder null, NR:551). It is in the middle of the destination's
// width, except beside a label, where it is at the icon box (applyXOffset, NR:811, 1041-1044);
// with paddings that differ at the two sides that is not the place of the icon box, in the
// source as here. Nor is it in y beside a label higher than the box: the box is in the middle of
// that, the ink 6 below the padding (NR:772-775, 1048). In a destination that an app makes
// higher than it asks to be, which the source's column never does (NR:526-530), the ink stays
// on the icon box. Hover is primary at 0.04, the ripple primary at 0.12, both primary itself
// where it is translucent (NR:969-975); while pressed the theme's highlightColor lies over it
// (ink_well.dart:1076; theme_data.dart:597), and the focus is the theme's focusColor
// (ink_well.dart:1077; theme_data.dart:563), since the source gives neither (NR:985-996). The
// ripple of a finger begins at once, but in a rail that scrolls, whose drag is a rival of the
// tap, 100 ms after it went down, or with its lift (NavigationIcon.qml). Space, Return and Enter
// and the press of assistive technology as with NavigationDestination.
//
// For assistive technology it is a tab (SemanticsRole.tab, NR:978), selected while it is chosen
// (NR:979), with the label as name, also where it is not shown (NR:802-803, 829, 909), and its
// place as description, "Tab 1 of 3" (NR:998, 557-560; material_localizations.dart:1172-1176);
// the source merges the two into one label (NR:976). Pressing it chooses it.
//
// Parts, read-only, for measuring and tests: indicatorItem, the indicator as drawn (null while
// it is not drawn; it is scaled in its width by a transform, so its own box is the whole
// 56 x 32), iconItem the square of the icon, labelItem the lines of the label, null while the
// rail shows no labels. background is null: the destination draws its ink in the icon box.
//
// Known deviations from the source: those of NavigationDestination (see there). Return and Enter
// click without a picture of the press, as with the buttons (TextButton.qml), where the source
// starts a ripple and holds highlightColor for 100 ms (ink_well.dart:902, 921-937), which is seen
// in a rail.
//
// Not ported: icons and a label of any widget, and the destination's own indicatorColor and
// indicatorShape (NR:1175, 1178): the source's rail never reads them, it gives every destination
// its own (NR:550-551).
T.TabButton {
    id: control

    // The name of the icon while it is chosen (NR:1172); empty: the same icon
    property string selectedIcon

    // The parts, for measuring and tests
    readonly property Item indicatorItem: iconBox.indicatorItem
    readonly property Item iconItem: iconBox.iconItem
    readonly property Item labelItem: inner.below || inner.extension > 0 ? label : null

    implicitWidth: inner.below ? Math.max(inner.minWidth, Math.max(inner.iconWidth, label.implicitWidth) + control.leftPadding + control.rightPadding) : Math.max(inner.minWidth + (inner.minExtendedWidth - inner.minWidth) * inner.extension, inner.minWidth + (label.implicitWidth + 8) * inner.extension) + control.leftPadding + control.rightPadding
    implicitHeight: control.topPadding + control.bottomPadding + (inner.below ? inner.iconHeight + inner.labelShare * (4 + label.height) + 12 : inner.besideHeight)

    padding: 0
    horizontalPadding: control.padding !== 0 || !inner.below ? control.padding : 8 // NR:797-798, 813, 886-888, 945-947, 1206
    font: control.Theme.textTheme.labelMedium.font // DEF:30, 35

    Accessible.role: Accessible.PageTab
    Accessible.name: control.text
    Accessible.description: inner.index < 0 ? "" : qsTr("Tab %1 of %2").arg(inner.index + 1).arg(inner.column.count) // material_localizations.dart:1172-1176
    Accessible.selected: control.checked
    Accessible.onPressAction: {
        if (control.enabled)
            control.click();
    }
    // As NavigationDestination.qml (accessibility/TellsChecked.qml)
    Accessible.checkable: tellsChecked.checkable
    Accessible.checked: tellsChecked.checked
    Accessible.onCheckableChanged: tellsChecked.keep(control.checked)
    Accessible.onCheckedChanged: tellsChecked.keep(control.checked)

    // The keyboard gives the focus, a tap or a click does not, as with NavigationDestination
    focusPolicy: Qt.TabFocus
    // A word still being composed is in a text field's text before the choice changes
    // (textfield/composedtext.h)
    onPressedChanged: {
        if (!control.pressed)
            ComposedText.commit();
    }
    // What the rail chose while it and its destinations were made is shown at once
    // (navigationmotion.h)
    Component.onCompleted: motion.completed()
    // One that comes into a rail has no way there either (NR:443-447); its column tells the others
    onParentChanged: motion.settle()

    Keys.onPressed: event => iconBox.notePress(event)
    // Return and Enter click it as Space does, which comes from the template: the source's
    // ActivateIntent (flutter 3.47.9: widgets/app.dart:1265-1267, 1346-1348, chosen at
    // 1392-1403)
    Keys.onReturnPressed: control.click()
    Keys.onEnterPressed: control.click()
    // DirectionalFocusIntent (flutter 3.47.9: widgets/app.dart:1277-1282)
    Keys.onUpPressed: event => event.accepted = inner.focusBeside(-1)
    Keys.onDownPressed: event => event.accepted = inner.focusBeside(1)

    // What the destination asks its rail, not for apps
    QtObject {
        id: inner

        // The column it is in and the rail around that, null outside of one
        readonly property NavigationRailDestinations column: control.parent as NavigationRailDestinations
        readonly property NavigationRail rail: inner.column === null ? null : inner.column.rail as NavigationRail
        // order: the place is another one when that changes
        readonly property int index: inner.column === null || inner.column.order < 0 ? -1 : inner.column.indexOf(control)

        readonly property int labelType: inner.rail === null ? NavigationRail.None : inner.rail.labelType
        // Whether the label is below the icon, and how far the one beside it is there
        readonly property bool below: inner.labelType !== NavigationRail.None
        readonly property real extension: inner.below || inner.rail === null ? 0 : inner.rail.extendedProgress
        // The share of the label below the icon in the layout (NR:850, 862-866, 904-907)
        readonly property real labelShare: motion.layoutValue

        readonly property real minWidth: inner.rail === null ? 80 : inner.rail.minWidth
        readonly property real minExtendedWidth: inner.rail === null ? 256 : inner.rail.minExtendedWidth
        readonly property bool useIndicator: inner.rail === null || inner.rail.useIndicator
        // The icon with the indicator behind it or alone (_AddIndicator, NR:1081-1104)
        readonly property real iconWidth: inner.useIndicator ? motion.indicatorWidth : 24
        readonly property real iconHeight: inner.useIndicator ? motion.indicatorHeight : 24

        // The height without a label below the icon: 6 above and below that, or a higher label's
        readonly property real besideHeight: Math.max(12 + inner.iconHeight, inner.extension > 0 ? label.height : 0)

        // NR:969-975
        function inkOf(opacity: real): color {
            const primary = control.Theme.colorScheme.primary;
            return primary.a < 1 ? primary : Qt.rgba(primary.r, primary.g, primary.b, opacity);
        }

        // Gives the focus to the next enabled destination in the direction of the index; false
        // where there is none
        function focusBeside(step: int): bool {
            if (inner.column === null)
                return false;
            for (let index = inner.index + step; index >= 0 && index < inner.column.count; index += step) {
                const item = inner.column.itemAt(index);
                if (item !== null && item.enabled && item.visible) {
                    item.forceActiveFocus(Qt.TabFocusReason);
                    return true;
                }
            }
            return false;
        }
    }

    TellsChecked {
        id: tellsChecked

        objectName: "tellsChecked"
        control: control
        selected: control.checked
    }

    // The selection and the indicator's fade (navigationmotion.h)
    NavigationMotion {
        id: motion

        place: NavigationMotion.InRail
        selected: control.checked
        labelBehavior: inner.labelType === NavigationRail.All ? NavigationMotion.AlwaysShow : inner.labelType === NavigationRail.Selected ? NavigationMotion.OnlyShowSelected : NavigationMotion.AlwaysHide
    }

    // No animated segue if the number of destinations changes (NR:443-447)
    Connections {
        function onSettled() {
            motion.settle();
        }

        target: inner.column
    }

    background: null

    contentItem: Item {
        id: layout

        // The middle of the icon box, from the left: beside a label it is that of the first
        // minWidth (NR:779-792, 823-826)
        readonly property real iconMiddle: inner.below ? layout.width / 2 : control.mirrored ? layout.width - inner.minWidth / 2 : inner.minWidth / 2
        // The middle of the ink, from the left of the destination (NR:1040-1044; indicatorOffset
        // of 772-775 has the left padding in both directions)
        readonly property real inkMiddle: {
            if (inner.extension === 0)
                return control.width / 2;
            const offset = inner.minWidth / 2 + control.leftPadding;
            return control.mirrored ? control.width - offset : offset;
        }

        NavigationIcon {
            id: iconBox

            x: layout.iconMiddle - iconBox.width / 2
            // Beside a label higher than the box the box is in the middle (the Row, NR:823)
            y: inner.below ? 0 : (layout.height - inner.iconHeight) / 2
            control: control
            motion: motion
            indicatorColor: inner.rail === null ? control.Theme.colorScheme.secondaryContainer : inner.rail.indicatorColor
            hasIndicator: inner.useIndicator
            inkShift: layout.inkMiddle - control.leftPadding - layout.iconMiddle
            // 6 below the padding also where a higher label has the icon box lower (NR:772-775,
            // 1048), counted in the source's height, not in one that an app gives
            inkDrop: inner.below ? 0 : 6 - (inner.besideHeight - inner.iconHeight) / 2
            hoverOpacity: 0 // the one of its own below
            highlightColor: control.Theme.dark ? "#40cccccc" : "#66bcbcbc" // theme_data.dart:597
            splashColor: inner.inkOf(0.12)
            // The drag of a rail that scrolls (flutter 3.47.9: widgets/scrollable.dart, whose
            // drag recognizer takes no mouse)
            fingerWaits: inner.rail !== null && inner.rail.scrollsNow
            iconName: motion.forwardOrCompleted && control.selectedIcon !== "" ? control.selectedIcon : control.icon.name
            // With Material 3 Expressive on its way between the two (navigationmotion.h)
            iconColor: !control.enabled ? Qt.rgba(control.Theme.colorScheme.onSurface.r, control.Theme.colorScheme.onSurface.g, control.Theme.colorScheme.onSurface.b, 0.38) : motion.blends ? motion.blend(control.Theme.colorScheme.onSurfaceVariant, control.Theme.colorScheme.onSecondaryContainer) : motion.forwardOrCompleted ? control.Theme.colorScheme.onSecondaryContainer : control.Theme.colorScheme.onSurfaceVariant
            iconY: (inner.iconHeight - iconBox.iconItem.height) / 2

            // The hover in a color of its own (NR:973-975); its alpha is the opacity
            StateLayer {
                objectName: "hoverLayer"
                x: iconBox.inkShift
                y: iconBox.inkDrop
                width: iconBox.width
                height: iconBox.height
                radius: inner.useIndicator ? Shapes.full : 0
                enabled: control.enabled
                color: inner.inkOf(0.04)
                hoverOpacity: 1
                hovered: iconBox.hovered
            }
        }

        // The ClipRect (NR:822, 889): what the label's share leaves out lies beyond
        Item {
            id: labelBox

            anchors.fill: parent
            clip: inner.below ? inner.labelShare < 1 : inner.extension < 1
            visible: inner.below || inner.extension > 0

            Text {
                id: label

                readonly property real room: inner.below ? layout.width : Math.max(0, layout.width - inner.minWidth - 8 * inner.extension)

                x: inner.below ? (layout.width - label.width) / 2 : control.mirrored ? layout.width - inner.minWidth - label.width : inner.minWidth
                y: inner.below ? inner.iconHeight + 4 * inner.labelShare : (layout.height - label.height) / 2
                // All of it is laid out also while it has a share of its width only (Align)
                width: inner.below || inner.extension === 1 ? Math.min(label.implicitWidth, label.room) : label.implicitWidth
                height: label.lineCount * label.lineHeight
                // in whole 255ths, as RenderAnimatedOpacity draws (flutter 3.47.9:
                // rendering/proxy_box.dart:1054, engine/src/flutter/lib/ui/painting.dart:505-507);
                // beside the icon over the first quarter (Interval(0.0, 0.25), NR:808-810)
                opacity: Math.round((inner.below ? motion.labelValue : Math.min(1, inner.extension / 0.25)) * 255) / 255
                // the control has the name
                Accessible.ignored: true
                text: control.text
                textFormat: Text.PlainText
                wrapMode: Text.Wrap
                // TextAlign.start. Qt turns the side round itself where the text inherits the
                // mirroring.
                horizontalAlignment: control.mirrored && !label.LayoutMirroring.enabled ? Text.AlignRight : Text.AlignLeft
                font: control.font
                color: !control.enabled ? Qt.rgba(control.Theme.colorScheme.onSurface.r, control.Theme.colorScheme.onSurface.g, control.Theme.colorScheme.onSurface.b, 0.38) : control.Theme.colorScheme.onSurface
                lineHeightMode: Text.FixedHeight
                lineHeight: control.Theme.textTheme.labelMedium.pixelLineHeight
                topPadding: TextLeading.topPadding(label.font, label.lineHeight, Text.AlignTop)
                bottomPadding: TextLeading.bottomPadding(label.font, label.lineHeight, Text.AlignTop)
            }
        }
    }
}
