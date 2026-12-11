// SPDX-License-Identifier: BSD-3-Clause

// The scenes type_scale/*: one line of text in one style of the text theme,
// centered. The style is named as the property of Theme.textTheme. The part
// label is the line.

import QtQuick
import QtQuick.Controls
import Material3
import Material3Compare

Scene {
    id: scene

    required property string style
    readonly property textStyle textStyle: scene.Theme.textTheme[scene.style]

    parts: ({
            label: text(label)
        })

    Rectangle {
        anchors.fill: parent
        color: scene.Theme.colorScheme.surface
    }

    Label {
        id: label

        // The original centers the line where it falls, between pixels too.
        anchors.alignWhenCentered: false
        anchors.centerIn: parent
        color: scene.textStyle.color
        font: scene.textStyle.font
        lineHeight: scene.textStyle.pixelLineHeight
        lineHeightMode: Text.FixedHeight
        text: "Hamburg 123"
    }
}
