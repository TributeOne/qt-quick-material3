// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages), see timepickermodel.h.
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#include "timepickermodel.h"

#include "motion/itemseen.h"

#include <QtGui/QAccessible>
#include <QtQml/QQmlInfo>
#include <QtCore/QPointer>

namespace Material3 {

// The source asserts the numbers of a time (time.dart:84-85)
void TimePickerModel::setInitialTime(const TimeOfDay &time)
{
    if (!time.isValid()) {
        qmlWarning(this) << "initialTime has an hour of 0 to 23 and a minute of 0 to 59, both "
                            "whole; the time before is kept";
        return;
    }
    if (m_given && m_initial == time)
        return;
    const TimeOfDay before = initialTime();
    m_given = true;
    m_initial = time;
    if (time != before)
        emit initialTimeChanged();
}

void TimePickerModel::resetInitialTime()
{
    if (!m_given)
        return;
    m_given = false;
    if (m_initial != m_clock)
        emit initialTimeChanged();
}

void TimePickerModel::componentComplete()
{
    m_complete = true;
    readFormat();
    select(initialTime());
}

void TimePickerModel::reset()
{
    const TimeOfDay clock = TimeOfDay::now();
    const bool other = !m_given && clock != m_clock;
    m_clock = clock;
    const QPointer<TimePickerModel> alive(this);
    if (other)
        emit initialTimeChanged();
    if (alive)
        select(initialTime());
    if (alive)
        setMode(Hour);
    if (alive)
        emit begunAgain();
}

void TimePickerModel::select(const TimeOfDay &time)
{
    if (m_selected == time)
        return;
    m_selected = time;
    const QPointer<TimePickerModel> alive(this);
    emit selectedTimeChanged();
    if (alive)
        emit textsChanged();
}

void TimePickerModel::choose(const TimeOfDay &time)
{
    if (!time.isValid() || time == m_selected)
        return;
    const QPointer<TimePickerModel> alive(this);
    select(time);
    // Only what is still chosen is told: the app may have begun again when it saw it
    if (alive && m_selected == time)
        emit timeChosen(time);
}

void TimePickerModel::choosePeriod(bool pm)
{
    if (pm == m_selected.isPm())
        return;
    choose({ (m_selected.hour() + TimeOfDay::hoursPerPeriod) % TimeOfDay::hoursPerDay,
             m_selected.minute() });
}

void TimePickerModel::step(int mode, int by)
{
    if (mode == Minute) {
        constexpr int all = TimeOfDay::minutesPerHour;
        choose({ m_selected.hour(), ((m_selected.minute() + by) % all + all) % all });
        return;
    }
    const int all = isTwelveHour() ? TimeOfDay::hoursPerPeriod : TimeOfDay::hoursPerDay;
    const int offset = isTwelveHour() && m_selected.isPm() ? all : 0;
    choose({ offset + ((m_selected.hour() + by) % all + all) % all, m_selected.minute() });
}

void TimePickerModel::setMode(int mode)
{
    if (m_mode == mode)
        return;
    m_mode = mode;
    const QPointer<TimePickerModel> alive(this);
    setNumbers();
    if (alive)
        emit modeChanged();
}

void TimePickerModel::setAlwaysUse24HourFormat(bool always)
{
    if (m_always24 == always)
        return;
    m_always24 = always;
    readFormat();
}

void TimePickerModel::setLocale(const QLocale &locale)
{
    if (m_locale == locale)
        return;
    m_locale = locale;
    readFormat();
}

void TimePickerModel::readFormat()
{
    if (!m_complete)
        return;
    m_format = TimeFormat::of(m_locale, m_always24);
    const QPointer<TimePickerModel> alive(this);
    setNumbers();
    if (alive)
        emit formatChanged();
    if (alive)
        emit textsChanged();
}

// _build24HourRing, _build12HourRing and _buildMinutes (T:1516-1604). Midnight is written as the
// language writes an hour, the other hours without a leading 0 (T:1528-1533).
QStringList TimePickerModel::numbersOf(int mode) const
{
    QStringList numbers;
    if (mode == Minute) {
        for (int minute = 0; minute < TimeOfDay::minutesPerHour; minute += 5)
            numbers.append(TimeFormat::minuteText(minute, m_locale));
        return numbers;
    }
    const int all = isTwelveHour() ? TimeOfDay::hoursPerPeriod : TimeOfDay::hoursPerDay;
    numbers.append(isTwelveHour() ? TimeFormat::numberText(all, m_locale)
                                  : m_format.hourText(0, m_locale));
    for (int hour = 1; hour < all; ++hour)
        numbers.append(TimeFormat::numberText(hour, m_locale));
    return numbers;
}

void TimePickerModel::setNumbers()
{
    const QStringList numbers = numbersOf(m_mode);
    if (m_numbers == numbers)
        return;
    m_numbers = numbers;
    emit numbersChanged();
}

// formatTimeOfDay() (material_localizations.dart:1044-1072) in the language's own order
QString TimePickerModel::timeText() const
{
    const QLocale::FormatType shortFormat = QLocale::ShortFormat;
    if (m_always24 && TimeFormat::of(m_locale, false).twelveHour)
        return hourText() + separator() + minuteText();
    return m_locale.toString(m_selected.toTime(), shortFormat);
}

void TimePickerModel::putAfter(QQuickItem *item, QQuickItem *other)
{
    if (item && other)
        item->stackAfter(other);
}

bool TimePickerModel::seen(QQuickItem *item)
{
    return isSeen(item);
}

void TimePickerModel::tellValue(QQuickItem *control, int value)
{
    if (!control || !QAccessible::isActive())
        return;
    QAccessibleValueChangeEvent event(control, value);
    QAccessible::updateAccessibility(&event);
}

} // namespace Material3
