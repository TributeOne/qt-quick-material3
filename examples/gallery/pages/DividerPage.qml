// SPDX-License-Identifier: BSD-3-Clause
import QtQuick
import QtQuick.Layouts
import Material3

// Divider and VerticalDivider: the default line, indents, a hairline, and vertical ones
// between pieces of text.
Item {
    id: root

    // The long text between the vertical dividers: as wide as its line, narrower and
    // wrapped when the row does not fit the window (rounded up: the layout gives whole
    // pixels, and a line one fraction too narrow would wrap)
    component RowText: PageText {
        id: rowText

        Layout.fillWidth: true
        Layout.maximumWidth: Math.ceil(rowText.implicitWidth)
        wrapMode: Text.Wrap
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
            spacing: 0

            PageText {
                text: qsTr("default")
            }

            Divider {
                objectName: "defaultDivider"
                Layout.fillWidth: true
            }

            PageText {
                text: qsTr("indent 16, end indent 24")
            }

            Divider {
                objectName: "indentedDivider"
                Layout.fillWidth: true
                indent: 16
                endIndent: 24
            }

            PageText {
                text: qsTr("thickness 4, radius 2")
            }

            Divider {
                objectName: "thickDivider"
                Layout.fillWidth: true
                thickness: 4
                radius: 2
            }

            PageText {
                Layout.fillWidth: true
                wrapMode: Text.Wrap
                text: qsTr("thickness 0: a hairline, one pixel of the screen")
            }

            Divider {
                objectName: "hairlineDivider"
                Layout.fillWidth: true
                thickness: 0
            }

            PageText {
                text: qsTr("vertical")
            }

            RowLayout {
                Layout.fillWidth: true
                Layout.topMargin: 8
                spacing: 0

                PageText {
                    text: qsTr("default")
                }

                VerticalDivider {
                    objectName: "defaultVerticalDivider"
                    Layout.fillHeight: true
                    Layout.preferredHeight: 48
                }

                RowText {
                    text: qsTr("indent 8, end indent 8")
                }

                VerticalDivider {
                    objectName: "indentedVerticalDivider"
                    Layout.fillHeight: true
                    indent: 8
                    endIndent: 8
                }

                PageText {
                    text: qsTr("hairline")
                }

                VerticalDivider {
                    objectName: "hairlineVerticalDivider"
                    Layout.fillHeight: true
                    thickness: 0
                }

                PageText {
                    text: qsTr("end")
                }
            }
        }
    }
}
