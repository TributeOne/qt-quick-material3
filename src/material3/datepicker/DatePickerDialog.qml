// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): its DatePickerDialog, the header of it and showDatePicker()
// (date_picker.dart). With Material 3 Expressive the change between the calendar and the field is that of
// Compose Material 3 1.5.0 (https://developer.android.com/jetpack/androidx/releases/compose-material3).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License. Copyright 2022 The Android
// Open Source Project. Used under the Apache License, Version 2.0. See THIRD_PARTY_NOTICES.md for both.
// The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T
import Material3

// A dialog to choose a date, from a calendar or by typing it: what the source shows with
// showDatePicker() (date_picker.dart:215), an extra type of this style (docs/decisions/0015), with its
// names:
//
//     DatePickerDialog {
//         id: dialog
//
//         firstDate: new Date(2020, 0, 1)
//         lastDate: new Date(2030, 11, 31)
//         initialDate: page.day
//         onAccepted: {
//             if (!isNaN(selectedDate))
//                 page.day = selectedDate
//         }
//     }
//
//     dialog.open()
//
// Short references in this file: D date_picker.dart, G generated/date_picker_defaults_m3.g.dart, L
// material_localizations.dart, K compose material3 1.5.0: DatePicker.kt.
//
// The result. The source's function gives a Future; a Dialog of Qt has signals: accepted() for the
// button OK, with the date in selectedDate, and rejected() for Cancel, Escape, the back key and a press
// beside the dialog. OK without a chosen date accepts too, with an invalid date in selectedDate: the
// source gives null then, as for Cancel, so an app looks at the date. selectedDate is what is chosen at
// the moment and stays when the dialog has closed, after rejected() too, where it counts for nothing.
// selectedDateChanged comes with every change of it, also as open() begins anew, so the place to read
// the date is onAccepted.
//
// Every open() begins anew: with initialDate, initialEntryMode and initialCalendarMode, and what was
// typed is gone. The contents are made when the dialog opens and go when it has closed. OK, Cancel and
// the button of the entry modes belong to the opening they were pressed in: where the app closes the
// dialog when it hears of the date, or opens it anew, they do no more.
//
// The dates and the predicate, locale, dayDelegate and weekdayDelegate are those of CalendarDatePicker,
// and the texts of the field those of InputDatePickerFormField. helpText is the line above the date, and
// the name of the dialog for assistive technology; cancelText and confirmText name the buttons.
//
// Entry modes. entryMode is DatePickerDialog.Calendar or DatePickerDialog.Input, between which a button
// in the header changes, or CalendarOnly or InputOnly, without that button. datePickerModeChanged(mode)
// comes with such a change by the user alone. On the way to the calendar a text that is a date that can
// be chosen becomes the chosen one, and another text is gone (D:576-579); on the way back the field shows
// the chosen date, selected as a whole. OK with a text that is no such date shows the error and leaves the
// dialog open, and from then on the error follows the text (D:548-560, 573). A window that is turned keeps
// both (D:545-546).
//
// Size (D:46-50, 591-607, 788-795): 360 x 568 with the calendar and 328 x 270 with the field, in a window
// that is wider than high 496 x 346 and 496 x 160, times Theme.textScale up to 3, and never closer than 16
// to the sides of the window and 24 to its upper and lower edge, inside its safe area and above an
// on-screen keyboard (Dialog.qml). From one size to another it takes 200 ms along easeIn; what is in the
// dialog changes at once. An app that sets width or height has a dialog of that size. landscape says which
// layout it is; it follows the window, and an app may set it.
//
// In a room of less than 270 above the paddings the upright layout leaves out the header of the field, or
// the calendar and the buttons and shows its header alone (D:825-845). No phone is that small for the
// calendar, only a desktop window that is narrow and lower than 318. The header of the field goes on a
// small phone too, since an on-screen keyboard takes its room: in 320 x 568 with a keyboard of 300 there
// are 220 left. A field that is higher than the room above the buttons has the height of that room (D:713).
//
// Keyboard. Return in the field goes on to Cancel and takes nothing (D:609-612), when the key is let go:
// held down it would repeat on the button. In a wide window too, where the source goes on to the button of
// the entry modes, see below. The Enter of the number pad is another key, which the source leaves to the
// text input (flutter 3.47.9: widgets/shortcuts.dart:576-581), and that has it do the field's action on
// every desktop: a date that can be chosen is taken, the field gives up the focus and the dialog stays,
// without an error. On iOS and Android both do that, as the key of the on-screen keyboard.
//
// While the dialog closes nothing in it answers to the pointer (flutter 3.47.9: widgets/routes.dart:
// 1223-1225), nor to a key that a button or the field still gets.
//
// On iOS OK and Cancel hide the on-screen keyboard before they close the dialog, which Dialog.qml leaves
// to an app; where Escape or a press beside the dialog closes it, the keyboard goes later, as there.
//
// Material 3 Expressive: material_ui has no difference for it. From Compose Material 3 comes how the
// calendar and the field change places (K:1472-1535, SwitchableDateEntryContent()), by the springs of the
// motion scheme:
// - the calendar goes out 48 upwards and comes back from there; the field comes from below, from as far
//   as the room above the buttons is high, and goes back there. The one that comes lies above;
// - both fade: in by the default effects spring, out by the fast one;
// - the size of the dialog goes by the default spatial spring, as do the two places, so it is a little
//   too small or too large before it rests. What does not fit in it yet is cut off.
// The one that goes keeps its looks, but for those of the focus, and answers nothing any more; one that
// comes back is a new one, where Compose has the same with its state. Mirrored, both stand at the right
// edge, where Compose places them by the left one. A dialog of a size that an app has set keeps it, and the
// two go by that size. The header, the buttons, their places and the sizes at the ends are those of
// Material 3, and so are the 200 ms of a window that is turned: in Compose the header changes at once too,
// and a DatePicker has no other form in a wide window.
//
// Parts, for measuring and tests, null while the dialog is closed or has none: helpItem, dateItem, the two
// lines of the header; dividerItem; modeButton; calendarPicker; inputField; cancelButton; confirmButton.
//
// Known deviations from the source: those of Dialog, CalendarDatePicker and InputDatePickerFormField. A
// hardware keyboard on iOS and Android has the Return of the on-screen one, which Qt does not tell from it;
// in the source it goes on to the next control there too. In the date of the header the languages have the
// order of Qt's long format, without the brackets that some have around the day of the week. The Tab key
// comes to the button of the entry modes first in a wide window too, where it lies at the lower edge;
// in the source it is the next one after the field there, so that Return goes on to it and not to Cancel.
//
// Not ported: calendarDelegate; builder, useRootNavigator, routeSettings, anchorPoint and restorationId,
// which belong to the source's routes; textDirection, which is LayoutMirroring here; insetPadding;
// DatePickerThemeData; the sizes of Material 2.
Dialog {
    id: control

    // DatePickerEntryMode (date.dart:419)
    enum EntryMode {
        Calendar,
        Input,
        CalendarOnly,
        InputOnly
    }

    property alias firstDate: chosen.firstDate
    property alias lastDate: chosen.lastDate
    property alias currentDate: chosen.currentDate
    property alias initialDate: chosen.initialDate
    property alias selectableDayPredicate: chosen.selectableDayPredicate
    readonly property alias selectedDate: chosen.selectedDate

    property int initialEntryMode: DatePickerDialog.Calendar
    readonly property alias entryMode: told.mode
    // CalendarDatePicker.Day or CalendarDatePicker.Year
    property int initialCalendarMode: CalendarDatePicker.Day

    property string helpText: qsTr("Select date") // L:986
    property string cancelText: qsTr("Cancel") // L:1188
    property string confirmText: qsTr("OK") // L:1206
    property string errorFormatText: qsTr("Invalid format.") // L:974
    property string errorInvalidText: qsTr("Out of range.") // L:980
    property string fieldHintText: CalendarFormat.compactHint(control.locale) // L:947
    property string fieldLabelText: qsTr("Enter Date") // L:959
    property int inputMethodHints: Qt.ImhDate | Qt.ImhNoAutoUppercase
    // By their names, as Icon has them (D:749, 762)
    property string switchToInputEntryModeIcon: "edit_outlined"
    property string switchToCalendarEntryModeIcon: "calendar_today"
    property Component dayDelegate: null
    property Component weekdayDelegate: null

    // As CalendarDatePicker.landscape
    property bool landscape: T.Overlay.overlay ? T.Overlay.overlay.width > T.Overlay.overlay.height : false

    signal datePickerModeChanged(mode: int)

    // The parts
    readonly property alias helpItem: parts.help
    readonly property alias dateItem: parts.title
    readonly property alias dividerItem: parts.divider
    readonly property alias modeButton: parts.mode
    // In a change by the button or by toggleEntryMode() the one that goes is null as soon as the app has heard of
    // the new one and of entryMode; an opening tells of entryMode first, and so does a change in a page that
    // is still being made
    readonly property alias calendarPicker: told.calendar
    readonly property alias inputField: told.field
    readonly property alias cancelButton: parts.cancel
    readonly property alias confirmButton: parts.confirm

    // What the button OK does (D:548-560). Nothing in a dialog that is closed or closes.
    function confirm(): void {
        if (!now.open)
            return;
        const opening = now.opening;
        const field = parts.field;
        if (now.input && field !== null) {
            const valid = field.validate();
            // the app has heard of the error, and may have closed the dialog or opened it anew
            if (opening !== now.opening)
                return;
            if (!valid) {
                now.autovalidate = true;
                return;
            }
            field.save();
            // and here of the date
            if (opening !== now.opening)
                return;
        }
        parts.body?.hideKeyboard();
        // and here of the keyboard
        if (opening === now.opening)
            control.accept();
    }

    // What the button Cancel does
    function cancel(): void {
        if (!now.open)
            return;
        const opening = now.opening;
        parts.body?.hideKeyboard();
        // as in confirm()
        if (opening === now.opening)
            control.reject();
    }

    // What the button in the header does (D:569-585)
    function toggleEntryMode(): void {
        if (!now.open)
            return;
        const opening = now.opening;
        if (now.mode === DatePickerDialog.Calendar) {
            now.autovalidate = false;
            told.late = false;
            flight.beginChange();
            now.mode = DatePickerDialog.Input;
            flight.endChange();
        } else if (now.mode === DatePickerDialog.Input) {
            parts.field?.save();
            // as in confirm()
            if (opening !== now.opening)
                return;
            told.late = false;
            flight.beginChange();
            now.mode = DatePickerDialog.Calendar;
            flight.endChange();
        } else {
            return;
        }
        told.tell();
        // the app has heard of entryMode
        if (opening !== now.opening)
            return;
        // Nobody saw it: the contents have no way (datepickerslide.h), and the size has none either. Its spring alone
        // would go below 270, where the header goes. The app has heard of the mode before it hears of the size.
        if (parts.slide !== null && !parts.slide.moving && control.Theme.styleVariant === Theme.Material3Expressive)
            flight.land();
        if (opening === now.opening)
            control.datePickerModeChanged(now.mode);
    }

    title: control.helpText
    header: null
    footer: null
    padding: 0
    topPadding: 0
    bottomPadding: 0
    leftPadding: 0
    rightPadding: 0

    // Dialog keeps 40 to the sides, this one 16 (D:370)
    implicitWidth: now.widthOf(flight.width)

    onAboutToShow: {
        now.shown = true;
        now.open = false;
        session.active = false;
        chosen.readClock();
        chosen.reset();
        now.autovalidate = false;
        now.mode = control.initialEntryMode;
        told.mode = now.mode;
        flight.land();
        // A close() of the app that heard of the date or the mode does not keep the dialog from opening
        // (Qt 6.11.3: qquickpopup.cpp:792-793). Without an exit transition it has closed by now.
        now.open = now.shown;
        told.late = false;
        session.active = now.shown;
        told.tell();
    }
    // The number at the result too, before the app's own handler (Qt 6.11.3: qqmlnotifier.cpp:51-81): when a
    // page goes in that one, nothing here hears of aboutToHide() any more, which comes after it
    // (qquickdialog.cpp:548-558)
    onAccepted: ++now.opening
    onRejected: ++now.opening
    onAboutToHide: {
        ++now.opening;
        now.open = false;
    }
    onClosed: {
        now.shown = false;
        session.active = false;
    }

    CalendarDates {
        id: chosen

        locale: control.locale
    }

    // Not "state", nor "dates" for the one above: in the pickers, a component of their own, a
    // property of theirs with that name comes first
    QtObject {
        id: now

        property int mode: DatePickerDialog.Calendar
        property bool autovalidate: false
        // From aboutToShow() until aboutToHide(). The contents stay longer: while the dialog closes, and
        // for the rest of the turn in which it has closed.
        property bool open: false
        // From aboutToShow() until closed()
        property bool shown: false
        // Another number after every result and every closing, so for every opening. What goes on after a signal of the
        // app compares it: open alone does not tell a dialog that was opened anew.
        property int opening: 0
        readonly property bool input: now.mode === DatePickerDialog.Input || now.mode === DatePickerDialog.InputOnly
        // The largest scale of all of it (D:788-795)
        readonly property real textScale: Math.min(control.Theme.textScale, 3)

        // The dialog's: the attached object of a plain QtObject has none (Qt 6.11.3: qquickoverlay.cpp:872-885)
        readonly property Item overlay: control.T.Overlay.overlay

        // As wide as it can be in the window (D:370)
        readonly property real widest: now.overlay ? Math.max(0, now.overlay.width - 32 - (control.useSafeArea ? now.overlay.SafeArea.margins.left + now.overlay.SafeArea.margins.right : 0)) : Infinity

        // As high as it can be: what Dialog leaves of the window, once it has followed the keyboard
        readonly property real highest: now.overlay ? Math.max(0, now.overlay.height - 48 - (control.useSafeArea ? now.overlay.SafeArea.margins.top : 0) - Math.max(control.useSafeArea ? now.overlay.SafeArea.margins.bottom : 0, ViewInsets.bottom)) : Infinity

        function widthOf(width: real): real {
            return Math.min(now.widest, Math.max(280, width));
        }

        // The size of the dialog with one of its contents (D:46-50, 591-607)
        function sizeWith(input: bool): size {
            const height = control.landscape ? (input ? 160 : 346) : input ? 270 : 568;
            return Qt.size((control.landscape ? 496 : input ? 328 : 360) * now.textScale, height * now.textScale);
        }

        // What is chosen in the contents
        function choose(date: date): void {
            if (now.open)
                chosen.chooseDay(CalendarFormat.dayOf(date));
        }
    }

    // What the app sees of the pickers. In a change by the button or by toggleEntryMode(), once all of it is done:
    // the new one, the mode, and null for the old one, so that a binding that takes the part of the mode always has
    // one; in a page that is still being made the new one comes last. In an opening the mode, and the picker once
    // the contents are made. The dialog does not tell while it makes them: Qt completes them one after the other,
    // and crashes when a handler takes the page away in the middle (Qt 6.11.3: qqmlobjectcreator.cpp:1629-1648). A
    // delegate of the app is made there too, and what it changes in its own Component.onCompleted is told there.
    // And in the middle of a change, while a binding of these is evaluated, Qt would refuse to evaluate it again (a
    // binding loop) for a handler that closes the dialog, opens it or changes it back, and leave the dialog with one
    // half of each.
    QtObject {
        id: told

        property int mode: DatePickerDialog.Calendar
        property CalendarDatePicker calendar: null
        property InputDatePickerFormField field: null
        // The picker of the mode was not there yet: while a Loader makes the page asynchronously, those in it do so
        // too (Qt 6.11.3: qquickloader.cpp:727, qqmlincubator.cpp:24-42). Theirs tell of it when they have it.
        property bool late: false

        // A signal and no function: an app that hears of the date in the middle of a change may take its page
        // away, and the context of that is gone then. A handler does nothing there, a call of a function
        // is an error (Qt 6.11.3: qqmlboundsignal.cpp:165-175, qqmlvmemetaobject.cpp:1307-1312).
        signal tell

        onTell: {
            told.late = (now.input ? parts.field : parts.calendar) === null;
            // After each of the three the app may have changed it again. And only what is different is written: a
            // property for an object tells of the first null that is written into it, though it reads null before
            // (Qt 6.11.3: qqmlvmemetaobject.cpp:496, 1064-1069).
            if (now.input) {
                if (told.field !== parts.field)
                    told.field = parts.field;
            } else if (told.calendar !== parts.calendar) {
                told.calendar = parts.calendar;
            }
            told.mode = now.mode;
            if (now.input) {
                if (told.calendar !== null)
                    told.calendar = null;
            } else if (told.field !== null) {
                told.field = null;
            }
        }
    }

    // They are set by the contents, and are null again when those are gone
    QtObject {
        id: parts

        property DatePickerDialogBody body: null
        property Label help: null
        property Label title: null
        property Item divider: null
        property IconButton mode: null
        property CalendarDatePicker calendar: null
        property InputDatePickerFormField field: null
        property DatePickerSlide slide: null // the calendar's, which moves in every change that is seen
        property TextButton cancel: null
        property TextButton confirm: null
    }

    // The source's AnimatedContainer: from the size there is to the next one (D:809-813)
    DialogSizeMotion {
        id: flight

        // While it has its contents. Not control.visible, which goes by the window too and is still
        // false in a dialog that is opened before its window shows.
        shown: session.active
        target: now.sizeWith(now.input)
    }

    // A Loader has the implicit size of its item
    contentItem: Item {
        implicitWidth: flight.width
        implicitHeight: flight.height

        Loader {
            id: session

            anchors.fill: parent
            active: false
            focus: true
            sourceComponent: bodyComponent
            // An item that went lives until the end of the turn. It is forgotten where its Loader drops it, and only
            // there: that one makes it anew.
            onActiveChanged: {
                if (!session.active) {
                    parts.calendar = null;
                    parts.field = null;
                }
            }
            onLoaded: {
                if (told.late)
                    told.tell();
            }
        }
    }

    Component {
        id: bodyComponent

        DatePickerDialogBody {
            id: body

            closing: !now.open

            readonly property bool mirrored: control.mirrored
            readonly property bool landscape: control.landscape
            readonly property bool changes: now.mode === DatePickerDialog.Calendar || now.mode === DatePickerDialog.Input
            // D:825-845
            readonly property bool roomy: body.finalHeight >= Math.min(flight.target.height, 270)
            readonly property bool showsHeader: body.landscape || body.roomy || !now.input
            readonly property bool showsPicker: body.landscape || body.roomy || now.input

            // Material 3 Expressive: from a change of the contents until they and the size are at rest the
            // header goes by the height at the end, and each content has the room of a dialog at
            // rest with it, since a spring goes beyond its end. That is the size an app has set, or the
            // dialog's own, as far as the window has room for it.
            readonly property bool sliding: calendarSlide.moving || fieldSlide.moving
            property bool changing: false
            // Read when a change begins, and no binding: where Qt cuts a popup at its margins, the size counts as
            // set for as long as it tells of it (Qt 6.11.3: qquickpopuppositioner.cpp:271-282)
            property bool ownWidth: false
            property bool ownHeight: false
            readonly property real finalHeight: body.changing ? body.restWith(now.input).height : body.height

            function restWith(input: bool): size {
                const whole = now.sizeWith(input);
                return Qt.size(body.ownWidth ? body.width : Math.min(body.between(control.T.Overlay.overlay?.width, control.leftMargin, control.rightMargin), now.widthOf(whole.width)), body.ownHeight ? body.height : Math.min(body.between(control.T.Overlay.overlay?.height, control.topMargin, control.bottomMargin), now.highest, whole.height));
            }

            // What the margins of the popup, which it has not by itself, leave of the window
            function between(length: var, before: real, after: real): real {
                return length === undefined ? Infinity : Math.max(0, length - Math.max(0, before) - Math.max(0, after));
            }

            function roomWith(input: bool): size {
                if (!body.changing)
                    return Qt.size(body.pickerWidth, body.pickerHeight);
                const rest = body.restWith(input);
                return Qt.size(Math.max(0, rest.width - (body.landscape ? 152 : 0)), Math.max(0, rest.height - body.pickerY - body.actionsHeight));
            }

            // The slides and the size do not rest at the same moment
            function rest(): void {
                if (body.sliding) {
                    body.ownWidth = body.hasOwnWidth(control.contentItem.parent);
                    body.ownHeight = body.hasOwnHeight(control.contentItem.parent);
                    body.changing = true;
                } else if (!flight.moving || body.Theme.styleVariant !== Theme.Material3Expressive) {
                    // with Material 3 also where a change of that level has ended the slides
                    body.changing = false;
                }
            }

            // The header (D:985-1032)
            readonly property real titleScale: Math.min(now.textScale, body.changes ? 1.4 : 1.6)
            readonly property real helpScale: Math.min(body.titleScale, body.landscape ? 1.4 : 1.6)
            readonly property textStyle headline: now.input && body.landscape ? body.Theme.textTheme.headlineSmall : body.Theme.textTheme.headlineLarge // D:625-639, G:61
            readonly property textStyle titleStyle: body.headline.clampTextScale(body.titleScale)
            readonly property textStyle helpStyle: body.Theme.textTheme.labelLarge.clampTextScale(body.helpScale) // G:64
            readonly property color headerColor: body.Theme.colorScheme.onSurfaceVariant // G:58
            // 120, or more from a scale of 1.3 on (D:1030-1032, 1039)
            readonly property real headerHeight: body.showsHeader ? 120 * (body.titleScale > 1.3 ? body.titleScale - 0.2 : 1) : 0
            // The date and the button in one row, 12 above the lower edge or 38 below the help text
            // (D:1043-1057)
            readonly property real rowHeight: Math.max(title.height, body.changes ? mode.height : 0)
            readonly property real rowY: 16 + help.height + Math.max(0, Math.min(38, body.headerHeight - 28 - help.height - body.rowHeight))

            readonly property real pickerX: body.landscape && !body.mirrored ? 152 : 0
            readonly property real pickerY: body.landscape ? 0 : body.headerHeight
            readonly property real pickerWidth: Math.max(0, body.width - (body.landscape ? 152 : 0))
            // D:650
            readonly property real actionsHeight: Math.max(52, bar.height)
            readonly property real pickerHeight: Math.max(0, body.height - body.pickerY - body.actionsHeight)

            // From the start edge of a box to its left one
            function directed(start: real, width: real, inside: real): real {
                return body.mirrored ? inside - start - width : start;
            }

            clip: true // D:808
            Theme.textScale: now.textScale
            onSlidingChanged: body.rest()

            Component.onCompleted: {
                parts.body = body;
                parts.help = help;
                parts.title = title;
                parts.divider = divider;
                parts.mode = mode;
                parts.slide = calendarSlide;
                parts.cancel = cancel;
                parts.confirm = confirm;
            }

            Label {
                id: help

                readonly property real start: body.landscape ? 16 : 24 // D:1043, 1075
                readonly property real room: Math.max(0, body.landscape ? 152 - 32 : body.width - 36)

                x: body.directed(help.start, help.width, body.width)
                y: 16 // D:1047, 1073
                width: Math.min(help.implicitWidth, help.room)
                visible: body.showsHeader
                // the dialog has it as its name
                Accessible.ignored: true
                text: control.helpText
                textFormat: Text.PlainText
                elide: Text.ElideRight // D:1006-1007
                font: body.helpStyle.font
                lineHeight: body.helpStyle.pixelLineHeight
                color: body.headerColor
            }

            Label {
                id: title

                // The size of the letters without the limit of the header (D:999-1000, 1021-1025)
                readonly property real fullSize: body.headline.font.pixelSize
                readonly property real start: body.landscape ? 16 : 24
                readonly property real room: Math.max(0, body.landscape ? 152 - 32 : body.width - 36 - (body.changes ? mode.width : 0))

                x: body.directed(title.start, title.width, body.width)
                // Beneath the help text, where it is beside the picker (D:1078)
                readonly property real below: 32 + help.height

                y: body.landscape ? title.below : body.rowY + (body.rowHeight - title.height) / 2
                // Beside the picker it takes the room down to the button (D:1078, an Expanded). Not by its
                // own implicit size, which follows its height where the text is cut, nor by y, which
                // goes by the height below the picker: both would be a loop in a window that turns.
                width: lines.width
                height: body.landscape ? Math.max(lines.implicitHeight, body.height - (body.changes ? 6 + mode.height : 0) - title.below) : lines.implicitHeight
                visible: body.showsHeader
                text: CalendarFormat.mediumText(chosen.selectedDay, control.locale)
                textFormat: Text.PlainText
                wrapMode: Text.Wrap
                maximumLineCount: body.landscape ? (title.fullSize > 40 ? 3 : 2) : title.fullSize > 70 ? 2 : 1
                elide: Text.ElideRight
                horizontalAlignment: body.mirrored && !title.LayoutMirroring.enabled ? Text.AlignRight : Text.AlignLeft
                font: body.titleStyle.font
                lineHeight: body.titleStyle.pixelLineHeight
                color: body.headerColor
            }

            // The date again, for its size: in one line, and in the lines it has
            Label {
                id: line

                visible: false
                Accessible.ignored: true
                text: title.text
                textFormat: Text.PlainText
                font: title.font
                lineHeight: title.lineHeight
            }

            Label {
                id: lines

                visible: false
                Accessible.ignored: true
                text: title.text
                textFormat: Text.PlainText
                font: title.font
                lineHeight: title.lineHeight
                width: body.landscape ? Math.min(line.implicitWidth, title.room) : title.room
                wrapMode: title.wrapMode
                maximumLineCount: title.maximumLineCount
                elide: Text.ElideRight
            }

            IconButton {
                id: mode

                // D:1043, 1050-1056 and, at the lower edge, 1085-1093
                x: body.landscape ? body.directed(8, mode.width, body.width) : body.directed(body.width - 12 - mode.width, mode.width, body.width)
                y: body.landscape ? body.height - 6 - mode.height : body.rowY + (body.rowHeight - mode.height) / 2
                visible: body.showsHeader && body.changes
                enabled: body.changes
                icon.name: now.input ? control.switchToCalendarEntryModeIcon : control.switchToInputEntryModeIcon
                color: body.headerColor
                text: now.input ? qsTr("Switch to calendar") : qsTr("Switch to input") // L:992, 995
                tooltip: mode.text
                onClicked: control.toggleEntryMode()
            }

            // Its room is none (D:843, 854). The line across is the border below it and lies above that place,
            // the upright one the border at the left, and lies right of it, mirrored too (divider.dart)
            Rectangle {
                id: divider

                x: body.landscape ? body.directed(152, 0, body.width) : 0
                y: body.landscape ? 0 : body.headerHeight - 1
                width: body.landscape ? 1 : body.width
                height: body.landscape ? body.height : 1
                color: body.Theme.colorScheme.outlineVariant // generated/divider_defaults_m3.g.dart:17
                Accessible.role: Accessible.Separator
            }

            Connections {
                target: flight

                function onMovingChanged(): void {
                    body.rest();
                }
            }

            // The two pickers: the one that is not shown is gone, and new when it comes back. With
            // Material 3 Expressive it goes after its way out, and answers nothing on it
            // (datepickerslide.h).
            DatePickerSlide {
                id: calendarSlide

                content: month
                shown: !now.input
            }

            DatePickerSlide {
                id: fieldSlide

                content: entry
                shown: now.input
            }

            Item {
                id: pickers

                x: body.pickerX
                y: body.pickerY
                width: body.pickerWidth
                height: body.pickerHeight
                visible: body.showsPicker
                clip: body.changing // K:1530-1535

                Loader {
                    id: month

                    readonly property size room: body.roomWith(false)

                    x: body.mirrored ? pickers.width - month.room.width : 0
                    y: -48 * calendarSlide.away // K:1487, 1516, 1523
                    z: calendarSlide.shown ? 1 : 0
                    width: month.room.width
                    height: Math.min(month.room.height, (item as CalendarDatePicker)?.implicitHeight ?? 0)
                    opacity: calendarSlide.opacity
                    layer.enabled: month.opacity > 0 && month.opacity < 1
                    active: calendarSlide.there
                    onActiveChanged: {
                        if (!month.active)
                            parts.calendar = null;
                    }
                    // before the contents are ready their Loader tells
                    onLoaded: {
                        if (told.late && session.status === Loader.Ready)
                            told.tell();
                    }

                    sourceComponent: CalendarDatePicker {
                        id: calendar

                        locale: control.locale
                        landscape: control.landscape
                        firstDate: chosen.dateOf(chosen.firstDay)
                        lastDate: chosen.dateOf(chosen.lastDay)
                        currentDate: chosen.currentDate
                        initialDate: chosen.selectedDate
                        initialCalendarMode: control.initialCalendarMode
                        selectableDayPredicate: chosen.selectableDayPredicate
                        dayDelegate: control.dayDelegate
                        weekdayDelegate: control.weekdayDelegate
                        onDateChanged: date => {
                            if (calendarSlide.shown)
                                now.choose(date);
                        }
                        Component.onCompleted: parts.calendar = calendar
                    }
                }

                // The field with what lies beyond its edges, the label and the outline: it fades as one
                // picture, and a layer is drawn into the bounds of the item it is of, whatever its
                // sourceRect is (Qt 6.11.3: qquickitem.cpp, QQuickItemLayer::updateGeometry())
                Item {
                    id: sheet

                    readonly property size room: body.roomWith(true)

                    x: body.mirrored ? pickers.width - sheet.room.width : 0
                    y: Math.max(0, (sheet.room.height - entry.height) / 2) + fieldSlide.away * sheet.room.height - entry.y // D:711, K:1510-1511, 1527
                    z: fieldSlide.shown ? 1 : 0
                    width: sheet.room.width
                    height: entry.height + 2 * entry.y
                    opacity: fieldSlide.opacity
                    layer.enabled: sheet.opacity > 0 && sheet.opacity < 1

                    Loader {
                        id: entry

                        x: 24 // D:707
                        y: 24
                        width: Math.max(0, sheet.room.width - 48)
                        height: Math.min(sheet.room.height, (item as InputDatePickerFormField)?.implicitHeight ?? 0) // D:713
                        active: fieldSlide.there
                        Theme.textScale: Math.min(now.textScale, 2) // D:714-715
                        onActiveChanged: {
                            if (!entry.active)
                                parts.field = null;
                        }
                        onLoaded: {
                            if (told.late && session.status === Loader.Ready)
                                told.tell();
                        }

                        sourceComponent: InputDatePickerFormField {
                            id: field

                            // Return was pressed here and has not come up yet
                            property bool leaving: false

                            // The key that goes on, or the action of the text input (D:721), which ends the
                            // composing and gives up the focus (flutter 3.47.9: widgets/editable_text.dart:
                            // 3914-3947). The desktops too have it for the Enter of the number pad (flutter
                            // 3.47.9, engine: FlutterTextInputPlugin.mm:873-886, windows/text_input_plugin.cc:
                            // 85-104, linux/fl_text_input_handler.cc:530-541).
                            function answer(event: KeyEvent): void {
                                event.accepted = true;
                                if (event.isAutoRepeat || !now.open)
                                    return;
                                const platform = field.Theme.platform;
                                if (event.key === Qt.Key_Return && platform !== Theme.IOS && platform !== Theme.Android) {
                                    field.leaving = true;
                                    return;
                                }
                                const opening = now.opening;
                                // Qt's own Return does so before accepted() (Qt 6.11.3: qquicktextinput.cpp,
                                // processKeyEvent()), and this one comes before it
                                ComposedText.commit();
                                // the app has heard of the text
                                if (opening !== now.opening)
                                    return;
                                field.submit();
                                field.focus = false;
                            }

                            locale: control.locale
                            firstDate: chosen.dateOf(chosen.firstDay)
                            lastDate: chosen.dateOf(chosen.lastDay)
                            initialDate: chosen.selectedDate
                            selectableDayPredicate: chosen.selectableDayPredicate
                            errorFormatText: control.errorFormatText
                            errorInvalidText: control.errorInvalidText
                            fieldHintText: control.fieldHintText
                            fieldLabelText: control.fieldLabelText
                            inputMethodHints: control.inputMethodHints
                            autovalidate: now.autovalidate
                            onDateSubmitted: date => {
                                if (fieldSlide.shown)
                                    now.choose(date);
                            }
                            onDateSaved: date => now.choose(date)
                            onActiveFocusChanged: field.leaving = false
                            Keys.onReturnPressed: event => field.answer(event)
                            Keys.onEnterPressed: event => field.answer(event)
                            Keys.onReleased: event => {
                                if (!field.leaving || event.isAutoRepeat || event.key !== Qt.Key_Return)
                                    return;
                                event.accepted = true;
                                if (!now.open)
                                    return;
                                cancel.forceActiveFocus(Qt.TabFocusReason);
                            }
                            Component.onCompleted: {
                                parts.field = field;
                                field.selectAll();
                                // A button that has the focus keeps it, as with the source's autofocus
                                // (flutter 3.47.9: widgets/focus_manager.dart:1481)
                                if (!mode.activeFocus) {
                                    entry.focus = true;
                                    field.focus = true;
                                }
                            }
                        }
                    }
                }
            }

            OverflowBarLayout {
                id: bar

                // D:649-683
                x: body.pickerX + body.directed(body.pickerWidth - 8 - bar.width, bar.width, body.pickerWidth)
                y: body.height - body.actionsHeight + (body.actionsHeight - bar.height) / 2
                width: Math.min(bar.implicitWidth, Math.max(0, body.pickerWidth - 16))
                height: bar.implicitHeight
                spacing: 8 // D:658
                mirrored: body.mirrored
                visible: body.showsPicker
                Theme.textScale: Math.min(now.textScale, body.landscape ? 1.6 : 3) // D:652

                TextButton {
                    id: cancel

                    text: control.cancelText
                    onClicked: control.cancel()
                }

                TextButton {
                    id: confirm

                    text: control.confirmText
                    onClicked: control.confirm()
                }
            }
        }
    }
}
