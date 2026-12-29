// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the header of its PaginatedDataTable
// (paginated_data_table.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import QtQuick.Shapes
import Material3

// The row above the table of a PaginatedDataTable. Not for apps.
Rectangle {
    id: root

    property string text
    property Item titleContent: null
    property list<Item> actions
    property int selectedRowCount: 0

    readonly property bool selecting: root.selectedRowCount > 0
    readonly property alias label: title
    // What is drawn of the icons among the actions: at 54 % of whatever color it has (PT:657-658;
    // flutter 3.47.9: widgets/icon.dart:293-297; animated_icons.dart:113-116). Only that and not the
    // Icon, which may have a Badge; and by the opacity of what no app reaches, so that an opacity
    // the app gives holds too.
    readonly property list<Item> glyphs: {
        let found = [];
        for (const action of root.actions)
            found = found.concat(root.glyphsOf(action));
        return found;
    }
    // Those that have it now
    property list<Item> faded

    // material_localizations.dart:1179-1185
    function selectedTitle(): string {
        return root.selectedRowCount === 1 ? qsTr("1 item selected") : qsTr("%1 items selected").arg(root.selectedRowCount);
    }

    // The glyph is the first child of an Icon, an AnimatedIcon has a Shape for each path
    function glyphsOf(item: Item): list<Item> {
        let found = [];
        if (item instanceof AnimatedIcon) {
            for (const child of item.children) {
                if (child instanceof Shape)
                    found.push(child);
            }
            return found;
        }
        if (item instanceof Icon)
            found.push(item.children[0]);
        for (const child of item?.children ?? [])
            found = found.concat(root.glyphsOf(child));
        return found;
    }

    function fade(): void {
        for (const glyph of root.faded) {
            if (glyph && !root.glyphs.includes(glyph))
                glyph.opacity = 1;
        }
        for (const glyph of root.glyphs)
            glyph.opacity = 0.54; // PT:658
        root.faded = root.glyphs;
    }

    // PT:662; the 8 before each action is in the row below
    implicitWidth: 24 + Math.max(title.implicitWidth, root.titleContent?.implicitWidth ?? 0) + row.width + 14
    // secondaryHeaderColor (theme_data.dart:582): grey 700 and blue 50, whatever the scheme
    color: root.selecting ? root.Theme.dark ? "#616161" : "#e3f2fd" : "#00000000"

    onGlyphsChanged: root.fade()
    Component.onCompleted: root.fade()

    // The children are the text or the app's item, and the actions at the end (PT:663)
    Item {
        id: titleBox

        anchors.left: parent.left
        anchors.leftMargin: 24 // PT:662
        anchors.right: row.left
        height: root.height

        Label {
            id: title

            readonly property textStyle textStyle: root.selecting ? root.Theme.textTheme.titleMedium : root.Theme.textTheme.titleLarge

            anchors.verticalCenter: parent.verticalCenter
            width: titleBox.width
            text: root.selecting ? root.selectedTitle() : root.text
            textFormat: Text.PlainText
            // PT:542-549: a selection takes the place of a header, not of none
            visible: root.selecting ? root.text !== "" || root.titleContent !== null : root.titleContent === null
            font: title.textStyle.font
            lineHeight: title.textStyle.pixelLineHeight
            color: root.selecting ? root.Theme.colorScheme.secondary : title.textStyle.color // PT:653-656
            wrapMode: Text.Wrap
        }

        Item {
            id: ownTitle

            width: titleBox.width
            height: titleBox.height
            visible: !root.selecting
            children: root.titleContent ? [root.titleContent] : []

            Binding {
                target: root.titleContent
                property: "width"
                value: ownTitle.width
                when: root.titleContent !== null
                restoreMode: Binding.RestoreBindingOrValue
            }

            Binding {
                target: root.titleContent
                property: "y"
                value: (ownTitle.height - (root.titleContent?.height ?? 0)) / 2
                when: root.titleContent !== null
                restoreMode: Binding.RestoreBindingOrValue
            }
        }
    }

    Row {
        id: row

        anchors.right: parent.right
        anchors.rightMargin: 14 // PT:662
        anchors.verticalCenter: parent.verticalCenter
        // 8 before each of them (PT:553-558)
        leftPadding: row.children.length > 0 && !row.LayoutMirroring.enabled ? 8 : 0
        rightPadding: row.children.length > 0 && row.LayoutMirroring.enabled ? 8 : 0
        spacing: 8
        children: root.actions
    }
}
