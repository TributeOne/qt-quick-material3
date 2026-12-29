// SPDX-License-Identifier: BSD-3-Clause

// A YearPicker of three years, which fills up its list with years that cannot be chosen.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    // The parts are made
    property bool ready: false

    function year(number: int): DatePickerYear {
        return scene.ready ? picker.yearItem(number) : null;
    }

    function partsOf(years: list<int>): var {
        const parts = {
            container: surface(picker)
        };
        for (const number of years)
            parts["year_" + number] = surface(scene.year(number)?.shapeItem);
        for (let number = 2009; number < 2027; ++number)
            parts["year_label_" + number] = text(scene.year(number)?.yearItem);
        return parts;
    }

    parts: scene.partsOf([2009, 2016, 2017, 2018, 2025])

    Component.onCompleted: scene.ready = true

    Rectangle {
        anchors.fill: parent
        color: scene.Theme.colorScheme.surface
    }

    YearPicker {
        id: picker

        anchors.fill: parent
        currentDate: new Date(2016, 0, 1)
        firstDate: new Date(2016, 0, 1)
        lastDate: new Date(2018, 11, 31)
        locale: Qt.locale("en_US")
        selectedDate: new Date(2017, 0, 1)
    }
}
