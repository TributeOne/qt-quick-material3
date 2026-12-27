// SPDX-License-Identifier: BSD-3-Clause

// An item of a toolbar of the series floating_toolbar/*: a box of 48, the size of an icon
// button with its room for the finger, and in its middle a block of 24, the size of an icon,
// in blockColor, as on the original's side (FloatingToolbarScenes.kt, Item). With a
// transparent blockColor, the default, it is the box alone. The block is antialiased: the
// style rounds no place to whole device pixels.

import QtQuick

Item {
    id: item

    property color blockColor: "#00000000"

    height: 48
    width: 48

    Rectangle {
        anchors.centerIn: parent
        antialiasing: true
        color: item.blockColor
        height: 24
        visible: item.blockColor.a > 0
        width: 24
    }
}
