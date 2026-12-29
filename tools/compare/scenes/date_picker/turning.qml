// SPDX-License-Identifier: BSD-3-Clause

// 100 ms after the arrow to the next month has been used. The original calls onPressed, which draws
// no ink on the button, so the pages are turned here as its onClicked does. going is the box of a day of the month that
// goes, coming of one of the month that comes.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    // The parts are made
    property bool ready: false

    // shown is read for the month that comes, which is made later
    function partsOf(shown: int): var {
        const parts = {
            container: surface(picker),
            title: text(picker.modeButton.titleItem),
            arrow: icon(picker.modeButton.arrowItem),
            previous: icon(picker.previousButton.iconItem),
            next: icon(picker.nextButton.iconItem)
        };
        if (!scene.ready)
            return parts;
        parts.going = surface(picker.dayItem(new Date(2016, 0, 23))?.contentItem);
        parts.coming = surface(picker.dayItem(new Date(2016, 1, 21))?.contentItem);
        // in sight are the Saturdays of January and all but those of February
        const january = picker.pagesItem.monthItem(2016 * 12) as DatePickerMonth;
        const february = picker.pagesItem.monthItem(2016 * 12 + 1) as DatePickerMonth;
        parts.going_weekday_6 = text(january?.weekdayItem(6)?.nameItem);
        for (let number = 2; number <= 30; number += 7)
            parts["going_label_" + number] = text(picker.dayItem(new Date(2016, 0, number))?.numberItem);
        for (let column = 0; column < 6; ++column)
            parts["coming_weekday_" + column] = text(february?.weekdayItem(column)?.nameItem);
        for (let number = 1; number <= 29; ++number) {
            if (number % 7 !== 6)
                parts["coming_label_" + number] = text(picker.dayItem(new Date(2016, 1, number))?.numberItem);
        }
        return parts;
    }

    parts: scene.partsOf(picker.dates.shownMonth)

    Component.onCompleted: {
        picker.pagesItem.ensurePolished();
        picker.pagesItem.turn(1);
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
        lastDate: new Date(2016, 11, 31)
        locale: Qt.locale("en_US")
    }
}
