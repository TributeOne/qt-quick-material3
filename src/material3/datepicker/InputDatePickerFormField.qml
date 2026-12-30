// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): its InputDatePickerFormField
// (input_date_picker_form_field.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T
import Material3

// A text field for a date: the source's InputDatePickerFormField
// (input_date_picker_form_field.dart:38), an extra type of this style (docs/decisions/0015), with
// its names:
//
//     InputDatePickerFormField {
//         firstDate: new Date(2020, 0, 1)
//         lastDate: new Date(2030, 11, 31)
//         initialDate: new Date(2026, 0, 5)
//         onDateSubmitted: date => page.day = date
//     }
//
// Short references in this file: I input_date_picker_form_field.dart, L
// material_localizations.dart.
//
// It is a TextField of this style with an outline (I:264-268) and has all of its properties; label,
// hint and error text have their own names here, as in the source: fieldLabelText, fieldHintText,
// errorFormatText for what is no date, and errorInvalidText for a date that cannot be chosen. A date
// is a date of QML of which only the day counts, and firstDate, lastDate and selectableDayPredicate
// are those of CalendarDatePicker, which says more on both.
//
// The text. The field shows initialDate and shows it anew when that is another one (I:182-193). It is
// written in the short form of the locale with two digits for the day and the month and four for the
// year: 01/05/2026 for en_US, 05.01.2026 for de_DE. It is read by the same order and signs, with
// fewer digits too, 1/5/2026, in the digits of the locale or in 0 to 9 (calendarformat.h). A year of
// two digits is one of the first century, as in the source, and so mostly out of range. locale is
// that of the controls around the field, unless an app sets it.
//
// Validation. Qt has no Form, which the source leaves this to, so the field has its three parts:
// validate() says whether the text is a date that can be chosen and shows the error text if not;
// save() gives such a date with dateSaved(date) and does nothing with another text (I:240-251); and
// with autovalidate the error follows every change. acceptEmptyDate lets an empty field pass, which
// gives no date. dateSubmitted(date) comes with Return and Enter, and with the action of an on-screen
// keyboard, for a date that can be chosen; it shows no error, as in the source.
//
// autofocus gives the field the focus of its scope and selects the text when it is made (I:200-206).
//
// Known deviations from the source: it asserts that the dates are in order and that initialDate can
// be chosen (I:69-87), where this field shows what it is given and validate() says that it cannot.
// flutter_localizations writes a date as its language does, German as 5.1.2026
// (flutter_localizations/lib/src/material_localizations.dart:753, 761); here a day and a month have
// two digits in every language, as the source's own texts have them (L:863-869) and as the hint says.
//
// Not ported: calendarDelegate, see CalendarDatePicker, and with it its input formatters, of which
// the Gregorian one has none (date.dart:171); DatePickerThemeData.inputDecorationTheme.
TextField {
    id: root

    property alias firstDate: dates.firstDate
    property alias lastDate: dates.lastDate
    property alias initialDate: dates.initialDate
    property alias selectableDayPredicate: dates.selectableDayPredicate
    property alias locale: language.locale

    property string fieldLabelText: qsTr("Enter Date") // L:959
    property string fieldHintText: CalendarFormat.compactHint(root.locale) // L:947
    property string errorFormatText: qsTr("Invalid format.") // L:974
    property string errorInvalidText: qsTr("Out of range.") // L:980
    property bool acceptEmptyDate: false
    property bool autovalidate: false
    property bool autofocus: false

    signal dateSubmitted(date: date)
    signal dateSaved(date: date)

    // The day that is written when the text is written anew (_selectedDate, I:159)
    property int day: 0
    // The error of the last validate()
    property string foundError: ""

    function validate(): bool {
        root.foundError = root.errorOf(root.text, root.locale, dates.firstDay, dates.lastDay, dates.selectableDayPredicate);
        return root.foundError === "";
    }

    function save(): void {
        const day = root.readDay();
        if (day !== 0)
            root.dateSaved(dates.dateOf(day));
    }

    function submit(): void {
        const day = root.readDay();
        if (day !== 0)
            root.dateSubmitted(dates.dateOf(day));
    }

    // I:227-238. The range is named, since allows() reads it silently.
    function errorOf(text: string, locale: var, first: int, last: int, predicate: var): string {
        if (text === "" && root.acceptEmptyDate)
            return "";
        const day = CalendarFormat.readCompact(text, locale);
        if (day === 0)
            return root.errorFormatText;
        return dates.allows(day, predicate) ? "" : root.errorInvalidText;
    }

    // The day of the text if it can be chosen, else 0 (I:240-247)
    function readDay(): int {
        const day = CalendarFormat.readCompact(root.text, root.locale);
        if (day === 0 || !dates.allows(day, dates.selectableDayPredicate))
            return 0;
        root.day = day;
        return day;
    }

    function writeDay(): void {
        root.text = CalendarFormat.compactText(root.day, root.locale);
    }

    border: TextField.Outline
    labelText: root.fieldLabelText
    placeholderText: root.fieldHintText
    errorText: root.autovalidate ? root.errorOf(root.text, root.locale, dates.firstDay, dates.lastDay, dates.selectableDayPredicate) : root.foundError
    // TextInputType.datetime (I:282)
    inputMethodHints: Qt.ImhDate | Qt.ImhNoAutoUppercase
    focus: root.autofocus

    onAccepted: root.submit()

    Component.onCompleted: {
        root.day = CalendarFormat.dayOf(dates.initialDate);
        root.writeDay();
        if (root.autofocus)
            root.selectAll();
    }

    CalendarDates {
        id: dates

        locale: root.locale
        onInitialDateChanged: {
            root.day = CalendarFormat.dayOf(dates.initialDate);
            root.writeDay();
        }
    }

    // The locale of the controls around the field, which a TextField has none of (Qt 6.11.3)
    T.Control {
        id: language

        // The dates in the other language (I:176-179)
        onLocaleChanged: root.writeDay()
    }
}
