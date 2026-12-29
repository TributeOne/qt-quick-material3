// SPDX-License-Identifier: BSD-3-Clause

// A month in which today is selected.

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

    parts: scene.partsOf([3, 4])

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
        firstDate: new Date(2015, 0, 1)
        initialDate: new Date(2016, 0, 3)
        lastDate: new Date(2016, 11, 31)
        locale: Qt.locale("en_US")
    }
}
