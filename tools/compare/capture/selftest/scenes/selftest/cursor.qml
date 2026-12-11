// SPDX-License-Identifier: BSD-3-Clause

// Self-test: the text cursor of an empty input that has active focus. The
// cursor is the only ink inside the part input. The mark is 20 wide while the
// input has active focus and 10 wide otherwise.

import QtQuick
import Material3Compare

Scene {
    id: scene

    parts: ({
            focusMark: surface(focusMark),
            input: surface(input)
        })

    Rectangle {
        anchors.fill: parent
        color: "#ffffff"
    }

    Rectangle {
        id: focusMark

        color: "#336699"
        height: 10
        width: input.activeFocus ? 20 : 10
    }

    TextInput {
        id: input

        color: "#000000"
        focus: true
        font.pixelSize: 30
        height: 40
        width: 100
        x: 40
        y: 40
    }
}
