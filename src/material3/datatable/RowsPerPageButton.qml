// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the DropdownButton (dropdown.dart) that its
// PaginatedDataTable shows (paginated_data_table.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T
import Material3

// How many rows a page of a PaginatedDataTable has, and the choice of another number. Not for
// apps. Closed it is the source's DropdownButton: the number in bodySmall, in the room of the
// widest one, and an arrow of 24, 48 high. A tap opens a Menu, see PaginatedDataTable.qml.
T.AbstractButton {
    id: control

    property string label
    property int value: 0
    property var options: []
    // The menu while it is open
    property Menu menu: null

    readonly property alias valueItem: number
    readonly property alias arrowItem: arrow
    readonly property alias hoverItem: hover

    signal chosen(int value)

    // The width of the widest option (IndexedStack, dropdown.dart:1700) and of the number that holds
    function widest(font: font): real {
        return control.options.reduce((width, option) => Math.max(width, metrics.advanceWidth(String(option))), metrics.advanceWidth(String(control.value)));
    }

    function open(): void {
        if (control.menu)
            return;
        control.menu = menuForm.createObject(control) as Menu;
        for (const option of control.options)
            control.menu.addItem(optionForm.createObject(control.menu.contentItem, {
                option: option
            }) as MenuItem);
        control.menu.popup(control, 0, 0);
    }

    // The key that chose a number still repeats when the menu gives the focus back: it opens no new one
    function press(event: KeyEvent): void {
        if (!event.isAutoRepeat)
            control.click();
    }

    implicitWidth: control.widest(number.font) + 24
    implicitHeight: 48 // dropdown.dart:36
    focusPolicy: Qt.TabFocus

    Accessible.role: Accessible.ButtonMenu
    Accessible.name: String(control.value)
    Accessible.description: control.label
    Accessible.onPressAction: control.click()

    Keys.onReturnPressed: event => control.press(event)
    Keys.onEnterPressed: event => control.press(event)
    onClicked: control.open()

    HoverSensor {
        id: sensor
    }

    FontMetrics {
        id: metrics

        font: number.font
    }

    Label {
        id: number

        // its start, whatever the width of the number (AlignmentDirectional.centerStart)
        anchors.left: parent.left
        anchors.verticalCenter: parent.verticalCenter
        text: control.value
        font: control.Theme.textTheme.bodySmall.font
        lineHeight: control.Theme.textTheme.bodySmall.pixelLineHeight
        color: control.enabled ? control.Theme.textTheme.bodySmall.color : control.Theme.dark ? "#62ffffff" : "#61000000" // dropdown.dart:1720, theme_data.dart:596
        Accessible.ignored: true
    }

    Icon {
        id: arrow

        anchors.right: parent.right
        anchors.verticalCenter: parent.verticalCenter
        name: "arrow_drop_down"
        size: 24
        // dropdown.dart:1619-1620, 1625-1626
        color: control.enabled ? control.Theme.dark ? "#b3ffffff" : "#616161" : control.Theme.dark ? "#1affffff" : "#bdbdbd"
    }

    // The InkWell around it, with the theme's colors (theme_data.dart:563-564, 597-598); hovered and
    // focused fade in 50 ms (ink_well.dart:1038-1040)
    background: Item {
        Rectangle {
            anchors.fill: parent
            color: control.Theme.dark ? Qt.rgba(1, 1, 1, 0.12) : Qt.rgba(0, 0, 0, 0.12)
            opacity: control.visualFocus ? 1 : 0

            Behavior on opacity {
                NumberAnimation {
                    duration: 50
                }
            }
        }

        Rectangle {
            id: hover

            anchors.fill: parent
            color: control.Theme.dark ? Qt.rgba(1, 1, 1, 0.04) : Qt.rgba(0, 0, 0, 0.04)
            opacity: sensor.hovered ? 1 : 0

            Behavior on opacity {
                NumberAnimation {
                    duration: 50
                }
            }
        }

        StateLayer {
            id: pressLayer

            anchors.fill: parent
            color: control.Theme.dark ? "#40cccccc" : "#66bcbcbc"
            rippleColor: control.Theme.dark ? "#40cccccc" : "#66c8c8c8"
            pressedOpacity: 1
            pressed: control.down
            pressX: control.pressX
            pressY: control.pressY
        }
    }

    onCanceled: pressLayer.cancel()
    onReleased: {
        ComposedText.commit();
        pressLayer.confirm();
    }

    Component {
        id: menuForm

        Menu {
            id: menu

            onClosed: {
                control.menu = null;
                menu.destroy();
            }
        }
    }

    Component {
        id: optionForm

        MenuItem {
            id: entry

            required property int option

            text: entry.option
            // which one holds is told and, with Material 3 Expressive, shown
            checkable: true
            // the one that holds stays so when it is chosen again
            autoExclusive: true
            checked: entry.option === control.value
            onTriggered: control.chosen(entry.option)
        }
    }
}
