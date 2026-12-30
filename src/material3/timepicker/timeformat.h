// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): its TimeOfDayFormat and HourFormat (time.dart) and what
// its MaterialLocalizations write of a time (material_localizations.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#pragma once

#include "timeofday.h"

#include <QtCore/QLocale>
#include <QtCore/QString>

namespace Material3 {

// How a language writes a time, as far as a TimePicker needs it, and nothing an app uses: the
// source's TimeOfDayFormat (time.dart), read from the short time format of a QLocale.
//
// The source has a list of its own with one of six formats for a language; an app of Qt has the
// format of the QLocale everywhere else, so the picker follows that one.
//
// A person's setting. The format of a language, QLocale("de_DE"), is that of Qt's own data and knows
// none. For that of the system, QLocale::system() and with it Qt.locale() of QML where no other
// default was set, Qt asks the platform: on macOS and iOS CFDateFormatter for the short style (Qt
// 6.11.3, qtbase: src/corelib/text/qlocale_mac.mm:466-472), on Android java.text.DateFormat
// (src/corelib/text/qlocale_android.cpp:101-107). What of a person's
// setting for 24 hours is in that was read there and not measured.
struct TimeFormat
{
    // The hours of a half of the day, with AM and PM
    bool twelveHour = false;
    // They come before the time (TimeOfDayFormat.a_space_h_colon_mm)
    bool periodFirst = false;
    // The hour always has two digits
    bool twoDigits = false;
    // Between the hour and the minute, without the spaces around it
    QString separator = QStringLiteral(":");

    static TimeFormat read(const QString &format);
    // With alwaysUse24HourFormat a language of 12 hours has 24, with two digits (flutter 3.47.9:
    // flutter_localizations/lib/src/material_localizations.dart:709-720)
    static TimeFormat of(const QLocale &locale, bool alwaysUse24HourFormat);

    // formatHour(), formatMinute() (material_localizations.dart:826-857; flutter 3.47.9:
    // flutter_localizations/lib/src/material_localizations.dart:130-145)
    QString hourText(int hour, const QLocale &locale) const;
    static QString minuteText(int minute, const QLocale &locale);
    // A number in the digits of the language
    static QString numberText(int number, const QLocale &locale, bool twoDigits = false);
};

} // namespace Material3
