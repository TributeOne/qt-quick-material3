// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the entries of its DropdownMenu
// (dropdown_menu.dart:989-1138).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import Material3

// An entry in the menu of a DropdownMenu: a MenuItem that takes no focus and is highlighted from
// outside. The inside of DropdownMenu.qml and not an interface for apps.
//
// It is never the current item of its menu, which would have the focus with it: Qt's menu makes the
// one that is hovered the current one (Qt 6.11.3: qquickmenu.cpp, onItemHovered()), so hovered is
// off, and the hover is shown by the look's own HoverSensor (dropdown_menu.dart:1087, 1122:
// ExcludeFocus, requestFocusOnHover).
MenuItem {
    id: control

    // The DropdownMenuEntry it shows, null for the moment in which there are fewer
    property DropdownMenuEntry description: null
    // Whether it is the highlighted one
    property bool marked: false
    // The paddings before what comes first and behind what comes last, and the gap that the source
    // has between the padding and the label, behind an icon (dropdown_menu.dart:1123-1131)
    property real startPadding: 12
    property real endPadding: 12
    property real labelGap: 4

    readonly property Item markItem: mark

    text: DropdownMenuParts.escaped(control.description?.label ?? "")
    icon.name: control.description?.leadingIcon ?? ""
    trailingIcon: control.description?.trailingIcon ?? ""
    hoverEnabled: false
    focusPolicy: Qt.NoFocus
    leftPadding: control.mirrored ? control.endPadding : control.startPadding + control.labelGap
    rightPadding: control.mirrored ? control.startPadding + control.labelGap : control.endPadding

    Accessible.name: control.description?.label ?? ""

    // The look has the label right behind the icon's spacing. So all of it begins at the gap, and
    // the icon goes back by that.
    onIconItemChanged: {
        if (control.iconItem !== null)
            control.iconItem.transform = [back];
    }

    // The overlay of a highlighted entry is that of a focused one in every state
    // (dropdown_menu.dart:1053-1066). With Material 3 Expressive the ink is the container's.
    function takeInk(): void {
        const ink = control.background as MenuPanelInk;
        if (ink !== null)
            ink.hoverOpacity = Qt.binding(() => control.marked ? 0.1 : 0.08);
    }

    onBackgroundChanged: control.takeInk()
    Component.onCompleted: control.takeInk()

    Translate {
        id: back

        x: control.mirrored ? control.labelGap : -control.labelGap
    }

    // Below the ink. The source simulates the focused state, whose background it sets itself
    // (dropdown_menu.dart:1056-1067); the ink's own focus is not seen, since nothing has the focus.
    // With Material 3 Expressive it has the shape of the entry's container.
    Rectangle {
        id: mark

        readonly property Rectangle container: control.containerItem as Rectangle

        z: -2
        x: mark.container?.x ?? 0
        y: mark.container?.y ?? 0
        width: mark.container?.width ?? control.width
        height: mark.container?.height ?? control.height
        topLeftRadius: mark.container?.topLeftRadius ?? 0
        topRightRadius: mark.container?.topRightRadius ?? 0
        bottomLeftRadius: mark.container?.bottomLeftRadius ?? 0
        bottomRightRadius: mark.container?.bottomRightRadius ?? 0
        visible: control.marked
        color: Qt.alpha(control.Theme.colorScheme.onSurface, 0.12)
    }
}
