// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): what its ListTile paints below its content, the
// fill of its Ink and the highlights and the splash of its InkWell (list_tile.dart,
// ink_well.dart), in the colors of its ThemeData (theme_data.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import Material3

// The container of a list tile: its fill, and over it what shows that the tile is hovered,
// focused or pressed. The background of SwitchListTile and, as
// ListTileInk, what the other tiles show from their first state on (ListTileSurface). Not an
// interface for apps.
//
// The source's ListTile is an InkWell that is given no overlay color (list_tile.dart:987-
// 999), so its highlights and its splash have the colors of the theme and not the state
// layer opacities of Material 3 (ink_well.dart:1073-1078, 1133-1135). ThemeData gives them
// without regard to Material 3 (theme_data.dart:563-564, 597-598):
//
//     hovered      black or white (dark theme) at 0.04
//     focused      black or white at 0.12
//     pressed      the highlight #bcbcbc at 0x66 of 0xff, in the dark theme #cccccc at 0x40
//     the splash   #c8c8c8 at 0x66, in the dark theme #cccccc at 0x40
//
// The tile has no shape of its own (RoundedRectangleBorder without a radius,
// generated/list_tile_defaults_m3.g.dart:16): a rectangle.
//
// A tile that is not interactive shows no state at all (interactive).
//
// The pressed highlight and the splash have other colors than hovered and focused, so the
// container has two state layers: one for hovered and focused, and one for the press with
// the highlight color and the splash color as its ripple color.
Rectangle {
    id: root

    // The states of the tile: hovered is that of a mouse (a HoverSensor of the tile),
    // focused its visualFocus
    property bool hovered: false
    property bool focused: false
    property bool pressed: false
    // false: the tile has no InkWell that takes anything, the source's tile without onTap
    // and onLongPress (list_tile.dart:989-990), and the container shows none of the
    // states, whatever it is given. The tile keeps its input away itself (the
    // interactive of ListTile and ItemDelegate).
    property bool interactive: true
    // Where the press happened, in the tile's coordinates
    property real pressX: root.width / 2
    property real pressY: root.height / 2

    // The colors of the press: the theme's highlightColor and splashColor (theme_data.dart:597,
    // 598), which an InkWell may be given others for (the header of an ExpansionPanel). Their
    // alpha is the opacity.
    property color highlightColor: root.Theme.dark ? "#40cccccc" : "#66bcbcbc"
    property color splashColor: root.Theme.dark ? "#40cccccc" : "#66c8c8c8"

    // The press was given up without a release (StateLayer.cancel)
    function cancel() {
        pressLayer.cancel();
    }

    // The press was released (StateLayer.confirm)
    function confirm() {
        pressLayer.confirm();
    }

    // Colors.transparent (generated/list_tile_defaults_m3.g.dart:25)
    color: "#00000000"

    // The container contains no point. It takes no input, and it is drawn below the
    // tile's content but can come after the content item among the tile's children (a
    // ListTile creates its content item first), and childAt, with which tools find what
    // lies at a point, goes by the order of the children and asks contains(): without the
    // mask it would find the container instead of an item in the tile.
    containmentMask: NoPointer {}

    StateLayer {
        anchors.fill: parent
        // theme_data.dart:563-564
        color: root.Theme.dark ? "#ffffff" : "#000000"
        hoverOpacity: 0.04 // theme_data.dart:564
        focusOpacity: 0.12 // theme_data.dart:563
        hovered: root.interactive && root.hovered
        focused: root.interactive && root.focused
    }

    StateLayer {
        id: pressLayer

        anchors.fill: parent
        color: root.highlightColor
        // for the ripple (ink_well.dart:1132-1135)
        rippleColor: root.splashColor
        pressedOpacity: 1
        pressed: root.interactive && root.pressed
        pressX: root.pressX
        pressY: root.pressY
    }
}
