// SPDX-License-Identifier: BSD-3-Clause

// January 2016 with the 15th selected, the 3rd as today, and days out of the range at both ends.
// The press is on the 20th. day_<i> is the box of a circle and label_<i> its number.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    // The parts are made
    property bool ready: false

    function day(number: int): DatePickerDay {
        return scene.ready ? picker.dayItem(new Date(2016, 0, number)) : null;
    }

    function weekday(column: int): DatePickerWeekday {
        return scene.ready ? picker.weekdayItem(column) : null;
    }

    function partsOf(days: list<int>): var {
        const parts = {
            container: surface(picker),
            title: text(picker.modeButton.titleItem),
            arrow: icon(picker.modeButton.arrowItem),
            previous: icon(picker.previousButton.iconItem),
            next: icon(picker.nextButton.iconItem)
        };
        for (let column = 0; column < 7; ++column)
            parts["weekday_" + column] = text(scene.weekday(column)?.nameItem);
        for (const number of days)
            parts["day_" + number] = surface(scene.day(number)?.contentItem);
        for (let number = 1; number <= 31; ++number)
            parts["label_" + number] = text(scene.day(number)?.numberItem);
        return parts;
    }

    parts: scene.partsOf([1, 3, 15, 20, 31])
    pressPoint: Qt.point(180, 268)
    target: picker

    Component.onCompleted: {
        picker.pagesItem.ensurePolished();
        scene.ready = true;
    }

    Rectangle {
        anchors.fill: parent
        color: scene.Theme.colorScheme.surface
    }

    CalendarDatePicker {
        id: picker

        anchors.fill: parent
        currentDate: new Date(2016, 0, 3)
        firstDate: new Date(2016, 0, 2)
        initialDate: new Date(2016, 0, 15)
        lastDate: new Date(2016, 0, 27)
        locale: Qt.locale("en_US")
    }
}
