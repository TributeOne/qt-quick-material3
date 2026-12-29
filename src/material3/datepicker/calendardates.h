// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the dates of its CalendarDatePicker and
// its YearPicker (calendar_date_picker.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).
//
// The references C are lines of calendar_date_picker.dart.

#pragma once

#include "calendardays.h"

#include <QtQml/QJSValue>
#include <QtQml/QQmlParserStatus>
#include <QtQml/qqmlregistration.h>
#include <QtCore/QPointer>
#include <QtCore/QLocale>
#include <QtCore/QObject>

namespace Material3 {

// What the date pickers have in common, and nothing an app uses: the first and the last date and
// today, as an app gives them (calendardays.h) and as days.
//
// The source asserts that there are a first and a last date and that they are in this order
// (C:200-204, 1553). An app of Qt sets them one after the other, also later, so here is always a
// range: without a first or a last date it ends today, with a warning, and a last date before the
// first one counts as the first one.
class CalendarRange : public QObject, public QQmlParserStatus
{
    Q_OBJECT
    Q_INTERFACES(QQmlParserStatus)
    Q_PROPERTY(QDateTime firstDate READ firstDate WRITE setFirstDate NOTIFY rangeChanged FINAL)
    Q_PROPERTY(QDateTime lastDate READ lastDate WRITE setLastDate NOTIFY rangeChanged FINAL)
    // Today by the clock where the app gives none
    Q_PROPERTY(QDateTime currentDate READ currentDate WRITE setCurrentDate RESET resetCurrentDate
               NOTIFY currentDateChanged FINAL)
    // The language of the picker
    Q_PROPERTY(QLocale locale MEMBER m_locale NOTIFY localeChanged FINAL)
    // The dates as Julian days
    Q_PROPERTY(int firstDay READ firstDay NOTIFY rangeChanged FINAL)
    Q_PROPERTY(int lastDay READ lastDay NOTIFY rangeChanged FINAL)
    Q_PROPERTY(int today READ today NOTIFY currentDateChanged FINAL)
    QML_ANONYMOUS

public:
    using QObject::QObject;

    QDateTime firstDate() const { return CalendarDays::handOut(m_first); }
    void setFirstDate(const QDateTime &date);
    QDateTime lastDate() const { return CalendarDays::handOut(m_last); }
    void setLastDate(const QDateTime &date);
    QDateTime currentDate() const { return CalendarDays::handOut(currentDay()); }
    void setCurrentDate(const QDateTime &date);
    void resetCurrentDate();

    QDate firstDayDate() const;
    QDate lastDayDate() const;
    QDate currentDay() const { return m_current.isValid() ? m_current : m_clock; }
    int firstDay() const { return int(firstDayDate().toJulianDay()); }
    int lastDay() const { return int(lastDayDate().toJulianDay()); }
    int today() const { return int(currentDay().toJulianDay()); }

    // Looks at the clock again: for a picker that comes into sight, maybe on another day
    Q_INVOKABLE void readClock();

    // Whether the picker is still one, asked after an app has heard of something: it may have done
    // away with the picker there. A Loader ends the bindings and functions of what it unloads at
    // once, and the objects go later. So this is to be asked of an object that is held in a
    // constant, and nothing else of the picker before it.
    Q_INVOKABLE bool isThere() const;

    // A number as the language writes it, without a separator in a year (formatDecimal() and
    // formatYear(), material_localizations.dart:1026-1040, 860)
    Q_INVOKABLE static QString numberText(int number, const QLocale &locale);

signals:
    void rangeChanged();
    void currentDateChanged();
    void localeChanged();
    // Around everything that can take an item of the picker its focus, because it is disabled or
    // away afterwards: another range, month or mode. Once around several of them.
    void aboutToChange();
    void changed();

protected:
    // Such a change, from its making to its end
    class Change
    {
    public:
        explicit Change(CalendarRange *of);
        ~Change();
        Q_DISABLE_COPY_MOVE(Change)

    private:
        QPointer<CalendarRange> m_of;
    };

