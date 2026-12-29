// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): its CalendarDatePicker (calendar_date_picker.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T
import Material3

// A month to choose a day from, with the months beside it and a list of years: the source's
// CalendarDatePicker (calendar_date_picker.dart:147), an extra type of this style
// (docs/decisions/0015), with its names:
//
//     CalendarDatePicker {
//         width: 328
//         firstDate: new Date(2020, 0, 1)
//         lastDate: new Date(2030, 11, 31)
//         initialDate: new Date(2026, 2, 14)
//         selectableDayPredicate: date => date.getDay() !== 0
//         onDateChanged: date => page.day = date
//     }
//
// Short references in this file: C calendar_date_picker.dart, G
// generated/date_picker_defaults_m3.g.dart, ML material_localizations.dart, K DatePicker.kt of
// Compose Material 3 1.5.0.
//
// Dates. A date is a date of QML, of which only the day counts; what the picker gives is the start
// of the day in local time, so getFullYear(), getMonth() and getDate() of it say the day in every
// time zone, also on a day on which the clocks change (calendardays.h). An app makes one with new
// Date(year, month, day), with months from 0. Where the clocks go forward at midnight, QML (Qt
// 6.11.3) is an hour off on that one day of the year: new Date(year, month, day) is the evening
// before in Cairo and Beirut, and in Samoa so is a day after the clocks went back. new Date(year,
// month, day, 12) is the right day in every zone. new
// Date("2026-03-14") is another thing: JavaScript reads it as the start of the day in UTC, which is
// the evening before west of Greenwich. Qt's MonthGrid hands out the start of the day in UTC, where
// an app has to read getUTCDate() and its like.
//
// A QDate of C++ is such a date too: the engine makes the start of the day in UTC of it, so
// firstDate: backend.day, where that is a QDate, is the day before in every zone west of Greenwich, New
// York for one. The picker cannot tell it from a moment that is meant, so it does not guess. Give a
// QDateTime from C++, QDate::startOfDay(), or make the date anew in QML:
// new Date(day.getUTCFullYear(), day.getUTCMonth(), day.getUTCDate()). The other way take what the
// picker gives as a QDateTime, whose date() is the day. A QDateTime in UTC or in a zone of its own is
// the day it is in local time, also where C++ sets it on the picker itself.
//
// firstDate and lastDate are the first and the last day that can be chosen; without them the range
// is today, with a warning. currentDate, today where the app sets none (assign undefined to go
// back), has an outline; the clock is read when the picker is made and when it becomes visible.
// initialDate is the day that is selected at first, none by default, whose month is shown at first,
// or that of currentDate. initialCalendarMode is CalendarDatePicker.Day, the default, or
// CalendarDatePicker.Year, for the list of years at first. As in the source both count only when the
// picker is made; reset() begins again with the values they have then, as another key does there: the
// selected day is announced again too. Unlike there a month that is another one by it is told.
// The range, currentDate and selectableDayPredicate count at any time: a range that leaves the shown
// month behind takes it to its nearest one.
//
// selectableDayPredicate(date) says whether a day of the range can be chosen. What it reads of the
// app's properties is followed: a day changes with them. In a list that is changed in place nothing
// is followed, as in every binding.
//
// selectedDate, read only, is the chosen day, an invalid date for none. dateChanged(date) comes with
// every tap on a day, also on the one that is chosen already, and when a year is chosen in which the
// day can be chosen (C:368-396): the same day of the month, or the last one of a shorter month, in
// the range (C:371-379). displayedMonthChanged(month) gives the first day of the month that is shown
// now, when it is another one: by an arrow, a swipe, already under the finger when more than half of
// the month is in sight, the keyboard, a year, a new range or reset(), and before a dateChanged of
// the same tap. It is a signal alone, as in the source.
//
// The choice of a year shows the month that was shown in that year, or the nearest one of the range,
// and the days again; the title shows the years and hides them.
//
// Size. The picker has the width it is given, 360 by itself, that of the source's dialog
// (date_picker.dart:46), and its own height: 52 for the title and 48 for each of seven rows, or 42 in
// a window that is wider than it is high, where the days also lie closer (C:35-54, 463-477, 1437-
// 1442). landscape says which; it follows the window, as the source's MediaQuery does, and an app may
// set it. With less height the rows are lower. The texts follow Theme.textScale up to 2, those of the
// days in a wide window up to 1.5 (C:62-69), and above 1.3 the rows grow with them.
//
// Nothing has a fill: the picker shows what it lies on.
//
// Language. The names of the months and the weekdays, the first day of a week, the digits and the
// full date that assistive technology is told are those of the control's locale, as in Qt's
// MonthGrid: locale: Qt.locale("en_US") gives what the source has without an app's localizations. A
// month is written as Qt's MonthGrid writes it, its name and the year; the source's own languages may
// have another order. The words of the picker itself are English, for the app to translate
// (docs/decisions/0018).
//
// dayDelegate and weekdayDelegate are components for an own look of a day and of the name of a
// weekday, the source's dayBuilder and weekdayBuilder (C:1398-1422, 1202-1216). An item of one is as
// large as its place and gets values for those of these properties that it has: day, a date, and
// selected, disabled, hovered, focused and pressed; or weekday, 1 for Monday to 7. With a property
// child it gets what the picker shows itself, as the lowest of its children, the circle below it
// included; without it that is not shown:
//
//     dayDelegate: Item {
//         required property date day
//         required property Item child
//
//         Badge {
//             visible: page.hasEvent(parent.day)
//         }
//     }
//
// The tap, the ink and what assistive technology is told stay those of the picker.
//
// Months are pages: a swipe or an arrow turns them, in 200 ms by an arrow, and what a finger lets go
// comes to rest by the spring of the source's scrollers (datepickerpages.h). A mouse drags no page, a
// wheel or a touch pad sideways does. At the first and the last month the pages stop. Up and down
// belongs to what the picker is in. Only the shown month and those beside it are made, whatever the
// range is.
//
// Keyboard. The title, the arrows, and the days as one stop of the Tab key: the selected day, today,
// or the first one that can be chosen. The arrow keys go to the next day that can be chosen, by a
// day or a week and into the next month, left and right as the days lie; Space, Return and Enter
// choose it. The month turns with the keyboard, and the day with the month, to the same number where
// it can. An arrow that is disabled, by the last month or by a new range, hands the focus to the other
// one; the days and the list of years, when the one gives way to the other, to the title.
//
// For assistive technology a day is a button named by its number, the full date and "Today",
// selected or not (C:1443-1457). The names of the weekdays are nothing that is told. A new month, and
// the month or the year of the selected day when the list of years goes or comes, are announced, on
// a desktop the chosen day too, and the selected day when the picker is first shown (C:307-313, 344-
// 356, 397-412, 793). The title is a button "Select year" with the month in its name.
//
// Material 3 Expressive: material_ui has nothing for it. From Compose Material 3 come two motions of
// the scheme's default effects spring: the colors of a day and of a year that is selected, or no
// longer (K:959-1066), and the way of a month to its rest after a swipe (K:762-784). Everything else
// is as before, the 200 ms of an arrow too, which Compose leaves to its list and not to the scheme.
// Not taken: the list of years that expands and fades in Compose (K:1673-1689). It is a panel there
// with a color of its own that slides over the days; here it takes the place of the days, on what the
// picker lies on, and both would be read through one another.
//
// Parts, for measuring and tests: modeButton, with its titleItem and arrowItem; previousButton and
// nextButton; pagesItem, the area of the months; dayItem(date), the button of a day in a month that
// is made, else null, with its circleItem and numberItem; weekdayItem(column) in the shown month; and
// yearPicker, null while the days are shown.
//
// Known deviations from the source: the source asserts that the dates are in order and that
// initialDate is in the range and can be chosen (C:201-218); here a last date before the first counts
// as the first one, and an initialDate outside of the range is no choice. The keyboard does not stop
// on a day before firstDate in the first month, which takes no focus in the source (C:803-826), and
// keeps its day on a way over several months in which none can be chosen. The arrow keys go on from
// the day that has the focus, also where an app or assistive technology gave it that; the source goes
// on from the last day of the keyboard, or from the selected one (C:867-879, 902-906). The keyboard in the list
// of years: YearPicker. A finger cannot pull a month beyond the first or the last one, as in this
// style's TabBarView. That the title is expanded is told as a text, since Qt Quick has no such state.
//
// Not ported: calendarDelegate, other calendars than the Gregorian one, since QDate and the dates of
// QML are Gregorian; the vibration of a tap (C:331-342), since Qt has none; DatePickerThemeData, as
// for every component of this style.
T.Control {
    id: root

    enum CalendarMode {
        Day,
        Year
    }

    property alias firstDate: calendar.firstDate
    property alias lastDate: calendar.lastDate
    property alias currentDate: calendar.currentDate
    property alias initialDate: calendar.initialDate
    property alias initialCalendarMode: calendar.initialMode
    property alias selectableDayPredicate: calendar.selectableDayPredicate
    readonly property alias selectedDate: calendar.selectedDate

    property bool landscape: root.Window.width > root.Window.height

    property Component dayDelegate: null
    property Component weekdayDelegate: null

    signal dateChanged(date: date)
    signal displayedMonthChanged(month: date)

    // The parts
    readonly property CalendarDates dates: calendar
    readonly property DatePickerModeButton modeButton: title
    readonly property IconButton previousButton: previous
    readonly property IconButton nextButton: next
    readonly property DatePickerPages pagesItem: monthPages
    readonly property YearPicker yearPicker: yearLoader.item as YearPicker

    readonly property bool showsYears: calendar.mode === CalendarDates.Year
    readonly property bool canGoBack: calendar.shownMonth > calendar.firstMonth
    readonly property bool canGoOn: calendar.shownMonth < calendar.lastMonth
    // generated/date_picker_defaults_m3.g.dart:32
    readonly property color subHeaderColor: Qt.rgba(root.Theme.colorScheme.onSurface.r, root.Theme.colorScheme.onSurface.g, root.Theme.colorScheme.onSurface.b, 0.6)
    // C:458-477
    readonly property real textScale: Math.min(root.Theme.textScale, 3)
    readonly property real daysHeight: 7 * ((root.landscape ? 42 : 48) + (root.textScale > 1.3 ? (root.textScale - 1) * 8 : 0))

    property bool announcedInitialDate: false
    // Who had the focus before a change, and whether it was shown
    property Item focused: null
    property bool focusShown: false

    function reset(): void {
        const dates = calendar;
        dates.reset();
        // the app has heard of it, and may have done away with the picker
        if (!dates.isThere())
            return;
        root.announcedInitialDate = false;
        root.announceInitialDate();
    }

    function dayItem(date: date): DatePickerDay {
        const month = monthPages.monthItem(date.getFullYear() * 12 + date.getMonth()) as DatePickerMonth;
        return month?.dayItem(calendar.firstDayOf(month.month) + date.getDate() - 1) as DatePickerDay ?? null;
    }

    function weekdayItem(column: int): DatePickerWeekday {
        return (monthPages.monthItem(calendar.shownMonth) as DatePickerMonth)?.weekdayItem(column) ?? null;
    }

    // The item in the picker that has the focus, or null
    function focusInside(): Item {
        const focused = root.Window.activeFocusItem;
        for (let at = focused; at !== null && at !== undefined; at = at.parent) {
            if (at === root)
                return focused;
        }
        return null;
    }

    // The focus stays in the picker, and shown as it was, when what has it is disabled or away
    // after a change: who has it is noted before the change, since Qt takes it from an item that is
    // disabled, and it is handed on once after the change, when what takes it is enabled.
    function noteFocus(): void {
        root.focused = root.focusInside();
        root.focusShown = (root.focused as T.Control)?.visualFocus ?? false;
    }

    function handFocusOn(): void {
        const from = root.focused;
        root.focused = null;
        if (from === null)
            return;
        const now = root.focusInside();
        // the Loader is a scope, which is left with the focus of a year that is gone
        if (now !== null && now !== root && now !== yearLoader && now.visible && now.enabled)
            return;
        // Somebody else may have it by now: the app has put it there
        const other = root.Window.activeFocusItem;
        if (now === null && other !== null && !root.isInside(other))
            return;
        let to = title;
        if (from === previous && next.enabled && next.visible)
            to = next;
        else if (from === next && previous.enabled && previous.visible)
            to = previous;
        to.forceActiveFocus(root.focusShown ? Qt.TabFocusReason : Qt.OtherFocusReason);
    }

    // Whether the picker lies in it, as in the scope that is left with the focus
    function isInside(item: Item): bool {
        for (let at = root.parent; at !== null; at = at.parent) {
            if (at === item)
                return true;
        }
        return false;
    }

    function announceDay(day: int, prefix: string): void {
        title.Accessible.announce(prefix + calendar.fullText(day, root.locale) + (day === calendar.today ? ", " + qsTr("Today") : "")); // ML:1131
    }

    // C:397-412, ML:1134
    function announceChosen(day: int): void {
        const platform = root.Theme.platform;
        if (platform === Theme.Linux || platform === Theme.MacOS || platform === Theme.Windows)
            root.announceDay(day, qsTr("Selected") + " ");
    }

    // When the picker is first seen (C:307-313)
    function announceInitialDate(): void {
        if (root.announcedInitialDate || !root.visible || root.Window.window === null)
            return;
        root.announcedInitialDate = true;
        if (calendar.selectedDay !== 0)
            root.announceDay(calendar.selectedDay, "");
    }

    implicitWidth: 360
    implicitHeight: 52 + root.daysHeight

    // What is in it is told, not itself
    Accessible.ignored: true

    onVisibleChanged: {
        if (!root.visible)
            return;
        const dates = calendar;
        dates.readClock();
        // as in reset()
        if (dates.isThere())
            root.announceInitialDate();
    }
    Window.onWindowChanged: root.announceInitialDate()
    Component.onCompleted: root.announceInitialDate()

    CalendarDates {
        id: calendar

        locale: root.locale
        onAboutToChange: root.noteFocus()
        onChanged: root.handFocusOn()
        onDisplayedMonthChanged: month => root.displayedMonthChanged(month)
        onTurned: title.Accessible.announce(calendar.monthText(calendar.shownMonth, root.locale)) // C:793
        onAboutToChoose: day => root.announceChosen(day)
        onDateChosen: date => root.dateChanged(date)
    }

    contentItem: Item {
        // The title comes before the arrows and the days for the Tab key, as it does for the eye
        DatePickerModeButton {
            id: title

            // C:583-584, 619-621: it leaves the arrows their room
            x: root.mirrored ? parent.width - 16 - title.width : 16
            width: Math.max(0, parent.width - 20 - (root.showsYears ? 0 : 108))
            height: 52
            open: root.showsYears
            text: calendar.monthText(calendar.shownMonth, root.locale)
            onClicked: {
                calendar.mode = root.showsYears ? CalendarDates.Day : CalendarDates.Year;
                // C:348-354
                if (calendar.selectedDay !== 0)
                    title.Accessible.announce(root.showsYears ? calendar.numberText(calendar.selectedDate.getFullYear(), root.locale) : calendar.monthText(calendar.selectedMonth, root.locale));
            }
        }

        // C:990-1022
        IconButton {
            id: previous

            x: root.mirrored ? 4 + next.width : parent.width - 4 - next.width - previous.width
            y: (52 - previous.height) / 2
            visible: !root.showsYears
            enabled: root.canGoBack
            icon.name: "chevron_left"
            color: root.subHeaderColor
            text: qsTr("Previous month") // ML:1095
            tooltip: root.canGoBack ? previous.text : ""
            onClicked: monthPages.turn(-1)
        }

        IconButton {
            id: next

            x: root.mirrored ? 4 : parent.width - 4 - next.width
            y: (52 - next.height) / 2
            visible: !root.showsYears
            enabled: root.canGoOn
            icon.name: "chevron_right"
            color: root.subHeaderColor
            text: qsTr("Next month") // ML:1092
            tooltip: root.canGoOn ? next.text : ""
            onClicked: monthPages.turn(1)
        }

        DatePickerPages {
            id: monthPages

            y: 52
            width: parent.width
            height: Math.max(0, parent.height - 52)
            visible: !root.showsYears
            dates: calendar
            view: scroller
            mirrored: root.mirrored
            macOS: root.Theme.platform === Theme.MacOS
            landscape: root.landscape
            mouseOver: sensor.hovered
            dayDelegate: root.dayDelegate
            weekdayDelegate: root.weekdayDelegate
            // the range, whose days are above 0, is read in tabDay() alone
            tabDay: calendar.firstDay + calendar.lastDay > 0 ? calendar.tabDay(calendar.shownMonth, calendar.keyedDay, calendar.selectedDay, calendar.today, calendar.selectableDayPredicate) : 0

            monthDelegate: DatePickerMonth {
                pages: monthPages
            }

            Flickable {
                id: scroller

                anchors.fill: parent
                clip: true // C:1034-1036
                flickableDirection: Flickable.HorizontalFlick
                // The pages have the scrolling of the platform (C:1036-1043; flutter:
                // widgets/page_view.dart:998-1003, widgets/scroll_configuration.dart:243-257):
                // BouncingScrollPhysics on iOS and macOS, ClampingScrollPhysics elsewhere
                boundsBehavior: root.Theme.platform === Theme.IOS || root.Theme.platform === Theme.MacOS ? Flickable.DragAndOvershootBounds : Flickable.StopAtBounds
                // It comes to rest on a month and does not run on
                maximumFlickVelocity: 0
                // A mouse does not drag (flutter 3.47.9: widgets/scroll_configuration.dart:29-38, 120)
                acceptedButtons: Qt.NoButton
            }

            HoverSensor {
                id: sensor
            }
        }

        Loader {
            id: yearLoader

            // C:438-449
            y: 52
            width: parent.width
            height: Math.max(0, parent.height - 52)
            active: root.showsYears

            sourceComponent: YearPicker {
                locale: root.locale
                firstDate: calendar.firstDate
                lastDate: calendar.lastDate
                currentDate: calendar.currentDate
                selectedDate: calendar.monthDate(calendar.shownMonth)
                onDateChanged: date => calendar.chooseYear(date)
            }
        }
    }
}
