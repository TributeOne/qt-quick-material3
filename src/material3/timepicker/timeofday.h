// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): its TimeOfDay (time.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#pragma once

#include <QtQml/qqmlregistration.h>
#include <QtCore/QObject>
#include <QtCore/QTime>

namespace Material3 {

// A time of the day as a clock shows it, without a day and a time zone: the source's TimeOfDay
// (time.dart:54), a value. In QML it is made of its two numbers, and one that is left out is 0:
//
//     initialTime: ({ hour: 7, minute: 15 })
//
// hour is 0 to 23, minute 0 to 59, both whole. The source asserts that (time.dart:84-85); here a
// number outside of it, a fraction or what is no number (NaN) makes the value one that is not
// valid, and the number reads -1. TimePicker does not take such a one.
//
// "Left out" is also a number that is undefined, ({ hour: undefined }): QML hands neither on (Qt
// 6.11.3: qqmlglobal.cpp:383-386), and it is 0 without a word. A text for a number is taken where it
// is one ("7"); another one is no number, and the value is not valid. A text for the whole time is no
// time, and QML does not assign it.
//
// A Date of QML has neither number as a property. QML makes 0:00 of it, without a word (Qt 6.11.3:
// qqmlglobal.cpp:371-383), so its two numbers are given by hand:
//
//     initialTime: ({ hour: date.getHours(), minute: date.getMinutes() })
class TimeOfDay
{
    Q_GADGET
    // Numbers that may be a fraction, so that one can be refused: as an int QML would round it and
    // make 0 of NaN
    Q_PROPERTY(qreal hour READ hourNumber WRITE setHour FINAL)
    Q_PROPERTY(qreal minute READ minuteNumber WRITE setMinute FINAL)
    Q_PROPERTY(bool valid READ isValid FINAL)
    QML_VALUE_TYPE(timeOfDay)
    QML_STRUCTURED_VALUE

public:
    static constexpr int hoursPerDay = 24; // time.dart:74
    static constexpr int hoursPerPeriod = 12; // time.dart:77
    static constexpr int minutesPerHour = 60; // time.dart:80

    constexpr TimeOfDay() = default;
    constexpr TimeOfDay(int hour, int minute)
        : m_hour(hour >= 0 && hour < hoursPerDay ? hour : -1),
          m_minute(minute >= 0 && minute < minutesPerHour ? minute : -1)
    {
    }

    // The seconds are left out (time.dart:65); an invalid QTime gives an invalid time
    static TimeOfDay fromTime(QTime time) { return { time.hour(), time.minute() }; }
    static TimeOfDay now() { return fromTime(QTime::currentTime()); } // time.dart:71
    QTime toTime() const { return isValid() ? QTime(m_hour, m_minute) : QTime(); }

    constexpr bool isValid() const { return m_hour >= 0 && m_minute >= 0; }
    // -1 for a number that is none of a clock
    constexpr int hour() const { return m_hour; }
    constexpr int minute() const { return m_minute; }
    void setHour(qreal hour) { m_hour = whole(hour, hoursPerDay); }
    void setMinute(qreal minute) { m_minute = whole(minute, minutesPerHour); }

    constexpr bool isPm() const { return m_hour >= hoursPerPeriod; } // time.dart:96
    // 1 to 12 (time.dart:101)
    constexpr int hourOfPeriod() const
    {
        return m_hour % hoursPerPeriod == 0 ? hoursPerPeriod : m_hour % hoursPerPeriod;
    }

    friend constexpr bool operator==(const TimeOfDay &a, const TimeOfDay &b)
    {
        return a.m_hour == b.m_hour && a.m_minute == b.m_minute;
    }
    friend constexpr bool operator!=(const TimeOfDay &a, const TimeOfDay &b) { return !(a == b); }

private:
    qreal hourNumber() const { return m_hour; }
    qreal minuteNumber() const { return m_minute; }
    static int whole(qreal number, int end);

    int m_hour = 0;
    int m_minute = 0;
};

} // namespace Material3
