// SPDX-License-Identifier: BSD-3-Clause
// Derived from the Flutter framework 3.47.9 (https://github.com/flutter/flutter): how its
// TableBorder is painted (rendering/table_border.dart).
// Copyright 2014 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

pragma ComponentBehavior: Bound
import QtQuick
import Material3

// The lines of DataTable.border. Not for apps. Those between the cells lie in the middle of where
// two of them meet and go up to the edges of the table (flutter: rendering/table_border.dart:280-331),
// those around it lie inside its edges (flutter: rendering/table_border.dart:142-167).
Item {
    id: root

    required property DataTableLayout table

    readonly property TableBorder border: root.table.border
    readonly property real topWidth: root.lineWidth(root.border.top)
    readonly property real rightWidth: root.lineWidth(root.border.right)
    readonly property real bottomWidth: root.lineWidth(root.border.bottom)
    readonly property real leftWidth: root.lineWidth(root.border.left)
    readonly property real horizontalWidth: root.lineWidth(root.border.horizontalInside)
    readonly property real verticalWidth: root.lineWidth(root.border.verticalInside)
    readonly property bool uniform: root.topWidth === root.rightWidth && root.topWidth === root.bottomWidth && root.topWidth === root.leftWidth

    function lineWidth(own: real): real {
        return own < 0 ? root.border.width : own;
    }

    // The middle of a line is between two pixels where its width is odd
    component Line: Rectangle {
        antialiasing: true
        color: root.border.color
        visible: width > 0 && height > 0
    }

    width: root.table.width
    height: root.table.height

    Repeater {
        model: root.verticalWidth > 0 ? root.table.columnEdges : []

        Line {
            required property real modelData

            x: modelData - width / 2
            width: root.verticalWidth
            height: root.height
        }
    }

    Repeater {
        model: root.horizontalWidth > 0 ? root.table.rowEdges : []

        Line {
            required property real modelData

            y: modelData - height / 2
            width: root.width
            height: root.horizontalWidth
        }
    }

    Rectangle {
        anchors.fill: parent
        color: "#00000000"
        radius: root.border.radius
        border.width: root.topWidth
        border.color: root.border.color
        antialiasing: true
        visible: root.uniform && root.topWidth > 0
    }

    Line {
        visible: !root.uniform && height > 0
        width: root.width
        height: root.topWidth
    }

    Line {
        visible: !root.uniform && height > 0
        y: root.height - height
        width: root.width
        height: root.bottomWidth
    }

    Line {
        visible: !root.uniform && width > 0
        width: root.leftWidth
        height: root.height
    }

    Line {
        visible: !root.uniform && width > 0
        x: root.width - width
        width: root.rightWidth
        height: root.height
    }
}
