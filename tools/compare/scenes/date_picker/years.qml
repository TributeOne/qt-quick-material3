// SPDX-License-Identifier: BSD-3-Clause

// The list of years of a CalendarDatePicker, with the press on 2017. year_<i> is the shape of a year
// and year_label_<i> its text.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    // The parts are made
    property bool ready: false

    function year(number: int): DatePickerYear {
        // the finger lifts after the picture and chooses a year: there is no list then
        return scene.ready ? picker.yearPicker?.yearItem(number) ?? null : null;
    }

    function partsOf(years: list<int>): var {
        const parts = {
            container: surface(picker),
            title: text(picker.modeButton.titleItem),
            arrow: icon(picker.modeButton.arrowItem)
        };
        for (const number of years)
            parts["year_" + number] = surface(scene.year(number)?.shapeItem);
        for (let number = 2010; number < 2028; ++number)
            parts["year_label_" + number] = text(scene.year(number)?.yearItem);
        return parts;
    }

    parts: scene.partsOf([2010, 2015, 2016, 2017])
    pressPoint: Qt.point(180, 198)
    target: picker

    Component.onCompleted: scene.ready = true

    Rectangle {
        anchors.fill: parent
        color: scene.Theme.colorScheme.surface
    }

    CalendarDatePicker {
        id: picker

        anchors.fill: parent
        currentDate: new Date(2016, 0, 3)
        firstDate: new Date(2001, 0, 1)
        initialCalendarMode: CalendarDatePicker.Year
        initialDate: new Date(2016, 0, 15)
        lastDate: new Date(2031, 11, 31)
        locale: Qt.locale("en_US")
    }
}