    void classBegin() override { }
    void componentComplete() override;
    bool isComplete() const { return m_complete; }

private:
    QDate m_first;
    QDate m_last;
    QDate m_current;
    QDate m_clock = QDate::currentDate();
    QLocale m_locale;
    int m_changes = 0;
    bool m_complete = false;
};

// The state of a CalendarDatePicker (_CalendarDatePickerState and the days of _MonthPickerState):
// the day that is chosen, the month and the mode that are shown, and the day the keyboard is on.
//
// A day is its Julian day, 0 for none, and a month a number (CalendarDays::monthOf()). What the
// app gives as initial values counts when the picker is made and with reset().
//
// A range that changes may leave the shown month behind: it is brought back into the range with
// the next turn of the event loop, or before the next frame, so that an app that sets the first
// and the last date one after the other shows nothing of the moment in between.
class CalendarDates : public CalendarRange
{
    Q_OBJECT
    Q_PROPERTY(QDateTime initialDate READ initialDate WRITE setInitialDate RESET resetInitialDate
               NOTIFY initialDateChanged FINAL)
    Q_PROPERTY(int initialMode READ initialMode WRITE setInitialMode NOTIFY initialModeChanged
               FINAL)
    Q_PROPERTY(QJSValue selectableDayPredicate READ selectableDayPredicate
               WRITE setSelectableDayPredicate NOTIFY selectableDayPredicateChanged FINAL)
    Q_PROPERTY(QDateTime selectedDate READ selectedDate NOTIFY selectedDateChanged FINAL)
    Q_PROPERTY(int selectedDay READ selectedDay NOTIFY selectedDateChanged FINAL)
    // Its month, 0 for none
    Q_PROPERTY(int selectedMonth READ selectedMonth NOTIFY selectedDateChanged FINAL)
    Q_PROPERTY(int mode READ mode WRITE setMode NOTIFY modeChanged FINAL)
    Q_PROPERTY(int firstMonth READ firstMonth NOTIFY rangeChanged FINAL)
    Q_PROPERTY(int lastMonth READ lastMonth NOTIFY rangeChanged FINAL)
    Q_PROPERTY(int shownMonth READ shownMonth NOTIFY shownMonthChanged FINAL)
    // The day the keyboard went to last, or 0
    Q_PROPERTY(int keyedDay READ keyedDay NOTIFY keyedDayChanged FINAL)
    QML_ELEMENT

public:
    enum Mode { Day, Year }; // DatePickerMode (date.dart:449-455)
    Q_ENUM(Mode)

    using CalendarRange::CalendarRange;

    QDateTime initialDate() const { return CalendarDays::handOut(m_initial); }
    void setInitialDate(const QDateTime &date);
    void resetInitialDate() { setInitialDate({}); }
    int initialMode() const { return m_initialMode; }
    void setInitialMode(int mode);
    QJSValue selectableDayPredicate() const { return m_predicate; }
    void setSelectableDayPredicate(const QJSValue &predicate);
    QDateTime selectedDate() const { return CalendarDays::handOut(m_selected); }
    int selectedDay() const { return dayNumber(m_selected); }
    int selectedMonth() const
    {
        return m_selected.isValid() ? CalendarDays::monthOf(m_selected) : 0;
    }
    int mode() const { return m_mode; }
    void setMode(int mode);
    int firstMonth() const { return CalendarDays::monthOf(firstDayDate()); }
    int lastMonth() const { return CalendarDays::monthOf(lastDayDate()); }
    int shownMonth() const { return m_shown; }
    int keyedDay() const { return dayNumber(m_keyed); }

    // The initial values count again, those of now, as with another key in the source
    Q_INVOKABLE void reset();

    // Whether a day can be chosen (C:1254-1257). The predicate comes in, so that a binding depends
    // on it, and on what of the app it reads.
    Q_INVOKABLE bool allows(int day, const QJSValue &predicate) const;
    // The day of the shown month that the Tab key comes to (C:867-879), 0 where none can be chosen
    Q_INVOKABLE int tabDay(int month, int keyed, int selected, int today,
                           const QJSValue &predicate) const;

    // A tap on a day (C:392-396, 757-760)
    Q_INVOKABLE void chooseDay(int day);
    // A tap on a year: a month of it (C:368-390)
    Q_INVOKABLE void chooseYear(const QDateTime &month);
    // The pages have come to a month (C:777-796)
    void turnTo(int month);
    // The keyboard is on this day. Where the day that the Tab key comes to is being read from here,
    // and is this one already, it is kept without a signal
    void focusOn(int day, bool tells = true);
    // The keyboard goes from a day by some days on to the next one that can be chosen, also in
    // another month (C:902-913, 934-950). Returns whether there is one.
    bool goBy(int days, int from);
    // Nothing takes the pages to the month of the keyed day any more
    void endWay();
    // The shown month is in the range from here on
    void keepInRange();

