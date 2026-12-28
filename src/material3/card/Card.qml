// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): its Card (card.dart) with the defaults of Material 3
// (generated/card_defaults_m3.g.dart, generated/filled_card_defaults_m3.g.dart,
// generated/outlined_card_defaults_m3.g.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T
import Material3

// A surface with rounded corners around what belongs together: the source's Card
// (card.dart:95), an extra type of this style (docs/decisions/0015) on the template Pane:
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
// variant chooses among its three kinds (card.dart:22), the source's constructors: Card.Elevated,
// the default, with a low shadow; Card.Filled (Card.filled, card.dart:124), in a stronger color
// without a shadow; Card.Outlined (Card.outlined, card.dart:152), with a line around it and
// without a shadow. They differ in the values below and in nothing else.
//
// What is in it is the app's, the source's child: items declared in the card are children of
// its contentItem, the box the source gives its child. The card is as high as its one child
// asks for with its implicit height, so several rows are put into a Column; it takes the width
// it is given. contentWidth and contentHeight are Qt's (Pane).
//
// The references E, F and O below are the lines of generated/card_defaults_m3.g.dart,
// generated/filled_card_defaults_m3.g.dart and generated/outlined_card_defaults_m3.g.dart.
//
// margin is the room around the surface, 4 on every side (E 12, F 12, O 12).
// It belongs to the card: the surface is the card less its margins (card.dart:277-279), and
// the implicit size has them. They are Qt's insets, so an app sets all of them with margin, or
// one side with topInset, leftInset, rightInset or bottomInset. padding is Qt's too: the room
// between the edge of the surface and the content, none by default, horizontalPadding and
// verticalPadding one direction of it. The four paddings of the sides (topPadding and so on)
// are measured by Qt from the edge of the card and have both in them: leave them alone.
//
// color is surfaceContainerLow (E 18), of the filled card surfaceContainerHighest (F 18), of the
// outlined one surface (O 18); radius is 12 (E 28, F 28, O 28); elevation is 1 (E 12), of the
// other two 0 (F 12, O 12), with a shadow in the color scheme's shadow (E 21, F 21, O 21). What
// an app sets holds for every kind. A new elevation is shown at once.
//
// The outlined card has a line of 1 in outlineVariant along the inside of its surface (O 29;
// flutter: painting/borders.dart:71). It lies in front of what is in the card, ink included
// (borderOnForeground, card.dart:109; material.dart:943-949), takes no room from it and no press.
// The source's RoundedRectangleBorder fills the ring between the rounded rectangle and the one
// 1 further in (flutter: painting/rounded_rectangle_border.dart:124-139), which is the border of
// a Rectangle, as in chip/ChipContainer.qml, and not the stroke that Outline draws. It follows
// radius.
//
// Nothing is clipped (clipBehavior, E 12, F 12, O 12): what reaches out of the surface is seen,
// so the ink of a row at the card's end covers the rounded corners, as in the source. The ink of
// the rows is their own; it lies above the card's surface.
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
// With Theme.styleVariant Theme.Material3Expressive the card is the same: neither the source nor
// Compose Material 3 has another form or a spring for it (docs/expressive.md).
//
// Parts, for measuring and tests: background is the surface, without the margins; outlineItem the
// line of the outlined card, null for the others.
//
// Known deviations from the source: a press on the bare surface reaches also an item that lies
// behind the card without being around it. The source's Material keeps it from that one
// (material.dart:486, 613); Qt cannot tell the two apart. As the source's Material a Pane is
// no scope for the focus there, and is one here.
//
// Not ported: shadowColor, surfaceTintColor (transparent, E 24, F 24, O 24), shape other than the
// radius, with it another side than the outlined card's, borderOnForeground false, clipBehavior,
// semanticContainer, CardTheme, and the 200 ms in which the source's Material goes over to
// another elevation, another radius and another side (material.dart:205, 877-900).
T.Pane {
    id: control

    // _CardVariant (card.dart:22)
    enum Variant {
        Elevated,
        Filled,
        Outlined
    }

    property int variant: Card.Elevated

    // E 18, F 18, O 18
    property color color: {
        switch (control.variant) {
        case Card.Filled:
            return control.Theme.colorScheme.surfaceContainerHighest;
        case Card.Outlined:
            return control.Theme.colorScheme.surface;
        default:
            return control.Theme.colorScheme.surfaceContainerLow;
        }
    }
    // E 12, F 12, O 12
    property real elevation: control.variant === Card.Elevated ? Elevations.level1 : Elevations.level0
    // E 28, F 28, O 28
    property real radius: Shapes.medium
    // E 12, F 12, O 12
    property real margin: 4

    readonly property Item outlineItem: outline.item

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

    // The outline is made for an outlined card only, as a child of the card itself: what is
    // declared in a Pane goes into its contentItem
    QtObject {
        id: outline

        readonly property bool needed: control.variant === Card.Outlined
        property Rectangle item: null
        readonly property Component component: Rectangle {
            anchors.fill: parent
            anchors.topMargin: control.topInset
            anchors.leftMargin: control.leftInset
            anchors.rightMargin: control.rightInset
            anchors.bottomMargin: control.bottomInset
            // over the contentItem (material.dart:943-949)
            z: 1
            radius: control.radius
            color: "#00000000"
            border.width: 1 // flutter: painting/borders.dart:71
            border.color: control.Theme.colorScheme.outlineVariant // O 29
            border.pixelAligned: false
        }

        function update(): void {
            if (outline.needed && outline.item === null) {
                outline.item = outline.component.createObject(control) as Rectangle;
            } else if (!outline.needed && outline.item !== null) {
                const item = outline.item;
                outline.item = null;
                item.destroy();
            }
        }

        onNeededChanged: outline.update()
        Component.onCompleted: outline.update()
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
