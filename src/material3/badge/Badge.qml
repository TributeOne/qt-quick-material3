// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): its Badge (badge.dart) with the defaults of Material 3
// (generated/badge_defaults_m3.g.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import Material3

// A dot or a short text on the corner of an item, a count or a state of what the item stands
// for: the source's Badge (badge.dart:50), an extra type of this style (docs/decisions/0015):
//
//     Badge {
//         label: qsTr("3")
//
//         Icon { name: "mail" }
//     }
//
// The child it lies on is the item declared in it, typically an Icon of 24. The badge is as large
// as its child, and what is drawn reaches out of it and takes no room (badge.dart:246-262).
// Without a child it is the drawn badge alone, in the size it has or is given
// (badge.dart:230-232). In a badge that is given a larger size than its child, the child is at
// the top and the start (flutter: widgets/basic.dart:4750), unless it has a place of its own.
//
// There is no property child: what is declared goes into contentData, as in the sheets, so that a
// Timer, a handler or a Repeater may be among it. The child is the first item there, whichever
// that is at the time, a Repeater not counted; without any item there is none.
//
// label is the text, one to four characters. Without one the badge is small, a dot with the
// diameter smallSize, 6 (D 13); with one it is large, a stadium at least largeSize, 16, high
// (D 14): as high as the label with its padding, and as wide, but at least as wide as it is high
// (badge.dart:457-470). horizontalPadding, 4, and verticalPadding, 0, are the source's padding
// (D 15).
//
// count is the source's Badge.count (badge.dart:77-93): with one that is not negative the label
// is the number, and above maxCount, 999, that number with a plus, "999+". A label an app sets
// takes its place.
//
// isLabelVisible: false draws no badge, small or large, and leaves the child
// (badge.dart:188-190).
//
// alignment says where on the child it lies, at the top and the end by default (D 16):
// Qt.AlignLeft is the start and Qt.AlignRight the end, turned round in a mirrored layout, with
// Qt.AlignHCenter, Qt.AlignTop, Qt.AlignVCenter and Qt.AlignBottom. The place is the source's
// (badge.dart:350-367):
// - In x the badge counts as smallSize or largeSize wide, whatever it is, so a longer label
//   grows to the right, also from right to left, where it covers the child.
// - In y it is the edge itself: the dot begins at the top of the child, and with Qt.AlignBottom
//   it hangs below it. The large badge has its middle there, and 8 further down
//   (badge.dart:240-244).
// - offset moves the large badge, and not the small one (badge.dart:253): 4 to the right and 4
//   up, from right to left 4 to the left and 4 up (badge.dart:237-239). One an app sets is not
//   turned round.
//
// backgroundColor is error, textColor onError, textStyle labelSmall (D 24-30); the color of
// textStyle has no effect (badge.dart:205-207).
//
// In a button, whose icon is no widget of the app's, the badge is put on the button's iconItem,
// which is the source's IconButton with a Badge as its icon; the empty Item stands for the
// child, and z keeps the badge above an animatedIcon, which comes into the same place:
//
//     IconButton {
//         id: button
//
//         icon.name: "mail"
//
//         Badge {
//             parent: button.iconItem
//             anchors.fill: parent
//             z: 1
//             label: qsTr("3")
//
//             Item {}
//         }
//     }
//
// It takes no press and no hover. For assistive technology the label is a text after the
// child, as the source's is, and the dot is nothing: say what either means in the name of what
// it lies on.
//
// With Theme.styleVariant Theme.Material3Expressive it is the same: neither the source nor
// Compose Material 3 has another form or a motion for it (docs/expressive.md).
//
// Parts, for measuring and tests: background is the dot or the stadium, labelItem the lines of
// the label; null while they are not drawn.
//
// Known deviations from the source: a press and the hover on the badge go to what is below it.
// The source's badge takes them from its child where it lies over it, so that a badge around an
// IconButton covers a corner of the button (flutter: rendering/proxy_box.dart:2468), and leaves
// them to what is around both. Qt Quick offers them to every item under the point, so the badge
// could take them from all of these, a list or a card around it included, or from none. In a
// button the source's label becomes a part of the button's name; here it stays a text of its own
// below the button, whose name is the app's. label is a text and an empty one is none; an empty
// Text of the source is a large badge. The source clips the label to the stadium
// (badge.dart:211); here nothing is clipped, which shows only where a label is larger than a
// badge that is given a size.
//
// Not ported: a label that is any widget, a padding of one side alone, an alignment between
// those of Qt.Alignment or one that stays left or right in both layout directions, and
// BadgeTheme.
//
// D is generated/badge_defaults_m3.g.dart.
Item {
    id: control

    // What is declared in the badge, its child (badge.dart:184) and what else there is
    default property alias contentData: holder.data

    // badge.dart:172; with a count Badge.count (badge.dart:93)
    property string label: control.count < 0 ? "" : control.count > control.maxCount ? control.maxCount + "+" : control.count
    property int count: -1
    property int maxCount: 999 // badge.dart:88
    property bool isLabelVisible: true // badge.dart:66

    property color backgroundColor: control.Theme.colorScheme.error // D 24
    property color textColor: control.Theme.colorScheme.onError // D 27
    property real smallSize: 6 // D 13
    property real largeSize: 16 // D 14
    property textStyle textStyle: control.Theme.textTheme.labelSmall // D 30
    // D 15
    property real horizontalPadding: 4
    property real verticalPadding: 0
    property int alignment: Qt.AlignTop | Qt.AlignRight // D 16
    // badge.dart:237-239
    property point offset: Qt.point(inner.mirrored ? -4 : 4, -4)

    readonly property Item background: control.isLabelVisible ? pill : null
    readonly property Item labelItem: control.isLabelVisible && inner.large ? text : null

    implicitWidth: inner.child !== null ? inner.child.width : control.isLabelVisible ? inner.badgeWidth : 0
    implicitHeight: inner.child !== null ? inner.child.height : control.isLabelVisible ? inner.badgeHeight : 0

    QtObject {
        id: inner

        // The first item; a Repeater is one too, but nothing to see
        readonly property Item child: {
            for (const item of holder.children) {
                if (!(item as Repeater))
                    return item;
            }
            return null;
        }

        readonly property bool mirrored: control.LayoutMirroring.enabled
        readonly property bool large: control.label !== ""

        // _RenderIntrinsicHorizontalStadium (badge.dart:457-470)
        readonly property real badgeHeight: inner.large ? Math.max(control.largeSize, text.implicitHeight + 2 * control.verticalPadding) : control.smallSize
        readonly property real badgeWidth: inner.large ? Math.max(inner.badgeHeight, text.implicitWidth + 2 * control.horizontalPadding) : control.smallSize

        // badge.dart:202-203, 220-221
        readonly property real widthOffset: inner.large ? control.largeSize : control.smallSize

        // The resolved alignment as a share of the box: 0, 0.5 or 1
        readonly property real shareX: (control.alignment & Qt.AlignHCenter) !== 0 ? 0.5 : ((control.alignment & Qt.AlignRight) !== 0) !== inner.mirrored ? 1 : 0
        readonly property real shareY: (control.alignment & Qt.AlignVCenter) !== 0 ? 0.5 : (control.alignment & Qt.AlignBottom) !== 0 ? 1 : 0

        // _RenderBadge.performLayout (badge.dart:350-367) with the offset of badge.dart:237-253
        readonly property real badgeX: (control.width - inner.widthOffset) * inner.shareX + (inner.large ? control.offset.x : 0)
        readonly property real badgeY: control.height * inner.shareY + (inner.large ? control.offset.y + 8 - inner.badgeHeight / 2 : 0)
    }

    // What is declared, below the badge whatever its z. From right to left it is moved to where
    // the child of a larger badge is at the right (AlignmentDirectional.topStart); a child that is
    // not at 0 has been given a place.
    Item {
        id: holder

        x: inner.mirrored && inner.child !== null && inner.child.x === 0 ? control.width - inner.child.width : 0
        width: control.width
        height: control.height
    }

    // badge.dart:196-228
    Rectangle {
        id: pill

        x: inner.child !== null ? inner.badgeX : 0
        y: inner.child !== null ? inner.badgeY : 0
        width: inner.child !== null ? inner.badgeWidth : control.width
        height: inner.child !== null ? inner.badgeHeight : control.height
        visible: control.isLabelVisible
        radius: Math.min(pill.width, pill.height) / 2 // flutter: painting/stadium_border.dart:101
        color: control.backgroundColor

        Text {
            id: text

            x: (pill.width - text.width) / 2
            y: (pill.height - text.height) / 2
            visible: inner.large
            // the source's Text is a text for assistive technology
            Accessible.role: Accessible.StaticText
            Accessible.name: control.label
            Accessible.ignored: control.labelItem === null
            text: control.label
            textFormat: Text.PlainText
            color: control.textColor
            font: control.textStyle.font
            lineHeightMode: Text.FixedHeight
            lineHeight: control.textStyle.pixelLineHeight
            topPadding: TextLeading.topPadding(text.font, text.lineHeight, Text.AlignTop)
            bottomPadding: TextLeading.bottomPadding(text.font, text.lineHeight, Text.AlignTop)
        }
    }
}
