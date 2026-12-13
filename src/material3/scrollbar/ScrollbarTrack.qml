// SPDX-License-Identifier: BSD-3-Clause

import QtQuick

// The track of a scroll bar with the line at its inner side, which ScrollbarLook
// (scrollbarlook.h) makes when it is first seen and gives its places and colors. Not for apps.
Rectangle {
    id: root

    property alias borderColor: line.color
    readonly property Item borderItem: line

    antialiasing: true

    Rectangle {
        id: line

        antialiasing: true
    }
}
