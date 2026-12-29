// SPDX-License-Identifier: BSD-3-Clause

import QtQuick
import Material3

// A row of the reorderable lists: a box in a color of the color scheme with a text, in one of
// four heights, or 32 more as a width.
Item {
    id: row

    required property int index

    readonly property Item textItem: label
    readonly property bool horizontal: ListView.view?.orientation === ListView.Horizontal
    readonly property real extent: [56, 72, 48, 64][row.index % 4]

    width: row.horizontal ? row.extent + 32 : parent.width
    height: row.horizontal ? parent.height : row.extent

    Rectangle {
        anchors.fill: parent
        anchors.margins: 4
        color: row.index % 2 ? row.Theme.colorScheme.secondaryContainer : row.Theme.colorScheme.surfaceContainerHigh
    }

    Label {
        id: label

        anchors.left: parent.left
        anchors.leftMargin: 12
        anchors.verticalCenter: parent.verticalCenter
        text: "Row " + row.index
        font: row.Theme.textTheme.bodyMedium.font
        lineHeight: row.Theme.textTheme.bodyMedium.pixelLineHeight
        color: row.Theme.colorScheme.onSurface
    }
}
