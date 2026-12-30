// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): how its date pickers write and read a date
// (material_localizations.dart:863-882, 904-935).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#pragma once

#include <QtQml/qqmlregistration.h>
#include <QtCore/QDateTime>
#include <QtCore/QLocale>
#include <QtCore/QObject>

namespace Material3 {

// The texts of a date in the date pickers, in the words, the order and the digits of a locale.
// Nothing an app uses. A day is its Julian day, as in CalendarDates, and 0 is none.
//
// The compact form is that of the field: Qt's short format of the locale, whose year has two
// digits in many languages (en_US, de_DE), with four for it and two for the day and the month, as
// formatCompactDate() writes them (material_localizations.dart:863-869): 01/05/2026, 05.01.2026.
//
// It is read by the same order and the same signs, and the digits of the locale count as well as
// 0 to 9. As with parseCompactDate() (:904-935) a number may have fewer digits, a month knows its
// days, and a year of two digits is one of the first century. Spaces and marks of the writing
// direction do not count where they stand between the numbers.
//
// The medium form, that of the dialog's title, is the short day of the week, the short month and
// the day (:878-882). Qt has no such format: it is the locale's long one without the year and
// without the words that belong to it.
class CalendarFormat : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    using QObject::QObject;

    Q_INVOKABLE static QString compactText(int day, const QLocale &locale);
    // mm/dd/yyyy (:947) in the order of the locale
    Q_INVOKABLE static QString compactHint(const QLocale &locale);
    // 0 for what is no date. A date that nobody can choose is one, which the range tells.
    Q_INVOKABLE static int readCompact(const QString &text, const QLocale &locale);
    Q_INVOKABLE static QString mediumText(int day, const QLocale &locale);
    // The day of a date an app gives, or that the calendar gave (calendardays.h)
    Q_INVOKABLE static int dayOf(const QDateTime &date);
};

} // namespace Material3
