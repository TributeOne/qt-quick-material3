// SPDX-License-Identifier: BSD-3-Clause
import QtQuick
import QtQuick.Layouts
import Material3

// SelectableText: a paragraph in the default style, and lines in a style and a line height of
// the app's.
Item {
    id: root

    Flickable {
        anchors.fill: parent
        contentHeight: content.implicitHeight + 32
        clip: true

        ColumnLayout {
            id: content

            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.margins: 16
            spacing: 8

            PageText {
                text: qsTr("The default style")
            }

            SelectableText {
                objectName: "plainText"
                Layout.fillWidth: true
                text: qsTr("A part of this text can be selected and copied. It cannot be changed, and it wraps like any other text of the page.")
            }

            PageText {
                text: qsTr("Size 24, line height 1.4")
            }

            SelectableText {
                objectName: "largeText"
                Layout.fillWidth: true
                font: root.Theme.textTheme.titleLarge.copyWith(24).font
                lineHeight: 1.4
                text: qsTr("The first line\nThe second line, which is longer than the first\n\nAnd one after an empty line")
            }
        }
    }
}
