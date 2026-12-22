// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.13.0,
// https://github.com/flutter/packages): its RadioListTile (radio_list_tile.dart) on its
// ListTile (list_tile.dart) with the defaults of Material 3.
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import QtQuick.Templates as T
import Material3

// A list tile with a radio button; a tap anywhere on the tile chooses it. The source's
// RadioListTile (radio_list_tile.dart:168), with its names:
//
//     RadioListTile {
//         width: parent.width
//         title: "Title"
//         checked: true
//         onToggled: console.log(checked)
//     }
//
// From Qt (QtQuick.Templates.RadioDelegate): checked, toggled() and clicked(), enabled (false
// for the source's enabled false), and the paddings as in ListTile: the source's
// contentPadding, so a contentPadding of 0 is leftPadding and rightPadding 0. The two ways to
// choose, by Qt or by the app's model (checkable: false, autoExclusive: false, checked bound,
// onClicked), and the keyboard of a group are those of RadioButton, see RadioButton.qml. The
// rows of a ListView have one parent, so without more they are a group.
//
// The layout, the texts and the states are ListTile's; the differences:
// - controlAffinity places the radio button: RadioListTile.Leading and RadioListTile.Platform,
//   the default, at the start, with secondary at the end; RadioListTile.Trailing at the end,
//   with secondary at the start (radio_list_tile.dart:736-743).
// - The radio button has the tap target size shrinkWrap (radio_list_tile.dart:693): 40 by 40,
//   and 32 by 32 with the density of the desktop.
// - The texts and icons of a selected tile have the color scheme's secondary
//   (radio_list_tile.dart:747-753). There are no textColor, iconColor and selectedColor: the
//   source's RadioListTile has none. selected is not checked, as in the source.
// - There is no interactive: a radio tile is enabled or not (radio_list_tile.dart:760, 764).
//
// For assistive technology it is one element, as the source's MergeSemantics makes it
// (radio_list_tile.dart:751): a radio button with the title as its name, the subtitle as its
// description, checked or not checked, and the selected state. On iOS it is a button that is
// selected where it is checked or selected (RadioChoice.toldAsSelected).
//
// For measuring and tests, read-only: background is the container, titleItem and
// subtitleItem as in ListTile, leadingItem and trailingItem the items at the start and
// the end, one of them the box of the radio button (the indicator, a RadioIndicator).
//
// Known deviation: the source's radio button takes a tap on itself, with its own reaction (it
// is excluded from the focus only, radio_list_tile.dart:687); here the tile takes every tap, as
// RadioListTile does, and the radio button shows no reaction of its own. Not ported:
// toggleable, the radio button's own colors, side and radius, radioScaleFactor,
// materialTapTargetSize, mouseCursor, the themes, titleAlignment, the adaptive constructor.
T.RadioDelegate {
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
    // The item on the other side of the radio button
    property Item secondary: null
    property int controlAffinity: RadioListTile.Platform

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

    // Whether the radio button is at the start (radio_list_tile.dart:739-743)
    readonly property bool radioLeading: control.controlAffinity !== RadioListTile.Trailing

    readonly property Item titleItem: content.titleItem
    readonly property Item subtitleItem: content.subtitleItem
    readonly property Item leadingItem: control.radioLeading ? control.indicator : control.secondary
    readonly property Item trailingItem: control.radioLeading ? control.secondary : control.indicator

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
    // A word still being composed is in a text field's text before toggled() and
    // clicked() (textfield/composedtext.h)
    onPressedChanged: {
        if (!control.pressed)
            ComposedText.commit();
    }

    // See RadioButton.qml
    Accessible.role: choice.toldAsSelected ? Accessible.Button : Accessible.RadioButton
    Accessible.name: content.toldName
    Accessible.description: content.toldDescription
    Accessible.selectable: true
    Accessible.selected: control.selected || (choice.toldAsSelected && control.checked)
    Accessible.checkable: !choice.toldAsSelected
    Accessible.checked: control.checked
    Accessible.onCheckableChanged: {
        if (control.Accessible.checkable === choice.toldAsSelected)
            control.Accessible.checkable = !choice.toldAsSelected;
    }

    Keys.onPressed: event => {
        if (choice.takesKey(event.key, event.modifiers))
            event.accepted = true;
    }

    RadioChoice {
        id: choice

        button: control
        group: control.T.ButtonGroup.group
        onToldAsSelectedChanged: control.Accessible.checkable = !choice.toldAsSelected
    }

    // The source's Radio inside the tile, with MaterialTapTargetSize.shrinkWrap
    // (radio_list_tile.dart:693). The content places it as its leading or trailing item.
    indicator: RadioIndicator {
        checked: control.checked
    }

    // the hover of a mouse, never that of a finger
    HoverSensor {
        id: sensor
    }

    // The fill, and the feedback of the states from the first one on
    background: ListTileSurface {
        control: control
        hovered: sensor.hovered
        color: control.selected ? control.selectedTileColor : control.tileColor
    }

    contentItem: ListTileContent {
        id: content

        title: control.title
        subtitle: control.subtitle
        // radio_list_tile.dart:739-743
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
        titleMaximumLineCount: control.titleMaximumLineCount
        subtitleMaximumLineCount: control.subtitleMaximumLineCount
        // radio_list_tile.dart:747-753: no radio theme, so the color scheme's secondary
        selectedColor: control.Theme.colorScheme.secondary
    }
}
