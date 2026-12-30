// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the state of its time picker (time_picker.dart,
// _TimePickerState).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).
//
// The references T are lines of time_picker.dart.

#pragma once

#include "timeformat.h"
#include "timeofday.h"

#include <QtQml/QQmlParserStatus>
#include <QtQml/qqmlregistration.h>
#include <QtQuick/QQuickItem>
#include <QtCore/QLocale>
#include <QtCore/QObject>
#include <QtCore/QStringList>

namespace Material3 {

// The state of a TimePicker, and nothing an app uses: the chosen time, whether the hour or the
// minute is being chosen, and how the language writes both.
//
// What the app gives as initialTime counts when the picker is made and with reset().
class TimePickerModel : public QObject, public QQmlParserStatus
{
    Q_OBJECT
    Q_INTERFACES(QQmlParserStatus)
    // The present time where the app gives none
    Q_PROPERTY(Material3::TimeOfDay initialTime READ initialTime WRITE setInitialTime
               RESET resetInitialTime NOTIFY initialTimeChanged FINAL)
    Q_PROPERTY(Material3::TimeOfDay selectedTime READ selectedTime NOTIFY selectedTimeChanged
               FINAL)
    Q_PROPERTY(int mode READ mode WRITE setMode NOTIFY modeChanged FINAL)
    Q_PROPERTY(bool alwaysUse24HourFormat READ alwaysUse24HourFormat WRITE setAlwaysUse24HourFormat
               NOTIFY formatChanged FINAL)
    Q_PROPERTY(QLocale locale READ locale WRITE setLocale NOTIFY formatChanged FINAL)
    // TimeFormat
    Q_PROPERTY(bool twelveHour READ isTwelveHour NOTIFY formatChanged FINAL)
    Q_PROPERTY(bool periodFirst READ isPeriodFirst NOTIFY formatChanged FINAL)
    Q_PROPERTY(QString separator READ separator NOTIFY formatChanged FINAL)
    Q_PROPERTY(QString amText READ amText NOTIFY formatChanged FINAL)
    Q_PROPERTY(QString pmText READ pmText NOTIFY formatChanged FINAL)
    // The chosen time in words, and its parts
    Q_PROPERTY(QString timeText READ timeText NOTIFY textsChanged FINAL)
    Q_PROPERTY(QString hourText READ hourText NOTIFY textsChanged FINAL)
    Q_PROPERTY(QString minuteText READ minuteText NOTIFY textsChanged FINAL)
    // The hour as it is shown, 1 to 12 or 0 to 23
    Q_PROPERTY(int shownHour READ shownHour NOTIFY textsChanged FINAL)
    Q_PROPERTY(int minute READ minute NOTIFY selectedTimeChanged FINAL)
    Q_PROPERTY(bool pm READ isPm NOTIFY selectedTimeChanged FINAL)
    // What the dial shows, from the top clockwise; of 24 numbers the last twelve are the inner ring
    Q_PROPERTY(QStringList numbers READ numbers NOTIFY numbersChanged FINAL)
    QML_ELEMENT

public:
    enum Mode { Hour, Minute }; // _HourMinuteMode (T:90)
    Q_ENUM(Mode)

    using QObject::QObject;

    TimeOfDay initialTime() const { return m_given ? m_initial : m_clock; }
    void setInitialTime(const TimeOfDay &time);
    void resetInitialTime();
    // What the dial shows in a mode
    Q_INVOKABLE QStringList numbersOf(int mode) const;
    TimeOfDay selectedTime() const { return m_selected; }
    int mode() const { return m_mode; }
    void setMode(int mode);
    bool alwaysUse24HourFormat() const { return m_always24; }
    void setAlwaysUse24HourFormat(bool always);
    QLocale locale() const { return m_locale; }
    void setLocale(const QLocale &locale);

    bool isTwelveHour() const { return m_format.twelveHour; }
    bool isPeriodFirst() const { return m_format.periodFirst; }
    QString separator() const { return m_format.separator; }
    QString amText() const { return m_locale.amText(); }
    QString pmText() const { return m_locale.pmText(); }
    QString timeText() const;
    QString hourText() const { return m_format.hourText(m_selected.hour(), m_locale); }
    QString minuteText() const { return TimeFormat::minuteText(m_selected.minute(), m_locale); }
    int shownHour() const { return isTwelveHour() ? m_selected.hourOfPeriod() : m_selected.hour(); }
    int minute() const { return m_selected.minute(); }
    bool isPm() const { return m_selected.isPm(); }
    QStringList numbers() const { return m_numbers; }

    // The initial time counts again, the one of now, as with another key in the source
    Q_INVOKABLE void reset();
    // A time that a person has chosen (_handleTimeChanged, T:3005-3011); the one that is chosen
    // already is none
    Q_INVOKABLE void choose(const Material3::TimeOfDay &time);
    // AM or PM (T:581-606)
    Q_INVOKABLE void choosePeriod(bool pm);
    // The next number or the one before, round and round, an hour of twelve in its half of the day
    // (T:414-428, 541-547)
    Q_INVOKABLE void step(int mode, int by);
    // For the Tab key, which goes by the order of the items: item comes after the other one
    Q_INVOKABLE static void putAfter(QQuickItem *item, QQuickItem *other);
    // To assistive technology: Qt Quick does it by itself only for a control whose role is that of a
    // value before QML sets one (Qt 6.11.3, qtdeclarative: src/quick/items/
    // qquickaccessibleattached.cpp:369-373)
    // Whether a motion in the item would be seen (motion/itemseen.h)
    Q_INVOKABLE static bool seen(QQuickItem *item);
    Q_INVOKABLE static void tellValue(QQuickItem *control, int value);

signals:
    void initialTimeChanged();
    void selectedTimeChanged();
    void modeChanged();
    void formatChanged();
    void textsChanged();
    void numbersChanged();
    // By reset()
    void begunAgain();
    // For the app
    void timeChosen(Material3::TimeOfDay time);

protected:
    void classBegin() override { }
    void componentComplete() override;

private:
    void readFormat();
    void setNumbers();
    void select(const TimeOfDay &time);

    TimeOfDay m_initial;
    TimeOfDay m_clock = TimeOfDay::now();
    TimeOfDay m_selected = m_clock;
    QLocale m_locale;
    TimeFormat m_format = TimeFormat::of(m_locale, false);
    QStringList m_numbers;
    int m_mode = Hour;
    bool m_given = false;
    bool m_always24 = false;
    bool m_complete = false;
};

} // namespace Material3
