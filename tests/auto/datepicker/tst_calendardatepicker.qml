// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls as QQC
import QtTest
import Material3

// CalendarDatePicker and YearPicker at rest: where everything lies, its colors, what is chosen and
// told, and the keyboard (calendar_date_picker.dart; test/calendar_date_picker_test.dart). The motion
// of the months is in tst_datepickerpages.cpp.
TestCase {
    id: testCase

    name: "CalendarDatePicker"
    when: windowShown
    width: 400
    height: 700
    visible: true

    readonly property colorScheme light: themed.Theme.colorScheme

    Item {
        id: themed

        Theme.brightness: Theme.Light
    }

    Component {
        id: pickerComponent

        CalendarDatePicker {
            id: picker

            property int blocked: -1

            landscape: false
            locale: Qt.locale("en_US")
            Theme.brightness: Theme.Light
            firstDate: new Date(2001, 0, 1)
            lastDate: new Date(2031, 11, 31)
            currentDate: new Date(2016, 0, 3)
            initialDate: new Date(2016, 0, 15)
            onDateChanged: date => testCase.told.push("date " + testCase.short(date))
            onDisplayedMonthChanged: month => testCase.told.push("month " + testCase.short(month))
        }
    }

    Component {
        id: yearsComponent

        YearPicker {
            id: years

            locale: Qt.locale("en_US")
            Theme.brightness: Theme.Light
            width: 328
            firstDate: new Date(2001, 4, 10)
            lastDate: new Date(2031, 7, 20)
            currentDate: new Date(2016, 0, 3)
            selectedDate: new Date(2018, 5, 9)
            onDateChanged: date => testCase.told.push(testCase.short(date))
        }
    }

    Component {
        id: scopeComponent

        Column {
            property alias before: before
            property alias picker: inner
            property alias after: after

            QQC.Button {
                id: before
            }

            CalendarDatePicker {
                id: inner

                landscape: false
                locale: Qt.locale("en_US")
                firstDate: new Date(2016, 0, 1)
                lastDate: new Date(2016, 11, 31)
                currentDate: new Date(2016, 0, 3)
                initialDate: new Date(2016, 0, 15)
            }

            QQC.Button {
                id: after
            }
        }
    }

    // What the signals of the picker of a test gave
    property list<string> told: []
    property int closed: 0

    function short(date: date): string {
        return date.getFullYear() + "-" + (date.getMonth() + 1) + "-" + date.getDate();
    }

    function init() {
        testCase.told = [];
        failOnWarning(/TypeError|ReferenceError|Binding loop|Unable to|activeFocusOnTab/);
    }

    function make(more): CalendarDatePicker {
        const picker = createTemporaryObject(pickerComponent, testCase, more ?? {}) as CalendarDatePicker;
        verify(picker);
        waitForRendering(picker);
        return picker;
    }

    function day(picker: CalendarDatePicker, year: int, month: int, number: int): DatePickerDay {
        return picker.dayItem(new Date(year, month - 1, number));
    }

    function near(actual: real, expected: real, what: string): void {
        fuzzyCompare(actual, expected, 0.02, what);
    }

    function middle(item: Item, inside: Item): point {
        return inside.mapFromItem(item, item.width / 2, item.height / 2);
    }

    // Of a Text, which keeps its color in 8 bits
    function sameColor(actual: color, expected: color): void {
        compare(String(actual), String(expected));
    }

    function alpha(color: color, opacity: real): color {
        return Qt.rgba(color.r, color.g, color.b, opacity);
    }

    // 52 above, seven rows of 48, padding 12 (calendar_date_picker.dart:35-54, 463-477, 1280-1289)
    function test_layout() {
        const picker = make({
            width: 328
        });
        compare(picker.implicitWidth, 360);
        compare(picker.implicitHeight, 52 + 7 * 48);
        compare(picker.modeButton.height, 52);
        compare(picker.modeButton.x, 16);
        compare(picker.modeButton.width, 328 - 20 - 108);
        compare(picker.nextButton.x + picker.nextButton.width, 324);
        compare(picker.previousButton.x + picker.previousButton.width, picker.nextButton.x);
        const tile = (328 - 24) / 7;
        // January 2016 begins with a Friday
        for (const of of [[1, 5, 0], [2, 6, 0], [3, 0, 1], [15, 5, 2], [31, 0, 5]]) {
            const item = day(picker, 2016, 1, of[0]);
            const at = middle(item, picker);
            near(at.x, 12 + (of[1] + 0.5) * tile, "x of " + of[0]);
            near(at.y, 52 + 48 * (of[2] + 1.5), "y of " + of[0]);
            compare(item.height, 48);
            // a circle in a cell of tile by 48 with a padding of 4 (:1368-1395, 1437-1442)
            near(item.circleItem.width, tile - 8, "a circle");
        }
        const sunday = picker.weekdayItem(0);
        near(middle(sunday, picker).x, 12 + tile / 2, "Sunday");
        near(middle(sunday, picker).y, 52 + 24, "Sunday");
    }

    function test_layoutLandscape() {
        const picker = make({
            width: 360,
            landscape: true
        });
        compare(picker.implicitHeight, 52 + 7 * 42);
        const tile = (360 - 16) / 7;
        const item = day(picker, 2016, 1, 15);
        near(middle(item, picker).x, 8 + 5.5 * tile, "x");
        near(middle(item, picker).y, 52 + 42 * 3.5, "y");
        near(item.circleItem.width, 42, "a circle without a padding");
    }

    // A month of 28 days that fills four rows, one of five and one of six
    function test_weeks_data() {
        return [
            {
                tag: "four",
                year: 2015,
                month: 2,
                last: 28,
                row: 3,
                column: 6
            },
            {
                tag: "five",
                year: 2016,
                month: 2,
                last: 29,
                row: 4,
                column: 1
            },
            {
                tag: "six",
                year: 2016,
                month: 1,
                last: 31,
                row: 5,
                column: 0
            }
        ];
    }

    function test_weeks(data) {
        const picker = make({
            width: 360,
            initialDate: new Date(data.year, data.month - 1, 1)
        });
        const item = day(picker, data.year, data.month, data.last);
        near(middle(item, picker).x, 12 + (data.column + 0.5) * 48, "x");
        near(middle(item, picker).y, 52 + 48 * (data.row + 1.5), "y");
        compare(day(picker, data.year, data.month, data.last + 1), null);
        compare(picker.implicitHeight, 52 + 7 * 48);
    }

    function test_mirrored() {
        const picker = make({
            width: 360
        });
        const ltr = middle(day(picker, 2016, 1, 1), picker).x;
        picker.LayoutMirroring.enabled = true;
        waitForRendering(picker);
        near(middle(day(picker, 2016, 1, 1), picker).x, 360 - ltr, "a day");
        near(picker.modeButton.x + picker.modeButton.width, 344, "the title");
        compare(picker.nextButton.x, 4);
        compare(picker.previousButton.x, 4 + picker.nextButton.width);
        near(middle(picker.weekdayItem(0), picker).x, 360 - 12 - 24, "Sunday");
    }

    function test_firstWeekdayOfTheLocale() {
        const picker = make({
            width: 360,
            locale: Qt.locale("de_DE")
        });
        near(middle(day(picker, 2016, 1, 1), picker).x, 12 + 4.5 * 48, "a Friday");
        compare(picker.modeButton.text, "Januar 2016");
        compare(picker.weekdayItem(0).nameItem.text, "M");
    }

    // date_picker_defaults_m3.g.dart:32-36, 67-134
    function test_colors() {
        for (const brightness of [Theme.Light, Theme.Dark]) {
            const picker = make({
                width: 360,
                firstDate: new Date(2016, 0, 2)
            });
            picker.Theme.brightness = brightness;
            const colors = picker.Theme.colorScheme;
            const today = day(picker, 2016, 1, 3);
            const plain = day(picker, 2016, 1, 4);
            const chosen = day(picker, 2016, 1, 15);
            const before = day(picker, 2016, 1, 1);
            compare(plain.numberItem.color, colors.onSurface);
            compare(plain.circleItem.color.a, 0);
            compare(plain.circleItem.border.width, 0);
            compare(today.numberItem.color, colors.primary);
            compare(today.circleItem.border.width, 1);
            compare(today.circleItem.border.color, colors.primary);
            compare(chosen.numberItem.color, colors.onPrimary);
            compare(chosen.circleItem.color, colors.primary);
            verify(!before.enabled);
            sameColor(before.numberItem.color, alpha(colors.onSurface, 0.38));
            sameColor(picker.modeButton.titleItem.color, alpha(colors.onSurface, 0.6));
            compare(picker.modeButton.arrowItem.color, alpha(colors.onSurface, 0.6));
            compare(picker.weekdayItem(0).nameItem.color, colors.onSurface);
            mouseClick(today);
            compare(today.circleItem.color, colors.primary);
            compare(today.circleItem.border.color, colors.onPrimary);
        }
    }

    // Selected and disabled at once: selected comes first (date_picker_defaults_m3.g.dart:73-90)
    function test_selectedAndDisabled() {
        const picker = make({
            width: 360
        });
        picker.selectableDayPredicate = date => date.getDate() !== 15 && date.getDate() !== 3;
        const chosen = day(picker, 2016, 1, 15);
        verify(!chosen.enabled);
        compare(chosen.circleItem.color, picker.Theme.colorScheme.primary);
        compare(chosen.numberItem.color, picker.Theme.colorScheme.onPrimary);
        // today, disabled: its outline has the color of its text
        const today = day(picker, 2016, 1, 3);
        sameColor(today.numberItem.color, alpha(picker.Theme.colorScheme.primary, 0.38));
        compare(today.circleItem.border.color, alpha(picker.Theme.colorScheme.primary, 0.38));
        mouseClick(chosen);
        compare(testCase.told.length, 0);
    }

    function test_choosesADay() {
        const picker = make({
            width: 360
        });
        mouseClick(day(picker, 2016, 1, 12));
        compare(testCase.told, ["date 2016-1-12"]);
        compare(testCase.short(picker.selectedDate), "2016-1-12");
        verify(!day(picker, 2016, 1, 15).selected);
        // again the same one (calendar_date_picker.dart:392-396)
        mouseClick(day(picker, 2016, 1, 12));
        compare(testCase.told, ["date 2016-1-12", "date 2016-1-12"]);
    }

    function test_noInitialDate() {
        const picker = make({
            width: 360,
            initialDate: undefined
        });
        verify(isNaN(picker.selectedDate.getTime()));
        compare(picker.modeButton.text, "January 2016");
        compare(testCase.told.length, 0);
    }

    // Outside of the range: no choice, and the nearest month
    function test_initialDateOutside() {
        const picker = make({
            width: 360,
            initialDate: new Date(2040, 0, 1)
        });
        verify(isNaN(picker.selectedDate.getTime()));
        compare(picker.modeButton.text, "December 2031");
    }

    function test_initialDateLater() {
        const picker = make({
            width: 360
        });
        picker.initialDate = new Date(2018, 3, 5);
        compare(picker.modeButton.text, "January 2016");
        compare(testCase.short(picker.selectedDate), "2016-1-15");
        picker.reset();
        compare(picker.modeButton.text, "April 2018");
        compare(testCase.short(picker.selectedDate), "2018-4-5");
        compare(testCase.told, ["month 2018-4-1"]);
    }

    function test_arrows() {
        const picker = make({
            width: 360
        });
        mouseClick(picker.nextButton);
        tryCompare(picker.pagesItem, "moving", false);
        compare(picker.modeButton.text, "February 2016");
        compare(testCase.told, ["month 2016-2-1"]);
        mouseClick(picker.previousButton);
        tryCompare(picker.pagesItem, "moving", false);
        compare(picker.modeButton.text, "January 2016");
        compare(testCase.told, ["month 2016-2-1", "month 2016-1-1"]);
        near(middle(day(picker, 2016, 1, 3), picker).x, 12 + 24, "where it was");
    }

    function test_arrowsAtTheEnds() {
        const picker = make({
            width: 360,
            firstDate: new Date(2016, 0, 10),
            lastDate: new Date(2016, 1, 10)
        });
        verify(!picker.previousButton.enabled);
        verify(picker.nextButton.enabled);
        compare(picker.previousButton.tooltip, "");
        compare(picker.nextButton.tooltip, "Next month");
        mouseClick(picker.nextButton);
        tryCompare(picker.pagesItem, "moving", false);
        verify(picker.previousButton.enabled);
        verify(!picker.nextButton.enabled);
        // in the range by a day
        verify(day(picker, 2016, 2, 10).enabled);
        verify(!day(picker, 2016, 2, 11).enabled);
        verify(!day(picker, 2016, 1, 9).enabled);
        verify(day(picker, 2016, 1, 10).enabled);
    }

    function test_oneMonth() {
        const picker = make({
            width: 360,
            firstDate: new Date(2016, 0, 10),
            lastDate: new Date(2016, 0, 20)
        });
        verify(!picker.previousButton.enabled);
        verify(!picker.nextButton.enabled);
        compare(picker.pagesItem.monthItemCount(), 1);
    }

    function test_rangeThatChanges() {
        const picker = make({
            width: 360
        });
        // the shown month stays where it can; the pages are other ones
        picker.firstDate = new Date(2015, 10, 1);
        waitForRendering(picker);
        compare(picker.modeButton.text, "January 2016");
        compare(testCase.told.length, 0);
        near(middle(day(picker, 2016, 1, 3), picker).x, 12 + 24, "a day");
        // both ends one after the other: one new month is told, not the one in between
        picker.firstDate = new Date(2018, 0, 5);
        picker.lastDate = new Date(2018, 5, 5);
        tryCompare(picker.modeButton, "text", "January 2018");
        compare(testCase.told, ["month 2018-1-1"]);
        verify(!picker.previousButton.enabled);
        // the chosen day is out of the range and stays the chosen one
        compare(testCase.short(picker.selectedDate), "2016-1-15");
        picker.lastDate = new Date(2017, 5, 5);
        tryCompare(picker.modeButton, "text", "January 2018");
        waitForRendering(picker);
        verify(day(picker, 2018, 1, 5).enabled);
        verify(!day(picker, 2018, 1, 6).enabled);
    }

    // One end after the other, with no month between them for a moment: the month of that moment,
    // November 2015, is not told
    function test_rangeThatIsEmptyForAMoment() {
        const picker = make({
            width: 360,
            firstDate: new Date(2015, 10, 1)
        });
        picker.lastDate = new Date(2013, 5, 5);
        picker.firstDate = new Date(2012, 0, 1);
        tryCompare(picker.modeButton, "text", "June 2013");
        compare(testCase.told, ["month 2013-6-1"]);
    }

    function test_currentDate() {
        const picker = make({
            width: 360
        });
        picker.currentDate = new Date(2016, 0, 20, 23, 30);
        compare(day(picker, 2016, 1, 3).circleItem.border.width, 0);
        compare(day(picker, 2016, 1, 20).circleItem.border.width, 1);
        picker.currentDate = undefined;
        const now = new Date();
        compare(testCase.short(picker.currentDate), testCase.short(now));
    }

    function test_noRange() {
        ignoreWarning(/needs a firstDate and a lastDate/);
        const picker = make({
            width: 360,
            firstDate: undefined,
            lastDate: undefined,
            initialDate: undefined,
            currentDate: new Date(2016, 0, 3)
        });
        verify(day(picker, 2016, 1, 3).enabled);
        verify(!day(picker, 2016, 1, 4).enabled);
    }

    // The predicate is followed: another one, and what it reads of the app
    function test_predicate() {
        const picker = make({
            width: 360
        });
        picker.selectableDayPredicate = date => date.getDate() !== picker.blocked;
        verify(day(picker, 2016, 1, 7).enabled);
        picker.blocked = 7;
        verify(!day(picker, 2016, 1, 7).enabled);
        picker.blocked = 8;
        verify(day(picker, 2016, 1, 7).enabled);
        verify(!day(picker, 2016, 1, 8).enabled);
        picker.selectableDayPredicate = undefined;
        verify(day(picker, 2016, 1, 8).enabled);
    }

    function test_predicateThatFails() {
        const picker = make({
            width: 360
        });
        for (let i = 0; i < 31; ++i)
            ignoreWarning(/selectableDayPredicate: Error: no/);
        picker.selectableDayPredicate = date => {
            throw new Error("no");
        };
        verify(!day(picker, 2016, 1, 7).enabled);
    }

    // -------------------------------------------------------------------- the years

    function test_mode() {
        const picker = make({
            width: 360
        });
        compare(picker.yearPicker, null);
        mouseClick(picker.modeButton);
        verify(picker.yearPicker);
        verify(!picker.previousButton.visible);
        verify(!picker.pagesItem.visible);
        compare(picker.modeButton.width, 340);
        compare(picker.modeButton.text, "January 2016");
        tryCompare(picker.modeButton.arrowItem, "rotation", 180);
        compare(picker.yearPicker.y, 0);
        compare(picker.yearPicker.height, 336);
        verify(picker.yearPicker.yearItem(2016).selected);
        mouseClick(picker.modeButton);
        compare(picker.yearPicker, null);
        verify(picker.pagesItem.visible);
        compare(testCase.told.length, 0);
    }

    function test_initialMode() {
        const picker = make({
            width: 360,
            initialCalendarMode: CalendarDatePicker.Year
        });
        verify(picker.yearPicker);
        compare(picker.modeButton.arrowItem.rotation, 180);
    }

    function test_choosesAYear() {
        const picker = make({
            width: 360
        });
        mouseClick(picker.modeButton);
        waitForRendering(picker);
        mouseClick(picker.yearPicker.yearItem(2018));
        compare(picker.yearPicker, null);
        compare(picker.modeButton.text, "January 2018");
        compare(testCase.told, ["month 2018-1-1", "date 2018-1-15"]);
        near(middle(day(picker, 2018, 1, 1), picker).x, 12 + 1.5 * 48, "a Monday");
    }

    // The month is out of the range in that year: the nearest one (:368-390)
    function test_yearAtTheEnds() {
        const picker = make({
            width: 360,
            firstDate: new Date(2014, 5, 10),
            lastDate: new Date(2018, 2, 20),
            initialDate: new Date(2016, 4, 31)
        });
        mouseClick(picker.modeButton);
        waitForRendering(picker);
        mouseClick(picker.yearPicker.yearItem(2018));
        compare(picker.modeButton.text, "March 2018");
        // the 31st is after the last day
        compare(testCase.told, ["month 2018-3-1", "date 2018-3-20"]);
        mouseClick(picker.modeButton);
        waitForRendering(picker);
        mouseClick(picker.yearPicker.yearItem(2014));
        compare(picker.modeButton.text, "June 2014");
        compare(testCase.told.slice(2), ["month 2014-6-1", "date 2014-6-20"]);
    }

    // The number of the chosen day, up to the last one of the month (:371-376)
    function test_yearKeepsTheNumber() {
        const picker = make({
            width: 360,
            initialDate: new Date(2016, 4, 31)
        });
        mouseClick(picker.modeButton);
        waitForRendering(picker);
        mouseClick(picker.yearPicker.yearItem(2018));
        compare(testCase.told, ["month 2018-5-1", "date 2018-5-31"]);
        mouseClick(picker.nextButton);
        tryCompare(picker.modeButton, "text", "June 2018");
        mouseClick(picker.modeButton);
        waitForRendering(picker);
        mouseClick(picker.yearPicker.yearItem(2017));
        compare(testCase.told.slice(-1), ["date 2017-6-30"]);
    }

    // In a shorter month the last day (:371-376), and nothing where that cannot be chosen (:383-388)
    function test_yearAndTheDay() {
        const picker = make({
            width: 360,
            initialDate: new Date(2016, 1, 29)
        });
        mouseClick(picker.modeButton);
        waitForRendering(picker);
        mouseClick(picker.yearPicker.yearItem(2018));
        compare(testCase.told, ["month 2018-2-1", "date 2018-2-28"]);
        picker.selectableDayPredicate = date => date.getFullYear() !== 2017;
        mouseClick(picker.modeButton);
        waitForRendering(picker);
        mouseClick(picker.yearPicker.yearItem(2017));
        compare(picker.modeButton.text, "February 2017");
        compare(testCase.told.slice(2), ["month 2017-2-1"]);
        compare(testCase.short(picker.selectedDate), "2018-2-28");
    }

    // 72 by 36 in rows of 52, three of them side by side (:46-51, 1777-1787)
    function test_yearLayout() {
        const years = createTemporaryObject(yearsComponent, testCase) as YearPicker;
        waitForRendering(years);
        compare(years.implicitHeight, 336);
        compare(years.listItem.y, 16);
        compare(years.listItem.height, 336 - 32);
        const chosen = years.yearItem(2018);
        const width = (328 - 32 - 16) / 3;
        near(chosen.width, width, "width");
        compare(chosen.height, 52);
        compare(chosen.shapeItem.width, 72);
        compare(chosen.shapeItem.height, 36);
        // 2018 is the 18th: the last one of the sixth row, which stands as the third
        near(middle(chosen, years).x, 16 + 2 * (width + 8) + width / 2, "x");
        near(middle(chosen, years).y, 16 + 2 * 52 + 26, "y");
    }

    function test_yearColors() {
        for (const brightness of [Theme.Light, Theme.Dark]) {
            const years = createTemporaryObject(yearsComponent, testCase, {
                firstDate: new Date(2015, 0, 1)
            }) as YearPicker;
            years.Theme.brightness = brightness;
            waitForRendering(years);
            const colors = years.Theme.colorScheme;
            compare(years.yearItem(2018).shapeItem.color, colors.primary);
            compare(years.yearItem(2018).yearItem.color, colors.onPrimary);
            compare(years.yearItem(2017).yearItem.color, colors.onSurfaceVariant);
            compare(years.yearItem(2017).shapeItem.color.a, 0);
            compare(years.yearItem(2016).yearItem.color, colors.primary);
            compare(years.yearItem(2016).shapeItem.border.width, 1);
            compare(years.yearItem(2016).shapeItem.border.color, colors.primary);
        }
    }

    // Fewer than 18 are filled up on both sides (:1645-1646)
    function test_shortRange() {
        const years = createTemporaryObject(yearsComponent, testCase, {
            firstDate: new Date(2016, 0, 1),
            lastDate: new Date(2018, 11, 31)
        }) as YearPicker;
        waitForRendering(years);
        compare(years.listItem.count, 6);
        compare(years.listItem.contentY, 0);
        const first = years.yearItem(2009);
        verify(first && !first.enabled);
        near(middle(first, years).y, 16 + 26, "the first row");
        sameColor(first.yearItem.color, alpha(years.Theme.colorScheme.onSurfaceVariant, 0.38));
        verify(years.yearItem(2016).enabled);
        verify(!years.yearItem(2026).enabled);
        mouseClick(first);
        compare(testCase.told.length, 0);
    }

    // The month of the selected date, in the range (:1711-1725)
    function test_yearGiven() {
        const years = createTemporaryObject(yearsComponent, testCase, {
            firstDate: new Date(2014, 7, 10),
            lastDate: new Date(2020, 2, 20)
        }) as YearPicker;
        waitForRendering(years);
        for (const year of [2014, 2017, 2020])
            mouseClick(years.yearItem(year));
        compare(testCase.told, ["2014-8-1", "2017-6-1", "2020-3-1"]);
        compare(years.yearItem(2018).selected, true);
    }

    function test_selectedYearLater() {
        const years = createTemporaryObject(yearsComponent, testCase, {
            firstDate: new Date(1900, 0, 1),
            lastDate: new Date(2099, 11, 31)
        }) as YearPicker;
        waitForRendering(years);
        years.selectedDate = new Date(1950, 0, 1);
        waitForRendering(years);
        near(middle(years.yearItem(1950), years).y, 16 + 2 * 52 + 26, "the third row");
        // none, or another range, does not move the list (:1607-1613)
        const y = years.listItem.contentY;
        years.selectedDate = undefined;
        waitForRendering(years);
        compare(years.listItem.contentY, y);
        verify(!years.yearItem(1950).selected);
        years.lastDate = new Date(2089, 11, 31);
        waitForRendering(years);
        compare(years.listItem.contentY, y);
        // another day of a year that has gone out of sight brings it back
        years.selectedDate = new Date(1950, 0, 1);
        years.listItem.contentY = y + 1000;
        years.selectedDate = new Date(1950, 0, 2);
        compare(years.listItem.contentY, y);
    }

    // Only what is in sight is made
    function test_manyYears() {
        const first = new Date(2000, 0, 1);
        // the constructor takes a year below 100 for one of the 20th century
        first.setFullYear(1);
        const picker = make({
            width: 360,
            firstDate: first,
            lastDate: new Date(9999, 11, 31)
        });
        compare(picker.firstDate.getFullYear(), 1);
        wait(800);
        verify(picker.pagesItem.monthItemCount() <= 3);
        mouseClick(picker.modeButton);
        waitForRendering(picker);
        compare(picker.yearPicker.listItem.count, 3333);
        verify(picker.yearPicker.listItem.contentItem.children.length < 20);
        verify(picker.yearPicker.yearItem(2016).selected);
    }

    // -------------------------------------------------------------------- the keyboard

    function chosenByKeys(): var {
        const scope = createTemporaryObject(scopeComponent, testCase);
        waitForRendering(scope);
        scope.before.forceActiveFocus(Qt.TabFocusReason);
        return scope;
    }

    function test_tab() {
        const scope = chosenByKeys();
        const picker = scope.picker;
        keyClick(Qt.Key_Tab);
        verify(picker.modeButton.visualFocus);
        // the first month has none before it
        keyClick(Qt.Key_Tab);
        verify(picker.nextButton.visualFocus);
        keyClick(Qt.Key_Tab);
        verify(day(picker, 2016, 1, 15).visualFocus);
        keyClick(Qt.Key_Tab);
        verify(scope.after.activeFocus);
        keyClick(Qt.Key_Backtab);
        verify(day(picker, 2016, 1, 15).visualFocus);
        keyClick(Qt.Key_Backtab);
        verify(picker.nextButton.visualFocus);
    }

    function test_arrowKeys() {
        const scope = chosenByKeys();
        const picker = scope.picker;
        day(picker, 2016, 1, 15).forceActiveFocus(Qt.TabFocusReason);
        keyClick(Qt.Key_Right);
        verify(day(picker, 2016, 1, 16).visualFocus);
        keyClick(Qt.Key_Down);
        verify(day(picker, 2016, 1, 23).visualFocus);
        keyClick(Qt.Key_Left);
        keyClick(Qt.Key_Up);
        verify(day(picker, 2016, 1, 15).visualFocus);
        // the Tab key comes back to where the keys left
        keyClick(Qt.Key_Left);
        keyClick(Qt.Key_Tab);
        verify(scope.after.activeFocus);
        keyClick(Qt.Key_Backtab);
        verify(day(picker, 2016, 1, 14).visualFocus);
        for (const key of [Qt.Key_Space, Qt.Key_Return, Qt.Key_Enter]) {
            keyClick(Qt.Key_Right);
            keyClick(key);
            const focused = testCase.Window.window.activeFocusItem as DatePickerDay;
            verify(focused.selected);
        }
        compare(picker.selectedDate.getDate(), 17);
    }

    // By the Tab key from before the picker to the day it comes to
    function tabToTheDays(scope): DatePickerDay {
        scope.before.forceActiveFocus(Qt.TabFocusReason);
        for (let i = 0; i < 4; ++i) {
            keyClick(Qt.Key_Tab);
            const focused = testCase.Window.window.activeFocusItem as DatePickerDay;
            if (focused !== null)
                return focused;
        }
        fail("no day");
        return null;
    }

    // What the picker shows and allows at first: no initial date, or another one
    function begin(picker: CalendarDatePicker, date: var): void {
        picker.initialDate = date;
        picker.reset();
        tryCompare(picker.pagesItem, "moving", false);
        waitForRendering(picker);
    }

    // The selected day, else today, else the first day that can be chosen (:867-879, 803-826), and a
    // key from there
    function test_firstTab_data() {
        return [
            {
                tag: "selected",
                initial: new Date(2016, 0, 15),
                closed: 0,
                months: 0,
                first: 15
            },
            {
                tag: "today",
                initial: new Date(NaN),
                closed: 0,
                months: 0,
                first: 3
            },
            {
                tag: "today cannot be chosen",
                initial: new Date(NaN),
                closed: 3,
                months: 0,
                first: 1
            },
            {
                tag: "another month",
                initial: new Date(2016, 0, 15),
                closed: 0,
                months: 1,
                first: 1
            },
            {
                tag: "another month without its first day",
                initial: new Date(2016, 0, 15),
                closed: 1,
                months: 1,
                first: 2
            }
        ];
    }

    function test_firstTab(data) {
        const scope = chosenByKeys();
        const picker = scope.picker;
        picker.selectableDayPredicate = date => date.getDate() !== data.closed;
        begin(picker, data.initial);
        for (let i = 0; i < data.months; ++i) {
            mouseClick(picker.nextButton);
            tryCompare(picker.pagesItem, "moving", false);
        }
        compare(tabToTheDays(scope), day(picker, 2016, 1 + data.months, data.first));
        keyClick(Qt.Key_Down);
        verify(day(picker, 2016, 1 + data.months, data.first + 7).visualFocus);
    }

    // The day of a tap (:756-759), and a key from there
    function test_tabAfterATap() {
        const scope = chosenByKeys();
        const picker = scope.picker;
        mouseClick(day(picker, 2016, 1, 20));
        compare(tabToTheDays(scope), day(picker, 2016, 1, 20));
        keyClick(Qt.Key_Left);
        verify(day(picker, 2016, 1, 19).visualFocus);
    }

    // With an arrow button the day of the keyboard goes along to the same number, else to the first
    // one that can be chosen (:786-792, 803-826), and a key goes on from there
    function test_tabThenAnArrowButton_data() {
        return [
            {
                tag: "the first Tab",
                selected: 15,
                tapped: 0,
                key: 0,
                then: 15
            },
            {
                tag: "a key",
                selected: 15,
                tapped: 0,
                key: Qt.Key_Right,
                then: 16
            },
            {
                tag: "a tap",
                selected: 15,
                tapped: 20,
                key: 0,
                then: 20
            },
            {
                tag: "no such day",
                selected: 31,
                tapped: 0,
                key: 0,
                then: 1
            }
        ];
    }

    function test_tabThenAnArrowButton(data) {
        const scope = chosenByKeys();
        const picker = scope.picker;
        begin(picker, new Date(2016, 0, data.selected));
        if (data.tapped)
            mouseClick(day(picker, 2016, 1, data.tapped));
        else
            tabToTheDays(scope);
        if (data.key)
            keyClick(data.key);
        mouseClick(picker.nextButton);
        tryCompare(picker.pagesItem, "moving", false);
        compare(picker.modeButton.text, "February 2016");
        compare(tabToTheDays(scope), day(picker, 2016, 2, data.then));
        keyClick(Qt.Key_Right);
        verify(day(picker, 2016, 2, data.then + 1).visualFocus);
    }

    // From the day that has the focus, whoever gave it that
    function test_arrowKeysFromAnotherDay() {
        const scope = chosenByKeys();
        const picker = scope.picker;
        day(picker, 2016, 1, 16).forceActiveFocus(Qt.TabFocusReason);
        keyClick(Qt.Key_Left);
        verify(day(picker, 2016, 1, 15).visualFocus);
        keyClick(Qt.Key_Tab);
        verify(scope.after.activeFocus);
    }

    // Over the end of a month and back (:902-913), and at the end of the range nothing
    function test_arrowKeysOverTheMonth() {
        const scope = chosenByKeys();
        const picker = scope.picker;
        day(picker, 2016, 1, 30).forceActiveFocus(Qt.TabFocusReason);
        keyClick(Qt.Key_Down);
        tryCompare(picker.pagesItem, "moving", false);
        compare(picker.modeButton.text, "February 2016");
        verify(day(picker, 2016, 2, 6).visualFocus);
        keyClick(Qt.Key_Up);
        tryCompare(picker.pagesItem, "moving", false);
        verify(day(picker, 2016, 1, 30).visualFocus);
        day(picker, 2016, 1, 1).forceActiveFocus(Qt.TabFocusReason);
        keyClick(Qt.Key_Left);
        keyClick(Qt.Key_Up);
        verify(day(picker, 2016, 1, 1).visualFocus);
        compare(picker.modeButton.text, "January 2016");
    }

    // The same from the selected day by keys alone
    function test_arrowKeysOverTheMonthFromTheSelected() {
        const scope = chosenByKeys();
        const picker = scope.picker;
        begin(picker, new Date(2016, 0, 30));
        compare(tabToTheDays(scope), day(picker, 2016, 1, 30));
        keyClick(Qt.Key_Down);
        tryCompare(picker.pagesItem, "moving", false);
        compare(picker.modeButton.text, "February 2016");
        verify(day(picker, 2016, 2, 6).visualFocus);
        keyClick(Qt.Key_Up);
        tryCompare(picker.pagesItem, "moving", false);
        verify(day(picker, 2016, 1, 30).visualFocus);
    }

    // Held over several months without a stop in between
    function test_arrowKeyHeld() {
        const scope = chosenByKeys();
        const picker = scope.picker;
        day(picker, 2016, 1, 15).forceActiveFocus(Qt.TabFocusReason);
        for (let i = 0; i < 20; ++i)
            keyClick(Qt.Key_Down);
        tryCompare(picker.pagesItem, "moving", false);
        compare(picker.modeButton.text, "June 2016");
        verify(day(picker, 2016, 6, 3).visualFocus);
    }

    function test_arrowKeysJumpOver() {
        const scope = chosenByKeys();
        const picker = scope.picker;
        picker.selectableDayPredicate = date => date.getDay() !== 0 && date.getDay() !== 6;
        day(picker, 2016, 1, 15).forceActiveFocus(Qt.TabFocusReason);
        keyClick(Qt.Key_Right);
        verify(day(picker, 2016, 1, 18).visualFocus);
        keyClick(Qt.Key_Left);
        verify(day(picker, 2016, 1, 15).visualFocus);
    }

    function test_arrowKeysMirrored() {
        const scope = chosenByKeys();
        const picker = scope.picker;
        picker.LayoutMirroring.enabled = true;
        picker.LayoutMirroring.childrenInherit = true;
        day(picker, 2016, 1, 15).forceActiveFocus(Qt.TabFocusReason);
        keyClick(Qt.Key_Left);
        verify(day(picker, 2016, 1, 16).visualFocus);
    }

    // A month without a day to choose has no stop, and the keys get out of it
    function test_monthWithoutDays() {
        const scope = chosenByKeys();
        const picker = scope.picker;
        picker.selectableDayPredicate = date => date.getMonth() !== 1;
        picker.nextButton.forceActiveFocus(Qt.TabFocusReason);
        keyClick(Qt.Key_Space);
        tryCompare(picker.pagesItem, "moving", false);
        compare(picker.modeButton.text, "February 2016");
        keyClick(Qt.Key_Tab);
        verify(scope.after.activeFocus);
        picker.previousButton.forceActiveFocus(Qt.TabFocusReason);
        keyClick(Qt.Key_Space);
        tryCompare(picker.pagesItem, "moving", false);
        day(picker, 2016, 1, 31).forceActiveFocus(Qt.TabFocusReason);
        keyClick(Qt.Key_Right);
        tryCompare(picker.pagesItem, "moving", false);
        compare(picker.modeButton.text, "March 2016");
        verify(day(picker, 2016, 3, 1).visualFocus);
    }

    // The range begins or ends in such a month: the keys get out of it, on the side where there are
    // days
    function test_monthWithoutDaysAtAnEnd_data(): var {
        const rows = [];
        for (const mirrored of [false, true]) {
            const on = mirrored ? Qt.Key_Left : Qt.Key_Right;
            const back = mirrored ? Qt.Key_Right : Qt.Key_Left;
            const how = mirrored ? ", mirrored" : "";
            rows.push({
                tag: "first month, a day on" + how,
                mirrored: mirrored,
                atFirst: true,
                key: on,
                to: new Date(2016, 3, 1)
            }, {
                tag: "first month, a week on" + how,
                mirrored: mirrored,
                atFirst: true,
                key: Qt.Key_Down,
                to: new Date(2016, 3, 4)
            }, {
                tag: "first month, a day back" + how,
                mirrored: mirrored,
                atFirst: true,
                key: back,
                to: null
            }, {
                tag: "last month, a day back" + how,
                mirrored: mirrored,
                atFirst: false,
                key: back,
                to: new Date(2016, 1, 29)
            }, {
                tag: "last month, a week back" + how,
                mirrored: mirrored,
                atFirst: false,
                key: Qt.Key_Up,
                to: new Date(2016, 1, 29)
            }, {
                tag: "last month, a day on" + how,
                mirrored: mirrored,
                atFirst: false,
                key: on,
                to: null
            });
        }
        return rows;
    }

    function test_monthWithoutDaysAtAnEnd(data: var): void {
        const scope = chosenByKeys();
        const picker = scope.picker;
        picker.LayoutMirroring.enabled = data.mirrored;
        picker.LayoutMirroring.childrenInherit = true;
        if (data.atFirst)
            picker.firstDate = new Date(2016, 2, 15);
        else
            picker.lastDate = new Date(2016, 2, 20);
        picker.selectableDayPredicate = date => date.getMonth() !== 2;
        begin(picker, data.atFirst ? new Date(2016, 3, 10) : new Date(2016, 1, 10));
        day(picker, 2016, data.atFirst ? 4 : 2, 10).forceActiveFocus(Qt.TabFocusReason);
        mouseClick(data.atFirst ? picker.previousButton : picker.nextButton);
        tryCompare(picker.pagesItem, "moving", false);
        compare(picker.modeButton.text, "March 2016");
        verify(picker.pagesItem.activeFocus);
        keyClick(data.key);
        tryCompare(picker.pagesItem, "moving", false);
        if (data.to === null) {
            compare(picker.modeButton.text, "March 2016");
            verify(picker.pagesItem.activeFocus);
        } else {
            verify(day(picker, 2016, data.to.getMonth() + 1, data.to.getDate()).visualFocus);
        }
    }

    // The same from the selected day by keys alone
    function test_monthWithoutDaysFromTheSelected() {
        const scope = chosenByKeys();
        const picker = scope.picker;
        picker.selectableDayPredicate = date => date.getMonth() !== 1;
        begin(picker, new Date(2016, 0, 31));
        compare(tabToTheDays(scope), day(picker, 2016, 1, 31));
        keyClick(Qt.Key_Right);
        tryCompare(picker.pagesItem, "moving", false);
        compare(picker.modeButton.text, "March 2016");
        verify(day(picker, 2016, 3, 1).visualFocus);
        keyClick(Qt.Key_Left);
        tryCompare(picker.pagesItem, "moving", false);
        compare(picker.modeButton.text, "January 2016");
        verify(day(picker, 2016, 1, 31).visualFocus);
    }

    // What has the focus is never disabled or away under it
    function test_focusGoesOn() {
        const scope = chosenByKeys();
        const picker = scope.picker;
        picker.lastDate = new Date(2016, 1, 10);
        picker.nextButton.forceActiveFocus(Qt.TabFocusReason);
        keyClick(Qt.Key_Space);
        tryCompare(picker.pagesItem, "moving", false);
        verify(!picker.nextButton.enabled);
        verify(picker.previousButton.visualFocus);
        picker.modeButton.forceActiveFocus(Qt.TabFocusReason);
        keyClick(Qt.Key_Return);
        verify(picker.yearPicker);
        verify(picker.modeButton.visualFocus);
        keyClick(Qt.Key_Tab);
        verify(picker.yearPicker.yearItem(2016).visualFocus);
        keyClick(Qt.Key_Return);
        compare(picker.yearPicker, null);
        verify(picker.modeButton.visualFocus);
    }

    // An arrow that a new range disables (review S1), each way
    function test_focusOfAnArrowAndTheRange() {
        for (const reason of [Qt.TabFocusReason, Qt.OtherFocusReason]) {
            const scope = chosenByKeys();
            const picker = scope.picker;
            const shown = reason === Qt.TabFocusReason;
            picker.nextButton.forceActiveFocus(reason);
            picker.firstDate = new Date(2015, 0, 1);
            picker.lastDate = new Date(2016, 0, 31);
            verify(!picker.nextButton.enabled);
            verify(picker.previousButton.activeFocus);
            compare(picker.previousButton.visualFocus, shown);
            // the other one too: the title has it
            picker.firstDate = new Date(2016, 0, 1);
            verify(!picker.previousButton.enabled);
            verify(picker.modeButton.activeFocus);
            compare(picker.modeButton.visualFocus, shown);
            scope.destroy();
            wait(0);
        }
    }

    // reset() that changes between the days and the years
    function test_focusAndReset() {
        for (const reason of [Qt.TabFocusReason, Qt.OtherFocusReason]) {
            const scope = chosenByKeys();
            const picker = scope.picker;
            const shown = reason === Qt.TabFocusReason;
            day(picker, 2016, 1, 15).forceActiveFocus(reason);
            picker.initialCalendarMode = CalendarDatePicker.Year;
            picker.reset();
            verify(picker.yearPicker);
            verify(picker.modeButton.activeFocus);
            compare(picker.modeButton.visualFocus, shown);
            waitForRendering(picker);
            picker.yearPicker.yearItem(2016).forceActiveFocus(reason);
            picker.initialCalendarMode = CalendarDatePicker.Day;
            picker.reset();
            compare(picker.yearPicker, null);
            verify(picker.modeButton.activeFocus);
            compare(picker.modeButton.visualFocus, shown);
            scope.destroy();
            wait(0);
        }
    }

    // What has the focus elsewhere keeps it
    function test_focusElsewhere() {
        const scope = chosenByKeys();
        scope.picker.initialCalendarMode = CalendarDatePicker.Year;
        scope.picker.reset();
        verify(scope.before.activeFocus);
        scope.picker.lastDate = new Date(2016, 0, 31);
        verify(scope.before.activeFocus);
    }

    // A dialog that has the focus itself, with nothing in it chosen yet, keeps it
    function test_focusOfTheDialogAround() {
        const dialog = createTemporaryQmlObject("import QtQuick\nFocusScope { width: 360; height: 400 }", testCase) as FocusScope;
        const picker = createTemporaryObject(pickerComponent, dialog, {
            width: 360
        }) as CalendarDatePicker;
        waitForRendering(picker);
        dialog.forceActiveFocus();
        const window = testCase.Window.window;
        verify(window.activeFocusItem === dialog);
        picker.initialCalendarMode = CalendarDatePicker.Year;
        picker.reset();
        verify(window.activeFocusItem === dialog);
        picker.lastDate = new Date(2016, 0, 31);
        verify(window.activeFocusItem === dialog);
    }

    // A day that can be chosen no more, by the range, another predicate or what that reads
    function test_focusOfADisabledDay() {
        const scope = chosenByKeys();
        const picker = scope.picker;
        day(picker, 2016, 1, 15).forceActiveFocus(Qt.TabFocusReason);
        picker.firstDate = new Date(2016, 0, 20);
        verify(day(picker, 2016, 1, 20).visualFocus);
        picker.selectableDayPredicate = date => date.getDate() !== 20;
        verify(day(picker, 2016, 1, 21).visualFocus);
        picker.selectableDayPredicate = date => date.getDate() > testCase.closed;
        testCase.closed = 22;
        verify(day(picker, 2016, 1, 23).visualFocus);
        testCase.closed = 0;
    }

    // What the predicate reads of a day alone, that day hears of before the pages do: they read it
    // only once the day has the focus. The focus goes on all the same.
    function test_focusOfADayThatIsDisabledFirst() {
        const scope = chosenByKeys();
        const picker = scope.picker;
        picker.selectableDayPredicate = date => date.getDate() !== 25 || testCase.closed === 0;
        waitForRendering(picker);
        day(picker, 2016, 1, 25).forceActiveFocus(Qt.TabFocusReason);
        verify(day(picker, 2016, 1, 25).visualFocus);
        testCase.closed = 1;
        verify(!day(picker, 2016, 1, 25).enabled);
        const now = testCase.Window.window.activeFocusItem as DatePickerDay;
        verify(now, "a day has the focus");
        verify(now.visualFocus);
        verify(now.enabled);
        testCase.closed = 0;
    }

    function test_focusOfAYearAndTheRange() {
        const years = createTemporaryObject(yearsComponent, testCase) as YearPicker;
        waitForRendering(years);
        years.yearItem(2018).forceActiveFocus(Qt.TabFocusReason);
        years.lastDate = new Date(2015, 11, 31);
        verify(years.yearItem(2015).visualFocus);
    }

    function test_yearKeys() {
        const years = createTemporaryObject(yearsComponent, testCase, {
            firstDate: new Date(1900, 0, 1),
            lastDate: new Date(2030, 11, 31)
        }) as YearPicker;
        waitForRendering(years);
        years.yearItem(2018).forceActiveFocus(Qt.TabFocusReason);
        keyClick(Qt.Key_Right);
        verify(years.yearItem(2019).visualFocus);
        for (let i = 0; i < 20; ++i)
            keyClick(Qt.Key_Up);
        const year = years.yearItem(1959);
        verify(year.visualFocus);
        const y = middle(year, years).y;
        verify(y > 16 && y < 320, "scrolled into view");
        keyClick(Qt.Key_Space);
        compare(testCase.told, ["1959-6-1"]);
        years.yearItem(1959).forceActiveFocus();
        for (let i = 0; i < 40; ++i)
            keyClick(Qt.Key_Down);
        // no row further down for the last one
        verify((testCase.Window.window.activeFocusItem as DatePickerYear).year <= 2030);
        verify((testCase.Window.window.activeFocusItem as DatePickerYear).year > 2027);
    }

    // The focus stays with a year when the app selects another one, and the Tab key with it
    function test_yearSelectedUnderTheFocus() {
        const years = createTemporaryObject(yearsComponent, testCase) as YearPicker;
        waitForRendering(years);
        years.yearItem(2018).forceActiveFocus(Qt.TabFocusReason);
        years.selectedDate = new Date(2024, 0, 1);
        verify(years.yearItem(2018).visualFocus);
        compare(years.tabYear, 2018);
        keyClick(Qt.Key_Right);
        verify(years.yearItem(2019).visualFocus);
        compare(years.yearItem(2019).focusPolicy, Qt.TabFocus);
        compare(years.yearItem(2018).focusPolicy, Qt.NoFocus);
    }

    // Another number of columns leaves the list about where it is
    function test_yearsKeepTheirPlace() {
        const years = createTemporaryObject(yearsComponent, testCase, {
            firstDate: new Date(1900, 0, 1)
        }) as YearPicker;
        waitForRendering(years);
        const y = years.listItem.contentY;
        verify(y > 500);
        years.Theme.textScale = 2;
        waitForRendering(years);
        compare(years.columns, 2);
        compare(years.listItem.contentY, y);
    }

    // By a parent in C++, as a page is: no binding asks for what is gone (init() fails on that)
    function test_deletedWithItsParent() {
        for (const component of [pickerComponent, yearsComponent]) {
            const page = createTemporaryQmlObject("import QtQuick\nItem { width: 360; height: 400 }", testCase);
            const picker = component.createObject(page) as Item;
            verify(picker);
            waitForRendering(picker);
            page.destroy();
            wait(20);
        }
    }

    // Return is not for what is around. A key that is held: tst_datepickerpages.cpp
    function test_heldReturn() {
        const catcher = createTemporaryQmlObject("import QtQuick\nItem { property int keys: 0\nKeys.onReturnPressed: keys++ }", testCase);
        const picker = createTemporaryObject(pickerComponent, catcher, {
            width: 360
        }) as CalendarDatePicker;
        waitForRendering(picker);
        day(picker, 2016, 1, 12).forceActiveFocus(Qt.TabFocusReason);
        keyPress(Qt.Key_Return);
        keyRelease(Qt.Key_Return);
        compare(testCase.told.length, 1);
        compare(catcher.keys, 0);
    }

    // -------------------------------------------------------------------- text scale and width

    function test_textScale_data() {
        return [
            {
                tag: "1.3",
                scale: 1.3,
                height: 52 + 7 * 48,
                free: 48,
                font: 21,
                columns: 3
            },
            {
                tag: "2",
                scale: 2,
                height: 52 + 7 * 56,
                free: 78,
                font: 32,
                columns: 2
            },
            {
                tag: "3",
                scale: 3,
                height: 52 + 7 * 64,
                free: 108,
                font: 32,
                columns: 2
            }
        ];
    }

    function test_textScale(data) {
        const picker = make({
            width: 360
        });
        picker.Theme.textScale = data.scale;
        waitForRendering(picker);
        compare(picker.implicitHeight, data.height);
        compare(day(picker, 2016, 1, 15).numberItem.font.pixelSize, data.font);
        const rows = (data.height - 52) / 7;
        near(day(picker, 2016, 1, 15).height, rows, "the rows fill the height");
        // with more room as high as the scale of the picker has them (:1488-1505), which goes on
        // where that of the texts ends
        picker.height = 1000;
        waitForRendering(picker);
        near(day(picker, 2016, 1, 15).height, data.free, "a row with room");
        picker.height = undefined;
        mouseClick(picker.modeButton);
        compare(picker.yearPicker.columns, data.columns);
    }

    function test_narrow() {
        const picker = make({
            width: 220
        });
        const title = picker.modeButton;
        verify(title.titleItem.truncated);
        verify(title.x + title.width <= picker.previousButton.x);
        near(day(picker, 2016, 1, 15).circleItem.width, (220 - 24) / 7 - 8, "a circle");
        picker.height = 200;
        waitForRendering(picker);
        near(day(picker, 2016, 1, 31).height, 148 / 7, "a row");
    }

    // -------------------------------------------------------------------- own days

    component OwnDay: Item {
        required property date day
        property bool selected
        property Item child
    }

    Component {
        id: dayComponent

        OwnDay {}
    }

    Component {
        id: bareComponent

        Item {
            property int weekday
        }
    }

    function test_dayDelegate() {
        const picker = make({
            width: 360,
            dayDelegate: dayComponent
        });
        const chosen = day(picker, 2016, 1, 15);
        const own = chosen.slot.item as OwnDay;
        compare(testCase.short(own.day), "2016-1-15");
        compare(own.selected, true);
        compare(own.child, chosen.numberItem);
        compare(own.children[0], chosen.numberItem);
        verify(chosen.circleItem.visible);
        verify(chosen.numberItem.visible);
        // in the padding of 4 (calendar_date_picker.dart:1437-1442)
        compare(own.width, 40);
        compare(own.height, 40);
        near(middle(chosen.numberItem, chosen).x, 24, "the number stays");
        mouseClick(day(picker, 2016, 1, 14));
        compare(own.selected, false);
        // gone again: the picker's own look is back
        picker.dayDelegate = null;
        waitForRendering(picker);
        verify(chosen.numberItem.visible);
        compare(chosen.numberItem.parent, chosen.contentItem);
    }

    function test_weekdayDelegate() {
        const picker = make({
            width: 360,
            weekdayDelegate: bareComponent,
            dayDelegate: bareComponent
        });
        const sunday = picker.weekdayItem(0);
        compare(sunday.slot.item["weekday"], 7);
        compare(picker.weekdayItem(1).slot.item["weekday"], 1);
        verify(!sunday.nameItem.visible);
        const chosen = day(picker, 2016, 1, 15);
        verify(!chosen.numberItem.visible);
        verify(!chosen.circleItem.visible);
        mouseClick(day(picker, 2016, 1, 14));
        compare(testCase.told, ["date 2016-1-14"]);
    }
}
