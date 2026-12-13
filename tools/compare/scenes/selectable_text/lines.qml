// SPDX-License-Identifier: BSD-3-Clause

// A text to select, 240 wide, that wraps: size 24 with the line height 1.4.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    parts: ({
            text: text(words)
        })
    target: words

    Rectangle {
        anchors.fill: parent
        color: scene.Theme.colorScheme.surface
    }

    SelectableText {
        id: words

        anchors.alignWhenCentered: false
        anchors.centerIn: parent
        width: 240
        font: scene.Theme.textTheme.titleLarge.copyWith(24).font
        lineHeight: 1.4
        text: "The quick brown fox\njumps over the lazy dog"
    }
}
