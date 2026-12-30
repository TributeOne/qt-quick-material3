// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the picker in its TimePickerDialog (time_picker.dart,
// _TimePicker).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The look of Material 3 Expressive is derived from Material's library for
// Jetpack Compose, Compose Material 3 1.5.0
// (https://developer.android.com/jetpack/androidx/releases/compose-material3): the vibrant form of
// its time picker (commonMain/androidx/compose/material3/TimePicker.kt). Copyright 2023 The Android
// Open Source Project. Used under the Apache License, Version 2.0, see THIRD_PARTY_NOTICES.md. The
// Qt integration and all changes are part of this project (BSD-3-Clause, see LICENSE).

import QtQuick
import QtQuick.Templates as T
import Material3

// An hour and a minute to choose from a dial: what the source's TimePickerDialog has in it, an extra
// type of this style (docs/decisions/0015). The source keeps it to itself, as _TimePicker, with a
// note that it could be public (time_picker.dart:2792-2794); here it is, beside CalendarDatePicker,
// for a page or a panel:
//
//     TimePicker {
//         initialTime: ({ hour: 7, minute: 15 })
//         onTimeChanged: time => page.alarm = time
//     }
//
// Short references in this file: T time_picker.dart, G generated/time_picker_defaults_m3.g.dart, ML
// material_localizations.dart, K TimePicker.kt of Compose Material 3 1.5.0.
//
// Time. A time is a value of the type timeOfDay (timeofday.h), with hour, 0 to 23, and minute, and
// has no day and no zone. QML makes one of an object with these two; of a Date it cannot, and gives
// 0:00 without a word, so an app writes ({ hour: date.getHours(), minute: date.getMinutes() }).
//
// initialTime is the time that is chosen at first, the present one by default (assign undefined to
// go back to that; the clock is read when the picker is made and by reset()). It counts when the
// picker is made; reset() begins again with the value it has then and with the hour. As in
// CalendarDatePicker a later change alone does nothing, so that a binding to what timeChanged writes
// makes no circle, where the source takes a new time over (T:2941-2943). A time that is not valid is
// refused with a warning, and the one before stays.
//
// selectedTime, read only, is the chosen time. timeChanged(time) comes with every other time that is
// chosen: by a tap, under a finger that goes around the dial, for every number it passes, by AM and
// PM and by assistive technology. A tap on what is chosen already tells nothing.
//
// Format. How a time is written is the locale's, as in Qt's own controls: locale: Qt.locale("de_DE")
// has 24 hours, "en_US" 12 with AM and PM. It is read from the short time format of the locale: 12 or
// 24 hours, whether the hour has two digits, what stands between the numbers, and whether AM comes
// first; the digits and AM and PM are the locale's too. alwaysUse24HourFormat makes 24 hours of 12,
// with two digits, as MediaQuery.alwaysUse24HourFormat does in the source; false, the default, is the
// locale's own. What of a person's setting is in the format of the system's locale: timeformat.h.
// The source has formats of its own for its languages, which are not always those of Qt
// (docs/known-differences.md).
//
// With 24 hours the dial has two rings, 0 to 11 outside and 12 to 23 inside.
//
// What is done. The dial shows the hours or the minutes, the control of which has the other color. A
// tap on the dial or the end of a drag goes on from the hour to the minutes; a tap on the hour goes
// back. A tap on a minute takes one of the five-minute numbers, a drag every minute. A press counts
// anywhere on the area of the dial, also beside the circle. The rules of the press, those of several
// fingers and of a picker in a Flickable included: timedial.h.
//
// Size. The picker takes the size it is given: in portrait 310 x 420 by itself, in landscape 524 x
// 294, what the source's dialog leaves it (T:2451-2453, less the 48 of its buttons), and the paddings,
// which are 0. With Theme.textScale the source scales the whole dialog, up to 1.1: its height, and in
// landscape its width too, down to a least size (T:2458-2461, 2577-2625, 2718-2727). So the picker has
// 310 x 466.8 or 576.4 x 328.2 from there on, and what lays it out with 48 of buttons below it has the
// source's size and scales nothing itself. landscape says which; it follows the window, as the
// source's MediaQuery does, and an app may set it, by the room the picker has and not by the picker's
// own size, which follows it. In portrait the dial is up to 256 wide and stands in the middle of the
// height that is left, in landscape it takes what is left beside the header of 216. The hour and the
// minute do not follow
// Theme.textScale (T:387-389); AM, PM and the numbers of the dial do up to 2 (T:795, 1510), the line
// above all, helpText, without a limit. It is bodyMedium in onSurface: the source's defaults name
// labelMedium in onSurfaceVariant for it (G:164-168), but as a style by state that nothing resolves
// (T:276-277, 307-308), and so it is drawn as the text around it is.
//
// Nothing has a fill but the controls and the dial: the picker shows what it lies on, which is
// surfaceContainerHigh in the source's dialog.
//
// Right to left the help line and the halves of the landscape form change sides; the hour stays left
// of the minute, and AM and PM where the format has them (T:281-284, 318-320).
//
// Keyboard. The hour, the minute, AM and PM are stops of the Tab key, in the order in which they are
// read; Space, Return and Enter press them. The dial has no focus and there are no arrow keys, as in
// the source (T:1692), whose keyboard chooses a time in the input form. Where AM and PM go away with
// another format, the one of them that has the focus gives it to the number that is being chosen.
//
// For assistive technology the hour and the minute are spin boxes, "Select hours" and "Select
// minutes", whose value goes up and down round and round, the hour within its half of the day
// (T:414-451, 541-560), or is set, as Qt gives it to assistive technology; AM and PM are
// buttons, one of which is selected; the group of all has the time as its name (T:334-341). The dial is nothing that is told (T:3077).
//
// Material 3 Expressive. material_ui has nothing for it; with Theme.styleVariant
// Theme.Material3Expressive the picker has the vibrant form of Compose Material 3, the TimePicker with
// shapes (K:264-298):
// - The hour and the minute are 100 x 120, 132 wide in portrait with 24 hours, with corners of 16 and
//   16 between them, on surfaceContainerLowest; the one being chosen has a border of 2 and its number in
//   primary (K:684-709, 743, 1454-1460, 2459-2514, 3114-3121). They keep this width in the middle of a
//   wider picker and get narrower in a narrower one.
// - AM and PM are two buttons, 56 x 56 with 8 between them, 16 from the numbers, or in landscape 100 x
//   40 with 16 between them, 16 below the numbers; the selected one is primaryContainer with a bold
//   label, the other surfaceContainerLowest. A button is round by its corners, and pressed or selected
//   has a radius of 12, to which a spring takes it (K:1462-1472, 2400-2454, 2560-2654, 2995-3022).
// - The dial is surfaceContainerLowest, up to 256 wide in landscape too, 12 below the numbers or 52
//   beside them (K:688, 1478-1481, 1974-2005). The selector and the numbers go by springs (timedial.h,
//   TimePickerDial.qml).
// - By itself it is 288 wide and 256 high below the numbers, or 524 x 256. A helpText that is empty takes no
//   room, since the original has no such line in its picker.
// Everything else is as with Material 3: what a tap and a drag do (after a tap on an hour Compose waits
// for the selector and 100 ms more before it shows the minutes, in its plain form too, K:1912-1937, so
// that is nothing of Expressive), how the locale writes a time, where Compose always has two digits and
// ":" (K:3057-3063, 3132), the radii of the numbers' rings, which Compose has at 101 and 69 of 256 in
// both forms (K:1939-1957, 4047-4050), the dot between two numbers, the ripple, and what is told.
//
// Parts, for measuring and tests: hourItem and minuteItem, with their box and numberItem; amItem and
// pmItem, with their box and labelItem, that are not visible with 24 hours; helpItem; separatorItem;
// dialItem, with its circleItem, selectorItem, numberItem(index) and chosenNumberItem(index).
//
// Known deviations from the source: on Qt Quick's software renderer the number under the selector
// changes its color as a whole (TimePickerDial.qml). A separator that the source does not know is
// written as the language has it, with room for it.
//
// Not ported: the vibration of a choice (T:2963-2978), since Qt has none; two fingers of a touch pad
// that turn the dial (flutter: gestures/monodrag.dart:440-448); restoration; TimePickerThemeData, as
// for every component of this style. The input form and the dialog are not there yet.
T.Control {
    id: root

    property alias initialTime: timeModel.initialTime
    readonly property alias selectedTime: timeModel.selectedTime
    property alias alwaysUse24HourFormat: timeModel.alwaysUse24HourFormat
    property bool landscape: root.Window.width > root.Window.height
    property string helpText: qsTr("Select time") // ML:998

    signal timeChanged(time: timeOfDay)

    // The parts
    readonly property TimePickerModel model: timeModel
    readonly property TimePickerNumber hourItem: hour
    readonly property TimePickerNumber minuteItem: minute
    readonly property TimePickerPeriodButton amItem: period.amButton
    readonly property TimePickerPeriodButton pmItem: period.pmButton
    readonly property Label helpItem: help
    readonly property Label separatorItem: separator
    readonly property TimePickerDial dialItem: dial

    readonly property bool expressive: root.Theme.styleVariant === Theme.Material3Expressive
    readonly property real numberHeight: root.expressive ? 120 : 80
    readonly property real periodWidth: root.expressive ? 56 : 52
    // Beside the numbers, and from them to what a finger needs of AM and PM below them, 4 or 5 more to the box
    readonly property real periodGap: root.expressive ? 16 : 12
    readonly property real periodRowGap: root.expressive ? 12 : 11
    readonly property real dialGap: root.landscape ? (root.expressive ? 52 : 64) : root.expressive ? 12 : 28
    readonly property real helpSpace: root.expressive ? (root.helpText === "" ? 0 : help.height + 20) : help.height + 12

    // The distances: the 16 that a finger needs above and below AM and PM are taken from the 20
    // below the help line, the 36 above the dial and the 16 between the rows, also where there is no
    // AM and PM (T:257-275, 316, 3059-3073)
    readonly property real rowsTop: root.landscape ? (root.availableHeight - root.rowsHeight + (timeModel.periodFirst ? -1 : 1) * root.rowsInset) / 2 : root.helpSpace
    // The room for a finger at the outer side of AM and PM, which Compose does not count
    readonly property real rowsInset: root.expressive && timeModel.twelveHour ? 4 : 0
    readonly property real rowsHeight: root.landscape ? root.numberHeight + (timeModel.twelveHour ? root.periodRowGap + 48 : 0) : timeModel.twelveHour && !root.expressive ? 96 : root.numberHeight
    readonly property real numbersTop: root.landscape ? root.rowsTop + (timeModel.periodFirst ? 48 + root.periodRowGap : 0) : root.rowsTop + (root.rowsHeight - root.numberHeight) / 2
    readonly property real periodSpace: !root.landscape && timeModel.twelveHour ? root.periodWidth + root.periodGap : 0
    readonly property real numbersLeft: root.rowLeft + (timeModel.periodFirst ? root.periodSpace : 0)
    readonly property real numbersWidth: header.width - root.periodSpace
    // The numbers with AM and PM beside them: all of the width, or in its middle
    readonly property real rowWidth: 2 * root.numberWidth + root.separatorWidth + root.periodSpace
    readonly property real rowLeft: root.expressive ? Math.max(0, (header.width - root.rowWidth) / 2) : 0
    // T:515: 36 for the h of French Canadian, 24 for the source's other ones
    readonly property real separatorWidth: root.expressive ? (timeModel.separator === ":" ? 16 : Math.max(16, Math.ceil(separator.implicitWidth))) : Math.max(timeModel.separator === "h" ? 36 : 24, Math.ceil(separator.implicitWidth))
    readonly property textStyle separatorStyle: root.Theme.textTheme.displayLarge.clampTextScale(1, 1)
    readonly property real numberWidth: Math.max(0, Math.min(root.numberWidthAtMost, (root.numbersWidth - root.separatorWidth) / 2))
    readonly property real numberWidthAtMost: !root.expressive ? Number.POSITIVE_INFINITY : root.landscape || timeModel.twelveHour ? 100 : 132
    readonly property real dialTop: root.rowsTop + root.rowsHeight + root.dialGap

    // The order for the Tab key is that of reading: in portrait from right to left the right one of
    // AM and PM and the numbers comes first, and the minute before the hour
    readonly property bool periodLeads: timeModel.periodFirst !== (root.mirrored && !root.landscape)

    function reset(): void {
        timeModel.reset();
    }

    function setTabOrder(): void {
        const numbers = root.mirrored ? [minute, hour] : [hour, minute];
        const order = root.periodLeads ? [period, ...numbers] : [...numbers, period];
        timeModel.putAfter(order[1], order[0]);
        timeModel.putAfter(order[2], order[1]);
    }

    // The focus of AM and PM goes to the number that is being chosen when they go
    function keepFocus(): void {
        for (const button of [period.amButton, period.pmButton]) {
            if (button.activeFocus)
                (hour.selected ? hour : minute).forceActiveFocus(button.focusReason);
        }
    }

    // T:2577-2625
    readonly property real sizeScale: Math.min(1.1, root.Theme.textScale)

    // Not by dialTop, which follows the height in landscape: a loop while the picker turns
    implicitWidth: root.leftPadding + root.rightPadding + (root.landscape ? (root.expressive ? 524 : Math.max(416, 524 * root.sizeScale)) : root.expressive ? 288 : 310)
    implicitHeight: root.topPadding + root.bottomPadding + (!root.expressive ? Math.max(root.landscape ? 248 : 326, (root.landscape ? 342 : 468) * root.sizeScale) - 48 : root.landscape ? 256 : root.helpSpace + root.rowsHeight + root.dialGap + 256)

    // What is in it is told, not itself
    Accessible.ignored: true

    onMirroredChanged: root.setTabOrder()
    onPeriodLeadsChanged: root.setTabOrder()
    Component.onCompleted: root.setTabOrder()

    TimePickerModel {
        id: timeModel

        locale: root.locale
        onFormatChanged: {
            if (!timeModel.twelveHour)
                root.keepFocus();
        }
        onTimeChosen: time => root.timeChanged(time)
    }

    contentItem: Item {
        Item {
            id: header

            x: root.landscape && root.mirrored ? parent.width - header.width : 0
            width: root.landscape ? 216 : parent.width // T:50
            height: root.landscape ? parent.height : root.rowsTop + root.rowsHeight

            Accessible.role: Accessible.Grouping
            Accessible.name: timeModel.timeText

            Label {
                id: help

                x: root.mirrored ? header.width - help.width : 0
                width: Math.min(help.implicitWidth, header.width)
                horizontalAlignment: root.mirrored && !help.LayoutMirroring.enabled ? Text.AlignRight : Text.AlignLeft
                wrapMode: Text.Wrap
                text: root.helpText
                textFormat: Text.PlainText
                font: help.Theme.textTheme.bodyMedium.font
                lineHeight: help.Theme.textTheme.bodyMedium.pixelLineHeight
            }

            TimePickerNumber {
                id: hour

                model: timeModel
                part: TimePickerModel.Hour
                x: root.numbersLeft
                y: root.numbersTop
                width: root.numberWidth
                height: root.numberHeight
            }

            // T:468-527
            Label {
                id: separator

                Accessible.ignored: true
                x: root.numbersLeft + root.numberWidth + (root.separatorWidth - separator.width) / 2
                // K:3057-3063
                y: root.numbersTop + (root.numberHeight - separator.height) / 2 - (root.expressive ? 4 : 0)
                text: timeModel.separator
                textFormat: Text.PlainText
                font: root.separatorStyle.font
                lineHeight: root.separatorStyle.fontSize
            }

            TimePickerNumber {
                id: minute

                model: timeModel
                part: TimePickerModel.Minute
                x: root.numbersLeft + root.numberWidth + root.separatorWidth
                y: root.numbersTop
                width: root.numberWidth
                height: root.numberHeight
            }

            TimePickerPeriod {
                id: period

                model: timeModel
                landscape: root.landscape
                mirrored: root.mirrored
                visible: timeModel.twelveHour
                x: root.landscape ? 0 : timeModel.periodFirst ? root.rowLeft : root.rowLeft + (root.expressive ? root.rowWidth : header.width) - root.periodWidth
                y: root.landscape && !timeModel.periodFirst ? root.rowsTop + root.numberHeight + root.periodRowGap : root.rowsTop
                width: root.landscape ? header.width : root.periodWidth
            }
        }

        // T:3066-3092, 3094-3137; the dial is 256 at most where it is below (G:119-121)
        TimePickerDial {
            id: dial

            model: timeModel
            x: root.landscape ? (root.mirrored ? parent.width - 216 - root.dialGap - dial.width : 216 + root.dialGap) : (parent.width - dial.width) / 2
            y: root.landscape ? 0 : root.dialTop
            width: Math.max(0, root.landscape ? Math.min(root.expressive ? 256 : Number.POSITIVE_INFINITY, parent.width - 216 - root.dialGap) : Math.min(256, parent.width - 24))
            height: Math.max(0, parent.height - dial.y)
        }
    }
}
