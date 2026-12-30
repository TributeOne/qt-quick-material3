// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls as QQC
import QtTest
import Material3

// TimePicker at rest: where everything lies, its colors, the formats of the languages, what is
// chosen and told, and the keyboard (time_picker.dart; test/time_picker_test.dart). What a finger
// does on the dial and the way of the selector are in tst_timedial.cpp. "Measured" are rects of the
// original (material_ui 1.14.0), those of tools/golden/reference/time_picker.
TestCase {
    id: testCase

    name: "TimePicker"
    when: windowShown
    width: 700
    height: 700
    visible: true

    readonly property colorScheme light: themed.Theme.colorScheme

    // What the signal of the picker of a test gave
    property list<string> told: []

    Item {
        id: themed

        Theme.brightness: Theme.Light
    }

    Component {
        id: pickerComponent

        TimePicker {
            width: 310
            height: 420
            landscape: false
            locale: Qt.locale("en_US")
            Theme.brightness: Theme.Light
            initialTime: ({
                    hour: 7,
                    minute: 15
                })
            onTimeChanged: time => testCase.told.push(testCase.short(time))
        }
    }

    Component {
        id: expressiveComponent

        TimePicker {
            landscape: false
            locale: Qt.locale("en_US")
            Theme.styleVariant: Theme.Material3Expressive
            initialTime: ({
                    hour: 7,
                    minute: 15
                })
        }
    }

    Component {
        id: loaderComponent

        Loader {
            sourceComponent: expressiveComponent
        }
    }

    Component {
        id: plainComponent

        TimePicker {}
    }

    Component {
        id: windowComponent

        Window {
            property alias picker: inside

            width: 640
            height: 360
            visible: true

            TimePicker {
                id: inside
            }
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

            TimePicker {
                id: inner

                landscape: false
                locale: Qt.locale("en_US")
                initialTime: ({
                        hour: 7,
                        minute: 15
                    })
            }

            QQC.Button {
                id: after
            }
        }
    }

    function short(time: timeOfDay): string {
        return time.hour + ":" + time.minute;
    }

    function init() {
        testCase.told = [];
        failOnWarning(/TypeError|ReferenceError|Binding loop|Unable to|activeFocusOnTab/);
    }

    function make(more): TimePicker {
        const picker = createTemporaryObject(pickerComponent, testCase, more ?? {}) as TimePicker;
        verify(picker);
        waitForRendering(picker);
        return picker;
    }

    function near(item: Item, picker: TimePicker, rect: list<real>, what: string): void {
        const box = item.mapToItem(picker, Qt.rect(0, 0, item.width, item.height));
        fuzzyCompare(box.x, rect[0], 0.02, what + ".x");
        fuzzyCompare(box.y, rect[1], 0.02, what + ".y");
        fuzzyCompare(box.width, rect[2], 0.02, what + ".width");
        fuzzyCompare(box.height, rect[3], 0.02, what + ".height");
    }

    // Of a Text, which keeps its color in 8 bits
    function sameColor(actual: color, expected: color, what: string): void {
        compare(String(actual), String(expected), what);
    }

    function test_layout_data() {
        const landscape = {
            landscape: true,
            width: 524,
            height: 294
        };
        const day = {
            alwaysUse24HourFormat: true
        };
        return [
            {
                tag: "portrait",
                hour: [0, 40, 111, 80],
                minute: [135, 40, 111, 80],
                am: [258, 40, 52, 40],
                pm: [258, 80, 52, 40],
                dial: [27, 160, 256, 256]
            },
            {
                tag: "portrait, 24 hours",
                more: day,
                hour: [0, 32, 143, 80],
                minute: [167, 32, 143, 80],
                dial: [27, 152, 256, 256]
            },
            {
                tag: "landscape",
                more: landscape,
                hour: [0, 77.5, 96, 80],
                minute: [120, 77.5, 96, 80],
                am: [0, 173.5, 108, 38],
                pm: [108, 173.5, 108, 38],
                dial: [280, 25, 244, 244]
            },
            {
                tag: "landscape, 24 hours",
                more: Object.assign({}, landscape, day),
                hour: [0, 107, 96, 80],
                minute: [120, 107, 96, 80],
                dial: [280, 25, 244, 244]
            },
            {
                tag: "narrow",
                more: {
                    width: 240
                },
                hour: [0, 40, 76, 80],
                minute: [100, 40, 76, 80],
                am: [188, 40, 52, 40],
                pm: [188, 80, 52, 40],
                dial: [12, 180, 216, 216]
            },
            // AM comes first
            {
                tag: "a h:mm",
                more: {
                    locale: Qt.locale("ko_KR")
                },
                hour: [64, 40, 111, 80],
                minute: [199, 40, 111, 80],
                am: [0, 40, 52, 40],
                pm: [0, 80, 52, 40],
                dial: [27, 160, 256, 256]
            },
            {
                tag: "a h:mm, landscape",
                more: Object.assign({
                    locale: Qt.locale("ko_KR")
                }, landscape),
                hour: [0, 136.5, 96, 80],
                minute: [120, 136.5, 96, 80],
                am: [0, 82.5, 108, 38],
                pm: [108, 82.5, 108, 38],
                dial: [280, 25, 244, 244]
            }
        ];
    }

    // Measured
    function test_layout(row) {
        const picker = make(row.more);
        near(picker.hourItem.box, picker, row.hour, "hour");
        near(picker.minuteItem.box, picker, row.minute, "minute");
        compare(picker.amItem.visible, row.am !== undefined);
        compare(picker.pmItem.visible, row.pm !== undefined);
        if (row.am) {
            near(picker.amItem.box, picker, row.am, "am");
            near(picker.pmItem.box, picker, row.pm, "pm");
            // a finger has 48 for each (time_picker.dart:803-816, 942-970)
            compare(picker.amItem.height, 48);
            compare(picker.pmItem.height, 48);
        }
        near(picker.dialItem.circleItem, picker, row.dial, "dial");
        compare(picker.helpItem.x, 0);
        compare(picker.helpItem.height, 20);
    }

    // Right to left the hour stays left of the minute, and AM and PM on their side; measured
    function test_mirrored() {
        const picker = make();
        picker.LayoutMirroring.enabled = true;
        near(picker.hourItem.box, picker, [0, 40, 111, 80], "hour");
        near(picker.amItem.box, picker, [258, 40, 52, 40], "am");
        fuzzyCompare(picker.helpItem.x + picker.helpItem.width, 310, 0.02);
        picker.landscape = true;
        picker.width = 524;
        picker.height = 294;
        near(picker.hourItem.box, picker, [308, 77.5, 96, 80], "hour");
        near(picker.minuteItem.box, picker, [428, 77.5, 96, 80], "minute");
        near(picker.amItem.box, picker, [416, 173.5, 108, 38], "am");
        near(picker.pmItem.box, picker, [308, 173.5, 108, 38], "pm");
        near(picker.dialItem.circleItem, picker, [0, 25, 244, 244], "dial");
        fuzzyCompare(picker.helpItem.mapToItem(picker, picker.helpItem.width, 0).x, 524, 0.02);
        // The round corners stay those of the left and of the right one, which are in the middle
        // now (time_picker.dart:704-722)
        compare(picker.amItem.box.topLeftRadius, 8);
        compare(picker.amItem.box.bottomLeftRadius, 8);
        compare(picker.amItem.box.topRightRadius, 0);
        compare(picker.pmItem.box.topRightRadius, 8);
        compare(picker.pmItem.box.bottomRightRadius, 8);
        compare(picker.pmItem.box.topLeftRadius, 0);
    }

    function test_corners() {
        const picker = make();
        compare(picker.hourItem.box.radius, 8);
        const am = picker.amItem.box;
        const pm = picker.pmItem.box;
        compare([am.topLeftRadius, am.topRightRadius, am.bottomLeftRadius, am.bottomRightRadius], [8, 8, 0, 0]);
        compare([pm.topLeftRadius, pm.topRightRadius, pm.bottomLeftRadius, pm.bottomRightRadius], [0, 0, 8, 8]);
        verify(am.outlined);
        verify(!picker.hourItem.box.outlined);
    }

    // The sizes of the source's dialog, scaled up to 1.1 and down to its least ones, less the 48 of its
    // buttons, which are scaled with it (time_picker.dart:2451-2461, 2577-2625, 2718-2727)
    function test_implicitSize() {
        const picker = make();
        for (const [scale, height, width, low] of [[1, 420, 524, 294], [1.05, 443.4, 550.2, 311.1], [1.1, 466.8, 576.4, 328.2], [2, 466.8, 576.4, 328.2], [0.9, 373.2, 471.6, 259.8], [0.5, 278, 416, 200]]) {
            picker.Theme.textScale = scale;
            picker.landscape = false;
            compare(picker.implicitWidth, 310);
            fuzzyCompare(picker.implicitHeight, height, 0.001, "height at " + scale);
            picker.landscape = true;
            fuzzyCompare(picker.implicitWidth, width, 0.001, "width at " + scale);
            fuzzyCompare(picker.implicitHeight, low, 0.001, "height in landscape at " + scale);
        }
        // what is left beside the numbers is the dial's
        picker.Theme.textScale = 2;
        picker.width = picker.implicitWidth;
        picker.height = picker.implicitHeight;
        near(picker.dialItem.circleItem, picker, [280, 15.9, 296.4, 296.4], "dial at 2");
        picker.Theme.textScale = 1;
        picker.padding = 10;
        picker.leftPadding = 30;
        compare(picker.implicitWidth, 564);
        compare(picker.implicitHeight, 314);
        // what is in it has the size it has without them
        picker.width = 564;
        picker.height = 314;
        near(picker.dialItem.circleItem, picker, [310, 35, 244, 244], "dial");
    }

    function test_landscapeFollowsTheWindow() {
        const window = createTemporaryObject(windowComponent, testCase);
        tryCompare(window, "visible", true);
        const picker = window.picker as TimePicker;
        tryCompare(picker, "landscape", true);
        compare(picker.implicitWidth, 524);
        window.width = 400;
        window.height = 600;
        tryCompare(picker, "landscape", false);
        compare(picker.implicitWidth, 310);
        window.width = 600;
        window.height = 400;
        tryCompare(picker, "landscape", true);
    }

    // The hour, the minute and what is between them keep their size, AM and PM and the dial grow up
    // to 2, the help line without a limit (time_picker.dart:387-389, 795, 1510)
    function test_textScale() {
        const picker = make();
        picker.Theme.textScale = 3;
        compare(picker.hourItem.numberItem.font.pixelSize, 57);
        compare(picker.minuteItem.numberItem.font.pixelSize, 57);
        compare(picker.separatorItem.font.pixelSize, 57);
        compare(picker.amItem.labelItem.font.pixelSize, 32);
        compare(picker.dialItem.numberItem(1).font.pixelSize, 32);
        compare(picker.dialItem.chosenNumberItem(1).font.pixelSize, 32);
        compare(picker.helpItem.font.pixelSize, 42);
        // a label that is higher than its box begins at the top of it
        near(picker.amItem.box, picker, [258, 80, 52, 40], "am");
        compare(picker.amItem.labelItem.y, 0);
        compare(picker.amItem.labelItem.height, 40);
        verify(picker.amItem.contentItem.clip);
    }

    function test_colors_data() {
        return [
            {
                tag: "light",
                brightness: Theme.Light
            },
            {
                tag: "dark",
                brightness: Theme.Dark
            }
        ];
    }

    // generated/time_picker_defaults_m3.g.dart:40-50, 75-101, 109-116, 139-146, 177-206, 239-266
    function test_colors(row) {
        const picker = make();
        picker.Theme.brightness = row.brightness;
        const colors = picker.Theme.colorScheme;
        sameColor(picker.hourItem.box.color, colors.primaryContainer, "hour");
        sameColor(picker.hourItem.numberItem.color, colors.onPrimaryContainer, "hour text");
        sameColor(picker.minuteItem.box.color, colors.surfaceContainerHighest, "minute");
        sameColor(picker.minuteItem.numberItem.color, colors.onSurface, "minute text");
        sameColor(picker.separatorItem.color, colors.onSurface, "separator");
        sameColor(picker.helpItem.color, colors.onSurface, "help");
        sameColor(picker.amItem.box.color, colors.tertiaryContainer, "am");
        sameColor(picker.amItem.labelItem.color, colors.onTertiaryContainer, "am text");
        compare(picker.pmItem.box.color.a, 0);
        sameColor(picker.pmItem.labelItem.color, colors.onSurfaceVariant, "pm text");
        const dial = picker.dialItem;
        sameColor(dial.circleItem.color, colors.surfaceContainerHighest, "dial");
        sameColor(dial.selectorItem.color, colors.primary, "selector");
        sameColor(dial.handItem.color, colors.primary, "hand");
        sameColor(dial.dotItem.color, colors.onPrimary, "dot");
        sameColor(dial.numberItem(7).color, colors.onSurface, "number");
        sameColor(dial.chosenNumberItem(7).color, colors.onPrimary, "chosen number");
        picker.minuteItem.click();
        sameColor(picker.hourItem.box.color, colors.surfaceContainerHighest, "hour, not chosen");
        sameColor(picker.minuteItem.box.color, colors.primaryContainer, "minute, chosen");
    }

    function test_layoutExpressive_data() {
        const landscape = {
            landscape: true,
            width: 524,
            height: 256
        };
        const day = {
            alwaysUse24HourFormat: true
        };
        const korean = {
            locale: Qt.locale("ko_KR")
        };
        return [
            {
                tag: "portrait",
                hour: [0, 40, 100, 120],
                minute: [116, 40, 100, 120],
                am: [232, 40, 56, 56],
                pm: [232, 104, 56, 56],
                dial: [16, 172, 256, 256]
            },
            {
                tag: "portrait, 24 hours",
                more: day,
                hour: [4, 40, 132, 120],
                minute: [152, 40, 132, 120],
                dial: [16, 172, 256, 256]
            },
            {
                tag: "wider",
                more: {
                    width: 310
                },
                hour: [11, 40, 100, 120],
                minute: [127, 40, 100, 120],
                am: [243, 40, 56, 56],
                pm: [243, 104, 56, 56],
                dial: [27, 172, 256, 256]
            },
            {
                tag: "narrow",
                more: {
                    width: 240
                },
                hour: [0, 40, 76, 120],
                minute: [92, 40, 76, 120],
                am: [184, 40, 56, 56],
                pm: [184, 104, 56, 56],
                dial: [12, 192, 216, 216]
            },
            {
                tag: "without a help line",
                more: {
                    helpText: "",
                    height: 388
                },
                hour: [0, 0, 100, 120],
                minute: [116, 0, 100, 120],
                am: [232, 0, 56, 56],
                pm: [232, 64, 56, 56],
                dial: [16, 132, 256, 256]
            },
            {
                tag: "landscape",
                more: landscape,
                hour: [0, 40, 100, 120],
                minute: [116, 40, 100, 120],
                am: [0, 176, 100, 40],
                pm: [116, 176, 100, 40],
                dial: [268, 0, 256, 256]
            },
            {
                tag: "landscape, 24 hours",
                more: Object.assign({}, landscape, day),
                hour: [0, 68, 100, 120],
                minute: [116, 68, 100, 120],
                dial: [268, 0, 256, 256]
            },
            {
                tag: "landscape from right to left",
                more: landscape,
                mirrored: true,
                hour: [308, 40, 100, 120],
                minute: [424, 40, 100, 120],
                am: [424, 176, 100, 40],
                pm: [308, 176, 100, 40],
                dial: [0, 0, 256, 256]
            },
            {
                tag: "a h:mm",
                more: korean,
                hour: [72, 40, 100, 120],
                minute: [188, 40, 100, 120],
                am: [0, 40, 56, 56],
                pm: [0, 104, 56, 56],
                dial: [16, 172, 256, 256]
            },
            {
                tag: "a h:mm, landscape",
                more: Object.assign({}, landscape, korean),
                hour: [0, 96, 100, 120],
                minute: [116, 96, 100, 120],
                am: [0, 40, 100, 40],
                pm: [116, 40, 100, 40],
                dial: [268, 0, 256, 256]
            }
        ];
    }

    // compose material3: TimePicker.kt:1454-1481, 1974-2005, 2400-2654
    function test_layoutExpressive(row) {
        const picker = make(Object.assign({
            width: 288,
            height: 428
        }, row.more));
        picker.Theme.styleVariant = Theme.Material3Expressive;
        picker.LayoutMirroring.enabled = row.mirrored === true;
        near(picker.hourItem.box, picker, row.hour, "hour");
        near(picker.minuteItem.box, picker, row.minute, "minute");
        if (row.am) {
            near(picker.amItem.box, picker, row.am, "am");
            near(picker.pmItem.box, picker, row.pm, "pm");
            verify(picker.amItem.height >= 48);
            verify(picker.pmItem.height >= 48);
        }
        near(picker.dialItem.circleItem, picker, row.dial, "dial");
        // 4 above the middle of the numbers (TimePicker.kt:3057-3063)
        const separator = picker.separatorItem.mapToItem(picker, 0, picker.separatorItem.height / 2);
        fuzzyCompare(separator.y, row.hour[1] + 56, 0.02);
    }

    function test_implicitSizeExpressive() {
        const picker = make();
        picker.Theme.styleVariant = Theme.Material3Expressive;
        compare(picker.implicitWidth, 288);
        compare(picker.implicitHeight, 428);
        picker.helpText = "";
        compare(picker.implicitHeight, 388);
        picker.landscape = true;
        compare(picker.implicitWidth, 524);
        compare(picker.implicitHeight, 256);
    }

    function test_cornersWhenMade_data() {
        return [
            {
                tag: "AM"
            },
            {
                tag: "PM",
                hour: 19
            },
            {
                tag: "seen later",
                hidden: true
            },
            {
                tag: "in a Loader",
                loads: true
            }
        ];
    }

    // The button that is selected from the beginning has its corners at once, with no way to them
    // (compose material3: ToggleButton.kt:1699-1720)
    function test_cornersWhenMade(row) {
        const time = {
            hour: row.hour ?? 7,
            minute: 15
        };
        const made = createTemporaryObject(row.loads ? loaderComponent : expressiveComponent, testCase, row.loads ? {} : {
            initialTime: time,
            visible: !row.hidden
        });
        const picker = (row.loads ? (made as Loader).item : made) as TimePicker;
        verify(picker);
        const later = time.hour >= 12;
        for (let i = 0; i < 2; ++i) {
            compare([picker.amItem.selected, picker.pmItem.selected], [!later, later]);
            compare([picker.amItem.roundness, picker.pmItem.roundness], [null, null]);
            compare([picker.amItem.corner, picker.pmItem.corner], later ? [28, 12] : [12, 28]);
            picker.visible = true;
            waitForRendering(picker);
        }
    }

    // compose material3: TimePicker.kt:684-709, 743, 2855-2890, 3005-3010, 3114-3121
    function test_colorsExpressive(row) {
        const picker = make();
        picker.Theme.brightness = row.brightness;
        picker.Theme.styleVariant = Theme.Material3Expressive;
        const colors = picker.Theme.colorScheme;
        const hour = picker.hourItem;
        const minute = picker.minuteItem;
        sameColor(hour.box.color, colors.surfaceContainerLowest, "hour");
        sameColor(hour.numberItem.color, colors.primary, "hour text");
        sameColor(hour.box.outlineColor, colors.primary, "border");
        compare([hour.box.outlined, hour.box.outlineWidth, hour.box.radius], [true, 2, 16]);
        sameColor(minute.box.color, colors.surfaceContainerLowest, "minute");
        sameColor(minute.numberItem.color, colors.onSurface, "minute text");
        compare(minute.box.outlined, false);
        const am = picker.amItem;
        const pm = picker.pmItem;
        sameColor(am.box.color, colors.primaryContainer, "am");
        sameColor(am.labelItem.color, colors.onPrimaryContainer, "am text");
        sameColor(pm.box.color, colors.surfaceContainerLowest, "pm");
        sameColor(pm.labelItem.color, colors.onSurfaceVariant, "pm text");
        compare([am.box.outlined, pm.box.outlined], [false, false]);
        compare([am.labelItem.font.weight, pm.labelItem.font.weight], [700, 500]);
        compare([am.labelItem.font.pixelSize, pm.labelItem.font.pixelSize], [16, 16]);
        compare([am.box.topLeftRadius, am.box.bottomRightRadius, pm.box.topLeftRadius, pm.box.bottomRightRadius], [12, 12, 28, 28]);
        const dial = picker.dialItem;
        sameColor(dial.circleItem.color, colors.surfaceContainerLowest, "dial");
        sameColor(dial.selectorItem.color, colors.primary, "selector");
        sameColor(dial.handItem.color, colors.primary, "hand");
        sameColor(dial.numberItem(7).color, colors.onSurface, "number");
        sameColor(dial.chosenNumberItem(7).color, colors.onPrimary, "chosen number");
        // and back
        picker.Theme.styleVariant = Theme.Material3;
        sameColor(hour.box.color, colors.primaryContainer, "hour of Material 3");
        compare([hour.box.outlined, hour.box.radius, hour.box.height], [false, 8, 80]);
        compare([am.box.outlined, am.box.topLeftRadius, am.box.bottomLeftRadius, am.width], [true, 8, 0, 52]);
        compare(am.labelItem.font.weight, 500);
    }

    function test_colorsExpressive_data() {
        return testCase.test_colors_data();
    }

    // The theme's ink, not the overlays of the defaults (ink_well.dart:1073-1078; theme_data.dart:
    // 563-564, 597-598)
    function test_ink() {
        const picker = make();
        const box = picker.minuteItem.box;
        compare(box.stateLayer.color, Qt.color("#000000"));
        compare(box.stateLayer.hoverOpacity, 0.04);
        compare(box.stateLayer.focusOpacity, 0.12);
        compare(box.pressLayer.color, Qt.color("#66bcbcbc"));
        compare(box.pressLayer.rippleColor, Qt.color("#66c8c8c8"));
        picker.Theme.brightness = Theme.Dark;
        compare(box.stateLayer.color, Qt.color("#ffffff"));
        compare(box.pressLayer.color, Qt.color("#40cccccc"));
        compare(box.pressLayer.rippleColor, Qt.color("#40cccccc"));
    }

    // Qt Quick's software renderer cannot fill a shape with a picture: the number under the
    // selector has the other color as a whole there, and no other one
    function test_chosenNumberWithoutAGraphicsCard() {
        const picker = make();
        const dial = picker.dialItem;
        if (picker.GraphicsInfo.api !== GraphicsInfo.Software) {
            verify(dial.cuts);
            verify(dial.coverItem.visible);
            skip("the window draws with the graphics card");
        }
        verify(!dial.cuts);
        verify(!dial.coverItem.visible);
        for (let i = 0; i < 12; ++i)
            compare(dial.chosenNumberItem(i).visible, i === 7, "number " + i);
        const image = grabImage(picker);
        const label = dial.numberItem(7);
        const place = label.mapToItem(picker, 0, 0);
        // the glyph is there in the color on the selector, and nothing of the plain one
        const ratio = image.width / picker.width;
        let bright = 0;
        let dark = 0;
        for (let y = place.y * ratio; y < (place.y + label.height) * ratio; ++y) {
            for (let x = place.x * ratio; x < (place.x + label.width) * ratio; ++x) {
                const pixel = image.pixel(Math.floor(x), Math.floor(y));
                bright += pixel.hslLightness > 0.9 ? 1 : 0;
                dark += pixel.hslLightness < 0.2 ? 1 : 0;
            }
        }
        verify(bright > 3, "bright pixels: " + bright);
        compare(dark, 0);
        // between two numbers it is the nearer one, and a dot is there
        picker.initialTime = {
            hour: 7,
            minute: 23
        };
        picker.reset();
        picker.minuteItem.click();
        dial.settle();
        compare(dial.coveredNumber, 5);
        verify(dial.chosenNumberItem(5).visible);
        verify(!dial.chosenNumberItem(4).visible);
        verify(dial.dotItem.visible);
    }

    function texts(picker: TimePicker): string {
        return picker.hourItem.text + picker.separatorItem.text + picker.minuteItem.text;
    }

    function test_formats_data() {
        return [
            {
                tag: "en_US",
                time: "7:05",
                twelve: true,
                first: "12",
                second: "1"
            },
            {
                tag: "de_DE",
                time: "19:05",
                twelve: false,
                first: "00",
                second: "1"
            },
            {
                tag: "es_ES",
                time: "19:05",
                twelve: false,
                first: "0",
                second: "1"
            },
            {
                tag: "fi_FI",
                // the source has 07.05 (docs/known-differences.md)
                hour: 7,
                time: "7.05",
                twelve: false,
                first: "0",
                second: "1"
            },
            {
                tag: "fr_CA",
                time: "19h05",
                twelve: false,
                first: "00",
                second: "1"
            },
            // Two that the source has not: AM and PM first with a dot between the numbers, in digits
            // of its own, and twelve hours with two digits
            {
                tag: "as_IN",
                time: "\u09ed.\u09e6\u09eb",
                twelve: true,
                periodFirst: true,
                first: "\u09e7\u09e8",
                second: "\u09e7",
                minutes: ["\u09e6\u09e6", "\u09e6\u09eb"]
            },
            {
                tag: "gu_IN",
                time: "07:05",
                twelve: true,
                first: "12",
                second: "1"
            }
        ];
    }

    // time_picker.dart:1516-1604: the numbers of the dial have no leading 0, but midnight has one
    // where the language writes an hour with it
    function test_formats(row) {
        const picker = make({
            locale: Qt.locale(row.tag),
            initialTime: {
                hour: row.hour ?? 19,
                minute: 5
            }
        });
        compare(texts(picker), row.time);
        compare(picker.amItem.visible, row.twelve);
        compare(picker.numbersLeft, row.periodFirst ? 64 : 0);
        compare(picker.dialItem.numberItem(0).text, row.first);
        compare(picker.dialItem.numberItem(1).text, row.second);
        compare(picker.dialItem.numberItem(23) !== null, !row.twelve);
        picker.minuteItem.click();
        const minutes = row.minutes ?? ["00", "05"];
        compare(picker.dialItem.numberItem(0).text, minutes[0]);
        compare(picker.dialItem.numberItem(1).text, minutes[1]);
        compare(picker.dialItem.numberItem(12), null);
    }

    // The h of French Canadian has 36, the others 24 (time_picker.dart:515); measured
    function test_separator() {
        const picker = make({
            locale: Qt.locale("fr_CA")
        });
        compare(picker.hourItem.width, 137);
        compare(picker.minuteItem.x, 173);
        compare(picker.separatorItem.height, 57);
    }

    // The language and the format may change at any time, the time stays
    function test_otherFormatLater() {
        const picker = make({
            initialTime: {
                hour: 19,
                minute: 5
            }
        });
        compare(texts(picker), "7:05");
        compare(picker.dialItem.selectorDistance, 100);
        picker.alwaysUse24HourFormat = true;
        compare(texts(picker), "19:05");
        verify(!picker.amItem.visible);
        compare(picker.dialItem.selectorDistance, 72);
        picker.alwaysUse24HourFormat = false;
        picker.locale = Qt.locale("ko_KR");
        compare(texts(picker), "7:05");
        compare(picker.amItem.x, 0);
        compare(testCase.told, []);
        compare(testCase.short(picker.selectedTime), "19:5");
    }

    // Digits of the language's own
    function test_digits() {
        const picker = make({
            locale: Qt.locale("ar_EG")
        });
        compare(picker.minuteItem.text, "\u0661\u0665");
        compare(picker.dialItem.numberItem(1).text, "\u0661");
    }

    function test_chosen() {
        const picker = make();
        verify(picker.hourItem.selected);
        verify(picker.amItem.selected);
        mouseClick(picker.minuteItem);
        verify(picker.minuteItem.selected);
        compare(picker.dialItem.numberItem(1).text, "05");
        compare(testCase.told, []);
        // the boxes begin 8 inside of what a finger has
        mouseClick(picker.pmItem, 26, picker.pmItem.height - 2);
        compare(testCase.told, ["19:15"]);
        verify(picker.pmItem.selected);
        mouseClick(picker.pmItem);
        compare(testCase.told, ["19:15"]);
        mouseClick(picker.amItem, 26, 2);
        compare(testCase.told, ["19:15", "7:15"]);
        // a tap gives no focus
        verify(!picker.minuteItem.activeFocus);
        verify(!picker.amItem.activeFocus);
        mouseClick(picker.hourItem);
        verify(picker.hourItem.selected);
    }

    // It is chosen already: nothing changes, by one tap and by two. So it is in the source's mode
    // without an input form, dialOnly, measured there: two taps ask for the form, and that mode stays
    // what it is (time_picker.dart:386, 3013-3021, 2997-3001)
    function test_tapOnTheChosenPart() {
        const picker = make();
        mouseClick(picker.hourItem);
        verify(picker.hourItem.selected);
        mouseDoubleClickSequence(picker.hourItem);
        verify(picker.hourItem.selected);
        verify(!picker.hourItem.activeFocus);
        compare(testCase.told, []);
        compare(testCase.short(picker.selectedTime), "7:15");
    }

    // Without one it is the present time
    function test_initialTime() {
        const before = new Date();
        const picker = createTemporaryObject(plainComponent, testCase) as TimePicker;
        const after = new Date();
        const now = testCase.short(picker.selectedTime);
        verify(now === before.getHours() + ":" + before.getMinutes() || now === after.getHours() + ":" + after.getMinutes());
        compare(testCase.short(picker.initialTime), now);
        verify(picker.selectedTime.valid);
    }

    // It counts when the picker is made and with reset()
    function test_initialTimeLater() {
        const picker = make();
        picker.initialTime = {
            hour: 9,
            minute: 30
        };
        compare(testCase.short(picker.selectedTime), "7:15");
        picker.minuteItem.click();
        picker.reset();
        compare(testCase.short(picker.selectedTime), "9:30");
        verify(picker.hourItem.selected);
        // the selector is there and does not go there
        const place = picker.dialItem.numberPlace(9);
        fuzzyCompare(picker.dialItem.selector.x, place.x, 0.01);
        fuzzyCompare(picker.dialItem.selector.y, place.y, 0.01);
        compare(testCase.told, []);
        // back to the present time
        picker.initialTime = undefined;
        const before = new Date();
        picker.reset();
        const after = new Date();
        const now = testCase.short(picker.selectedTime);
        verify(now === before.getHours() + ":" + before.getMinutes() || now === after.getHours() + ":" + after.getMinutes());
    }

    function test_invalidTime_data() {
        return [
            {
                tag: "24:00",
                time: {
                    hour: 24,
                    minute: 0
                }
            },
            {
                tag: "7:60",
                time: {
                    hour: 7,
                    minute: 60
                }
            },
            {
                tag: "a fraction",
                time: {
                    hour: 7.5,
                    minute: 0
                }
            },
            {
                tag: "no number",
                time: {
                    hour: NaN,
                    minute: 0
                }
            }
        ];
    }

    // Refused with a warning, and the time before stays (time.dart:84-85)
    function test_invalidTime(row) {
        const picker = make();
        ignoreWarning(/initialTime has an hour of 0 to 23/);
        picker.initialTime = row.time;
        compare(testCase.short(picker.initialTime), "7:15");
        picker.reset();
        compare(testCase.short(picker.selectedTime), "7:15");
    }

    // A text is no time: QML does not assign it
    function test_textForATime() {
        const picker = make();
        let refused = false;
        try {
            picker["initialTime"] = "9:30";
        } catch (error) {
            refused = true;
        }
        verify(refused);
        compare(testCase.short(picker.initialTime), "7:15");
    }

    function test_helpText() {
        const picker = make();
        compare(picker.helpItem.text, "Select time");
        picker.helpText = "When should the light come on in the morning, and when should it go out again?";
        // it wraps, and the rest goes down
        compare(picker.helpItem.height, 40);
        compare(picker.hourItem.y, 60);
    }

    // What the source's Tab key does, in the order of reading; measured
    function test_tabOrder_data() {
        return [
            {
                tag: "plain",
                order: ["hour", "minute", "am", "pm"]
            },
            {
                tag: "24 hours",
                more: {
                    alwaysUse24HourFormat: true
                },
                order: ["hour", "minute"]
            },
            {
                tag: "a h:mm",
                more: {
                    locale: Qt.locale("ko_KR")
                },
                order: ["am", "pm", "hour", "minute"]
            },
            {
                tag: "a h:mm, landscape",
                more: {
                    locale: Qt.locale("ko_KR"),
                    landscape: true
                },
                order: ["am", "pm", "hour", "minute"]
            },
            {
                tag: "right to left",
                mirrored: true,
                order: ["am", "pm", "minute", "hour"]
            },
            {
                tag: "right to left, landscape",
                mirrored: true,
                more: {
                    landscape: true
                },
                order: ["minute", "hour", "am", "pm"]
            }
        ];
    }

    function test_tabOrder(row) {
        const column = createTemporaryObject(scopeComponent, testCase);
        const picker = column.picker as TimePicker;
        for (const name in row.more ?? {})
            picker[name] = row.more[name];
        picker.LayoutMirroring.enabled = row.mirrored ?? false;
        waitForRendering(picker);
        const items = {
            hour: picker.hourItem,
            minute: picker.minuteItem,
            am: picker.amItem,
            pm: picker.pmItem
        };
        column.before.forceActiveFocus(Qt.TabFocusReason);
        for (const name of row.order) {
            keyClick(Qt.Key_Tab);
            verify(items[name].activeFocus, name);
            verify(items[name].visualFocus, name);
        }
        keyClick(Qt.Key_Tab);
        verify(column.after.activeFocus);
        keyClick(Qt.Key_Backtab);
        verify(items[row.order[row.order.length - 1]].activeFocus);
    }

    function test_keys_data() {
        return [
            {
                tag: "Space",
                key: Qt.Key_Space
            },
            {
                tag: "Return",
                key: Qt.Key_Return
            },
            {
                tag: "Enter",
                key: Qt.Key_Enter
            }
        ];
    }

    function test_keys(row) {
        const picker = make();
        picker.minuteItem.forceActiveFocus(Qt.TabFocusReason);
        keyClick(row.key);
        verify(picker.minuteItem.selected);
        // the arrow keys choose nothing, as in the source
        for (const key of [Qt.Key_Up, Qt.Key_Down, Qt.Key_Left, Qt.Key_Right])
            keyClick(key);
        compare(testCase.told, []);
        verify(picker.minuteItem.activeFocus);
        picker.pmItem.forceActiveFocus(Qt.TabFocusReason);
        keyClick(row.key);
        compare(testCase.told, ["19:15"]);
    }

    // AM and PM go away with the focus on one of them: it goes to the number that is being chosen,
    // with its ring as it was
    function test_focusOfAmAndPm_data() {
        return [
            {
                tag: "AM, the hour",
                name: "amItem",
                reason: Qt.TabFocusReason,
                ring: true
            },
            {
                tag: "PM, the minute",
                name: "pmItem",
                minute: true,
                reason: Qt.TabFocusReason,
                ring: true
            },
            {
                tag: "without a ring",
                name: "pmItem",
                reason: Qt.OtherFocusReason,
                ring: false
            }
        ];
    }

    function test_focusOfAmAndPm(row) {
        const picker = make();
        if (row.minute)
            picker.minuteItem.click();
        picker[row.name].forceActiveFocus(row.reason);
        compare(picker[row.name].visualFocus, row.ring);
        picker.alwaysUse24HourFormat = true;
        const heir = row.minute ? picker.minuteItem : picker.hourItem;
        verify(heir.activeFocus);
        compare(heir.visualFocus, row.ring);
        // and a focus elsewhere stays where it is
        picker.alwaysUse24HourFormat = false;
        picker.minuteItem.forceActiveFocus(Qt.TabFocusReason);
        picker.alwaysUse24HourFormat = true;
        verify(picker.minuteItem.activeFocus);
    }

    function test_hover() {
        const picker = make();
        mouseMove(picker.minuteItem, 20, 20);
        tryCompare(picker.minuteItem.box.stateLayer, "hovered", true);
        verify(!picker.hourItem.box.stateLayer.hovered);
        mouseMove(picker.pmItem, 20, 20);
        tryCompare(picker.pmItem.box.stateLayer, "hovered", true);
        verify(!picker.minuteItem.box.stateLayer.hovered);
    }

    // Two pickers and what one of them is given do not touch each other
    function test_two() {
        const one = make();
        const other = make();
        one.pmItem.click();
        compare(testCase.short(one.selectedTime), "19:15");
        compare(testCase.short(other.selectedTime), "7:15");
    }
}
