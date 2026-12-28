// SPDX-License-Identifier: BSD-3-Clause

// An item of the scenes of carousel: a color and a line that keeps its place and its length however
// short the item is.

import QtQuick
import Material3

Rectangle {
    id: tile

    required property int index
    property bool filled: true
    readonly property alias label: label

    color: tile.filled ? [Theme.colorScheme.primaryContainer, Theme.colorScheme.secondaryContainer, Theme.colorScheme.tertiaryContainer][tile.index % 3] : "transparent"

    Label {
        id: label

        anchors.left: parent.left
        anchors.top: parent.top
        anchors.margins: 12
        color: tile.Theme.colorScheme.onSurface
        font: tile.Theme.textTheme.bodyLarge.font
        lineHeight: tile.Theme.textTheme.bodyLarge.pixelLineHeight
        lineHeightMode: Text.FixedHeight
        text: "Item " + tile.index
    }
}
