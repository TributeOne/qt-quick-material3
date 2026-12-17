// SPDX-License-Identifier: BSD-3-Clause

// Self-test of the clipboard: a scene that pastes what is on the clipboard
// once the program has applied the scene's own clipboard, and shows it as a
// bar 5 wide per character, the part "pasted".

import QtQuick
import Material3Compare

Scene {
    id: scene

    parts: ({
            pasted: surface(bar)
        })

    // After the program has set the clipboard, which it does once the scene
    // is created
    Component.onCompleted: Qt.callLater(input.paste)

    Rectangle {
        anchors.fill: parent
        color: "#ffffff"
    }

    TextInput {
        id: input

        visible: false
    }

    Rectangle {
        id: bar

        color: "#336699"
        width: input.length * 5
        height: 10
    }
}
