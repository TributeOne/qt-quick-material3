// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): its Card (card.dart) with the defaults of Material 3
// (generated/card_defaults_m3.g.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import QtQuick.Templates as T
import Material3

// A surface with rounded corners and a low shadow around what belongs together: the source's
// Card (card.dart:95), the elevated one, an extra type of this style (docs/decisions/0015) on
// the template Pane:
//
//     Card {
//         width: parent.width
//
//         Column {
//             width: parent.width
//
//             ListTile { width: parent.width; title: qsTr("Title") }
//             ListTile { width: parent.width; title: qsTr("Another title") }
//         }
//     }
//
// What is in it is the app's, the source's child: items declared in the card are children of
// its contentItem, the box the source gives its child. The card is as high as its one child
// asks for with its implicit height, so several rows are put into a Column; it takes the width
// it is given. contentWidth and contentHeight are Qt's (Pane).
//
// margin is the room around the surface, 4 on every side (generated/card_defaults_m3.g.dart:12).
// It belongs to the card: the surface is the card less its margins (card.dart:277-279), and
// the implicit size has them. They are Qt's insets, so an app sets all of them with margin, or
// one side with topInset, leftInset, rightInset or bottomInset. padding is Qt's too: the room
// between the edge of the surface and the content, none by default, horizontalPadding and
// verticalPadding one direction of it. The four paddings of the sides (topPadding and so on)
// are measured by Qt from the edge of the card and have both in them: leave them alone.
//
// color is surfaceContainerLow (generated/card_defaults_m3.g.dart:18), radius 12 (:28),
// elevation 1 (:12) with a shadow in the color scheme's shadow (:21). A new elevation is shown
// at once.
//
// Nothing is clipped (clipBehavior, :12): what reaches out of the surface is seen, so the ink of
// a row at the card's end covers the rounded corners, as in the source. The ink of the rows is
// their own; it lies above the card's surface.
//
// The card takes no tap and shows no state. A press on it that nothing in it takes goes to what
// is around it, a list or a MouseArea, as in the source; unlike a Pane of Qt, which takes every
// press.
//
// The font the card's children inherit is bodyMedium (material.dart:471-472, the Material in
// card.dart:279), as in BottomAppBar.
//
// For assistive technology it is a pane (Qt), around what is in it: the source's container
// (semanticContainer, card.dart:275-276).
//
// Part, for measuring and tests: background is the surface, without the margins.
//
// Known deviations from the source: a press on the bare surface reaches also an item that lies
// behind the card without being around it. The source's Material keeps it from that one
// (material.dart:486, 613); Qt cannot tell the two apart. As the source's Material a Pane is
// no scope for the focus there, and is one here.
//
// Not ported: the filled and the outlined card, shadowColor, surfaceTintColor (transparent,
// generated/card_defaults_m3.g.dart:24), shape other than the radius, borderOnForeground,
// clipBehavior, semanticContainer, CardTheme, and the 200 ms in which the source's Material
// goes over to another elevation (material.dart:205).
T.Pane {
    id: control

    // generated/card_defaults_m3.g.dart:18
    property color color: control.Theme.colorScheme.surfaceContainerLow
    // generated/card_defaults_m3.g.dart:12
    property real elevation: Elevations.level1
    // generated/card_defaults_m3.g.dart:28
    property real radius: Shapes.medium
    // generated/card_defaults_m3.g.dart:12
    property real margin: 4

    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset, contentWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset, contentHeight + topPadding + bottomPadding)

    topInset: control.margin
    leftInset: control.margin
    rightInset: control.margin
    bottomInset: control.margin
    topPadding: control.topInset + control.verticalPadding
    leftPadding: control.leftInset + control.horizontalPadding
    rightPadding: control.rightInset + control.horizontalPadding
    bottomPadding: control.bottomInset + control.verticalPadding

    font: control.Theme.textTheme.bodyMedium.font

    // The template takes every press (Qt 6.11.3: qquickpane.cpp, init())
    PressBlocker {
        target: control
        active: true
    }

    background: Rectangle {
        color: control.color
        radius: control.radius

        ElevationShadow {
            anchors.fill: parent
            z: -1
            color: control.Theme.colorScheme.shadow
            elevation: control.elevation
            radius: control.radius
        }
    }
}
