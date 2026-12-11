// SPDX-License-Identifier: BSD-3-Clause

// Self-test: the color scheme the application reports. The mark is 20 wide
// while the application reports a light scheme, 30 wide while it reports a
// dark one, and 10 wide otherwise.

import QtQuick
import Material3Compare

Scene {
    id: scene

    parts: ({
            schemeMark: surface(schemeMark)
        })

    Rectangle {
        anchors.fill: parent
        color: "#ffffff"
    }

    Rectangle {
        id: schemeMark

        color: "#336699"
        height: 10
        width: Application.styleHints.colorScheme === Qt.ColorScheme.Light ? 20 : Application.styleHints.colorScheme === Qt.ColorScheme.Dark ? 30 : 10
    }
}
