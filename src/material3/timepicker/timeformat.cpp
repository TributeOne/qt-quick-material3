// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages), see timeformat.h.
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#include "timeformat.h"

namespace Material3 {

// Marks of the writing direction, which say nothing between two items of their own
static bool isMark(QChar c)
{
    return c.category() == QChar::Other_Format;
}

// The format of Qt: h and H are the hour, m the minute, AP in either case the half of the day; in
// quotes is text, and two quotes are one (QLocale::toString()). h counts to 12 only where there is
// an AP.
TimeFormat TimeFormat::read(const QString &format)
{
    TimeFormat read;
    int hours = 0;
    bool small = false;
    bool period = false;
    bool minute = false;
    QString separator;
    const auto between = [&](QChar c) {
        if (hours > 0 && !minute && !isMark(c))
            separator += c;
    };
    for (qsizetype i = 0; i < format.size(); ++i) {
        const QChar c = format.at(i);
        if (c == u'\'') {
            if (i + 1 < format.size() && format.at(i + 1) == u'\'') {
                between(c);
                ++i;
                continue;
            }
            for (++i; i < format.size() && format.at(i) != u'\''; ++i)
                between(format.at(i));
        } else if (c == u'h' || c == u'H') {
            ++hours;
            small = c == u'h';
        } else if (c == u'm') {
            minute = true;
        } else if (c == u'a' || c == u'A') {
            period = true;
            read.periodFirst = hours == 0;
            if (i + 1 < format.size() && format.at(i + 1).toLower() == u'p')
                ++i;
        } else {
            between(c);
        }
    }
    read.twelveHour = period && small;
    read.periodFirst = read.periodFirst && read.twelveHour;
    read.twoDigits = hours > 1;
    separator = separator.trimmed();
    if (!separator.isEmpty())
        read.separator = separator;
    return read;
}

TimeFormat TimeFormat::of(const QLocale &locale, bool alwaysUse24HourFormat)
{
    TimeFormat format = read(locale.timeFormat(QLocale::ShortFormat));
    if (alwaysUse24HourFormat && format.twelveHour) {
        format.twelveHour = false;
        format.periodFirst = false;
        format.twoDigits = true;
    }
    return format;
}

QString TimeFormat::numberText(int number, const QLocale &locale, bool twoDigits)
{
    const QString text = locale.toString(number);
    return twoDigits && number < 10 ? locale.zeroDigit() + text : text;
}

QString TimeFormat::hourText(int hour, const QLocale &locale) const
{
    return numberText(twelveHour ? TimeOfDay(hour, 0).hourOfPeriod() : hour, locale, twoDigits);
}

QString TimeFormat::minuteText(int minute, const QLocale &locale)
{
    return numberText(minute, locale, true);
}

} // namespace Material3
