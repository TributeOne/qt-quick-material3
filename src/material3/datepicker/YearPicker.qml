// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): its YearPicker (calendar_date_picker.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T
import Material3

// A list of years to choose one from: the source's YearPicker (calendar_date_picker.dart:1533), an
// extra type of this style (docs/decisions/0015), with its names. A CalendarDatePicker has it in it;
// by itself it is for a choice of a year alone:
//
//     YearPicker {
//         width: 328
//         height: 336
//         firstDate: new Date(1950, 0, 1)
//         lastDate: new Date(2030, 11, 31)
//         selectedDate: page.day
//         onDateChanged: date => page.day = date
//     }
//
// Short references in this file: C calendar_date_picker.dart, K DatePicker.kt of Compose Material 3
// 1.5.0.
//
// dateChanged(date), the source's onChanged, gives the first day of the month that selectedDate has
// in the tapped year, January without one, or of the first or the last month of the range (C:1711-
// 1725). The picker never changes selectedDate itself. currentDate is today where the app sets none
// (assign undefined to go back); its year has an outline. Dates, their time zones, a range that is
// missing or turned round, and the language are as in a CalendarDatePicker, see there.
//
// The years stand in rows of three, or of two where Theme.textScale is above 1.65, and a range of
// less than 18 is filled up with years that cannot be chosen, so that the list fills its room
// (C:1590, 1644-1649, 1777-1787). It begins with the row of the selected year as the third one, and
// goes there again when selectedDate becomes another date (C:1607-1613); a new range or a selectedDate
// that is none any more leaves it where it is. Only the rows in sight are made. A picker has the
// height its page gives it, and scrolls; its implicit one, 336, is that in a CalendarDatePicker.
//
// Keyboard: the years are one stop of the Tab key, the selected one or the nearest that can be
// chosen, and the arrow keys go on from there and scroll the list. In the source every year is a stop
// of its own, a hundred of them before what comes after the picker; the days of its calendar are one
// stop, and so are Compose's years (K:2343-2360).
//
// For assistive technology a year is a button named by its number, selected or not (C:1701-1705).
//
// With Material 3 Expressive the colors of a year that is selected, or no longer, fade by the default
// effects spring of the motion scheme, as Compose's do (K:1026-1066; datepickercell.h).
//
// Parts, for measuring and tests: listItem, the ListView of the rows; yearItem(year), the button of a
// year that is made, else null, with its shapeItem and its yearItem.
//
// Known deviations from the source: the keyboard, above. The row that the list begins with is
// counted with the rows as they are, where the source counts rows of three that are 52 high at every
// text scale (C:1615-1621), and a list that cannot go as far is at its end at once, where the
// source's springs back to it.
//
// Not ported: calendarDelegate (CalendarDatePicker), dragStartBehavior, and the deprecated
// initialDate, which does nothing.
T.Control {
    id: root

    property alias firstDate: yearDates.firstDate
    property alias lastDate: yearDates.lastDate
    property alias currentDate: yearDates.currentDate
    property alias selectedDate: yearDates.selectedDate

    signal dateChanged(date: date)

    // The parts
    readonly property ListView listItem: list
    readonly property CalendarYears years: yearDates

    readonly property real textScale: Math.min(root.Theme.textScale, 3)
    // C:1777-1787
    readonly property int columns: root.textScale > 1.65 ? 2 : 3
    readonly property real rowHeight: 52 + (root.textScale > 1 ? (root.textScale - 1) * 9 : 0)
    // Padding 16, and 8 between two years (C:48, 50, 1757)
    readonly property real tileWidth: Math.max(0, (root.availableWidth - 32 - (root.columns - 1) * 8) / root.columns)

    // The year that the Tab key comes to
    property int tabYear: 0
    property bool placed: false
    // The rows of the list, whose place stays when they are other ones
    readonly property int rows: Math.ceil(yearDates.count / root.columns)

    function yearItem(year: int): DatePickerYear {
        const index = year - yearDates.firstShownYear;
        return list.itemAtIndex(Math.floor(index / root.columns))?.children[index % root.columns] as DatePickerYear ?? null;
    }

    // The year of this list that has the focus, or null
    function focusedYear(): DatePickerYear {
        const focused = root.Window.activeFocusItem as DatePickerYear;
        return focused !== null && focused.years === yearDates ? focused : null;
    }

    function rowOf(year: int): int {
        return Math.floor((year - yearDates.firstShownYear) / root.columns);
    }

    // A ListView with another model begins at its top; the source's list stays where it is
    // (C:1607-1613)
    function setRows(): void {
        const place = list.contentY;
        list.model = root.rows;
        if (!root.placed)
            return;
        list.forceLayout();
        list.contentY = Math.max(list.originY, Math.min(place, list.originY + list.contentHeight - list.height));
    }

    function showSelected(): void {
        const wanted = yearDates.selectedYear !== 0 ? yearDates.selectedYear : yearDates.firstYear;
        const year = Math.max(yearDates.firstYear, Math.min(wanted, yearDates.lastYear));
        // the Tab key stays with a year that has the focus
        if (root.focusedYear() === null)
            root.tabYear = year;
        if (!root.placed)
            return;
        // two rows down, to be about in the middle (C:1618-1620)
        const row = root.rowOf(year) - 2;
        const isShort = yearDates.count > yearDates.lastYear - yearDates.firstYear + 1;
        list.positionViewAtIndex(isShort ? 0 : Math.max(0, row), ListView.Beginning);
    }

    // The year that has the focus stays one that can be chosen
    property bool hasFocus: false
    property bool showsFocus: false

    function noteFocus(): void {
        const focused = root.focusedYear();
        root.hasFocus = focused !== null;
        root.showsFocus = root.hasFocus && focused.visualFocus;
    }

    function rangeIsAnother(): void {
        root.tabYear = Math.max(yearDates.firstYear, Math.min(root.tabYear, yearDates.lastYear));
        if (root.hasFocus) {
            list.forceLayout();
            list.positionViewAtIndex(list.currentIndex, ListView.Contain);
            const year = root.yearItem(root.tabYear);
            if (year !== null && !year.activeFocus)
                year.forceActiveFocus(root.showsFocus ? Qt.TabFocusReason : Qt.OtherFocusReason);
        }
        root.hasFocus = false;
    }

    // Once there is a room to place them in
    function placeFirst(): void {
        if (root.placed || !list.made || list.height <= 0)
            return;
        root.placed = true;
        root.showSelected();
    }

    // By a number of years, where there is one that can be chosen
    function goBy(count: int): void {
        const year = root.tabYear + count;
        if (year < yearDates.firstYear || year > yearDates.lastYear)
            return;
        list.positionViewAtIndex(root.rowOf(year), ListView.Contain);
        // it is the stop of the Tab key once it has the focus: Qt takes that from no item that has it
        root.yearItem(year)?.forceActiveFocus(Qt.TabFocusReason);
    }

    implicitWidth: 360
    implicitHeight: 336

    // What is in it is told, not itself
    Accessible.ignored: true

    onRowsChanged: root.setRows()

    onVisibleChanged: {
        if (root.visible)
            yearDates.readClock();
    }

    contentItem: Item {
        Divider {
            id: top

            width: parent.width
        }

        ListView {
            id: list

            // Before that it cannot be scrolled
            property bool made: false

            y: top.height
            width: parent.width
            height: Math.max(0, parent.height - top.height - bottom.height)
            clip: true
            // the row of the year that the Tab key comes to is made wherever the list is
            currentIndex: root.rowOf(root.tabYear)
            highlightFollowsCurrentItem: false
            keyNavigationEnabled: false
            // A mouse does not drag (flutter 3.47.9: widgets/scroll_configuration.dart:29-38, 120)
            acceptedButtons: Qt.NoButton
            // BouncingScrollPhysics on iOS and macOS, ClampingScrollPhysics elsewhere (flutter:
            // widgets/scroll_configuration.dart:243-257)
            boundsBehavior: root.Theme.platform === Theme.IOS || root.Theme.platform === Theme.MacOS ? Flickable.DragAndOvershootBounds : Flickable.StopAtBounds
            // A scope: the list gives its current row the focus, and so the year in it keeps it
            delegate: FocusScope {
                id: row

                required property int index

                width: list.width
                height: root.rowHeight

                Repeater {
                    id: cells

                    model: root.columns

                    DatePickerYear {
                        id: cell

                        required property int index
                        // The row may be gone before the years in it are, when there are other columns
                        readonly property int yearIndex: (row?.index ?? 0) * root.columns + cell.index
                        readonly property int column: root.mirrored ? root.columns - 1 - cell.index : cell.index

                        x: 16 + cell.column * (root.tileWidth + 8)
                        width: root.tileWidth
                        height: root.rowHeight
                        visible: cell.yearIndex < yearDates.count
                        years: root.years
                        year: yearDates.firstShownYear + cell.yearIndex
                        mouseOver: sensor.hovered
                        isTabStop: root.tabYear === cell.year
                        onClicked: root.dateChanged(yearDates.dateIn(cell.year))
                        onActiveFocusChanged: {
                            if (cell.activeFocus) {
                                root.tabYear = cell.year;
                                list.positionViewAtIndex(row?.index ?? 0, ListView.Contain);
                            }
                        }
                    }
                }
            }

            // MaterialScrollBehavior gives a vertical list a Scrollbar on the desktop
            // (app.dart:800-812)
            T.ScrollBar.vertical: ScrollBar {
                readonly property int platform: root.Theme.platform

                policy: platform === Theme.MacOS || platform === Theme.Linux || platform === Theme.Windows ? T.ScrollBar.AsNeeded : T.ScrollBar.AlwaysOff
            }

            Keys.onPressed: event => {
                if (event.modifiers & ~Qt.KeypadModifier)
                    return;
                switch (event.key) {
                case Qt.Key_Left:
                    root.goBy(root.mirrored ? 1 : -1);
                    break;
                case Qt.Key_Right:
                    root.goBy(root.mirrored ? -1 : 1);
                    break;
                case Qt.Key_Up:
                    root.goBy(-root.columns);
                    break;
                case Qt.Key_Down:
                    root.goBy(root.columns);
                    break;
                default:
                    return;
                }
                // also at an end: the key is not for what is around the years
                event.accepted = true;
            }

            onHeightChanged: root.placeFirst()
            Component.onCompleted: {
                list.made = true;
                root.setRows();
                root.placeFirst();
            }

            HoverSensor {
                id: sensor

                target: list
            }
        }

        Divider {
            id: bottom

            y: parent.height - bottom.height
            width: parent.width
        }
    }

    CalendarYears {
        id: yearDates

        locale: root.locale
        onSelectedDateChanged: {
            if (yearDates.selectedYear !== 0)
                root.showSelected();
        }
        onAboutToChange: root.noteFocus()
        onChanged: root.rangeIsAnother()
    }
}
