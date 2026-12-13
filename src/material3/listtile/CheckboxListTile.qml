// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.13.0,
// https://github.com/flutter/packages): its CheckboxListTile (checkbox_list_tile.dart) on
// its ListTile (list_tile.dart) with the defaults of Material 3.
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import QtQuick.Templates as T
import Material3

// A list tile with a check box; a tap anywhere on the tile changes it. The source's
// CheckboxListTile (checkbox_list_tile.dart:172), with its names:
//
//     CheckboxListTile {
//         width: parent.width
//         title: "Title"
//         checked: true
//         onToggled: console.log(checked)
//     }
//
// From Qt (QtQuick.Templates.CheckDelegate): checked and checkState (the source's value,
// with Qt.PartiallyChecked for null), tristate, toggled() and clicked() (its onChanged,
// after the user changed it; the template emits no toggled() for a tristate tile, only
// clicked()), enabled (false for the source's enabled false or onChanged null,
// checkbox_list_tile.dart:553, 618-619), and the paddings as in ListTile: the source's
// contentPadding, so a contentPadding of 0 is leftPadding and rightPadding 0. A tap,
// Space, Return and Enter change the value in the source's order
// (checkbox_list_tile.dart:532-542; for a tristate tile the style's nextCheckState).
// Unlike the source's, the tile keeps its state itself, as Qt's controls do: bind checked,
// or read it in onToggled.
//
// The layout, the texts, the states and the keyboard are ListTile's; the differences:
// - controlAffinity places the check box: CheckboxListTile.Leading at the start, with
//   secondary at the end; CheckboxListTile.Trailing and CheckboxListTile.Platform, the
//   default, at the end, with secondary at the start (checkbox_list_tile.dart:596-602).
// - The check box is 40 by 40 on every platform: the tile asks for the tap target size
//   shrinkWrap (checkbox_list_tile.dart:561), and the check box's density is the standard
//   one (generated/checkbox_defaults_m3.g.dart:130).
// - The texts and icons of a selected tile have the color scheme's secondary
//   (checkbox_list_tile.dart:604-611). There are no textColor, iconColor and
//   selectedColor: the source's CheckboxListTile has none.
// - isError is the check box's (checkbox_list_tile.dart:566).
// - There is no interactive: a check box tile without onChanged is a disabled one
//   (checkbox_list_tile.dart:618), which is enabled false here.
//
// For assistive technology it is one element, as the source's MergeSemantics makes it
// (checkbox_list_tile.dart:609): a list item with the title as its name, the subtitle as
// its description, the selected state, the checked state and, for a tristate tile that is
// partially checked, the mixed state. On iOS it is a check box named by both texts
// (listtiletexts.h).
//
// For measuring and tests, read-only: background is the container, titleItem and
// subtitleItem as in ListTile, leadingItem and trailingItem the items at the start and
// the end, one of them the box of the check box (the indicator, a CheckBoxIndicator).
//
// Known deviation: the source's check box takes a tap on itself, with its own reaction
// (the check box is excluded from the focus only, checkbox_list_tile.dart:550); here the
// tile takes every tap, as SwitchListTile does, and the check box shows no reaction of its
// own. Not ported: the check box's own colors, shape and side (activeColor, fillColor,
// checkColor, hoverColor, overlayColor, splashRadius, checkboxShape, side),
// checkboxScaleFactor, checkboxSemanticLabel, materialTapTargetSize, mouseCursor, the
// themes, titleAlignment, the adaptive constructor.
T.CheckDelegate {
    id: control

    // ListTileControlAffinity (list_tile.dart:71-85)
    enum ControlAffinity {
        Leading,
        Trailing,
        Platform
    }

    property string title
    property string subtitle
    // As in ListTile: items in place of the title and the subtitle
    property Item titleContent: null
    property Item subtitleContent: null
    // The item on the other side of the check box
    property Item secondary: null
    property int controlAffinity: CheckboxListTile.Platform
    // The check box's isError
    property bool isError: false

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
    property int subtitleMaximumLineCount: 2147483647
    property color tileColor: "#00000000"
    property color selectedTileColor: "#00000000"

    // Whether the check box is at the start (checkbox_list_tile.dart:599-602)
    readonly property bool checkBoxLeading: control.controlAffinity === CheckboxListTile.Leading

    readonly property Item titleItem: content.titleItem
    readonly property Item subtitleItem: content.subtitleItem
    readonly property Item leadingItem: control.checkBoxLeading ? control.indicator : control.secondary
    readonly property Item trailingItem: control.checkBoxLeading ? control.secondary : control.indicator

    // The source's order (checkbox_list_tile.dart:532-542): unchecked to checked,
    // checked to partially checked when tristate, else to unchecked, partially checked
    // to unchecked
    function sourceNextCheckState(): int {
        if (control.checkState === Qt.Unchecked)
            return Qt.Checked;
        if (control.checkState === Qt.Checked && control.tristate)
            return Qt.PartiallyChecked;
        return Qt.Unchecked;
    }

    // Where Qt's order differs, for a tristate check box (Qt goes from unchecked to
    // partially checked), nextCheckState is the source's. It is not set before: with a
    // nextCheckState function, the template does not emit toggled(), which it does for a
    // check box that is not tristate (Qt 6.11.3); it does not for a tristate one in any
    // case. Once set, it stays.
    function takeSourceOrder() {
        if (control.tristate && control.nextCheckState === undefined)
            control.nextCheckState = control.sourceNextCheckState;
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

    Accessible.role: content.toldAsOnIos ? Accessible.CheckBox : Accessible.ListItem
    Accessible.name: content.toldName
    Accessible.description: content.toldDescription
    Accessible.selectable: true
    Accessible.selected: control.selected
    Accessible.checkable: true
    Accessible.checked: control.checkState === Qt.Checked
    Accessible.checkStateMixed: control.tristate && control.checkState === Qt.PartiallyChecked

    // takeSourceOrder() above
    onTristateChanged: control.takeSourceOrder()
    Component.onCompleted: control.takeSourceOrder()

    Keys.onReturnPressed: control.click()
    Keys.onEnterPressed: control.click()
    // only a release is a tap (StateLayer.confirm)
    onDownChanged: {
        if (!control.down)
            container.cancel();
    }
    onReleased: container.confirm()

    // The source's Checkbox inside the tile, with MaterialTapTargetSize.shrinkWrap
    // (checkbox_list_tile.dart:561). The content places it as its leading or trailing
    // item.
    indicator: CheckBoxIndicator {
        checkState: control.checkState
        isError: control.isError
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
        pressed: control.down
        pressX: control.pressX
        pressY: control.pressY
    }

    contentItem: ListTileContent {
        id: content

        title: control.title
        subtitle: control.subtitle
        // checkbox_list_tile.dart:599-602
        leading: control.leadingItem
        trailing: control.trailingItem
        titleContent: control.titleContent
        subtitleContent: control.subtitleContent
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
        subtitleMaximumLineCount: control.subtitleMaximumLineCount
        // checkbox_list_tile.dart:606-611: no check box theme, so the color scheme's
        // secondary
        selectedColor: control.Theme.colorScheme.secondary
    }
}
