// SPDX-License-Identifier: BSD-3-Clause

// The scenes time_picker/*: a TimePicker that fills the scene, on the ground of the source's dialog.
// hour, minute, am and pm are the boxes of the controls, dial is the circle, selector that on the
// chosen value, dial_<i> the numbers from the top clockwise, the outer ring first. Without a
// binding of its own a scene is 7:15 in English with the hour being chosen.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    readonly property alias picker: picker
    property timeOfDay time: ({
            hour: 7,
            minute: 15
        })
    property bool day: false
    property string language: "en_US"
    property bool rightToLeft: false
    property real textScale: 1
    // Whether AM and PM are written as in the original's scene, in a language with other words
    property bool ownWords: false
    // How many numbers the dial has
    property int count: 12
    // The minutes are being chosen
    property bool minutes: false
    // A finger on the dial, by the angle of a clock and the distance from the middle
    property bool taps: false
    property bool drags: false
    property real angle: 0
    property real distance: 100
    // The numbers are made
    property bool ready: false

    function partsOf(count: int): var {
        const parts = {
            help: text(picker.helpItem),
            hour: surface(picker.hourItem.box),
            hour_text: text(picker.hourItem.numberItem),
            separator: text(picker.separatorItem),
            minute: surface(picker.minuteItem.box),
            minute_text: text(picker.minuteItem.numberItem),
            dial: surface(picker.dialItem.circleItem),
            selector: surface(picker.dialItem.selectorItem)
        };
        if (picker.amItem.visible) {
            parts.am = surface(picker.amItem.box);
            parts.am_text = text(picker.amItem.labelItem);
            parts.pm = surface(picker.pmItem.box);
            parts.pm_text = text(picker.pmItem.labelItem);
        }
        for (let i = 0; i < count; ++i)
            parts["dial_" + i] = text(scene.ready ? picker.dialItem.numberItem(i) : null);
        return parts;
    }

    parts: scene.partsOf(scene.count)
    target: picker.minuteItem

    Component.onCompleted: {
        if (scene.minutes) {
            picker.model.mode = TimePickerModel.Minute;
            picker.dialItem.settle();
        }
        if (scene.ownWords) {
            picker.amItem.text = "AM";
            picker.pmItem.text = "PM";
        }
        const radians = scene.angle * Math.PI / 180;
        const middle = picker.dialItem.middle;
        const place = Qt.point(middle.x + scene.distance * Math.sin(radians), middle.y - scene.distance * Math.cos(radians));
        if (scene.taps)
            picker.dialItem.tap(place);
        else if (scene.drags)
            picker.dialItem.dragTo(place);
        scene.ready = true;
    }

    Rectangle {
        anchors.fill: parent
        color: scene.Theme.colorScheme.surfaceContainerHigh
    }

    TimePicker {
        id: picker

        anchors.fill: parent
        landscape: scene.width > scene.height
        locale: Qt.locale(scene.language)
        alwaysUse24HourFormat: scene.day
        initialTime: scene.time
        LayoutMirroring.enabled: scene.rightToLeft
        Theme.textScale: scene.textScale
    }
}
