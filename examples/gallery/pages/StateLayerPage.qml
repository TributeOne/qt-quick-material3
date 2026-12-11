// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import QtQuick.Templates as T
import Material3

// StateLayer on surfaces of several shapes. Each surface is a button of the templates,
// which has the states the layer shows: move the pointer over it, reach it with the Tab
// key, press it. The ripple begins where the press is.
Item {
    id: root

    // A surface with its state layer, the way a control of the style is built
    component Surface: T.AbstractButton {
        id: surface

        property real radius: 0
        property real topLeftRadius: surface.radius
        property real topRightRadius: surface.radius
        property real bottomLeftRadius: surface.radius
        property real bottomRightRadius: surface.radius

        implicitWidth: 200
        implicitHeight: 64
        hoverEnabled: true
        onCanceled: layer.cancel()

        background: Rectangle {
            topLeftRadius: surface.topLeftRadius
            topRightRadius: surface.topRightRadius
            bottomLeftRadius: surface.bottomLeftRadius
            bottomRightRadius: surface.bottomRightRadius
            color: surface.Theme.colorScheme.surfaceContainerHighest

            StateLayer {
                id: layer

                anchors.fill: parent
                topLeftRadius: surface.topLeftRadius
                topRightRadius: surface.topRightRadius
                bottomLeftRadius: surface.bottomLeftRadius
                bottomRightRadius: surface.bottomRightRadius
                color: surface.Theme.colorScheme.onSurface
                hovered: surface.hovered
                focused: surface.visualFocus
                pressed: surface.down
                pressX: surface.pressX
                pressY: surface.pressY
            }
        }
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
            spacing: 8

            PageText {
                text: qsTr("small radius")
            }

            Surface {
                objectName: "smallSurface"
                radius: Shapes.small
            }

            PageText {
                Layout.topMargin: 8
                text: qsTr("stadium")
            }

            Surface {
                objectName: "stadiumSurface"
                radius: Shapes.full
            }

            PageText {
                Layout.topMargin: 8
                text: qsTr("circle")
            }

            Surface {
                objectName: "circleSurface"
                implicitWidth: 64
                radius: Shapes.full
            }

            PageText {
                Layout.topMargin: 8
                text: qsTr("four different corners")
            }

            Surface {
                objectName: "cornersSurface"
                implicitHeight: 96
                topLeftRadius: Shapes.none
                topRightRadius: Shapes.small
                bottomLeftRadius: Shapes.large
                bottomRightRadius: Shapes.extraLarge
            }

            PageText {
                Layout.topMargin: 8
                text: qsTr("disabled")
            }

            Surface {
                objectName: "disabledSurface"
                radius: Shapes.small
                enabled: false
            }
        }
    }
}
