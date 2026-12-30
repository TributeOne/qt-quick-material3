// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls as QQC
import QtTest
import Material3

// DatePickerDialog and InputDatePickerFormField: sizes and places, what is chosen and given, the way
// between the calendar and the field, the errors, and the keyboard (date_picker.dart:45-1100,
// input_date_picker_form_field.dart). How a date is written and read is in tst_calendarformat.cpp.
TestCase {
    id: testCase

    name: "DatePickerDialog"
    when: windowShown
    width: 400
    height: 700
    visible: true

    Component {
        id: dialogComponent

        DatePickerDialog {
            id: dialog

            Theme.platform: Theme.MacOS
            Theme.brightness: Theme.Light
            locale: Qt.locale("en_US")
            firstDate: new Date(2016, 0, 1)
            lastDate: new Date(2016, 11, 31)
            currentDate: new Date(2016, 0, 3)
            initialDate: new Date(2016, 0, 15)
            onAccepted: testCase.told.push("accepted " + testCase.short(dialog.selectedDate))
            onRejected: testCase.told.push("rejected")
            onDatePickerModeChanged: mode => testCase.told.push("mode " + mode)
        }
    }

    Component {
        id: fieldComponent

        InputDatePickerFormField {
            width: 280
            Theme.platform: Theme.MacOS
            locale: Qt.locale("en_US")
            firstDate: new Date(2016, 0, 1)
            lastDate: new Date(2016, 11, 31)
            onDateSubmitted: date => testCase.told.push("submitted " + testCase.short(date))
            onDateSaved: date => testCase.told.push("saved " + testCase.short(date))
        }
    }

    // A field in a control of another language
    Component {
        id: languageComponent

        QQC.Control {
            property alias field: inner

            locale: Qt.locale("de_DE")
            contentItem: InputDatePickerFormField {
                id: inner

                firstDate: new Date(2016, 0, 1)
                lastDate: new Date(2016, 11, 31)
                initialDate: new Date(2016, 0, 15)
            }
        }
    }

    // A dialog in a page that goes, and whose app answers the signals by closing the page
    Component {
        id: loaderComponent

        Loader {
            id: loader

            property DatePickerDialog dialog: null
            // At which of the dialog's signals the page goes too: "date" or "mode", and "reject" and
            // "accept" for an app that ends the dialog when it hears of the date. With "close" it does so too,
            // and the page stays, so that it hears of whatever else would come. "calendar" and "field": when
            // it hears of a new picker, "no calendar" and "no field": that the old one is gone, "entryMode": of
            // that. "back", "twice" and "anew": when it first hears of the calendar it changes the mode back, there and
            // back again, or closes the dialog and opens it.
            property string by: ""
            property list<string> told: []
            // What the app hears of the pickers
            property list<string> heard: []
            property bool input: false
            // While the page is still being made, and what the app calls right after it
            property bool opens: false
            property string then: ""

            function hear(what: string): void {
                loader.heard.push(what);
                if (loader.by === what || loader.by === "entryMode" && what.startsWith("mode "))
                    loader.active = false;
            }

            sourceComponent: Item {
                DatePickerDialog {
                    id: inner

                    Theme.platform: Theme.MacOS
                    locale: Qt.locale("en_US")
                    firstDate: new Date(2016, 0, 1)
                    lastDate: new Date(2016, 11, 31)
                    initialDate: new Date(2016, 0, 15)
                    initialEntryMode: loader.input ? DatePickerDialog.Input : DatePickerDialog.Calendar
                    onAccepted: {
                        loader.told.push("accepted");
                        if (loader.by !== "close")
                            loader.active = false;
                    }
                    onRejected: {
                        loader.told.push("rejected");
                        if (loader.by !== "close")
                            loader.active = false;
                    }
                    onSelectedDateChanged: {
                        if (loader.by === "date")
                            loader.active = false;
                        else if (loader.by === "accept")
                            inner.accept();
                        else if (loader.by === "reject" || loader.by === "close")
                            inner.reject();
                    }
                    onDatePickerModeChanged: {
                        loader.told.push("mode");
                        if (loader.by === "mode")
                            loader.active = false;
                    }
                    onCalendarPickerChanged: {
                        const answer = inner.calendarPicker !== null ? loader.by : "";
                        loader.hear(inner.calendarPicker !== null ? "calendar" : "no calendar");
                        if (answer === "back" || answer === "twice") {
                            loader.by = "";
                            inner.toggleEntryMode();
                            if (answer === "twice")
                                inner.toggleEntryMode();
                        } else if (answer === "anew") {
                            loader.by = "";
                            inner.close();
                            inner.open();
                        }
                    }
                    onInputFieldChanged: loader.hear(inner.inputField !== null ? "field" : "no field")
                    onEntryModeChanged: loader.hear("mode " + inner.entryMode)
                    onAboutToShow: loader.hear("about to show")
                    Component.onCompleted: {
                        loader.dialog = inner;
                        if (loader.opens)
                            inner.open();
                        if (loader.then !== "")
                            inner[loader.then]();
                    }
                }
            }
        }
    }

    // What lies below a dialog
    Component {
        id: belowComponent

        MouseArea {
            property int presses: 0

            width: 400
            height: 700
            onPressed: ++presses
        }
    }

    property list<string> told: []
    property size lastSize: Qt.size(0, 0)

    function short(date: date): string {
        return isNaN(date.getTime()) ? "none" : date.getFullYear() + "-" + (date.getMonth() + 1) + "-" + date.getDate();
    }

    function init() {
        testCase.told = [];
        failOnWarning(/TypeError|ReferenceError|Binding loop|Unable to|activeFocusOnTab|Error:|invalid context/);
    }

    function cleanup() {
        testCase.mirror(testCase.Window.window, false);
        ViewInsets.bottom = undefined;
        testCase.sizeWindow(400, 700);
    }

    // var: the window of the tests is a plain QQuickWindow, which qmllint does not take for a Window
    function mirror(window: var, on: bool): void {
        window.LayoutMirroring.enabled = on;
        window.LayoutMirroring.childrenInherit = on;
    }

    function sizeWindow(width: int, height: int): void {
        testCase.Window.window.width = width;
        testCase.Window.window.height = height;
        tryCompare(testCase.Window, "height", height);
        tryCompare(testCase.Window, "width", width);
    }

    function make(more): DatePickerDialog {
        const dialog = createTemporaryObject(dialogComponent, testCase, more ?? {}) as DatePickerDialog;
        verify(dialog, "the page does not load");
        return dialog;
    }

    function show(dialog: DatePickerDialog): void {
        dialog.open();
        tryCompare(dialog, "opened", true);
        testCase.settle(dialog);
    }

    function open(more): DatePickerDialog {
        const dialog = testCase.make(more);
        testCase.show(dialog);
        return dialog;
    }

    function keepsItsSize(dialog: DatePickerDialog): bool {
        const last = testCase.lastSize;
        testCase.lastSize = Qt.size(dialog.width, dialog.height);
        return testCase.lastSize === last;
    }

    // Longer than the 200 ms of the size
    function settle(dialog: DatePickerDialog): void {
        wait(260);
        // and under a load as long as it takes. Not waitForRendering(): it waits for the next picture, five
        // seconds for one of a scene that stands still.
        testCase.lastSize = Qt.size(0, 0);
        tryVerify(() => testCase.keepsItsSize(dialog));
        waitForPolish(testCase.Window.window);
    }

    function close(dialog: DatePickerDialog): void {
        tryCompare(dialog, "visible", false);
    }

    function box(item: Item): rect {
        return item.mapToItem(null, Qt.rect(0, 0, item.width, item.height));
    }

    // The place of an item in the dialog
    function within(dialog: DatePickerDialog, item: Item): rect {
        return item.mapToItem(dialog.contentItem, Qt.rect(0, 0, item.width, item.height));
    }

    function near(actual: real, expected: real, what: string): void {
        fuzzyCompare(actual, expected, 0.02, what);
    }

    function nearBox(actual: rect, expected: rect, what: string): void {
        testCase.near(actual.x, expected.x, what + " x");
        testCase.near(actual.y, expected.y, what + " y");
        testCase.near(actual.width, expected.width, what + " width");
        testCase.near(actual.height, expected.height, what + " height");
    }

    function tap(item: Item): void {
        mouseClick(item, item.width / 2, item.height / 2);
    }

    function middle(item: Item): point {
        return item.mapToItem(testCase, item.width / 2, item.height / 2);
    }

    function pressAt(place: point, byTouch: bool): void {
        if (!byTouch) {
            mouseClick(testCase, place.x, place.y);
            return;
        }
        const touch = touchEvent(testCase);
        touch.press(0, testCase, place.x, place.y).commit();
        touch.release(0, testCase, place.x, place.y).commit();
    }

    // How often accepted(), rejected() and datePickerModeChanged() came, heard outside of the page,
    // which may go meanwhile
    function countResults(dialog: DatePickerDialog): var {
        const counts = [0, 0, 0];
        dialog.accepted.connect(() => ++counts[0]);
        dialog.rejected.connect(() => ++counts[1]);
        dialog.datePickerModeChanged.connect(() => ++counts[2]);
        return counts;
    }

    function write(dialog: DatePickerDialog, text: string): void {
        dialog.inputField.text = text;
    }

    // ------------------------------------------------------------ sizes and places

    // date_picker.dart:46-50, 591-607. The dialog is in the middle of the window.
    function test_sizes_data() {
        return [
            {
                tag: "calendar, upright",
                window: [400, 700],
                mode: DatePickerDialog.Calendar,
                size: [360, 568]
            },
            {
                tag: "input, upright",
                window: [400, 700],
                mode: DatePickerDialog.Input,
                size: [328, 270]
            },
            {
                tag: "calendar, wide",
                window: [700, 400],
                mode: DatePickerDialog.Calendar,
                size: [496, 346]
            },
            {
                tag: "input, wide",
                window: [700, 400],
                mode: DatePickerDialog.Input,
                size: [496, 160]
            },
            // 16 to the sides (:370)
            {
                tag: "a narrow window",
                window: [360, 700],
                mode: DatePickerDialog.Calendar,
                size: [328, 568]
            },
            // 24 above and below
            {
                tag: "a low window",
                window: [360, 500],
                mode: DatePickerDialog.Calendar,
                size: [328, 452]
            },
            {
                tag: "a square window is upright",
                window: [500, 500],
                mode: DatePickerDialog.Input,
                size: [328, 270]
            }
        ];
    }

    function test_sizes(data) {
        testCase.sizeWindow(data.window[0], data.window[1]);
        const dialog = testCase.open({
            initialEntryMode: data.mode
        });
        near(dialog.width, data.size[0], "width");
        near(dialog.height, data.size[1], "height");
        const place = testCase.box(dialog.background);
        near(place.x, (data.window[0] - data.size[0]) / 2, "x");
        near(place.y, (data.window[1] - data.size[1]) / 2, "y");
    }

    // The header is 120 high with the date and the button 12 above its end, the buttons 52, and the
    // calendar begins at the line (date_picker.dart:649-656, 1036-1060)
    function test_upright() {
        const dialog = testCase.open();
        const help = testCase.within(dialog, dialog.helpItem);
        near(help.x, 24, "help");
        near(help.y, 16, "help");
        compare(dialog.helpItem.text, "Select date");
        compare(dialog.dateItem.text, "Fri, Jan 15");
        compare(dialog.dateItem.font.pixelSize, 32);
        const button = testCase.within(dialog, dialog.modeButton);
        near(button.x + button.width, 348, "button");
        const date = testCase.within(dialog, dialog.dateItem);
        near(Math.max(button.y + button.height, date.y + date.height), 108, "the row");
        near(date.y + date.height / 2, button.y + button.height / 2, "one row");
        nearBox(testCase.within(dialog, dialog.dividerItem), Qt.rect(0, 119, 360, 1), "line");
        nearBox(testCase.within(dialog, dialog.calendarPicker), Qt.rect(0, 120, 360, 388), "calendar");
        const ok = testCase.within(dialog, dialog.confirmButton);
        near(ok.x + ok.width, 352, "OK");
        near(ok.y + ok.height / 2, 542, "OK");
        const cancel = testCase.within(dialog, dialog.cancelButton);
        near(cancel.x + cancel.width, ok.x - 8, "Cancel");
        compare(dialog.inputField, null);
    }

    // The header is 152 wide and the calendar as high as it can be (date_picker.dart:1063-1100)
    function test_wide() {
        testCase.sizeWindow(700, 400);
        const dialog = testCase.open();
        near(testCase.within(dialog, dialog.helpItem).x, 16, "help");
        const date = testCase.within(dialog, dialog.dateItem);
        near(date.x, 16, "date");
        near(date.y, 32 + dialog.helpItem.height, "date");
        near(date.width, 120, "date");
        compare(dialog.dateItem.maximumLineCount, 2);
        const button = testCase.within(dialog, dialog.modeButton);
        near(button.x, 8, "button");
        near(button.y + button.height, 340, "button");
        near(date.y + date.height, button.y, "date");
        nearBox(testCase.within(dialog, dialog.dividerItem), Qt.rect(152, 0, 1, 346), "line");
        nearBox(testCase.within(dialog, dialog.calendarPicker), Qt.rect(152, 0, 344, 294), "calendar");
        const ok = testCase.within(dialog, dialog.confirmButton);
        near(ok.x + ok.width, 488, "OK");
        near(ok.y + ok.height / 2, 320, "OK");
    }

    // The field is 24 from the sides and in the middle of what is above the buttons
    // (date_picker.dart:694-735), and the date is smaller in a wide window (:625-639)
    function test_field() {
        let dialog = testCase.open({
            initialEntryMode: DatePickerDialog.Input
        });
        let field = testCase.within(dialog, dialog.inputField);
        near(field.x, 24, "x");
        near(field.width, 280, "width");
        near(field.y + field.height / 2, 120 + 49, "y");
        compare(dialog.dateItem.font.pixelSize, 32);
        dialog.close();
        testCase.close(dialog);

        testCase.sizeWindow(700, 400);
        dialog = testCase.open({
            initialEntryMode: DatePickerDialog.InputOnly
        });
        field = testCase.within(dialog, dialog.inputField);
        near(field.x, 176, "x");
        near(field.width, 296, "width");
        near(field.y + field.height / 2, 54, "y");
        compare(dialog.dateItem.font.pixelSize, 24);
        verify(!dialog.modeButton.visible);
    }

    function test_mirrored() {
        // As an app does it. A popup lies in the window's overlay and goes by the window; on the
        // popup itself LayoutMirroring does nothing (Qt 6.11.3: qquickitem.cpp:1490-1501).
        testCase.mirror(testCase.Window.window, true);
        const dialog = testCase.open();
        verify(dialog.mirrored);
        verify(dialog.calendarPicker.mirrored);
        const help = testCase.within(dialog, dialog.helpItem);
        near(help.x + help.width, 336, "help");
        near(testCase.within(dialog, dialog.modeButton).x, 12, "button");
        near(testCase.within(dialog, dialog.confirmButton).x, 8, "OK");
        testCase.sizeWindow(700, 400);
        testCase.settle(dialog);
        nearBox(testCase.within(dialog, dialog.calendarPicker), Qt.rect(0, 0, 344, 294), "calendar");
        nearBox(testCase.within(dialog, dialog.dividerItem), Qt.rect(344, 0, 1, 346), "line");
        const button = testCase.within(dialog, dialog.modeButton);
        near(button.x + button.width, 488, "button");
        testCase.tap(dialog.modeButton);
        testCase.settle(dialog);
        verify(dialog.inputField.LayoutMirroring.enabled);
        near(testCase.within(dialog, dialog.inputField).x, 24, "field");
    }

    // generated/date_picker_defaults_m3.g.dart:29, 58-64
    function test_colors() {
        const dialog = testCase.open();
        const scheme = dialog.Theme.colorScheme;
        const surface = dialog.background as Rectangle;
        compare(surface.radius, 28);
        compare(String(surface.color), String(scheme.surfaceContainerHigh));
        compare(String(dialog.helpItem.color), String(scheme.onSurfaceVariant));
        compare(String(dialog.dateItem.color), String(scheme.onSurfaceVariant));
        compare(String((dialog.dividerItem as Rectangle).color), String(scheme.outlineVariant));
        compare(dialog.helpItem.font.pixelSize, 14);
    }

    // A phone with a notch and a home indicator, upright and on its side (dialog.dart:1849-1850).
    // Without useSafeArea all of the window is the room of the dialog.
    function test_safeArea_data() {
        return [
            {
                tag: "upright",
                window: [360, 600],
                margins: [0, 60, 0, 40],
                safe: true,
                // 24 from both ends of 60 to 560
                box: [16, 84, 328, 452]
            },
            {
                tag: "upright, all of the window",
                window: [360, 600],
                margins: [0, 60, 0, 40],
                safe: false,
                box: [16, 24, 328, 552]
            },
            {
                tag: "on its side",
                window: [540, 400],
                margins: [40, 0, 0, 0],
                safe: true,
                // 16 from both ends of 40 to 540
                box: [56, 27, 468, 346]
            },
            {
                tag: "on its side, all of the window",
                window: [540, 400],
                margins: [40, 0, 0, 0],
                safe: false,
                box: [22, 27, 496, 346]
            }
        ];
    }

    function test_safeArea(data) {
        testCase.sizeWindow(data.window[0], data.window[1]);
        const dialog = testCase.make({
            useSafeArea: data.safe
        });
        const overlay = dialog.QQC.Overlay.overlay;
        try {
            testCase.setMargins(overlay, data.margins);
            testCase.show(dialog);
            nearBox(testCase.box(dialog.background), Qt.rect(...data.box), "dialog");
        } finally {
            testCase.setMargins(overlay, [0, 0, 0, 0]);
        }
    }

    function setMargins(item: Item, margins: var): void {
        item.SafeArea.additionalMargins.left = margins[0];
        item.SafeArea.additionalMargins.top = margins[1];
        item.SafeArea.additionalMargins.right = margins[2];
        item.SafeArea.additionalMargins.bottom = margins[3];
    }

    // The room above a keyboard. Without the header the field has its place (date_picker.dart:825-845).
    function test_lowRoom() {
        testCase.sizeWindow(360, 640);
        const dialog = testCase.open({
            initialEntryMode: DatePickerDialog.Input
        });
        verify(dialog.helpItem.visible);
        ViewInsets.bottom = 340;
        tryCompare(dialog, "height", 252);
        waitForRendering(dialog.contentItem);
        verify(!dialog.helpItem.visible);
        verify(!dialog.modeButton.visible);
        verify(dialog.inputField.visible);
        verify(dialog.confirmButton.visible);
        near(testCase.within(dialog, dialog.inputField).y + dialog.inputField.height / 2, 100, "field");
    }

    // The buttons are there in every window a phone or a tablet has, in both directions, and with a
    // keyboard where the field is: only a narrow desktop window lower than 318 has none. The field is
    // no higher than the room above them (date_picker.dart:697-735).
    function test_buttonsAreThere_data() {
        const rows = [];
        for (const size of [[320, 568], [360, 640], [390, 844], [412, 915], [600, 960], [800, 1280]]) {
            for (const turned of [false, true]) {
                const window = turned ? [size[1], size[0]] : size;
                const cases = [[DatePickerDialog.Calendar, 0], [DatePickerDialog.Input, 0], [DatePickerDialog.Input, turned ? size[0] * 0.55 : 300]];
                for (const [mode, keyboard] of cases) {
                    rows.push({
                        tag: window.join("x") + ", mode " + mode + ", keyboard " + keyboard,
                        window: window,
                        mode: mode,
                        keyboard: keyboard
                    });
                }
            }
        }
        return rows;
    }

    function test_buttonsAreThere(data) {
        testCase.sizeWindow(data.window[0], data.window[1]);
        ViewInsets.bottom = data.keyboard;
        const dialog = testCase.open({
            initialEntryMode: data.mode
        });
        verify(dialog.confirmButton.visible);
        const ok = testCase.box(dialog.confirmButton);
        const surface = testCase.box(dialog.background);
        verify(ok.y >= surface.y - 0.01, "above the dialog");
        verify(ok.y + ok.height <= surface.y + surface.height + 0.01, "below the dialog");
        verify(surface.y + surface.height <= data.window[1] - data.keyboard + 0.01, "under the keyboard");
        if (dialog.inputField !== null) {
            const field = testCase.box(dialog.inputField);
            verify(field.height > 0, "no field");
            verify(field.y >= surface.y - 0.01, "above the dialog");
            verify(field.y + field.height <= ok.y + 0.01, "field over the buttons");
        }
    }

    // With large text and an error the field is higher than that room even in a larger window
    function test_fieldInALowRoom() {
        testCase.sizeWindow(667, 375);
        ViewInsets.bottom = 206;
        const dialog = testCase.make({
            initialEntryMode: DatePickerDialog.Input
        });
        dialog.Theme.textScale = 2;
        testCase.show(dialog);
        testCase.write(dialog, "x");
        dialog.confirm();
        compare(dialog.inputField.errorText, "Invalid format.");
        testCase.settle(dialog);
        const field = testCase.box(dialog.inputField);
        verify(dialog.inputField.implicitHeight > field.height, "room enough");
        verify(field.y + field.height <= testCase.box(dialog.cancelButton).y + 0.01, "field over the buttons");
        verify(field.y + field.height <= testCase.box(dialog.confirmButton).y + 0.01, "field over the buttons");
    }

    function test_onlyTheHeader() {
        testCase.sizeWindow(300, 310);
        const dialog = testCase.open();
        verify(dialog.helpItem.visible);
        verify(!dialog.confirmButton.visible);
        // The way out is the key, or a press beside it
        keyClick(Qt.Key_Escape);
        testCase.close(dialog);
        compare(testCase.told, ["rejected"]);
    }

    // The sizes times the scale up to 3, the header by its own limits (date_picker.dart:61-75, 985-1032)
    function test_textScale_data() {
        return [
            {
                tag: "1.2",
                scale: 1.2,
                size: [432, 681.6],
                header: 120,
                title: 32 * 1.2,
                lines: 1
            },
            {
                tag: "2",
                scale: 2,
                size: [720, 1136],
                header: 120 * 1.2,
                title: 32 * 1.4,
                lines: 1
            },
            {
                tag: "2.5",
                scale: 2.5,
                size: [900, 1152],
                header: 120 * 1.2,
                title: 32 * 1.4,
                lines: 2
            }
        ];
    }

    function test_textScale(data) {
        testCase.sizeWindow(1000, 1200);
        const dialog = testCase.make();
        dialog.Theme.textScale = data.scale;
        testCase.show(dialog);
        near(dialog.width, data.size[0], "width");
        near(dialog.height, data.size[1], "height");
        near(testCase.within(dialog, dialog.dividerItem).y, data.header - 1, "header");
        fuzzyCompare(dialog.dateItem.font.pixelSize, data.title, 0.5);
        compare(dialog.dateItem.maximumLineCount, data.lines);
    }

    function test_calendarOnlyHasALargerDate() {
        testCase.sizeWindow(1000, 1200);
        const dialog = testCase.make({
            initialEntryMode: DatePickerDialog.CalendarOnly
        });
        dialog.Theme.textScale = 2;
        testCase.show(dialog);
        verify(!dialog.modeButton.visible);
        fuzzyCompare(dialog.dateItem.font.pixelSize, 32 * 1.6, 0.5);
        near(testCase.within(dialog, dialog.dividerItem).y, 120 * 1.4 - 1, "header");
    }

    // ------------------------------------------------------------ the result

    function test_choosesADay() {
        const dialog = testCase.open();
        testCase.tap(dialog.calendarPicker.dayItem(new Date(2016, 0, 20)));
        compare(dialog.dateItem.text, "Wed, Jan 20");
        compare(testCase.told, []);
        testCase.tap(dialog.confirmButton);
        testCase.close(dialog);
        compare(testCase.told, ["accepted 2016-1-20"]);
        compare(testCase.short(dialog.selectedDate), "2016-1-20");
        // its contents are gone
        compare(dialog.calendarPicker, null);
        compare(dialog.confirmButton, null);
    }

    function test_cancels_data() {
        return [
            {
                tag: "Cancel"
            },
            {
                tag: "Escape"
            },
            {
                tag: "beside it"
            }
        ];
    }

    function test_cancels(data) {
        const dialog = testCase.open();
        testCase.tap(dialog.calendarPicker.dayItem(new Date(2016, 0, 20)));
        if (data.tag === "Cancel")
            testCase.tap(dialog.cancelButton);
        else if (data.tag === "Escape")
            keyClick(Qt.Key_Escape);
        else
            mouseClick(testCase, 5, 5);
        testCase.close(dialog);
        compare(testCase.told, ["rejected"]);
    }

    function test_notDismissible() {
        const dialog = testCase.open({
            barrierDismissible: false
        });
        mouseClick(testCase, 5, 5);
        wait(50);
        verify(dialog.opened);
        compare(testCase.told, []);
        keyClick(Qt.Key_Escape);
        wait(50);
        verify(dialog.opened);
        compare(testCase.told, []);
    }

    // The source gives null (date_picker.dart:559)
    function test_noDate() {
        const dialog = testCase.open({
            initialDate: undefined
        });
        compare(dialog.dateItem.text, "");
        testCase.tap(dialog.confirmButton);
        testCase.close(dialog);
        compare(testCase.told, ["accepted none"]);
    }

    // Every open() begins anew
    function test_opensAnew() {
        const dialog = testCase.open();
        testCase.tap(dialog.calendarPicker.dayItem(new Date(2016, 0, 20)));
        testCase.tap(dialog.modeButton);
        testCase.settle(dialog);
        testCase.write(dialog, "nothing");
        testCase.tap(dialog.confirmButton);
        compare(dialog.inputField.errorText, "Invalid format.");
        keyClick(Qt.Key_Escape);
        testCase.close(dialog);
        testCase.show(dialog);
        compare(dialog.entryMode, DatePickerDialog.Calendar);
        compare(testCase.short(dialog.selectedDate), "2016-1-15");
        near(dialog.height, 568, "height");
        testCase.tap(dialog.modeButton);
        compare(dialog.inputField.text, "01/15/2016");
        compare(dialog.inputField.errorText, "");
    }

    function test_opensWhileItCloses() {
        const dialog = testCase.open();
        testCase.tap(dialog.calendarPicker.dayItem(new Date(2016, 0, 20)));
        dialog.close();
        wait(30);
        dialog.open();
        tryCompare(dialog, "opened", true);
        compare(testCase.short(dialog.selectedDate), "2016-1-15");
        verify(dialog.calendarPicker);
        compare(testCase.short(dialog.calendarPicker.selectedDate), "2016-1-15");
    }

    function test_initialValuesLater() {
        const dialog = testCase.make();
        dialog.initialDate = new Date(2016, 5, 2);
        dialog.initialCalendarMode = CalendarDatePicker.Year;
        testCase.show(dialog);
        compare(testCase.short(dialog.selectedDate), "2016-6-2");
        verify(dialog.calendarPicker.showsYears);
    }

    function test_rangeThatChanges() {
        const dialog = testCase.open({
            initialEntryMode: DatePickerDialog.Input
        });
        testCase.write(dialog, "02/10/2016");
        dialog.lastDate = new Date(2016, 0, 31);
        testCase.tap(dialog.confirmButton);
        compare(dialog.inputField.errorText, "Out of range.");
        // the error follows once it was shown (date_picker.dart:553)
        dialog.lastDate = new Date(2016, 2, 31);
        compare(dialog.inputField.errorText, "");
        testCase.tap(dialog.confirmButton);
        testCase.close(dialog);
        compare(testCase.told, ["accepted 2016-2-10"]);
    }

    // The texts of the app
    function test_texts() {
        const dialog = testCase.open({
            helpText: "Day of the trip",
            cancelText: "Back",
            confirmText: "Take it",
            fieldLabelText: "Day",
            fieldHintText: "month/day/year",
            errorFormatText: "No date",
            errorInvalidText: "Not then",
            initialEntryMode: DatePickerDialog.Input
        });
        compare(dialog.title, "Day of the trip");
        compare(dialog.helpItem.text, "Day of the trip");
        compare(dialog.cancelButton.text, "Back");
        compare(dialog.confirmButton.text, "Take it");
        compare(dialog.inputField.labelText, "Day");
        compare(dialog.inputField.placeholderText, "month/day/year");
        testCase.write(dialog, "x");
        testCase.tap(dialog.confirmButton);
        compare(dialog.inputField.errorText, "No date");
        testCase.write(dialog, "1/1/2020");
        compare(dialog.inputField.errorText, "Not then");
    }

    function test_locale() {
        const dialog = testCase.open({
            locale: Qt.locale("de_DE")
        });
        compare(dialog.dateItem.text, "Fr., 15. Jan.");
        testCase.tap(dialog.modeButton);
        testCase.settle(dialog);
        compare(dialog.inputField.text, "15.01.2016");
        compare(dialog.inputField.placeholderText, "dd.mm.yyyy");
        testCase.write(dialog, "3.2.2016");
        testCase.tap(dialog.confirmButton);
        testCase.close(dialog);
        compare(testCase.told, ["mode 1", "accepted 2016-2-3"]);
    }

    // ------------------------------------------------------------ the entry modes

    // date_picker.dart:569-585
    function test_changesTheMode() {
        const dialog = testCase.open();
        compare(dialog.modeButton.text, "Switch to input");
        compare(dialog.modeButton.icon.name, "edit_outlined");
        testCase.tap(dialog.modeButton);
        compare(testCase.told, ["mode 1"]);
        compare(dialog.entryMode, DatePickerDialog.Input);
        compare(dialog.modeButton.text, "Switch to calendar");
        compare(dialog.modeButton.icon.name, "calendar_today");
        compare(dialog.calendarPicker, null);
        compare(dialog.inputField.text, "01/15/2016");
        compare(dialog.inputField.selectedText, "01/15/2016");
        verify(dialog.inputField.activeFocus);
        testCase.write(dialog, "3/9/2016");
        compare(dialog.dateItem.text, "Fri, Jan 15");
        testCase.settle(dialog);
        near(dialog.height, 270, "height");
        testCase.tap(dialog.modeButton);
        compare(testCase.told, ["mode 1", "mode 0"]);
        compare(dialog.inputField, null);
        compare(dialog.dateItem.text, "Wed, Mar 9");
        compare(testCase.short(dialog.calendarPicker.selectedDate), "2016-3-9");
        compare(dialog.calendarPicker.dates.shownMonth, 2016 * 12 + 2);
    }

    // A text that is no date is gone, and the date before it stays (date_picker.dart:577,
    // input_date_picker_form_field.dart:240-247); the errors begin anew (date_picker.dart:573)
    function test_changesTheModeWithAnInvalidText() {
        const dialog = testCase.open({
            initialEntryMode: DatePickerDialog.Input
        });
        testCase.write(dialog, "2/30/2016");
        testCase.tap(dialog.confirmButton);
        compare(dialog.inputField.errorText, "Invalid format.");
        verify(dialog.opened);
        testCase.tap(dialog.modeButton);
        compare(testCase.short(dialog.calendarPicker.selectedDate), "2016-1-15");
        testCase.settle(dialog);
        testCase.tap(dialog.modeButton);
        compare(dialog.inputField.text, "01/15/2016");
        compare(dialog.inputField.errorText, "");
        testCase.write(dialog, "2/30/2016");
        compare(dialog.inputField.errorText, "");
    }

    function test_calendarBeginsAnew() {
        const dialog = testCase.open();
        dialog.calendarPicker.pagesItem.turn(1);
        testCase.settle(dialog);
        testCase.tap(dialog.calendarPicker.modeButton);
        verify(dialog.calendarPicker.showsYears);
        testCase.tap(dialog.modeButton);
        testCase.settle(dialog);
        testCase.tap(dialog.modeButton);
        verify(!dialog.calendarPicker.showsYears);
        compare(dialog.calendarPicker.dates.shownMonth, 2016 * 12);
    }

    // Its size flies for 200 ms, and what is in it is another one at once (date_picker.dart:809-845)
    function test_fliesToTheOtherSize() {
        const dialog = testCase.open();
        const heights = [];
        const follow = () => heights.push(dialog.height);
        dialog.heightChanged.connect(follow);
        testCase.tap(dialog.modeButton);
        verify(dialog.inputField);
        testCase.settle(dialog);
        dialog.heightChanged.disconnect(follow);
        near(dialog.height, 270, "height");
        near(dialog.width, 328, "width");
        verify(heights.length > 2, "steps");
        for (let i = 1; i < heights.length; ++i)
            verify(heights[i] <= heights[i - 1], "never back");
        // Curves.easeIn begins slowly
        verify(heights[0] > 500, heights[0]);
    }

    // The GlobalKeys of the source (date_picker.dart:545-546)
    function test_turnedWindowKeepsTheCalendar() {
        const dialog = testCase.open();
        testCase.tap(dialog.calendarPicker.dayItem(new Date(2016, 0, 20)));
        dialog.calendarPicker.pagesItem.turn(1);
        tryCompare(dialog.calendarPicker.dates, "shownMonth", 2016 * 12 + 1);
        const picker = dialog.calendarPicker;
        testCase.sizeWindow(700, 400);
        testCase.settle(dialog);
        near(dialog.width, 496, "width");
        near(dialog.height, 346, "height");
        compare(dialog.calendarPicker, picker);
        compare(picker.dates.shownMonth, 2016 * 12 + 1);
        testCase.sizeWindow(400, 700);
        testCase.settle(dialog);
        near(dialog.height, 568, "height");
        compare(dialog.calendarPicker, picker);
        compare(testCase.short(picker.selectedDate), "2016-1-20");
        compare(picker.dates.shownMonth, 2016 * 12 + 1);
    }

    // Where everything in the header and the picker lies, as a list of boxes
    function boxes(dialog: DatePickerDialog): var {
        return [dialog.helpItem, dialog.dateItem, dialog.modeButton, dialog.dividerItem, dialog.calendarPicker, dialog.cancelButton, dialog.confirmButton].map(item => testCase.within(dialog, item)).concat([Qt.rect(0, 0, dialog.width, dialog.height)]);
    }

    function test_turnedWindow_data() {
        return [
            {
                tag: "as it is",
                scale: 1,
                mirrored: false
            },
            {
                tag: "text scale",
                scale: 2,
                mirrored: false
            },
            {
                tag: "mirrored",
                scale: 1,
                mirrored: true
            },
            {
                tag: "text scale, mirrored",
                scale: 2,
                mirrored: true
            }
        ];
    }

    // Turned while it is open, it lies as one that is opened in such a window
    function test_turnedWindow(data) {
        testCase.mirror(testCase.Window.window, data.mirrored);
        const wide = [600 * data.scale, 400 * data.scale];
        const high = [400 * data.scale, 700 * data.scale];
        const wanted = {};
        for (const [name, size] of [["wide", wide], ["high", high]]) {
            testCase.sizeWindow(size[0], size[1]);
            const fresh = testCase.make();
            fresh.Theme.textScale = data.scale;
            testCase.show(fresh);
            testCase.settle(fresh);
            wanted[name] = testCase.boxes(fresh);
            fresh.reject();
            testCase.close(fresh);
        }
        const dialog = testCase.make();
        dialog.Theme.textScale = data.scale;
        testCase.show(dialog);
        for (const [name, size] of [["wide", wide], ["high", high], ["wide", wide]]) {
            testCase.sizeWindow(size[0], size[1]);
            testCase.settle(dialog);
            const now = testCase.boxes(dialog);
            for (let i = 0; i < now.length; ++i)
                nearBox(now[i], wanted[name][i], name + ", box " + i);
            const help = now[0];
            const date = now[1];
            verify(date.width > 0 && date.height >= dialog.dateItem.font.pixelSize, name + ", the date is there");
            if (name === "wide")
                verify(date.y >= help.y + help.height, "the date below the help");
        }
    }

    function test_turnedWindowKeepsTheText() {
        const dialog = testCase.open({
            initialEntryMode: DatePickerDialog.Input
        });
        testCase.write(dialog, "2/30/2016");
        testCase.tap(dialog.confirmButton);
        const field = dialog.inputField;
        for (const size of [[700, 400], [400, 700]]) {
            testCase.sizeWindow(size[0], size[1]);
            testCase.settle(dialog);
            compare(dialog.inputField, field);
            compare(field.text, "2/30/2016");
            compare(field.errorText, "Invalid format.");
        }
        testCase.write(dialog, "2/29/2016");
        compare(field.errorText, "");
    }

    // OK does not close the dialog with a text that is no date, and the error follows then
    // (date_picker.dart:548-560)
    function test_validates() {
        const dialog = testCase.open({
            initialEntryMode: DatePickerDialog.Input,
            selectableDayPredicate: date => date.getDay() !== 0
        });
        testCase.write(dialog, "1/1/2017");
        compare(dialog.inputField.errorText, "");
        testCase.tap(dialog.confirmButton);
        verify(dialog.opened);
        compare(dialog.inputField.errorText, "Out of range.");
        testCase.write(dialog, "1/");
        compare(dialog.inputField.errorText, "Invalid format.");
        // a Sunday
        testCase.write(dialog, "1/17/2016");
        compare(dialog.inputField.errorText, "Out of range.");
        // in the year 16
        testCase.write(dialog, "1/18/16");
        compare(dialog.inputField.errorText, "Out of range.");
        testCase.write(dialog, "1/18/2016");
        compare(dialog.inputField.errorText, "");
        compare(testCase.told, []);
        testCase.tap(dialog.confirmButton);
        testCase.close(dialog);
        compare(testCase.told, ["accepted 2016-1-18"]);
    }

    function test_okTakesTheFocus_data() {
        return [
            {
                tag: "iOS",
                platform: Theme.IOS,
                stays: true
            },
            {
                tag: "Android",
                platform: Theme.Android,
                stays: true
            },
            {
                tag: "macOS",
                platform: Theme.MacOS,
                stays: false
            }
        ];
    }

    // As a press outside of any field: a finger on a phone leaves the field its focus and so its
    // cursor, and on a desktop it takes it (flutter: widgets/editable_text.dart:6883-6906)
    function test_okTakesTheFocus(data) {
        const dialog = testCase.make({
            initialEntryMode: DatePickerDialog.Input
        });
        dialog.Theme.platform = data.platform;
        testCase.show(dialog);
        verify(dialog.inputField.activeFocus);
        testCase.write(dialog, "2/30/2016");
        const touch = touchEvent(dialog.confirmButton);
        touch.press(0, dialog.confirmButton).commit();
        touch.release(0, dialog.confirmButton).commit();
        compare(dialog.inputField.errorText, "Invalid format.");
        compare(dialog.inputField.activeFocus, data.stays);
        verify(dialog.opened);
    }

    function test_emptyFieldIsNoDate() {
        const dialog = testCase.open({
            initialEntryMode: DatePickerDialog.InputOnly,
            initialDate: undefined
        });
        compare(dialog.inputField.text, "");
        testCase.tap(dialog.confirmButton);
        compare(dialog.inputField.errorText, "Invalid format.");
        verify(dialog.opened);
    }

    // ------------------------------------------------------------ while it closes

    // The second press comes within the 150 ms of the closing: it answers to nothing and reaches what
    // is below, as in tst_dialogmodal.qml, test_secondClickWhileClosing()
    function test_secondPressWhileClosing_data() {
        const rows = [];
        for (const touch of [false, true]) {
            for (const first of ["confirmButton", "cancelButton"]) {
                for (const second of ["confirmButton", "cancelButton", "modeButton"])
                    rows.push({
                        tag: first + ", " + second + (touch ? ", touch" : ", mouse"),
                        first: first,
                        second: second,
                        touch: touch
                    });
            }
        }
        return rows;
    }

    function test_secondPressWhileClosing(data) {
        const below = createTemporaryObject(belowComponent, testCase);
        const dialog = testCase.open();
        const click = place => testCase.pressAt(place, data.touch);
        const places = [testCase.middle(dialog[data.first]), testCase.middle(dialog[data.second])];
        const result = data.first === "confirmButton" ? "accepted 2016-1-15" : "rejected";
        click(places[0]);
        compare(testCase.told, [result]);
        verify(!dialog.opened);
        click(places[1]);
        // still closing when the press came
        verify(dialog.visible);
        compare(testCase.told, [result]);
        compare(dialog.entryMode, DatePickerDialog.Calendar);
        compare(below.presses, 1);

        // opened again while it closes, every button answers
        dialog.open();
        tryCompare(dialog, "opened", true);
        testCase.settle(dialog);
        click(testCase.middle(dialog.modeButton));
        compare(dialog.entryMode, DatePickerDialog.Input);
        testCase.settle(dialog);
        click(testCase.middle(dialog[data.first]));
        compare(testCase.told, [result, "mode " + DatePickerDialog.Input, result]);
        compare(below.presses, 1);
        testCase.close(dialog);
    }

    // Pressed before the dialog closes and let go after it
    function test_heldWhileItCloses_data() {
        return [
            {
                tag: "confirmButton"
            },
            {
                tag: "cancelButton"
            },
            {
                tag: "modeButton"
            }
        ];
    }

    function test_heldWhileItCloses(data) {
        const dialog = testCase.open();
        const button = dialog[data.tag];
        mousePress(button, button.width / 2, button.height / 2);
        dialog.close();
        mouseRelease(button, button.width / 2, button.height / 2);
        verify(dialog.visible);
        compare(testCase.told, []);
        testCase.close(dialog);
        compare(testCase.told, []);
    }

    // Qt takes the focus from a popup that closes, but an app may give it back
    function test_keysWhileItCloses_data() {
        const rows = [];
        for (const name of ["confirmButton", "cancelButton", "modeButton"]) {
            for (const key of [Qt.Key_Space, Qt.Key_Return])
                rows.push({
                    tag: name + (key === Qt.Key_Space ? ", Space" : ", Return"),
                    name: name,
                    key: key
                });
        }
        return rows;
    }

    function test_keysWhileItCloses(data) {
        const dialog = testCase.open();
        dialog.confirmButton.forceActiveFocus(Qt.TabFocusReason);
        keyClick(data.key);
        const accepted = ["accepted 2016-1-15"];
        compare(testCase.told, accepted);
        // again where the first one was
        keyClick(data.key);
        compare(testCase.told, accepted);
        dialog[data.name].forceActiveFocus(Qt.TabFocusReason);
        keyClick(data.key);
        verify(dialog.visible);
        compare(testCase.told, accepted);
        compare(dialog.entryMode, DatePickerDialog.Calendar);
        testCase.close(dialog);
        compare(testCase.told, accepted);

        dialog.open();
        tryCompare(dialog, "opened", true);
        dialog.confirmButton.forceActiveFocus(Qt.TabFocusReason);
        keyClick(data.key);
        compare(testCase.told, accepted.concat(accepted));
        testCase.close(dialog);
    }

    // The choice is what the app has got
    function test_dayWhileItCloses() {
        const dialog = testCase.open();
        const day = dialog.calendarPicker.dayItem(new Date(2016, 0, 20));
        dialog.accept();
        day.forceActiveFocus(Qt.TabFocusReason);
        keyClick(Qt.Key_Space);
        verify(dialog.visible);
        compare(testCase.short(dialog.selectedDate), "2016-1-15");
        testCase.close(dialog);
    }

    function test_returnWhileItCloses_data() {
        return [
            {
                tag: "macOS",
                platform: Theme.MacOS
            },
            {
                tag: "iOS",
                platform: Theme.IOS
            }
        ];
    }

    function test_returnWhileItCloses(data) {
        const dialog = testCase.make({
            initialEntryMode: DatePickerDialog.Input
        });
        dialog.Theme.platform = data.platform;
        testCase.show(dialog);
        testCase.write(dialog, "3/9/2016");
        dialog.close();
        dialog.inputField.forceActiveFocus();
        keyClick(Qt.Key_Return);
        verify(dialog.visible);
        verify(!dialog.cancelButton.activeFocus);
        verify(dialog.inputField.activeFocus);
        compare(testCase.short(dialog.selectedDate), "2016-1-15");
        compare(testCase.told, []);
        testCase.close(dialog);
    }

    // OK of a dialog that is not there: it never was, it has just closed and its contents are still
    // there, or it has been closed for a while
    function test_functionsWhileClosed_data() {
        return [
            {
                tag: "as it is",
                instant: false
            },
            {
                tag: "without a transition",
                instant: true
            }
        ];
    }

    function test_functionsWhileClosed(data) {
        const dialog = testCase.make();
        if (data.instant)
            dialog.exit = null;
        const callAll = () => {
            dialog.confirm();
            dialog.cancel();
            dialog.toggleEntryMode();
        };
        const closings = [];
        callAll();
        compare(testCase.told, []);
        compare(dialog.entryMode, DatePickerDialog.Calendar);
        dialog.closed.connect(() => {
            closings.push(dialog.visible);
            callAll();
        });
        testCase.show(dialog);
        dialog.close();
        testCase.close(dialog);
        compare(closings, [false]);
        compare(testCase.told, []);
        wait(50);
        callAll();
        compare(testCase.told, []);
        compare(dialog.entryMode, DatePickerDialog.Calendar);
    }

    // The app answers a signal of the dialog by closing it, by opening it anew or by doing away with
    // it, once. What goes on then belongs to the opening that was: there is one result, as
    // Navigator.pop() gives it (date_picker.dart:548-566), and the new opening is as every other.
    function test_oneOpening_data() {
        const rows = [];
        const add = (instant, app, what, at, input, counts) => rows.push({
                tag: what + ", " + at + ", the app " + app + (instant ? ", without a transition" : ""),
                instant: instant,
                app: app,
                what: what,
                at: at,
                input: input,
                counts: counts
            });
        for (const instant of [false, true]) {
            for (const what of ["OK", "to the calendar", "Enter"]) {
                add(instant, "closes it", what, "selectedDateChanged", true, [0, 1, 0]);
                add(instant, "opens it anew", what, "selectedDateChanged", true, [0, 0, 0]);
            }
            // a dialog that is to go later is still open: the button does what it does, once
            add(instant, "destroys it", "OK", "selectedDateChanged", true, [1, 0, 0]);
            add(instant, "destroys it", "to the calendar", "selectedDateChanged", true, [0, 0, 1]);
            add(instant, "destroys it", "Enter", "selectedDateChanged", true, [0, 0, 0]);
            add(instant, "opens it anew", "to the calendar", "entryModeChanged", true, [0, 0, 0]);
            add(instant, "opens it anew", "to the field", "entryModeChanged", false, [0, 0, 0]);
            add(instant, "opens it anew", "a wrong text", "errorTextChanged", true, [0, 0, 0]);
        }
        return rows;
    }

    function test_oneOpening(data) {
        const initial = data.input ? DatePickerDialog.Input : DatePickerDialog.Calendar;
        const dialog = testCase.make({
            initialEntryMode: initial
        });
        if (data.instant)
            dialog.exit = null;
        testCase.show(dialog);
        const counts = testCase.countResults(dialog);
        if (data.input)
            testCase.write(dialog, data.what === "a wrong text" ? "x" : "3/9/2016");
        const heard = [];
        const source = data.at === "errorTextChanged" ? dialog.inputField : dialog;
        source[data.at].connect(() => {
            if (heard.push(data.at) > 1)
                return;
            if (data.app === "destroys it") {
                dialog.destroy();
            } else if (data.app === "closes it") {
                dialog.reject();
            } else {
                dialog.close();
                dialog.open();
            }
        });
        if (data.what === "Enter")
            keyClick(Qt.Key_Enter);
        else if (data.what === "OK" || data.what === "a wrong text")
            dialog.confirm();
        else
            dialog.toggleEntryMode();
        verify(heard.length > 0, "the app hears nothing");
        compare(counts, data.counts);
        if (data.app === "destroys it") {
            wait(300);
            compare(counts, data.counts);
            return;
        }
        if (data.app === "closes it") {
            testCase.close(dialog);
            wait(50);
            compare(counts, data.counts);
            return;
        }
        tryCompare(dialog, "opened", true);
        testCase.settle(dialog);
        compare(counts, data.counts);
        verify(dialog.opened);
        compare(dialog.entryMode, initial);
        compare(testCase.short(dialog.selectedDate), "2016-1-15");
        if (data.input) {
            compare(dialog.inputField.text, "01/15/2016");
            // no error before OK
            testCase.write(dialog, "x");
            compare(dialog.inputField.errorText, "");
            testCase.write(dialog, "3/10/2016");
        }
        dialog.confirm();
        compare(counts, [1, 0, 0]);
        testCase.close(dialog);
        compare(testCase.short(dialog.selectedDate), data.input ? "2016-3-10" : "2016-1-15");
    }

    // The date goes back to initialDate as the dialog opens. An app that closes it then does not keep
    // it from opening (Qt 6.11.3: qquickpopup.cpp:792-793), so it has its contents and answers. Without
    // an exit transition it has closed before it opens, is not to be seen and answers nothing.
    function test_closedAsItOpens_data() {
        return [
            {
                tag: "as it is",
                instant: false
            },
            {
                tag: "without a transition",
                instant: true
            }
        ];
    }

    function test_closedAsItOpens(data) {
        const dialog = testCase.open();
        testCase.tap(dialog.calendarPicker.dayItem(new Date(2016, 0, 20)));
        dialog.reject();
        testCase.close(dialog);
        wait(50);
        const counts = testCase.countResults(dialog);
        if (data.instant)
            dialog.exit = null;
        dialog.selectedDateChanged.connect(() => dialog.close());
        dialog.open();
        compare(testCase.short(dialog.selectedDate), "2016-1-15");
        if (data.instant) {
            compare(dialog.calendarPicker, null);
            dialog.confirm();
            dialog.cancel();
            compare(counts, [0, 0, 0]);
            wait(300);
            dialog.close();
            return;
        }
        verify(dialog.calendarPicker !== null, "no contents");
        tryCompare(dialog, "opened", true);
        testCase.settle(dialog);
        testCase.tap(dialog.confirmButton);
        compare(counts, [1, 0, 0]);
        testCase.close(dialog);
    }

    // ------------------------------------------------------------ the keyboard

    // date_picker.dart:609-612: on to Cancel, and nothing is taken. In a wide window the original goes
    // on to the button of the entry modes, which is before the field here.
    function test_returnGoesOn_data() {
        return [
            {
                tag: "Return",
                key: Qt.Key_Return,
                window: [400, 700]
            },
            {
                tag: "Return in a wide window",
                key: Qt.Key_Return,
                window: [700, 400]
            }
        ];
    }

    function test_returnGoesOn(data) {
        testCase.sizeWindow(data.window[0], data.window[1]);
        const dialog = testCase.open({
            initialEntryMode: DatePickerDialog.Input
        });
        verify(dialog.inputField.activeFocus);
        testCase.write(dialog, "3/9/2016");
        keyPress(data.key);
        // held down it does not come to the button, where the original closes the dialog
        // (date_picker.dart:609-612)
        verify(dialog.inputField.activeFocus);
        keyPress(data.key);
        verify(dialog.inputField.activeFocus);
        keyRelease(data.key);
        verify(dialog.cancelButton.activeFocus);
        verify(dialog.cancelButton.visualFocus);
        verify(dialog.opened);
        compare(dialog.dateItem.text, "Fri, Jan 15");
        compare(testCase.told, []);
    }

    // A Return that was pressed elsewhere and comes up in the field is not its own
    function test_returnOfTheButton() {
        const dialog = testCase.open();
        dialog.modeButton.forceActiveFocus(Qt.TabFocusReason);
        keyPress(Qt.Key_Return);
        verify(dialog.inputField);
        dialog.inputField.forceActiveFocus();
        keyRelease(Qt.Key_Return);
        verify(dialog.inputField.activeFocus);
        verify(dialog.opened);
    }

    // The action of an on-screen keyboard takes the date and gives up the focus, without an error.
    // The Enter of the number pad is that action on a desktop too: the source's shortcut has the other
    // key alone (date_picker.dart:609-612), and the platform's text input does the action (flutter
    // 3.47.9, engine: FlutterTextInputPlugin.mm:873-886, windows/text_input_plugin.cc:85-104,
    // linux/fl_text_input_handler.cc:530-541).
    function test_returnOnAPhone_data() {
        return [
            {
                tag: "Android",
                platform: Theme.Android,
                key: Qt.Key_Return
            },
            {
                tag: "iOS",
                platform: Theme.IOS,
                key: Qt.Key_Return
            },
            {
                tag: "Enter on iOS",
                platform: Theme.IOS,
                key: Qt.Key_Enter
            },
            {
                tag: "Enter on macOS",
                platform: Theme.MacOS,
                key: Qt.Key_Enter
            },
            {
                tag: "Enter on Windows",
                platform: Theme.Windows,
                key: Qt.Key_Enter
            },
            {
                tag: "Enter on Linux",
                platform: Theme.Linux,
                key: Qt.Key_Enter
            }
        ];
    }

    function test_returnOnAPhone(data) {
        const dialog = testCase.make({
            initialEntryMode: DatePickerDialog.Input
        });
        dialog.Theme.platform = data.platform;
        testCase.show(dialog);
        testCase.write(dialog, "2/30/2016");
        keyClick(data.key);
        verify(!dialog.inputField.activeFocus);
        verify(!dialog.cancelButton.activeFocus);
        verify(dialog.opened);
        compare(dialog.inputField.errorText, "");
        compare(dialog.inputField.text, "2/30/2016");
        compare(dialog.dateItem.text, "Fri, Jan 15");
        dialog.inputField.forceActiveFocus();
        testCase.write(dialog, "3/9/2016");
        keyClick(data.key);
        verify(!dialog.inputField.activeFocus);
        verify(!dialog.cancelButton.activeFocus);
        verify(dialog.opened);
        compare(dialog.dateItem.text, "Wed, Mar 9");
        // written anew, since the date is another one (input_date_picker_form_field.dart:182-193)
        compare(dialog.inputField.text, "03/09/2016");
        compare(testCase.told, []);
        // The dialog still hears the keys
        keyClick(Qt.Key_Escape);
        testCase.close(dialog);
        compare(testCase.told, ["rejected"]);
    }

    // The button keeps the focus that the keyboard gave it (flutter 3.47.9:
    // widgets/focus_manager.dart:1481)
    function test_modeByTheKeyboard() {
        const dialog = testCase.open();
        dialog.modeButton.forceActiveFocus(Qt.TabFocusReason);
        keyClick(Qt.Key_Space);
        verify(dialog.inputField);
        verify(dialog.modeButton.activeFocus);
        compare(dialog.inputField.selectedText, "01/15/2016");
        keyClick(Qt.Key_Tab);
        verify(dialog.inputField.activeFocus);
    }

    // The field that goes had the focus: the keys stay in the dialog
    function test_focusOfTheFieldThatGoes() {
        const dialog = testCase.open({
            initialEntryMode: DatePickerDialog.Input
        });
        verify(dialog.inputField.activeFocus);
        testCase.tap(dialog.modeButton);
        compare(dialog.inputField, null);
        keyClick(Qt.Key_Tab);
        let at = testCase.Window.activeFocusItem;
        verify(at);
        while (at !== null && at !== dialog.contentItem)
            at = at.parent;
        compare(at, dialog.contentItem, "the focus is in the dialog");
        keyClick(Qt.Key_Escape);
        testCase.close(dialog);
    }

    function test_tabs() {
        const dialog = testCase.open({
            initialEntryMode: DatePickerDialog.Input
        });
        verify(dialog.inputField.activeFocus);
        for (const name of ["cancelButton", "confirmButton", "modeButton", "inputField"]) {
            keyClick(Qt.Key_Tab);
            verify(dialog[name].activeFocus, name);
        }
    }

    // The button of the modes stays before the calendar and the field, which are above it in a wide
    // window and come first in the original
    function test_tabsInAWideWindow_data() {
        return [
            {
                tag: "calendar",
                mode: DatePickerDialog.Calendar
            },
            {
                tag: "field",
                mode: DatePickerDialog.Input
            }
        ];
    }

    function test_tabsInAWideWindow(data) {
        testCase.sizeWindow(700, 400);
        const dialog = testCase.open({
            initialEntryMode: data.mode
        });
        dialog.modeButton.forceActiveFocus(Qt.TabFocusReason);
        keyClick(Qt.Key_Tab);
        if (data.mode === DatePickerDialog.Input) {
            verify(dialog.inputField.activeFocus);
        } else {
            const picker = dialog.calendarPicker;
            verify(picker.modeButton.activeFocus);
            keyClick(Qt.Key_Tab);
            verify(picker.nextButton.activeFocus);
            keyClick(Qt.Key_Tab);
            verify(picker.dayItem(new Date(2016, 0, 15)).activeFocus);
        }
        for (const name of ["cancelButton", "confirmButton", "modeButton"]) {
            keyClick(Qt.Key_Tab);
            verify(dialog[name].activeFocus, name);
        }
    }

    // ------------------------------------------------------------ a dialog that goes

    function test_goes_data() {
        return [
            {
                tag: "in the middle of the flight",
                waits: 60
            },
            {
                tag: "while it opens",
                waits: 30
            },
            {
                tag: "while it closes",
                waits: 30
            }
        ];
    }

    function test_goes(data) {
        const loader = createTemporaryObject(loaderComponent, testCase);
        const dialog = loader.dialog;
        verify(dialog, "the page does not load");
        dialog.open();
        if (data.tag !== "while it opens") {
            tryCompare(dialog, "opened", true);
            if (data.tag === "while it closes")
                dialog.close();
            else
                testCase.tap(dialog.modeButton);
        }
        wait(data.waits);
        loader.active = false;
        // the clocks tick on until the items are deleted
        wait(300);
        compare(loader.item, null);
    }

    // The app does away with the page in the handler of the result
    function test_goesByItsResult_data() {
        return [
            {
                tag: "accepted",
                button: "confirmButton"
            },
            {
                tag: "rejected",
                button: "cancelButton"
            }
        ];
    }

    function test_goesByItsResult(data) {
        const loader = createTemporaryObject(loaderComponent, testCase);
        const dialog = loader.dialog;
        verify(dialog, "the page does not load");
        dialog.open();
        tryCompare(dialog, "opened", true);
        testCase.tap(dialog[data.button]);
        tryCompare(loader, "item", null);
        wait(300);
    }

    // The app does away with the page, or closes the dialog, when it hears of the date or of the mode
    function test_goesByAChange_data() {
        return [
            {
                tag: "OK, the date",
                by: "date",
                input: true,
                does: dialog => dialog.confirm(),
                told: []
            },
            {
                tag: "OK, the date, closed by the app",
                by: "reject",
                input: true,
                does: dialog => dialog.confirm(),
                told: ["rejected"]
            },
            {
                tag: "OK, the date, accepted by the app",
                by: "accept",
                input: true,
                does: dialog => dialog.confirm(),
                told: ["accepted"]
            },
            {
                tag: "OK, the date, closed in a page that stays",
                by: "close",
                input: true,
                does: dialog => dialog.confirm(),
                told: ["rejected"]
            },
            {
                tag: "to the calendar, the date, closed in a page that stays",
                by: "close",
                input: true,
                does: dialog => dialog.toggleEntryMode(),
                told: ["rejected"]
            },
            {
                tag: "to the calendar, the date",
                by: "date",
                input: true,
                does: dialog => dialog.toggleEntryMode(),
                told: []
            },
            {
                tag: "to the calendar, the date, closed by the app",
                by: "reject",
                input: true,
                does: dialog => dialog.toggleEntryMode(),
                told: ["rejected"]
            },
            {
                tag: "to the calendar, the mode",
                by: "mode",
                input: true,
                does: dialog => dialog.toggleEntryMode(),
                told: ["mode"]
            },
            {
                tag: "to the field, the mode",
                by: "mode",
                input: false,
                does: dialog => dialog.toggleEntryMode(),
                told: ["mode"]
            },
            {
                tag: "a day, the date",
                by: "date",
                input: false,
                does: dialog => testCase.tap(dialog.calendarPicker.dayItem(new Date(2016, 0, 20))),
                told: []
            }
        ];
    }

    function test_goesByAChange(data) {
        const loader = createTemporaryObject(loaderComponent, testCase);
        const dialog = loader.dialog;
        verify(dialog, "the page does not load");
        dialog.initialEntryMode = data.input ? DatePickerDialog.Input : DatePickerDialog.Calendar;
        dialog.open();
        tryCompare(dialog, "opened", true);
        testCase.settle(dialog);
        // told ends with the page, these do not
        const counts = testCase.countResults(dialog);
        if (data.input)
            dialog.inputField.text = "3/9/2016";
        loader.by = data.by;
        data.does(dialog);
        compare(loader.told, data.told);
        if (data.by === "close")
            tryCompare(dialog, "visible", false);
        else
            tryCompare(loader, "item", null);
        wait(300);
        compare(loader.told, data.told);
        const closedByTheApp = data.by === "reject" || data.by === "close";
        compare(counts[1], closedByTheApp ? 1 : 0);
        verify(counts[0] <= (data.by === "date" || data.by === "accept" ? 1 : 0), "a second result");
        verify(counts[2] <= (data.by === "date" || data.by === "mode" ? 1 : 0), "a mode after the result");
    }

    // The app does away with the page when it hears of a new picker. In the middle of the making of the contents
    // Qt went on with parts that had no context any more, and crashed.
    function test_goesByAPicker_data() {
        return [
            {
                tag: "the calendar of an opening",
                by: "calendar",
                input: false,
                before: []
            },
            {
                tag: "the field of an opening",
                by: "field",
                input: true,
                before: []
            },
            {
                tag: "the calendar of a second opening",
                by: "calendar",
                input: false,
                before: ["open", "close"]
            },
            {
                tag: "to the calendar",
                by: "calendar",
                input: true,
                before: ["open"]
            },
            {
                tag: "to the field",
                by: "field",
                input: false,
                before: ["open"]
            },
            {
                tag: "to the calendar, the mode",
                by: "entryMode",
                input: true,
                before: ["open"]
            },
            {
                tag: "to the field, the mode",
                by: "entryMode",
                input: false,
                before: ["open"]
            },
            {
                tag: "to the calendar, no field",
                by: "no field",
                input: true,
                before: ["open"]
            },
            {
                tag: "to the field, no calendar",
                by: "no calendar",
                input: false,
                before: ["open"]
            }
        ];
    }

    function test_goesByAPicker(data) {
        const loader = createTemporaryObject(loaderComponent, testCase);
        const dialog = loader.dialog;
        verify(dialog, "the page does not load");
        dialog.initialEntryMode = data.input ? DatePickerDialog.Input : DatePickerDialog.Calendar;
        if (data.before.includes("open")) {
            dialog.open();
            tryCompare(dialog, "opened", true);
        }
        if (data.before.includes("close"))
            dialog.close();
        loader.by = data.by;
        if (dialog.opened)
            dialog.toggleEntryMode();
        else
            dialog.open();
        tryCompare(loader, "item", null);
        wait(300);
    }

    // The app changes the mode back when it hears of the new picker
    function test_backByAPicker() {
        const loader = createTemporaryObject(loaderComponent, testCase, {
            input: true
        });
        const dialog = loader.dialog;
        verify(dialog, "the page does not load");
        dialog.open();
        tryCompare(dialog, "opened", true);
        loader.heard = [];
        loader.by = "back";
        dialog.toggleEntryMode();
        compare(loader.heard, ["calendar", "field", "no calendar"]);
        compare(dialog.entryMode, DatePickerDialog.Input);
        verify(dialog.inputField !== null);
        compare(dialog.calendarPicker, null);
    }

    // A dialog that opens while a Loader makes its page asynchronously: its contents are made so too, after
    // aboutToShow(), and the app hears of the picker then, once
    function test_opensWhileThePageIsMade_data() {
        return [
            {
                tag: "calendar",
                input: false,
                by: "",
                heard: ["about to show", "calendar"]
            },
            {
                tag: "field",
                input: true,
                by: "",
                heard: ["mode 1", "about to show", "field"]
            },
            {
                tag: "calendar, the page goes",
                input: false,
                by: "calendar",
                heard: ["about to show", "calendar"]
            },
            {
                tag: "field, the page goes",
                input: true,
                by: "field",
                heard: ["mode 1", "about to show", "field"]
            },
            {
                tag: "calendar, changed back",
                input: false,
                by: "back",
                heard: []
            },
            {
                tag: "calendar, changed there and back",
                input: false,
                by: "twice",
                heard: []
            },
            {
                tag: "calendar, opened anew",
                input: false,
                by: "anew",
                heard: []
            },
            {
                tag: "calendar, changed before it is there",
                input: false,
                by: "",
                then: "toggleEntryMode",
                heard: ["about to show", "mode 1", "field"]
            }
        ];
    }

    function test_opensWhileThePageIsMade(data) {
        const loader = createTemporaryObject(loaderComponent, testCase, {
            asynchronous: true,
            opens: true,
            input: data.input,
            by: data.by,
            then: data.then ?? ""
        });
        compare(loader.heard, [], "the page is not made asynchronously");
        const last = data.input || data.by === "back" || data.then ? "field" : "calendar";
        // of the calendar once more where the app answered the first one
        const times = data.by === "twice" || data.by === "anew" ? 2 : 1;
        const count = () => loader.heard.filter(what => what === last).length;
        tryVerify(() => count() === times, 5000, "never told");
        wait(300);
        if (data.by === last) {
            verify(!loader.active);
            compare(loader.item, null);
            compare(loader.heard.slice(0, data.heard.length), data.heard);
            return;
        }
        const dialog = loader.dialog;
        verify(loader.item, "the page is never ready");
        tryCompare(dialog, "opened", true);
        verify((last === "field" ? dialog.inputField : dialog.calendarPicker) !== null, "told of one that is gone");
        compare(last === "field" ? dialog.calendarPicker : dialog.inputField, null);
        compare(count(), times);
        if (data.by === "")
            compare(loader.heard, data.heard);
        // from here on as everywhere
        loader.heard = [];
        dialog.toggleEntryMode();
        compare(loader.heard, last === "field" ? ["calendar", "mode 0", "no field"] : ["field", "mode 1", "no calendar"]);
    }

    function test_closesWhileThePageIsMade() {
        const loader = createTemporaryObject(loaderComponent, testCase, {
            asynchronous: true,
            opens: true,
            then: "close"
        });
        compare(loader.heard, [], "the page is not made asynchronously");
        tryVerify(() => loader.item !== null);
        const dialog = loader.dialog;
        tryCompare(dialog, "visible", false);
        tryCompare(dialog, "calendarPicker", null);
        dialog.open();
        tryCompare(dialog, "opened", true);
        verify(dialog.calendarPicker !== null);
    }

    // The app changes the mode itself when it hears of the date that a change takes from the field
    function test_changedAsTheDateIsSaved() {
        const dialog = testCase.open({
            initialEntryMode: DatePickerDialog.Input
        });
        dialog.inputField.text = "3/9/2016";
        dialog.selectedDateChanged.connect(() => {
            if (dialog.entryMode === DatePickerDialog.Input)
                dialog.toggleEntryMode();
        });
        dialog.toggleEntryMode();
        verify(dialog.calendarPicker !== null, "no picker");
        compare(dialog.inputField, null);
        compare(dialog.entryMode, DatePickerDialog.Calendar);
        compare(testCase.short(dialog.selectedDate), "2016-3-9");
    }

    // The app closes the dialog and opens it anew when it hears of something of an opening
    function test_openedAnewAsItOpens_data() {
        return [
            {
                tag: "the date",
                changed: "selectedDateChanged",
                input: false
            },
            {
                tag: "the mode",
                changed: "entryModeChanged",
                input: true
            }
        ];
    }

    function test_openedAnewAsItOpens(data) {
        const dialog = testCase.open();
        testCase.tap(dialog.calendarPicker.dayItem(new Date(2016, 0, 20)));
        dialog.reject();
        testCase.close(dialog);
        wait(50);
        if (data.input)
            dialog.initialEntryMode = DatePickerDialog.Input;
        let times = 0;
        dialog[data.changed].connect(() => {
            if (++times > 1)
                return;
            dialog.close();
            dialog.open();
        });
        dialog.open();
        verify(times > 0, "the app has heard of nothing");
        verify((data.input ? dialog.inputField : dialog.calendarPicker) !== null, "no picker");
        compare(data.input ? dialog.calendarPicker : dialog.inputField, null);
        tryCompare(dialog, "opened", true);
        testCase.settle(dialog);
        verify((data.input ? dialog.inputField : dialog.calendarPicker) !== null, "no picker any more");
    }

    // Of a picker once all of the contents are made, in aboutToShow() already, and of a change as one: the new
    // picker, the mode, no old picker
    function test_tellsOfThePickers_data() {
        return [
            {
                tag: "calendar",
                input: false,
                opening: ["calendar"],
                change: ["field", "mode 1", "no calendar"]
            },
            {
                tag: "field",
                input: true,
                opening: ["mode 1", "field"],
                change: ["calendar", "mode 0", "no field"]
            }
        ];
    }

    function test_tellsOfThePickers(data) {
        const dialog = testCase.make({
            initialEntryMode: data.input ? DatePickerDialog.Input : DatePickerDialog.Calendar
        });
        let heard = [];
        let shown = null;
        // confirmButton is the last of the contents
        const hear = (name, item) => heard.push(item === null ? "no " + name : dialog.confirmButton === null ? name + " of unfinished contents" : name);
        dialog.calendarPickerChanged.connect(() => hear("calendar", dialog.calendarPicker));
        dialog.inputFieldChanged.connect(() => hear("field", dialog.inputField));
        dialog.entryModeChanged.connect(() => heard.push("mode " + dialog.entryMode));
        dialog.aboutToShow.connect(() => shown = data.input ? dialog.inputField : dialog.calendarPicker);
        testCase.show(dialog);
        verify(shown !== null, "no picker in aboutToShow()");
        compare(heard, data.opening);
        heard = [];
        dialog.toggleEntryMode();
        compare(heard, data.change);
    }

    // ------------------------------------------------------------ the field alone

    function makeField(more): InputDatePickerFormField {
        const field = createTemporaryObject(fieldComponent, testCase, more ?? {}) as InputDatePickerFormField;
        verify(field, "the page does not load");
        waitForRendering(field);
        return field;
    }

    function test_fieldAlone() {
        const field = testCase.makeField();
        compare(field.text, "");
        compare(field.labelText, "Enter Date");
        compare(field.placeholderText, "mm/dd/yyyy");
        compare(field.border, TextField.Outline);
        compare(field.errorText, "");
        verify(!field.validate());
        compare(field.errorText, "Invalid format.");
        field.text = "1/5/2016";
        // until it is asked again, without autovalidate
        compare(field.errorText, "Invalid format.");
        verify(field.validate());
        compare(field.errorText, "");
        field.save();
        compare(testCase.told, ["saved 2016-1-5"]);
        // it stands as it was written
        compare(field.text, "1/5/2016");
        field.text = "1/5/2017";
        field.save();
        compare(testCase.told, ["saved 2016-1-5"]);
        verify(!field.validate());
        compare(field.errorText, "Out of range.");
    }

    function test_fieldSubmits() {
        const field = testCase.makeField();
        field.forceActiveFocus();
        field.text = "1/5/2016";
        keyClick(Qt.Key_Return);
        compare(testCase.told, ["submitted 2016-1-5"]);
        field.text = "nothing";
        keyClick(Qt.Key_Return);
        compare(testCase.told, ["submitted 2016-1-5"]);
        compare(field.errorText, "");
    }

    function test_fieldMayBeEmpty() {
        const field = testCase.makeField({
            acceptEmptyDate: true
        });
        verify(field.validate());
        field.save();
        compare(testCase.told, []);
        field.text = " ";
        verify(!field.validate());
    }

    function test_fieldValidatesItself() {
        const field = testCase.makeField({
            autovalidate: true,
            initialDate: new Date(2016, 0, 15)
        });
        compare(field.errorText, "");
        field.text = "1/";
        compare(field.errorText, "Invalid format.");
        field.text = "1/5/2016";
        compare(field.errorText, "");
        field.firstDate = new Date(2016, 0, 6);
        compare(field.errorText, "Out of range.");
        field.firstDate = new Date(2016, 0, 1);
        compare(field.errorText, "");
        field.selectableDayPredicate = date => date.getDate() !== 5;
        compare(field.errorText, "Out of range.");
    }

    // The sum of the first and the last day stays the same here
    function test_fieldAndBothEndsOfTheRange() {
        const field = testCase.makeField({
            autovalidate: true,
            initialDate: new Date(2016, 0, 1)
        });
        compare(field.errorText, "");
        field.firstDate = new Date(2016, 0, 2);
        field.lastDate = new Date(2016, 11, 30);
        compare(field.errorText, "Out of range.");
    }

    function test_fieldAndAnotherDate() {
        const field = testCase.makeField({
            initialDate: new Date(2016, 0, 15)
        });
        compare(field.text, "01/15/2016");
        field.text = "x";
        field.initialDate = new Date(2016, 1, 3);
        compare(field.text, "02/03/2016");
        field.initialDate = undefined;
        compare(field.text, "");
    }

    function test_fieldWithTheFocus() {
        const field = testCase.makeField({
            autofocus: true,
            initialDate: new Date(2016, 0, 15)
        });
        verify(field.focus);
        compare(field.selectedText, "01/15/2016");
    }

    function test_fieldTakesTheLocaleAround() {
        const around = createTemporaryObject(languageComponent, testCase) as QQC.Control;
        verify(around, "the page does not load");
        const field = around.contentItem as InputDatePickerFormField;
        compare(field.text, "15.01.2016");
        compare(field.placeholderText, "dd.mm.yyyy");
        around.locale = Qt.locale("en_US");
        compare(field.text, "01/15/2016");
        compare(field.placeholderText, "mm/dd/yyyy");
    }
}
