// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the dates of its CalendarDatePicker and
// its YearPicker (calendar_date_picker.dart), see calendardates.h.
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#include "calendardates.h"

#include <QtQml/QJSEngine>
#include <QtQml/QQmlContext>
#include <QtQml/QQmlEngine>
#include <QtQml/QQmlInfo>
#include <QtCore/QPointer>

#include <algorithm>

namespace Material3 {

// What QDate and the languages can name. The calendars of the source end nowhere, and nobody
// picks a date out there.
static QDate withinYears(QDate day)
{
    if (!day.isValid())
        return day;
    return std::clamp(day, QDate(1, 1, 1), QDate(9999, 12, 31));
}

CalendarRange::Change::Change(CalendarRange *of) : m_of(of)
{
    if (of->m_changes++ == 0)
        emit of->aboutToChange();
}

CalendarRange::Change::~Change()
{
    // the app may have done away with the picker meanwhile
    if (m_of && --m_of->m_changes == 0)
        emit m_of->changed();
}

void CalendarRange::setFirstDate(const QDateTime &date)
{
    const QDate day = withinYears(CalendarDays::read(date));
    if (m_first == day)
        return;
    const Change change(this);
    m_first = day;
    emit rangeChanged();
}

void CalendarRange::setLastDate(const QDateTime &date)
{
    const QDate day = withinYears(CalendarDays::read(date));
    if (m_last == day)
        return;
    const Change change(this);
    m_last = day;
    emit rangeChanged();
}

void CalendarRange::setCurrentDate(const QDateTime &date)
{
    const QDate day = withinYears(CalendarDays::read(date));
    if (m_current == day)
        return;
    const QDate before = currentDay();
    m_current = day;
    if (currentDay() == before)
        return;
    emit currentDateChanged();
    if (!m_first.isValid() || !m_last.isValid())
        emit rangeChanged();
}

void CalendarRange::resetCurrentDate()
{
    setCurrentDate({});
}

QDate CalendarRange::firstDayDate() const
{
    return m_first.isValid() ? m_first : currentDay();
}

QDate CalendarRange::lastDayDate() const
{
    return std::max(firstDayDate(), m_last.isValid() ? m_last : currentDay());
}

void CalendarRange::readClock()
{
    const QDate before = currentDay();
    m_clock = QDate::currentDate();
    if (currentDay() == before)
        return;
    emit currentDateChanged();
    if (!m_first.isValid() || !m_last.isValid())
        emit rangeChanged();
}

bool CalendarRange::isThere() const
{
    const QQmlContext *context = qmlContext(this);
    return context && context->isValid();
}

QString CalendarRange::numberText(int number, const QLocale &locale)
{
    QLocale plain = locale;
    plain.setNumberOptions(locale.numberOptions() | QLocale::OmitGroupSeparator);
    return plain.toString(number);
}

void CalendarRange::componentComplete()
{
    m_complete = true;
    if (!m_first.isValid() || !m_last.isValid())
        qmlWarning(parent() ? parent() : this) << "needs a firstDate and a lastDate";
}

// ------------------------------------------------------------------------- the calendar

void CalendarDates::componentComplete()
{
    CalendarRange::componentComplete();
    connect(this, &CalendarRange::rangeChanged, this, &CalendarDates::rangeMoved);
    reset();
}

void CalendarDates::setInitialDate(const QDateTime &date)
{
    const QDate day = withinYears(CalendarDays::read(date));
    if (m_initial == day)
        return;
    m_initial = day;
    emit initialDateChanged();
}

void CalendarDates::setInitialMode(int mode)
{
    if (m_initialMode == mode)
        return;
    m_initialMode = mode;
    emit initialModeChanged();
}

void CalendarDates::setSelectableDayPredicate(const QJSValue &predicate)
{
    if (m_predicate.strictlyEquals(predicate))
        return;
    m_predicate = predicate;
    emit selectableDayPredicateChanged();
}

void CalendarDates::reset()
{
    // An initial date outside of the range, which the source asserts there is none of (C:205-212),
    // is no choice, and the nearest month is shown
    const QDate selected = m_initial.isValid() && m_initial >= firstDayDate()
                    && m_initial <= lastDayDate()
            ? m_initial
            : QDate();
    const QPointer<CalendarDates> alive(this);
    const Change change(this);
    endWay();
    setKeyed({});
    if (m_selected != selected) {
        m_selected = selected;
        emit selectedDateChanged();
    }
    if (alive)
        show(CalendarDays::monthOf(m_initial.isValid() ? m_initial : currentDay()));
    if (alive)
        setMode(m_initialMode);
}

void CalendarDates::setMode(int mode)
{
    mode = mode == Year ? Year : Day;
    if (m_mode == mode)
        return;
    const Change change(this);
    m_mode = mode;
    // The days are made anew when they come back (C:420-450): the keyboard is on none
    if (mode == Year) {
        endWay();
        setKeyed({});
    }
    emit modeChanged();
}

bool CalendarDates::allows(int day, const QJSValue &predicate) const
{
    if (day < firstDay() || day > lastDay())
        return false;
    if (!predicate.isCallable())
        return true;
    QJSEngine *engine = qjsEngine(this);
    if (!engine)
        return true;
    const QJSValue result = predicate.call({ engine->toScriptValue(dateOf(day)) });
    if (result.isError()) {
        qmlWarning(parent() ? parent() : this) << "selectableDayPredicate: " << result.toString();
        return false;
    }
    return result.toBool();
}

// _focusableDayForMonth() (C:803-826), which asks the predicate alone: the source has the keyboard
// on a day before the first date, which takes no focus, where the range begins later in the month
QDate CalendarDates::dayToFocus(int month, int preferred, const QJSValue &predicate) const
{
    const QDate first = CalendarDays::firstDayOf(month);
    const int count = first.daysInMonth();
    const auto allowed = [&](int number) {
        return allows(int(first.addDays(number - 1).toJulianDay()), predicate);
    };
    if (preferred <= count && allowed(preferred))
        return first.addDays(preferred - 1);
    for (int number = 1; number <= count; ++number) {
        if (allowed(number))
            return first.addDays(number - 1);
    }
    return {};
}

int CalendarDates::tabDay(int month, int keyed, int selected, int today,
                          const QJSValue &predicate) const
{
    if (keyed && allows(keyed, predicate))
        return keyed;
    const QDate chosen = QDate::fromJulianDay(selected);
    if (selected && CalendarDays::monthOf(chosen) == month && allows(selected, predicate))
        return selected;
    const QDate current = QDate::fromJulianDay(today);
    const bool now = CalendarDays::monthOf(current) == month;
    return dayNumber(dayToFocus(month, now ? current.day() : 1, predicate));
}

void CalendarDates::chooseDay(int day)
{
    const QPointer<CalendarDates> alive(this);
    const QDate chosen = QDate::fromJulianDay(day);
    setKeyed(chosen);
    emit aboutToChoose(day);
    if (m_selected != chosen) {
        m_selected = chosen;
        emit selectedDateChanged();
    }
    // also the day that was chosen already
    if (alive)
        emit dateChosen(CalendarDays::handOut(chosen));
}

void CalendarDates::chooseYear(const QDateTime &month)
{
    const QDate in = CalendarDays::read(month);
    if (!in.isValid())
        return;
    const int preferred = std::min(m_selected.isValid() ? m_selected.day() : 1, in.daysInMonth());
    const QDate value = std::clamp(QDate(in.year(), in.month(), preferred), firstDayDate(),
                                   lastDayDate());
    const QPointer<CalendarDates> alive(this);
    {
        const Change change(this);
        setMode(Day);
        if (alive)
            show(CalendarDays::monthOf(value));
    }
    if (!alive || !allows(int(value.toJulianDay()), m_predicate))
        return;
    if (m_selected != value) {
        m_selected = value;
        emit selectedDateChanged();
    }
    if (alive)
        emit dateChosen(CalendarDays::handOut(value));
}

void CalendarDates::show(int month, bool byPages)
{
    month = std::clamp(month, firstMonth(), lastMonth());
    if (m_shown == month)
        return;
    const bool first = m_shown == 0;
    const QPointer<CalendarDates> alive(this);
    const Change change(this);
    m_shown = month;
    if (m_onWay) {
        m_onWay = CalendarDays::monthOf(m_keyed) != month;
    } else if (m_keyed.isValid()) {
        // The keyboard goes along, to the same number where it can (C:786-792)
        setKeyed(dayToFocus(month, m_keyed.day(), m_predicate));
    }
    emit shownMonthChanged();
    if (byPages && alive)
        emit turned();
    if (!first && alive)
        emit displayedMonthChanged(monthDate(month));
}

void CalendarDates::turnTo(int month)
{
    show(month, true);
}

void CalendarDates::setKeyed(QDate day)
{
    if (m_keyed == day)
        return;
    m_keyed = day;
    emit keyedDayChanged();
}

void CalendarDates::focusOn(int day, bool tells)
{
    if (tells)
        setKeyed(QDate::fromJulianDay(day));
    else
        m_keyed = QDate::fromJulianDay(day);
}

bool CalendarDates::goBy(int days, int from)
{
    QDate next = QDate::fromJulianDay(from).addDays(days);
    while (next >= firstDayDate() && next <= lastDayDate()) {
        if (allows(int(next.toJulianDay()), m_predicate)) {
            m_onWay = CalendarDays::monthOf(next) != m_shown;
            setKeyed(next);
            return true;
        }
        next = next.addDays(days);
    }
    return false;
}

void CalendarDates::endWay()
{
    if (!m_onWay)
        return;
    m_onWay = false;
    if (m_keyed.isValid() && CalendarDays::monthOf(m_keyed) != m_shown)
        setKeyed(dayToFocus(m_shown, m_keyed.day(), m_predicate));
}

void CalendarDates::rangeMoved()
{
    if (m_rangeMoved)
        return;
    m_rangeMoved = true;
    QMetaObject::invokeMethod(this, &CalendarDates::keepInRange, Qt::QueuedConnection);
}

void CalendarDates::keepInRange()
{
    if (!m_rangeMoved)
        return;
    m_rangeMoved = false;
    show(m_shown);
}

QDateTime CalendarDates::dateOf(int day)
{
    return day ? CalendarDays::handOut(QDate::fromJulianDay(day)) : QDateTime();
}

QDateTime CalendarDates::monthDate(int month)
{
    return CalendarDays::handOut(CalendarDays::firstDayOf(month));
}

int CalendarDates::firstDayOf(int month)
{
    return dayNumber(CalendarDays::firstDayOf(month));
}

int CalendarDates::daysIn(int month)
{
    return CalendarDays::firstDayOf(month).daysInMonth();
}

int CalendarDates::freePlaces(int month, const QLocale &locale)
{
    return CalendarDays::freePlaces(month, locale.firstDayOfWeek());
}

int CalendarDates::weekdayAt(int column, const QLocale &locale)
{
    return (int(locale.firstDayOfWeek()) - 1 + column) % 7 + 1;
}

// As the title of Qt's MonthGrid
QString CalendarDates::monthText(int month, const QLocale &locale)
{
    const QDate first = CalendarDays::firstDayOf(month);
    if (!first.isValid())
        return {};
    return locale.standaloneMonthName(first.month()) + QLatin1Char(' ')
            + numberText(first.year(), locale);
}

QString CalendarDates::fullText(int day, const QLocale &locale)
{
    return day ? locale.toString(QDate::fromJulianDay(day), QLocale::LongFormat) : QString();
}

QString CalendarDates::weekdayText(int column, const QLocale &locale)
{
    return locale.standaloneDayName(weekdayAt(column, locale), QLocale::NarrowFormat);
}

// ------------------------------------------------------------------------- the years

void CalendarYears::setSelectedDate(const QDateTime &date)
{
    const QDate day = withinYears(CalendarDays::read(date));
    if (m_selected == day)
        return;
    m_selected = day;
    emit selectedDateChanged();
}

QDateTime CalendarYears::dateIn(int year) const
{
    const int month = year * 12 + (m_selected.isValid() ? m_selected.month() - 1 : 0);
    return CalendarDates::monthDate(std::clamp(month, CalendarDays::monthOf(firstDayDate()),
                                               CalendarDays::monthOf(lastDayDate())));
}

} // namespace Material3
