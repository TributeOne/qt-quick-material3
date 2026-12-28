// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): its ExpansionPanel and its ExpansionPanelRadio, and what
// its ExpansionPanelList builds of one (expansion_panel.dart, mergeable_material.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

pragma ComponentBehavior: Bound
import QtQuick
import Material3

// One panel of an ExpansionPanelList, and only of use in one: a header with an arrow at its end,
// and a body below it that shows while the panel is open. The source's ExpansionPanel
// (expansion_panel.dart:76), with its names, an extra type of this style (docs/decisions/0015).
// How it is used, who has the state and how it moves is written in ExpansionPanelList.qml.
//
// Short references in this file: EP expansion_panel.dart, MM mergeable_material.dart, ML
// material_localizations.dart.
//
// header is the source's headerBuilder: an item, which reads expanded where it is to look
// otherwise while the panel is open. The panel gives it the width up to the arrow. It is at least
// 48 high with the room around it (EP:19, 442), a lower item stands at the top of that, and
// while the panel is open the list's expandedHeaderPadding lies around it.
//
// body is the source's: an item as wide as the panel and as high as it wants to be, a Column for
// several rows. It is made with the panel and stays while the panel is closed, as the source's
// stays in its AnimatedCrossFade: what was typed into it is there when the panel opens again. It
// is not visible then and costs no drawing. (An ExpansionTile makes its content with every
// opening. A body that is dear to make belongs into a Loader that is active from the first
// opening on.)
//
// expanded is the source's isExpanded. canTapOnHeader: the whole header takes the tap and not the
// arrow alone. An item in the header that takes taps itself keeps them, so a ListTile there has
// interactive: false. value names the panel in a list with radio (the source's
// ExpansionPanelRadio, EP:144): of any type, and another one for every panel.
//
// backgroundColor is the color of the panel, the color scheme's surface by default
// (theme_data.dart:550, MM:588). splashColor is the ripple of a press on the header with
// canTapOnHeader; without it, it has no effect, since an IconButton of Material 3 takes none
// (EP:106-108). highlightColor is the color of a press on the header or on the arrow. Without
// them, and again with undefined, the colors are the theme's.
//
// Keyboard: the arrow is reached with the Tab key and turns the panel with Space, Return and
// Enter. With canTapOnHeader the header is a stop before it, and the arrow stays one, as in the
// source, whose IgnorePointer keeps only the pointer from it (EP:411-412). The focus of an item in
// the body goes to the arrow when the panel closes, and none comes into a body that fades out.
//
// For assistive technology the arrow is a button "Expand" or "Collapse" (EP:424-433; ML:1280,
// 1283) and the header is what the app makes it. With canTapOnHeader both are one button named
// after the header (EP:451, MergeSemantics), whose description is that text: the name is the
// Accessible.name of the header item, or the texts of the Labels in it, a line each. The header
// item itself is not told beside the button then, but what is in it is, a Label in a Row for
// example, where the source has it in the button alone: Qt has no way to leave out an item with
// everything in it. The app gives such a Label Accessible.ignored: true.
//
// Parts, read-only, for measuring and tests: background is the surface of the panel, headerItem
// the row of the header with the arrow, tapItem what takes the taps on it with canTapOnHeader and
// null without, expandIconItem the arrow, an IconButton with its iconItem, bodyItem the box in
// which the body is seen, not visible while the panel is closed.
ExpansionPanelFrame {
    id: root

    property color backgroundColor: root.Theme.colorScheme.surface

    readonly property Item background: surface
    readonly property Item headerItem: headerRow
    readonly property IconButton expandIconItem: arrow
    readonly property Item bodyItem: box
    readonly property Item tapItem: tapLoader.item as Item

    // The label of the source's merged header
    readonly property string headerName: {
        // asking an item for its Accessible makes it one that is told
        if (!root.canTapOnHeader || root.header === null)
            return "";
        const name = root.header.Accessible.name;
        return name !== "" ? name : root.textsIn(root.header).join("\n");
    }

    // The texts that are seen in an item, a line each as the source joins them (flutter:
    // semantics/semantics.dart:6999)
    function textsIn(item: Item): list<string> {
        const label = item as Text;
        if (label !== null)
            return label.text !== "" ? [label.text] : [];
        let found = [];
        for (const child of item.children) {
            if (child.visible)
                found = found.concat(root.textsIn(child));
        }
        return found;
    }

    mirrored: root.LayoutMirroring.enabled
    row: headerRow
    expandIcon: arrow
    bodyBox: box
    bodyHolder: holder

    // The header item is not told beside the button that is named after it. A Binding gives an item
    // that goes, and one that is told again, what the app had there. It has a target only then:
    // one that names Accessible makes the item one that is told, whatever its when is.
    Binding {
        property: "Accessible.ignored"
        target: root.canTapOnHeader ? root.header : null
        value: true
        when: root.canTapOnHeader && root.header !== null
    }

    // The slice (MM:586-592)
    Rectangle {
        id: surface

        anchors.fill: parent
        // a slice begins between two pixels (0.5 of divider): its edges are half covered, as the
        // source's are
        antialiasing: true
        color: root.backgroundColor
        topLeftRadius: root.topRadius
        topRightRadius: root.topRadius
        bottomLeftRadius: root.bottomRadius
        bottomRightRadius: root.bottomRadius
    }

    Rectangle {
        antialiasing: true
        color: root.topDividerColor
        height: root.topDividerWidth
        visible: height > 0
        width: parent.width
    }

    Rectangle {
        antialiasing: true
        color: root.bottomDividerColor
        height: root.bottomDividerWidth
        visible: height > 0
        width: parent.width
        y: parent.height - height
    }

    Item {
        id: headerRow

        Loader {
            id: tapLoader

            active: root.canTapOnHeader
            anchors.fill: parent

            sourceComponent: ExpansionPanelHeader {
                panel: root

                Accessible.description: arrow.text
                Accessible.name: root.headerName
            }
        }

        ExpandIcon {
            id: arrow

            Accessible.ignored: root.canTapOnHeader
            color: root.list?.expandIconColor ?? "#8a000000"
            // IgnorePointer (EP:411-412)
            containmentMask: root.canTapOnHeader ? noPointer : null
            expanded: root.expanded
            hasHighlightColor: root.hasHighlightColor
            highlightColor: root.highlightColor
            turns: root.iconTurns
            x: root.mirrored ? 8 : parent.width - width - 8 // EP:410
            y: (parent.height - height) / 2

            onClicked: root.press()
        }
    }

    // The ClipRect and the AnimatedSize of the cross fade (flutter:
    // widgets/animated_cross_fade.dart); the body stands at its top.
    Item {
        id: box

        clip: true
        visible: false

        Item {
            id: holder

            // the source fades the body as one picture. A picture that the graphics card may be
            // unable to hold is not made: what is in such a body fades piece by piece.
            layer.enabled: holder.opacity > 0 && holder.opacity < 1 && Math.max(holder.width, holder.height) * Screen.devicePixelRatio <= 4096
            opacity: root.bodyOpacity
        }
    }

    NoPointer {
        id: noPointer
    }
}
