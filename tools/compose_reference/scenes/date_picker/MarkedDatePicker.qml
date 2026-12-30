// SPDX-License-Identifier: BSD-3-Clause

// The series date_picker/*: a DatePickerDialog that changes between the calendar and the field, as the
// original's DatePicker does (DatePickerScenes.kt). Followed are, one a scene,
// - day: a circle in the place that the selected day has in the original, in the calendar;
// - field: a box in the place of the field;
// - below: a block that stands where the room of the two ends.
// The calendar and the field themselves are not seen: the circle and the box are painted into what holds
// them, which moves and fades. With day and field all of the scene is in the tint of the marker, over which
// the part is found from a low opacity on. So a part shows the way of the content it is in and nothing of how
// it looks. The header, which has no motion, lies above the scene, as the original's has none here.
//
// A popup that begins above its window or goes beyond its lower edge is moved and cut (Qt 6.11.3:
// qquickpopuppositioner.cpp:235-267), which the original's picker is not. So the overlay, which has the size
// of the window's content item, is made larger than the window on all sides, and the dialog has room.
//
// Not compared by these scenes: the header, the buttons, the colors and the sizes. Not covered: a
// change that turns back on its way.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    property alias mode: dialog.initialEntryMode
    // Which part is followed
    property string part
    readonly property color tint: "#FF80FF"
    // What holds the calendar and the field: they themselves are no parts of the dialog any more as they go
    property Item month: null
    property Item entry: null
    // The header and the row of the buttons (date_picker.dart:813, 640-671)
    readonly property real header: 120
    readonly property real actions: 52

    // The item that holds a part, which is not seen itself
    function holderOf(form: Item): Item {
        form.opacity = 0;
        return form.parent;
    }

    markers: scene.part === "below" ? ({
            below: "#00FFFF"
        }) : scene.part === "day" ? ({
            day: "#FF00FF"
        }) : ({
            field: "#FF00FF"
        })

    Component.onCompleted: {
        const content = scene.Window.contentItem;
        content.width = 800;
        content.height = 1000;
        dialog.open();
    }
    onTriggeredChanged: {
        if (scene.triggered)
            dialog.toggleEntryMode();
    }

    Rectangle {
        anchors.fill: parent
        color: scene.part === "below" ? "#ffffff" : scene.tint
    }

    DatePickerDialog {
        id: dialog

        x: 0
        y: -scene.header
        width: 360
        anchors.centerIn: undefined
        currentDate: new Date(2016, 0, 1)
        dim: false
        enter: null
        firstDate: new Date(2016, 0, 1)
        initialDate: new Date(2016, 0, 1)
        landscape: false
        lastDate: new Date(2016, 11, 31)
        locale: Qt.locale("en_US")
        visible: false
        onCalendarPickerChanged: {
            if (dialog.calendarPicker)
                scene.month = scene.holderOf(dialog.calendarPicker);
        }
        onInputFieldChanged: {
            if (dialog.inputField)
                scene.entry = scene.holderOf(dialog.inputField);
        }
    }

    Binding {
        property: "color"
        target: dialog.background
        value: "transparent"
    }

    // Over the row of the buttons
    Rectangle {
        color: scene.tint
        height: scene.actions
        parent: dialog.contentItem
        width: 360
        y: parent ? parent.height - scene.actions : 0
        z: 1
    }

    Rectangle {
        antialiasing: true
        color: "#FF00FF"
        height: 40
        parent: scene.month
        radius: 20
        visible: scene.month !== null && scene.part === "day"
        width: 40
        x: 96
        y: 108
    }

    Rectangle {
        antialiasing: true
        color: "#FF00FF"
        height: 56
        parent: scene.entry
        radius: 4
        visible: scene.entry !== null && scene.part === "field"
        width: parent ? parent.width : 0
    }

    // White over everything but the block
    Rectangle {
        color: "#ffffff"
        height: 1000
        parent: dialog.contentItem
        visible: scene.part === "below"
        width: 360
        z: 2

        Rectangle {
            antialiasing: true
            color: "#00FFFF"
            height: 24
            width: 240
            y: scene.header - 40 + dialog.contentItem.implicitHeight - scene.header - scene.actions
        }
    }
}