    // The day as a date for the app, and what a month begins with
    Q_INVOKABLE static QDateTime dateOf(int day);
    Q_INVOKABLE static QDateTime monthDate(int month);
    Q_INVOKABLE static int firstDayOf(int month);
    Q_INVOKABLE static int daysIn(int month);
    // How many places of the first week are free (date.dart:373-387)
    Q_INVOKABLE static int freePlaces(int month, const QLocale &locale);
    // Monday is 1, as in the source (C:1203)
    Q_INVOKABLE static int weekdayAt(int column, const QLocale &locale);
    // formatMonthYear(), formatFullDate() and narrowWeekdays (material_localizations.dart:891-895,
    // 885-888, 776) in the words of the locale
    Q_INVOKABLE static QString monthText(int month, const QLocale &locale);
    Q_INVOKABLE static QString fullText(int day, const QLocale &locale);
    Q_INVOKABLE static QString weekdayText(int column, const QLocale &locale);

signals:
    void initialDateChanged();
    void initialModeChanged();
    void selectableDayPredicateChanged();
    void selectedDateChanged();
    void modeChanged();
    void keyedDayChanged();
    void shownMonthChanged();
    // For the app: the first day of the month
    void displayedMonthChanged(const QDateTime &month);
    void dateChosen(const QDateTime &date);
    // A tap on a day, and the pages turned to another month by the person: for what is announced.
    // Both come before the app hears of it by selectedDateChanged(), dateChosen() and
    // displayedMonthChanged(), since it may do away with the picker there. The source calls the app
    // first, but in the same call (C:392-414, 777-796), so that it announces both all the same.
    void aboutToChoose(int day);
    void turned();

protected:
    void componentComplete() override;

private:
    static int dayNumber(QDate day) { return day.isValid() ? int(day.toJulianDay()) : 0; }
    void rangeMoved();
    void setKeyed(QDate day);
    void show(int month, bool byPages = false);
    QDate dayToFocus(int month, int preferred, const QJSValue &predicate) const;

    QDate m_initial;
    QDate m_selected;
    QDate m_keyed;
    QJSValue m_predicate;
    int m_initialMode = Day;
    int m_mode = Day;
    int m_shown = 0;
    // Whether the pages are on their way to the month of the keyed day
    bool m_onWay = false;
    bool m_rangeMoved = false;
};

// The years of a YearPicker (_YearPickerState)
class CalendarYears : public CalendarRange
{
    Q_OBJECT
    Q_PROPERTY(QDateTime selectedDate READ selectedDate WRITE setSelectedDate
               RESET resetSelectedDate NOTIFY selectedDateChanged FINAL)
    // 0 for none
    Q_PROPERTY(int selectedYear READ selectedYear NOTIFY selectedDateChanged FINAL)
    Q_PROPERTY(int firstYear READ firstYear NOTIFY rangeChanged FINAL)
    Q_PROPERTY(int lastYear READ lastYear NOTIFY rangeChanged FINAL)
    Q_PROPERTY(int currentYear READ currentYear NOTIFY currentDateChanged FINAL)
    // The years that are shown, with those that fill up a short range (C:1590, 1645-1646, 1756)
    Q_PROPERTY(int count READ count NOTIFY rangeChanged FINAL)
    Q_PROPERTY(int firstShownYear READ firstShownYear NOTIFY rangeChanged FINAL)
    QML_ELEMENT

public:
    static constexpr int leastYears = 18; // C:1590

    using CalendarRange::CalendarRange;

    QDateTime selectedDate() const { return CalendarDays::handOut(m_selected); }
    void setSelectedDate(const QDateTime &date);
    void resetSelectedDate() { setSelectedDate({}); }
    int selectedYear() const { return m_selected.isValid() ? m_selected.year() : 0; }
    int firstYear() const { return firstDayDate().year(); }
    int lastYear() const { return lastDayDate().year(); }
    int currentYear() const { return currentDay().year(); }
    int yearCount() const { return lastYear() - firstYear() + 1; }
    int count() const { return qMax(yearCount(), leastYears); }
    int firstShownYear() const { return firstYear() - (count() - yearCount()) / 2; }

    // The date that a tap on a year gives: the month of the selected date in that year, or the
    // first or the last one of the range (C:1711-1725)
    Q_INVOKABLE QDateTime dateIn(int year) const;

signals:
    void selectedDateChanged();

private:
    QDate m_selected;
};

} // namespace Material3
