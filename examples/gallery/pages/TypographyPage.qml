// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Material3

// The text theme: one line per style of Theme.textTheme, in its style, with its numbers
// and the family the system really draws it with. The font family typed here is set on
// this page, as Theme.fontFamily; the lines without a style keep the window's font.
Item {
    id: root

    // in the order of the source's TextTheme
    readonly property list<string> styleNames: ["displayLarge", "displayMedium", "displaySmall", "headlineLarge", "headlineMedium", "headlineSmall", "titleLarge", "titleMedium", "titleSmall", "bodyLarge", "bodyMedium", "bodySmall", "labelLarge", "labelMedium", "labelSmall"]

    function style(name: string): textStyle {
        return root.Theme.textTheme[name];
    }

    function selectFontFamily(family: string) {
        if (family === "")
            root.Theme.fontFamily = undefined;
        else
            root.Theme.fontFamily = family;
    }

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
            spacing: 12

            RowLayout {
                Layout.fillWidth: true
                spacing: 12

                TextField {
                    id: fontFamilyField

                    objectName: "fontFamilyField"
                    Layout.fillWidth: true
                    placeholderText: qsTr("Font family (empty: the platform's)")
                    onEditingFinished: root.selectFontFamily(text)
                }

                Button {
                    objectName: "clearFontFamilyButton"
                    text: qsTr("Clear")
                    onClicked: {
                        fontFamilyField.clear();
                        root.selectFontFamily("");
                    }
                }
            }

            Label {
                Layout.fillWidth: true
                text: qsTr("size / weight / line height in pixels (and as a multiple of the size) / letter spacing, and the family in use")
                wrapMode: Text.Wrap
            }

            Repeater {
                model: root.styleNames

                ColumnLayout {
                    id: entry

                    required property string modelData
                    readonly property textStyle style: root.style(modelData)

                    Layout.fillWidth: true
                    spacing: 0

                    Label {
                        id: sample

                        objectName: entry.modelData + "Sample"
                        Layout.fillWidth: true
                        text: entry.modelData
                        font: entry.style.font
                        color: entry.style.color
                        lineHeight: entry.style.pixelLineHeight
                        elide: Text.ElideRight
                    }

                    Label {
                        objectName: entry.modelData + "Values"
                        Layout.fillWidth: true
                        text: entry.style.fontSize + " / " + entry.style.fontWeight + " / " + entry.style.pixelLineHeight + " (" + entry.style.lineHeight + ") / " + entry.style.letterSpacing + "   " + sample.fontInfo.family
                        color: entry.Theme.colorScheme.onSurfaceVariant
                        elide: Text.ElideRight
                    }
                }
            }
        }
    }
}
