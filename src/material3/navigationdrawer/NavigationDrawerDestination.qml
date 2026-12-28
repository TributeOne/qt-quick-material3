// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): its NavigationDrawerDestination
// (navigation_drawer.dart:219) with what is built around it (navigation_drawer.dart:168-189,
// 336-486), the NavigationIndicator of its navigation bar (navigation_bar.dart:858-913), the
// Material 3 defaults (generated/navigation_drawer_defaults_m3.g.dart) and the colors its
// InkWell takes from the theme (ink_well.dart, theme_data.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import QtQuick.Templates as T
import Material3

// One destination of a NavigationDrawer: an extra type of this style (docs/decisions/0015).
// The references ND and DEF below are navigation_drawer.dart and
// generated/navigation_drawer_defaults_m3.g.dart, NB is navigation_bar.dart.
//
// From Qt: text is the label (ND:263), icon.name the icon, by its name as Icon has it
// (ND:244); enabled (ND:268) and clicked() as with every button. selectedIcon is the name of
// the icon while it is chosen; empty, the same icon (ND:256, 288). backgroundColor is laid
// behind the whole row, the padding at its sides too (ND:236, 425-427); at first it is
// transparent.
//
// The drawer sets selected, index (its place among the destinations), count (how many there
// are), indicatorColor and tilePadding. chosen(index) is told with clicked().
//
// The tile is as wide as the list less tilePadding at both sides and 56 high (ND:415-423;
// DEF:14), at every text size. In it, from the start: 16, the icon of 24, 12, the label
// (ND:403-410; DEF:39), in the middle of its height. The indicator is a stadium of 336 x 56,
// no wider than the tile (DEF:15-16; 280 in a drawer of 304), in the middle of it. When the
// choice changes it grows in its width from 0.4 of it, from its middle, in 500 ms along
// Curves.easeInOutCubicEmphasized (ND:170; NB:866-885), and shrinks the same way back; it is
// drawn until 100 ms after the choice left it (navigationbar/navigationmotion.h).
//
// The colors (DEF:33, 36-60): the icon and the label onSecondaryContainer while chosen, else
// onSurfaceVariant, and onSurfaceVariant at 0.38 while disabled. They change at once when the
// choice does (ND:297, 312-314). The label is labelLarge.
//
// The ink (ND:382-386) covers the tile in the shape of a stadium: hover the theme's
// hoverColor, black or white at 0.04, focus its focusColor at 0.12 (ink_well.dart:1076-1078;
// theme_data.dart:563-564), no highlight while pressed (highlightColor transparent), and the
// ripple in the theme's splashColor (ink_well.dart:1132-1135, theme_data.dart:598), over the
// indicator and under the icon; that of a finger begins 100 ms after it went down (ink/TapDown.qml).
// A disabled destination has none (ND:384).
//
// For assistive technology it has the label as its name, "Tab 1 of 3" as its description and is
// selected while it is chosen (ND:460-476; material_localizations.dart:1172-1176; the source
// has the two in one label). The source gives it no role; Qt wants one, and it is a tab, as the
// destination of a NavigationBar is there and Compose's item is (compose material3:
// NavigationDrawer.kt:1139). Pressing it chooses it.
//
// Material 3 Expressive: no difference. The source has no form of that level, and Compose's
// NavigationDrawerItem moves nothing: its colors, the indicator's among them, change at once
// (compose material3: NavigationDrawer.kt:1287-1307). So the indicator keeps the source's
// 500 ms there.
//
// Parts, for measuring and tests: indicatorItem, the indicator as drawn (null while it is not
// drawn; it is scaled in its width by a transform, so its own box is the whole one), iconItem
// the square of the icon, labelItem the line of the label; background is what backgroundColor
// paints.
//
// Known deviations from the source: a label that is longer than the tile ends in an ellipsis,
// where the source's runs out of it (its Row overflows). The ripple of a mouse begins at
// once everywhere; the source's waits as a finger's does where the drawer can be dragged. Space
// presses the destination while it is held, as with the buttons.
// Not ported: the source's icon, selectedIcon and label of any widget; Compose's badge.
T.AbstractButton {
    id: control

    property string selectedIcon: ""
    property color backgroundColor: "#00000000"

    // Set by the drawer
    property bool selected: false
    property int index: -1
    property int count: 0
    property color indicatorColor: control.Theme.colorScheme.secondaryContainer // DEF:33
    property real tilePadding: 12 // ND:77

    // The parts, for measuring and tests
    readonly property Item indicatorItem: motion.indicatorShown ? indicator : null
    readonly property Item iconItem: iconPart
    readonly property Item labelItem: label

    // The tap (ND:180), and an arrow key: the drawer gives the focus to another one
    signal chosen(index: int)
    signal stepped(from: int, by: int)

    x: control.tilePadding
    width: control.parent ? Math.max(0, control.parent.width - 2 * control.tilePadding) : control.implicitWidth
    implicitWidth: 16 + 24 + 12 + label.implicitWidth
    implicitHeight: 56 // DEF:14
    padding: 0
    // the background is that of the row
    leftInset: -control.tilePadding
    rightInset: -control.tilePadding
    font: control.Theme.textTheme.labelLarge.font // DEF:52

    Accessible.role: Accessible.PageTab
    Accessible.name: control.text
    Accessible.description: control.index < 0 ? "" : qsTr("Tab %1 of %2").arg(control.index + 1).arg(control.count) // material_localizations.dart:1172-1176
    Accessible.selected: control.selected
    Accessible.onPressAction: {
        if (control.enabled)
            control.click();
    }
    // as NavigationDestination.qml has it (accessibility/TellsChecked.qml)
    Accessible.checkable: tellsChecked.checkable
    Accessible.checked: tellsChecked.checked
    Accessible.onCheckableChanged: tellsChecked.keep(control.selected)
    Accessible.onCheckedChanged: tellsChecked.keep(control.selected)

    // The keyboard gives the focus, a tap or a click does not: the source's InkWell takes none
    focusPolicy: Qt.TabFocus
    onClicked: control.chosen(control.index)
    Component.onCompleted: motion.completed()

    Keys.onPressed: event => inkPress.notePress(event)
    // Return and Enter click it as Space does, which comes from the template: the source's
    // ActivateIntent (flutter 3.47.9: widgets/app.dart:1265-1267, 1346-1348)
    Keys.onReturnPressed: control.click()
    Keys.onEnterPressed: control.click()
    // DirectionalFocusIntent (flutter 3.47.9: widgets/app.dart:1277-1282)
    Keys.onUpPressed: control.stepped(control.index, -1)
    Keys.onDownPressed: control.stepped(control.index, 1)

    TellsChecked {
        id: tellsChecked

        control: control
        selected: control.selected
    }

    HoverSensor {
        id: sensor
    }

    // In the arena of a finger's press are the drags of the list and of the drawer too
    TapDown {
        id: inkPress

        control: control
        onCanceled: pressLayer.cancel()
        onConfirmed: pressLayer.confirm()
    }

    background: Rectangle {
        color: control.backgroundColor
        visible: control.backgroundColor.a > 0
    }

    contentItem: Item {
        id: tile

        // The indicator's motion is the source's at both levels (see above): below an item of
        // Material 3 it has no springs
        Item {
            Theme.styleVariant: Theme.Material3

            NavigationMotion {
                id: motion

                selected: control.selected
            }
        }

        // NavigationIndicator (NB:858-913): scaled in x about its middle
        Rectangle {
            id: indicator

            anchors.centerIn: parent
            width: Math.min(336, tile.width) // DEF:16
            height: Math.min(56, tile.height)
            radius: Shapes.full // StadiumBorder (DEF:15)
            color: control.indicatorColor
            visible: motion.indicatorShown
            antialiasing: true
            transform: Scale {
                origin.x: indicator.width / 2
                xScale: motion.indicatorScale
            }
        }

        // Hover and focus (ink_well.dart:1076-1078)
        StateLayer {
            anchors.fill: parent
            radius: Shapes.full
            enabled: control.enabled
            color: control.Theme.dark ? "#ffffff" : "#000000" // theme_data.dart:563-564
            hoverOpacity: 0.04 // theme_data.dart:564
            focusOpacity: 0.12 // theme_data.dart:563
            hovered: sensor.hovered
            focused: control.visualFocus
        }

        // The press: no highlight (ND:383), the ripple in splashColor (theme_data.dart:598;
        // ink_well.dart:1132-1135); its alpha is the opacity
        StateLayer {
            id: pressLayer

            objectName: "pressLayer"
            anchors.fill: parent
            radius: Shapes.full
            enabled: control.enabled
            color: "#00000000"
            rippleColor: control.Theme.dark ? "#40cccccc" : "#66c8c8c8"
            pressedOpacity: 1
            pressed: inkPress.down
            pressX: control.pressX
            pressY: control.pressY
        }

        Icon {
            id: iconPart

            x: control.mirrored ? tile.width - 16 - iconPart.width : 16 // ND:405
            y: (tile.height - iconPart.height) / 2
            size: 24 // DEF:39
            name: control.selected && control.selectedIcon !== "" ? control.selectedIcon : control.icon.name
            color: label.color
        }

        Text {
            id: label

            // ND:405-408
            readonly property real start: 16 + 24 + 12

            x: control.mirrored ? tile.width - label.start - label.width : label.start
            y: (tile.height - label.height) / 2
            width: Math.min(label.implicitWidth, Math.max(0, tile.width - label.start))
            height: label.lineHeight
            // the control has the name
            Accessible.ignored: true
            text: control.text
            textFormat: Text.PlainText
            elide: Text.ElideRight
            font: control.font
            // DEF:41-45, 53-58
            color: !control.enabled ? Qt.rgba(control.Theme.colorScheme.onSurfaceVariant.r, control.Theme.colorScheme.onSurfaceVariant.g, control.Theme.colorScheme.onSurfaceVariant.b, 0.38) : control.selected ? control.Theme.colorScheme.onSecondaryContainer : control.Theme.colorScheme.onSurfaceVariant
            lineHeightMode: Text.FixedHeight
            lineHeight: control.Theme.textTheme.labelLarge.pixelLineHeight
            topPadding: TextLeading.topPadding(label.font, label.lineHeight, Text.AlignTop)
            bottomPadding: TextLeading.bottomPadding(label.font, label.lineHeight, Text.AlignTop)
        }
    }
}
