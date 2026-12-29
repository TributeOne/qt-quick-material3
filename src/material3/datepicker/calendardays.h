// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the arithmetic of its date pickers (date.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#pragma once

#include <QtCore/QDate>
#include <QtCore/QDateTime>

namespace Material3 {

// The days and the months of the date pickers, and nothing an app uses.
//
// What an app gives and gets is a date of QML, a moment in time. A QDate would be the plainer type
// of a property, but the engine hands it out as the start of the day in UTC, which is the day
// before west of Greenwich, and reads one back by a rule that takes a local time for another day
// where the two agree (doc.qt.io/qt-6/qtqml-cppintegration-data.html, "QDate and JavaScript
// Date"). So the properties are QDateTime, the type that page advises, and a date goes through
// two doors only: read() takes the day a moment is in local time, and handOut() gives the start of
// the day in local time. In between a day is a QDate or its Julian day, and a month is a number: no
// time of day is added to anything, so no time zone and no day on which the clocks change can move
// a day.
//
// A QDateTime that C++ sets may be in UTC or in a zone of its own. The source takes the day it has
// there (DateUtils.dateOnly(), date.dart:269-271). Here it is the local one, since a date of
// JavaScript knows no zone: the same moment would be another day by the way it came. So the start
// of a day in UTC is the day before west of Greenwich, whichever way it comes.
namespace CalendarDays {

// Not valid where there is none
inline QDate read(const QDateTime &moment)
{
    return moment.toLocalTime().date();
}

// The first moment of the day, which is not midnight where the clocks go forward then. A day that
// a zone has left out, going over the date line, has none: the next one is given.
inline QDateTime handOut(QDate day)
{
    if (!day.isValid())
        return {};
    const QDateTime moment = day.startOfDay();
    return moment.isValid() ? moment : day.addDays(1).startOfDay();
}

// The months are counted through all years
inline int monthOf(QDate day)
{
    return day.year() * 12 + day.month() - 1;
}

inline QDate firstDayOf(int month)
{
    return QDate(month / 12, month % 12 + 1, 1);
}

// How many places are free before the first day of the month (date.dart:373-387)
inline int freePlaces(int month, Qt::DayOfWeek firstDayOfWeek)
{
    return (firstDayOf(month).dayOfWeek() - int(firstDayOfWeek) + 7) % 7;
}

} // namespace CalendarDays

} // namespace Material3
