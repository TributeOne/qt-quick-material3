// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): a month of its CalendarDatePicker
// (calendar_date_picker.dart, _DayPicker).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

pragma ComponentBehavior: Bound
import QtQuick
import Material3

// A month of a CalendarDatePicker: the names of the weekdays and the days. Not for apps;
// DatePickerPages makes it and gives it its size. Short reference: C calendar_date_picker.dart.
Item {
    id: root

    required property DatePickerPages pages
    required property int month

    readonly property bool landscape: root.pages.landscape
    // C:1280-1289
    readonly property real sidePadding: root.landscape ? 8 : 12
    readonly property real tileWidth: (root.width - 2 * root.sidePadding) / 7
    // Seven rows, the weekdays and six weeks, that are never higher than the room (C:1488-1505), by
    // the scale of the picker, not by the smaller one of the texts in them (C:1286-1292)
    readonly property real textScale: Math.min(root.Theme.textScale, 3)
    readonly property real rowHeight: (root.landscape ? 42 : 48) + (root.textScale > 1.3 ? (root.textScale - 1) * 30 : 0)
    readonly property real tileHeight: Math.min(root.rowHeight, root.height / 7)
    readonly property int freePlaces: root.pages.dates.freePlaces(root.month, root.pages.dates.locale)

    function dayItem(day: int): Item {
        return days.itemAt(day - root.pages.dates.firstDayOf(root.month));
    }

    function weekdayItem(column: int): DatePickerWeekday {
        return weekdays.itemAt(column) as DatePickerWeekday;
    }

    function tileX(column: int): real {
        return root.sidePadding + (root.pages.mirrored ? 6 - column : column) * root.tileWidth;
    }

    Repeater {
        id: weekdays

        model: 7

        DatePickerWeekday {
            id: weekday

            required property int index

            x: root.tileX(weekday.index)
            width: root.tileWidth
            height: root.tileHeight
            pages: root.pages
            column: weekday.index
        }
    }

    Repeater {
        id: days

        model: root.pages.dates.daysIn(root.month)

        DatePickerDay {
            id: day

            required property int index
            readonly property int place: root.freePlaces + day.index

            x: root.tileX(day.place % 7)
            y: (1 + Math.floor(day.place / 7)) * root.tileHeight
            width: root.tileWidth
            height: root.tileHeight
            pages: root.pages
            day: root.pages.dates.firstDayOf(root.month) + day.index
            number: day.index + 1
        }
    }
}
