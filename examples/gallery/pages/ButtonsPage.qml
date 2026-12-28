// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Material3

// The buttons: TextButton, FilledButton (also tonal), OutlinedButton, ElevatedButton, the
// four variants of IconButton and, at the end, two of FloatingActionButton, with and without
// an icon. Each row of label buttons has the button with and without an icon, enabled and
// disabled; the text buttons end with one whose icon stands after the label (iconAlignment);
// below the outlined ones, one in the error color of the scheme (foregroundColor and
// sideColor), and a row of label buttons that are toggle buttons: a click checks them. The
// last row of icon buttons are toggle buttons too, and below them one whose icon turns from
// play to pause (AnimatedIcon), its shape with it, with a click. The line at the top counts
// the clicks. The rows wrap when the window is narrower than a row, as on a phone.
//
// The buttons have their Material 3 Expressive form where the window has that level, which
// the start page chooses ("Material 3 Expressive"). The three segmented buttons at the top
// choose the size and the shape of that form (sizeVariant, shapeVariant) and the width of
// the icon buttons (iconButtonWidth); they do nothing with Material 3. A
// FloatingActionButton has neither sizes nor shapes to choose.
Item {
    id: root

    property int clicks: 0
    // whether the window has Material 3 Expressive
    readonly property bool expressive: root.Theme.styleVariant === Theme.Material3Expressive
    property int sizeVariant: ButtonSizeVariant.Small
    property int shapeVariant: ButtonShapeVariant.Round
    property int iconButtonWidth: IconButtonWidthVariant.Standard

    // The four variants of the icon button
    component IconRow: Flow {
        id: iconRow

        property bool checkable: false
        property bool buttonsEnabled: true

        Layout.fillWidth: true
        spacing: 16

        Repeater {
            model: [
                {
                    "name": "Standard",
                    "variant": IconButton.Standard
                },
                {
                    "name": "Filled",
                    "variant": IconButton.Filled
                },
                {
                    "name": "FilledTonal",
                    "variant": IconButton.FilledTonal
                },
                {
                    "name": "Outlined",
                    "variant": IconButton.Outlined
                }
            ]

            IconButton {
                required property var modelData

                objectName: iconRow.objectName + modelData.name
                variant: modelData.variant
                sizeVariant: root.sizeVariant
                iconButtonWidth: root.iconButtonWidth
                shapeVariant: root.shapeVariant
                enabled: iconRow.buttonsEnabled
                checkable: iconRow.checkable
                text: qsTr("Bookmark")
                icon.name: "bookmark_border"
                selectedIcon: "bookmark"
                onClicked: ++root.clicks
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

            SegmentedButton {
                id: sizeButton

                objectName: "sizeButton"
                enabled: root.expressive
                selected: [root.sizeVariant]
                onSelectionChanged: selection => root.sizeVariant = selection[0]

                ButtonSegment {
                    label: qsTr("XS")
                }

                ButtonSegment {
                    label: qsTr("S")
                }

                ButtonSegment {
                    label: qsTr("M")
                }

                ButtonSegment {
                    label: qsTr("L")
                }

                ButtonSegment {
                    label: qsTr("XL")
                }
            }

            SegmentedButton {
                id: shapeButton

                objectName: "shapeButton"
                enabled: root.expressive
                selected: [root.shapeVariant]
                onSelectionChanged: selection => root.shapeVariant = selection[0]

                ButtonSegment {
                    label: qsTr("Round")
                }

                ButtonSegment {
                    label: qsTr("Square")
                }
            }

            SegmentedButton {
                id: widthButton

                objectName: "widthButton"
                enabled: root.expressive
                selected: [root.iconButtonWidth]
                onSelectionChanged: selection => root.iconButtonWidth = selection[0]

                ButtonSegment {
                    label: qsTr("Narrow")
                }

                ButtonSegment {
                    label: qsTr("Standard")
                }

                ButtonSegment {
                    label: qsTr("Wide")
                }
            }

            PageText {
                objectName: "clicksText"
                text: qsTr("Clicks: %1").arg(root.clicks)
            }

            PageText {
                Layout.topMargin: 8
                text: qsTr("TextButton")
            }

            Flow {
                Layout.fillWidth: true
                spacing: 16

                TextButton {
                    objectName: "textButton"
                    sizeVariant: root.sizeVariant
                    shapeVariant: root.shapeVariant
                    text: qsTr("Label")
                    onClicked: ++root.clicks
                }

                TextButton {
                    objectName: "textButtonDisabled"
                    sizeVariant: root.sizeVariant
                    shapeVariant: root.shapeVariant
                    enabled: false
                    text: qsTr("Label")
                }

                TextButton {
                    objectName: "textButtonIcon"
                    sizeVariant: root.sizeVariant
                    shapeVariant: root.shapeVariant
                    text: qsTr("Label")
                    icon.name: "add"
                    onClicked: ++root.clicks
                }

                TextButton {
                    objectName: "textButtonIconDisabled"
                    sizeVariant: root.sizeVariant
                    shapeVariant: root.shapeVariant
                    enabled: false
                    text: qsTr("Label")
                    icon.name: "add"
                }

                TextButton {
                    objectName: "textButtonIconEnd"
                    sizeVariant: root.sizeVariant
                    shapeVariant: root.shapeVariant
                    text: qsTr("Label")
                    icon.name: "add"
                    iconAlignment: TextButton.End
                    onClicked: ++root.clicks
                }
            }

            PageText {
                Layout.topMargin: 8
                text: qsTr("FilledButton")
            }

            Flow {
                Layout.fillWidth: true
                spacing: 16

                FilledButton {
                    objectName: "filledButton"
                    sizeVariant: root.sizeVariant
                    shapeVariant: root.shapeVariant
                    text: qsTr("Label")
                    onClicked: ++root.clicks
                }

                FilledButton {
                    objectName: "filledButtonDisabled"
                    sizeVariant: root.sizeVariant
                    shapeVariant: root.shapeVariant
                    enabled: false
                    text: qsTr("Label")
                }

                FilledButton {
                    objectName: "filledButtonIcon"
                    sizeVariant: root.sizeVariant
                    shapeVariant: root.shapeVariant
                    text: qsTr("Label")
                    icon.name: "add"
                    onClicked: ++root.clicks
                }

                FilledButton {
                    objectName: "filledButtonIconDisabled"
                    sizeVariant: root.sizeVariant
                    shapeVariant: root.shapeVariant
                    enabled: false
                    text: qsTr("Label")
                    icon.name: "add"
                }
            }

            PageText {
                Layout.topMargin: 8
                text: qsTr("FilledButton, tonal")
            }

            Flow {
                Layout.fillWidth: true
                spacing: 16

                FilledButton {
                    objectName: "tonalButton"
                    sizeVariant: root.sizeVariant
                    shapeVariant: root.shapeVariant
                    tonal: true
                    text: qsTr("Label")
                    onClicked: ++root.clicks
                }

                FilledButton {
                    objectName: "tonalButtonDisabled"
                    sizeVariant: root.sizeVariant
                    shapeVariant: root.shapeVariant
                    tonal: true
                    enabled: false
                    text: qsTr("Label")
                }

                FilledButton {
                    objectName: "tonalButtonIcon"
                    sizeVariant: root.sizeVariant
                    shapeVariant: root.shapeVariant
                    tonal: true
                    text: qsTr("Label")
                    icon.name: "add"
                    onClicked: ++root.clicks
                }

                FilledButton {
                    objectName: "tonalButtonIconDisabled"
                    sizeVariant: root.sizeVariant
                    shapeVariant: root.shapeVariant
                    tonal: true
                    enabled: false
                    text: qsTr("Label")
                    icon.name: "add"
                }
            }

            PageText {
                Layout.topMargin: 8
                text: qsTr("OutlinedButton")
            }

            Flow {
                Layout.fillWidth: true
                spacing: 16

                OutlinedButton {
                    objectName: "outlinedButton"
                    sizeVariant: root.sizeVariant
                    shapeVariant: root.shapeVariant
                    text: qsTr("Label")
                    onClicked: ++root.clicks
                }

                OutlinedButton {
                    objectName: "outlinedButtonDisabled"
                    sizeVariant: root.sizeVariant
                    shapeVariant: root.shapeVariant
                    enabled: false
                    text: qsTr("Label")
                }

                OutlinedButton {
                    objectName: "outlinedButtonIcon"
                    sizeVariant: root.sizeVariant
                    shapeVariant: root.shapeVariant
                    text: qsTr("Label")
                    icon.name: "add"
                    onClicked: ++root.clicks
                }

                OutlinedButton {
                    objectName: "outlinedButtonIconDisabled"
                    sizeVariant: root.sizeVariant
                    shapeVariant: root.shapeVariant
                    enabled: false
                    text: qsTr("Label")
                    icon.name: "add"
                }
            }

            // An outline and a label in a color of their own
            OutlinedButton {
                sizeVariant: root.sizeVariant
                shapeVariant: root.shapeVariant
                foregroundColor: Theme.colorScheme.error
                sideColor: Theme.colorScheme.error
                text: qsTr("Delete")
                onClicked: ++root.clicks
            }

            PageText {
                Layout.topMargin: 8
                text: qsTr("ElevatedButton")
            }

            Flow {
                Layout.fillWidth: true
                spacing: 16

                ElevatedButton {
                    objectName: "elevatedButton"
                    sizeVariant: root.sizeVariant
                    shapeVariant: root.shapeVariant
                    text: qsTr("Label")
                    onClicked: ++root.clicks
                }

                ElevatedButton {
                    objectName: "elevatedButtonDisabled"
                    sizeVariant: root.sizeVariant
                    shapeVariant: root.shapeVariant
                    enabled: false
                    text: qsTr("Label")
                }

                ElevatedButton {
                    objectName: "elevatedButtonIcon"
                    sizeVariant: root.sizeVariant
                    shapeVariant: root.shapeVariant
                    text: qsTr("Label")
                    icon.name: "add"
                    onClicked: ++root.clicks
                }

                ElevatedButton {
                    objectName: "elevatedButtonIconDisabled"
                    sizeVariant: root.sizeVariant
                    shapeVariant: root.shapeVariant
                    enabled: false
                    text: qsTr("Label")
                    icon.name: "add"
                }
            }

            PageText {
                Layout.topMargin: 8
                Layout.fillWidth: true
                wrapMode: Text.Wrap
                text: qsTr("FilledButton, tonal, OutlinedButton, ElevatedButton, checkable (toggle buttons)")
            }

            Flow {
                Layout.fillWidth: true
                spacing: 16

                FilledButton {
                    objectName: "filledButtonToggle"
                    sizeVariant: root.sizeVariant
                    shapeVariant: root.shapeVariant
                    checkable: true
                    text: qsTr("Label")
                    onClicked: ++root.clicks
                }

                FilledButton {
                    objectName: "tonalButtonToggle"
                    sizeVariant: root.sizeVariant
                    shapeVariant: root.shapeVariant
                    tonal: true
                    checkable: true
                    text: qsTr("Label")
                    onClicked: ++root.clicks
                }

                OutlinedButton {
                    objectName: "outlinedButtonToggle"
                    sizeVariant: root.sizeVariant
                    shapeVariant: root.shapeVariant
                    checkable: true
                    text: qsTr("Label")
                    onClicked: ++root.clicks
                }

                ElevatedButton {
                    objectName: "elevatedButtonToggle"
                    sizeVariant: root.sizeVariant
                    shapeVariant: root.shapeVariant
                    checkable: true
                    text: qsTr("Label")
                    onClicked: ++root.clicks
                }
            }

            PageText {
                Layout.topMargin: 8
                Layout.fillWidth: true
                wrapMode: Text.Wrap
                text: qsTr("IconButton: Standard, Filled, FilledTonal, Outlined")
            }

            IconRow {
                objectName: "iconButton"
            }

            PageText {
                Layout.topMargin: 8
                text: qsTr("IconButton, disabled")
            }

            IconRow {
                objectName: "iconButtonDisabled"
                buttonsEnabled: false
            }

            PageText {
                Layout.topMargin: 8
                Layout.fillWidth: true
                wrapMode: Text.Wrap
                text: qsTr("IconButton, checkable (a toggle button)")
            }

            IconRow {
                objectName: "iconButtonToggle"
                checkable: true
            }

            PageText {
                Layout.topMargin: 8
                text: qsTr("IconButton with an AnimatedIcon")
            }

            IconButton {
                id: playButton

                property bool playing: false

                objectName: "playButton"
                variant: IconButton.Filled
                sizeVariant: root.sizeVariant
                iconButtonWidth: root.iconButtonWidth
                shapeVariant: playButton.playing ? ButtonShapeVariant.Square : ButtonShapeVariant.Round
                text: playButton.playing ? qsTr("Pause") : qsTr("Play")
                onClicked: {
                    playButton.playing = !playButton.playing;
                    ++root.clicks;
                }

                animatedIcon: AnimatedIcon {
                    icon: AnimatedIcons.PlayPause
                    progress: playButton.playing ? 1 : 0

                    // the time and the curve of the button's shape
                    Behavior on progress {
                        NumberAnimation {
                            duration: Durations.short4
                            easing.type: Easing.BezierSpline
                            easing.bezierCurve: Easings.legacy
                        }
                    }
                }
            }

            PageText {
                Layout.topMargin: 8
                text: qsTr("FloatingActionButton")
            }

            Flow {
                Layout.fillWidth: true
                // room for the shadows
                Layout.bottomMargin: 8
                spacing: 16

                FloatingActionButton {
                    objectName: "floatingActionButton"
                    text: qsTr("Label")
                    onClicked: ++root.clicks
                }

                FloatingActionButton {
                    objectName: "floatingActionButtonIcon"
                    text: qsTr("Label")
                    icon.name: "add"
                    onClicked: ++root.clicks
                }
            }
        }
    }
}
