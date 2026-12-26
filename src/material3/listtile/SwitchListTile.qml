// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): its SwitchListTile (switch_list_tile.dart) on its
// ListTile (list_tile.dart) with the defaults of Material 3.
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import QtQuick.Templates as T
import Material3

// A list tile with a switch at its end; a tap anywhere on the tile toggles it. The
// source's SwitchListTile (switch_list_tile.dart:187), with its names:
//
//     SwitchListTile {
//         width: parent.width
//         title: "Title"
//         checked: true
//         onToggled: console.log(checked)
//     }
//
// From Qt (QtQuick.Templates.SwitchDelegate): checked (the source's value), toggled() (its
// onChanged, after the user toggled), enabled, and the paddings as in ListTile. Unlike the
// source's, the tile keeps its state itself, as Qt's controls do: bind checked, or read it
// in onToggled.
//
// The layout, the texts, the states and the keyboard are ListTile's; the differences:
// - secondary is the item at the start (the source's leading side of the default
//   controlAffinity, switch_list_tile.dart:644-648); the end belongs to the switch.
// - The switch is 60 by 40 on every platform: the tile asks for the tap target size
//   shrinkWrap (switch_list_tile.dart:621).
// - The texts and icons of a selected tile have the color scheme's secondary
//   (switch_list_tile.dart:653-657, 660). There are no textColor, iconColor and
//   selectedColor: the source's SwitchListTile has none.
// - There is no interactive: the source's SwitchListTile has no such case, and a switch
//   tile without onChanged is a disabled one (switch_list_tile.dart:81, 668), which is
//   enabled false here.
//
// For assistive technology it is a list item with the title as its name, the subtitle as
// its description, the selected state and the checked state. On iOS it is a switch named by both
// texts (listtiletexts.h).
//
// For measuring and tests, read-only: background is the container, titleItem and
// subtitleItem as in ListTile, leadingItem is secondary, and trailingItem is the box of
// the switch (the indicator).
//
// The switch is a whole Switch, as in the source (switch_list_tile.dart:612-638): it can be
// dragged, and it shows the thumb and the circle of a press and the circle of a mouse over it
// (Switch.qml). A tap beside it changes the value, and the thumb goes its way without them
// (switch_list_tile.dart:668-673). The focus belongs to the tile (ExcludeFocus, :613). A press
// that is held on the switch beyond the press timeout shows on the tile too, and its ripple is
// canceled at the release: in the source both hear of the press, and the switch, which lies
// inside, gets the tap (flutter: gestures/tap.dart:212, 343-354, gestures/arena.dart:251-263).
//
// A press that goes more than 18 pixels away without a drag of the switch is no tap: the
// ripple is canceled and the release changes nothing (flutter:
// gestures/recognizer.dart:721-737). pressed stays true until the release, Qt's way for a
// switch.
//
// A tile that is the delegate of a ListView with reuseItems shows the value of its new row
// at once. One inside a delegate needs settle(), as a Switch does.
//
// Not ported: the switch's own colors and thumb icon, controlAffinity and the adaptive
// variant.
T.SwitchDelegate {
    id: control

    property string title
    property string subtitle
    // As in ListTile: items in place of the title and the subtitle
    property Item titleContent: null
    property Item subtitleContent: null
    // The item at the start, on the other side of the switch
    property Item secondary: null

    property bool isThreeLine: false
    property bool dense: false
    property bool selected: false

    // As in ListTile
    property real horizontalTitleGap: 16
    property real minVerticalPadding: 8
    property real minLeadingWidth: 24
    property real minTileHeight: content.defaultTileHeight
    property int titleElide: Text.ElideNone
    property int subtitleElide: Text.ElideNone
    property int titleMaximumLineCount: 2147483647
    property int subtitleMaximumLineCount: 2147483647
    property color tileColor: "#00000000"
    property color selectedTileColor: "#00000000"

    readonly property Item titleItem: content.titleItem
    readonly property Item subtitleItem: content.subtitleItem
    readonly property Item leadingItem: control.secondary
    readonly property Item trailingItem: control.indicator

    // As in Switch
    function settle() {
        box.settle();
    }

    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset, implicitContentWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset, implicitContentHeight + topPadding + bottomPadding)

    // generated/list_tile_defaults_m3.g.dart:13
    leftPadding: control.mirrored ? 24 : 16
    rightPadding: control.mirrored ? 16 : 24
    topPadding: 0
    bottomPadding: 0

    // The source's tile takes the focus from the keyboard, not from a tap
    // (list_tile.dart:993); a delegate of the templates takes none by itself.
    focusPolicy: Qt.TabFocus
    // A word still being composed is in a text field's text before toggled()
    // (textfield/composedtext.h)
    onPressedChanged: {
        if (!control.pressed)
            ComposedText.commit();
    }

    Accessible.role: content.toldAsOnIos ? Accessible.Switch : Accessible.ListItem
    Accessible.name: content.toldName
    Accessible.description: content.toldDescription
    Accessible.selectable: true
    Accessible.selected: control.selected
    Accessible.checkable: true
    Accessible.checked: control.checked

    Keys.onReturnPressed: control.click()
    Keys.onEnterPressed: control.click()
    // only a release is a tap (StateLayer.confirm)
    onDownChanged: {
        if (!control.down)
            container.cancel();
    }
    onReleased: {
        // a tap on the switch is not the tile's
        if (!box.motion.pressOnSwitch)
            container.confirm();
    }

    // The tile shows another row of a ListView now
    ListView.onReused: box.settle()

    // The source's Switch inside the tile, with MaterialTapTargetSize.shrinkWrap
    // (switch_list_tile.dart:621). The content places it as its trailing item.
    indicator: SwitchIndicator {
        id: box

        button: control
        checked: control.checked
        pressed: control.pressed
        // The mouse over the box of the switch: the tile's sensor knows where it is
        hovered: sensor.hovered && box.contains(box.mapFromItem(control, sensor.point.position))
        // The tap was lost, or it is the switch's
        onPressChanged: {
            if (box.motion.tapLost || (box.motion.pressOnSwitch && !box.motion.tapDown))
                container.cancel();
        }
        mirrored: control.mirrored
    }

    // the hover of a mouse, never that of a finger
    HoverSensor {
        id: sensor
    }

    background: ListTileBackground {
        id: container

        color: control.selected ? control.selectedTileColor : control.tileColor
        focused: control.visualFocus
        hovered: sensor.hovered
        pressed: control.down && !box.motion.tapLost && (!box.motion.pressOnSwitch || box.motion.tapDown)
        pressX: control.pressX
        pressY: control.pressY
    }

    contentItem: ListTileContent {
        id: content

        title: control.title
        subtitle: control.subtitle
        leading: control.secondary
        titleContent: control.titleContent
        subtitleContent: control.subtitleContent
        trailing: control.indicator
        isThreeLine: control.isThreeLine
        dense: control.dense
        selected: control.selected
        mirrored: control.mirrored
        horizontalTitleGap: control.horizontalTitleGap
        minVerticalPadding: control.minVerticalPadding
        minLeadingWidth: control.minLeadingWidth
        minTileHeight: control.minTileHeight
        titleElide: control.titleElide
        subtitleElide: control.subtitleElide
        titleMaximumLineCount: control.titleMaximumLineCount
        subtitleMaximumLineCount: control.subtitleMaximumLineCount
        // switch_list_tile.dart:653-657: no switch theme, so the color scheme's secondary
        selectedColor: control.Theme.colorScheme.secondary
    }
}
