// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.13.0,
// https://github.com/flutter/packages): its MaterialBanner (banner.dart) with the defaults of
// Material 3 (generated/banner_defaults_m3.g.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

pragma ComponentBehavior: Bound
import QtQuick
import Material3

// A short message with one action or a few, at the top of a page, that stays until the user
// answers it: the source's MaterialBanner (banner.dart:97) as it stands when it is put into a
// page, an extra type of this style (docs/decisions/0015):
//
//     MaterialBanner {
//         width: parent.width
//         text: qsTr("The server cannot be reached.")
//
//         leading: Icon { name: "cloud_off" }
//
//         TextButton { text: qsTr("Dismiss"); onClicked: page.dismissed = true }
//         TextButton { text: qsTr("Try again"); onClicked: page.connect() }
//     }
//
// The app makes it as wide as its page; it is as high as its content asks for. It shows and hides
// nothing by itself: an app that is done with it sets visible to false or lets it go.
//
// text is the message, plain text in bodyMedium, and wraps. The children are the actions,
// TextButtons as a rule.
//
// With one action the text and the action stand side by side, 16 from the start, 2 from the top
// and nothing else (banner.dart:310). With more the actions are below the text, which has 16 to
// the sides, 24 above and 4 below (:311). The actions have 8 to both sides and a box at least 52
// high (:192, :319-333), in whose middle they stand at the end, 8 apart, or below each other where
// they do not fit (OverflowRow). An action that is not visible does not count. While the banner
// itself is hidden Qt tells that of none of its children: those that were hidden before are left
// out then.
//
// leading is an item, an Icon for example, which keeps its size: 16 before the text (:316) and in
// the middle of its row's height. The banner makes it its child.
//
// backgroundColor is surfaceContainerLow without a tint (generated/banner_defaults_m3.g.dart:19,
// 22). elevation is 0 (banner.dart:335; the 1 in the generated defaults is not asked): a line of
// dividerColor, outlineVariant (:25), in the lowest 1 of the surface. Above 0 there is no line but
// the shadow, and 10 of room below the surface that belong to the banner (banner.dart:336-337).
//
// In a mirrored layout (LayoutMirroring) the start is on the right.
//
// The banner takes no tap. A press on it that no action takes goes to what is around it or behind
// it, as from a Card, which says what the source does there.
//
// For assistive technology the text is a static text and the actions are what they are. Nothing is
// announced: the source has its live region only in the form that its messenger shows
// (banner.dart:425-427).
//
// Parts, for measuring and tests: background is the surface, without the room below it, and
// labelItem the lines of the text.
//
// The text, and the action while there is one, have a text scale of at most 1.5
// (_kMaxContentTextScaleFactor, banner.dart:28, 428-443): the action has it as its Theme.textScale.
// The actions below the text and leading follow Theme.textScale unclamped, as in the source.
//
// Not ported: the form that the source's ScaffoldMessenger shows, with its motion, its safe area,
// the Hero and onVisible, and forceActionsBelow, overflowAlignment, minActionBarHeight, padding, margin,
// leadingPadding, contentTextStyle, surfaceTintColor, shadowColor and MaterialBannerTheme.
Item {
    id: root

    // The message
    property string text

    property Item leading: null

    // banner.dart:335
    property real elevation: 0

    // generated/banner_defaults_m3.g.dart:19
    property color backgroundColor: root.Theme.colorScheme.surfaceContainerLow

    // generated/banner_defaults_m3.g.dart:25
    property color dividerColor: root.Theme.colorScheme.outlineVariant

    // The actions, which are the banner's children
    default property alias actions: bar.data

    readonly property Item background: surface
    readonly property Item labelItem: label

    implicitWidth: Math.max(inner.leadingWidth + label.implicitWidth + 16 + (inner.single ? inner.barWidth : 16), inner.single ? 0 : inner.barWidth)
    implicitHeight: inner.surfaceHeight + inner.margin

    onLeadingChanged: inner.adopt()
    Component.onCompleted: inner.adopt()

    QtObject {
        id: inner

        // banner.dart:306
        readonly property bool single: bar.shownCount === 1
        readonly property bool mirrored: root.LayoutMirroring.enabled

        // banner.dart:336-337
        readonly property real margin: root.elevation > 0 ? 10 : 0

        // The item with the 16 behind it (banner.dart:316)
        readonly property real leadingWidth: root.leading ? root.leading.width + 16 : 0

        // The box of the actions (banner.dart:319-333)
        readonly property real barWidth: bar.implicitWidth + 16
        readonly property real barHeight: Math.max(52, bar.implicitHeight)

        // The row of leading, the text and the one action, with the padding around it
        // (banner.dart:310-311, 365-391)
        readonly property real above: inner.single ? 2 : 24
        readonly property real below: inner.single ? 0 : 4
        readonly property real rowHeight: Math.max(root.leading?.height ?? 0, label.implicitHeight, inner.single ? inner.barHeight : 0)
        readonly property real rowsHeight: inner.above + inner.rowHeight + inner.below
        readonly property real surfaceHeight: inner.rowsHeight + (inner.single ? 0 : inner.barHeight)

        property Item adopted: null

        // x of something that is wide, in the direction of the layout
        function directed(x: real, wide: real): real {
            return inner.mirrored ? root.width - x - wide : x;
        }

        function adopt(): void {
            const gone = inner.adopted;
            inner.adopted = root.leading;
            if (gone && gone !== root.leading && gone.parent === holder)
                gone.parent = null;
            if (root.leading)
                root.leading.parent = holder;
        }
    }

    // The Material (banner.dart:355-360)
    Rectangle {
        id: surface

        width: root.width
        height: root.height - inner.margin
        color: root.backgroundColor

        // One of the two, never both (banner.dart:393)
        Loader {
            z: root.elevation > 0 ? -1 : 0
            anchors.fill: parent
            sourceComponent: root.elevation > 0 ? shadow : line
        }
    }

    Component {
        id: shadow

        ElevationShadow {
            elevation: root.elevation
            color: root.Theme.colorScheme.shadow // material.dart:460
        }
    }

    // Divider(height: 0), 1 thick (generated/divider_defaults_m3.g.dart:12): a box without a
    // height at the lower edge, whose border is drawn upwards from there (flutter:
    // painting/borders.dart:934-947)
    Component {
        id: line

        Item {
            Rectangle {
                y: parent.height - 1
                width: parent.width
                height: 1
                color: root.dividerColor
            }
        }
    }

    Item {
        id: holder

        x: inner.directed(16, width)
        y: inner.above + (inner.rowHeight - height) / 2
        width: root.leading?.width ?? 0
        height: root.leading?.height ?? 0
    }

    Label {
        id: label

        x: inner.directed(16 + inner.leadingWidth, width)
        y: inner.above + (inner.rowHeight - height) / 2
        width: Math.max(0, root.width - 16 - inner.leadingWidth - (inner.single ? inner.barWidth : 16))
        text: root.text
        textFormat: Text.PlainText
        wrapMode: Text.Wrap
        // TextAlign.start, by the layout and not by the letters. Qt turns the side round
        // itself where the text inherits the mirroring.
        horizontalAlignment: inner.mirrored && !label.LayoutMirroring.enabled ? Text.AlignRight : Text.AlignLeft
        // generated/banner_defaults_m3.g.dart:28, its text scale at most 1.5 (banner.dart:28,
        // 428-436)
        font: root.Theme.textTheme.bodyMedium.clampTextScale(1.5).font
        lineHeight: root.Theme.textTheme.bodyMedium.clampTextScale(1.5).pixelLineHeight
    }

    OverflowBarLayout {
        id: bar

        x: inner.directed(inner.single ? root.width - 8 - width : 8, width)
        y: (inner.single ? inner.above + (inner.rowHeight - inner.barHeight) / 2 : inner.rowsHeight) + (inner.barHeight - height) / 2
        width: inner.single ? bar.implicitWidth : Math.max(0, root.width - 16)
        height: bar.implicitHeight
        spacing: 8 // banner.dart:328
        mirrored: inner.mirrored
        // The one action beside the text at a text scale of at most 1.5
        // (MediaQuery.withClampedTextScaling, banner.dart:437-443): TextScaler.clamp of a linear
        // scaler, with minScaleFactor 0 (flutter 3.47.9: painting/text_scaler.dart:91-100)
        Theme.textScale: inner.single ? Math.min(root.Theme.textScale, 1.5) : root.Theme.textScale
    }
}
