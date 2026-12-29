// SPDX-License-Identifier: BSD-3-Clause
#include "datepicker/calendardates.h"

#include <QtQml/QJSValue>
#include <QtQml/QQmlComponent>
#include <QtQml/QQmlEngine>
#include <QtTest/QTest>
#include <QtCore/QProcess>
#include <QtCore/QTimeZone>
#include <QtGui/QGuiApplication>

#include <algorithm>
#include <iterator>
#include <memory>

using namespace Qt::StringLiterals;

using Material3::CalendarDates;

// What an app of C++ hands to QML
class Backend : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QDate day MEMBER m_day CONSTANT)
    Q_PROPERTY(QDateTime start READ start CONSTANT)

public:
    QDateTime start() const { return m_day.startOfDay(); }

    QDate m_day { 2016, 3, 14 };
};

// The dates of a CalendarDatePicker and of a YearPicker (calendardays.h, calendardates.h): that a
// day stays the day it is in every time zone, the arithmetic of the months (date.dart:300-403), and
// what is chosen and shown (calendar_date_picker.dart, _CalendarDatePickerState).
class tst_CalendarDates : public QObject
{
    Q_OBJECT

private slots:
    void zones_data();
    void zones();
    void dayWithoutMidnight_data();
    void dayWithoutMidnight();
    void months();
    void weekdays();
    void texts();
    void inZone();
    void dateOfCpp();
    void momentOfCpp();
    void withoutMidnightHere();

private:
    void runIn(const QByteArray &zone, const QStringList &functions);
    std::unique_ptr<QObject> create(const QByteArray &code);

    QQmlEngine m_engine;
};

std::unique_ptr<QObject> tst_CalendarDates::create(const QByteArray &code)
{
    QQmlComponent component(&m_engine);
    component.setData("import QtQml\nimport Material3\n" + code, QUrl());
    std::unique_ptr<QObject> object(component.create());
    if (!object)
        qWarning().noquote() << component.errorString();
    return object;
}

void tst_CalendarDates::zones_data()
{
    QTest::addColumn<QByteArray>("zone");
    // west and east of Greenwich as far as it goes; zones in which the clocks go forward at
    // midnight, where a day does not begin at 0:00; and one that left out a day, 2011-12-30
    for (const char *zone :
         { "UTC", "Europe/Berlin", "America/New_York", "Pacific/Pago_Pago", "Pacific/Kiritimati",
           "Asia/Kolkata", "Europe/London", "America/Sao_Paulo", "Africa/Cairo", "Asia/Beirut",
           "Pacific/Apia" })
        QTest::newRow(zone) << QByteArray(zone);
}

// The zone of a program is that of its start
void tst_CalendarDates::zones()
{
    QFETCH(QByteArray, zone);
    runIn(zone, { u"inZone"_s, u"dateOfCpp"_s, u"momentOfCpp"_s });
}

void tst_CalendarDates::runIn(const QByteArray &zone, const QStringList &functions)
{
    QProcess program;
    QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
    environment.insert(QStringLiteral("TZ"), QString::fromLatin1(zone));
    program.setProcessEnvironment(environment);
    program.setProcessChannelMode(QProcess::MergedChannels);
    program.start(QCoreApplication::applicationFilePath(), functions);
    QVERIFY(program.waitForFinished(60000));
    const QByteArray output = program.readAll();
    QVERIFY2(program.exitStatus() == QProcess::NormalExit && program.exitCode() == 0,
             output.constData());
    QVERIFY2(output.contains("zone: " + zone), output.constData());
}

// Days of whose two ends the engine makes another day in Qt 6.11.3: those on which the clocks go
// from 0:00 to 1:00, and in Samoa, far from UTC, two that lie beside a change at another hour. The
// head of CalendarDatePicker.qml tells of it.
struct WithoutMidnight
{
    const char *zone;
    QDate day;
    int start; // the hour it begins with
    int first; // getDate() of new Date(year, month, day)
    int last; // of new Date(year, month, day, 23, 59)
};
static const WithoutMidnight withoutMidnight[] = {
    { "Africa/Cairo", QDate(2009, 4, 24), 1, 23, 24 },
    { "Asia/Beirut", QDate(2009, 3, 29), 1, 28, 29 },
    { "America/Sao_Paulo", QDate(2009, 10, 18), 1, 17, 18 },
    { "Pacific/Apia", QDate(2010, 9, 26), 1, 26, 27 },
    { "Pacific/Apia", QDate(2011, 4, 3), 0, 2, 3 },
    { "Pacific/Apia", QDate(2011, 9, 24), 0, 24, 25 },
};

void tst_CalendarDates::dayWithoutMidnight_data()
{
    QTest::addColumn<QByteArray>("zone");
    QByteArray last;
    for (const WithoutMidnight &one : withoutMidnight) {
        if (last != one.zone)
            QTest::newRow(one.zone) << QByteArray(one.zone);
        last = one.zone;
    }
}

void tst_CalendarDates::dayWithoutMidnight()
{
    QFETCH(QByteArray, zone);
    runIn(zone, { u"withoutMidnightHere"_s });
}

// Run by dayWithoutMidnight() in its zones
void tst_CalendarDates::withoutMidnightHere()
{
    const QByteArray here = qgetenv("TZ");
    qInfo().noquote() << "zone:" << here;
    for (const WithoutMidnight &one : withoutMidnight) {
        if (here != one.zone)
            continue;
        QCOMPARE(one.day.startOfDay().time(), QTime(one.start, 0));
        const QString code = QStringLiteral("new Date(%1, %2, %3%4)")
                                     .arg(one.day.year()).arg(one.day.month() - 1)
                                     .arg(one.day.day());
        const auto dayBy = [&](const char *time) {
            return m_engine.evaluate(code.arg(QLatin1String(time)) + ".getDate()"_L1).toInt();
        };
        // Qt has changed when one of these fails: look at the sentence in the head
        QCOMPARE(dayBy(""), one.first);
        QCOMPARE(dayBy(", 23, 59"), one.last);
        QCOMPARE(dayBy(", 12"), one.day.day());
        // the picker takes the day that the date says, and with noon it is the right one
        const auto dates = create("CalendarDates { firstDate: "
                                  + code.arg(QString()).toLatin1() + "; lastDate: firstDate\n"
                                  "currentDate: " + code.arg(", 12"_L1).toLatin1() + "\n"
                                  "readonly property string given:\n"
                                  "currentDate.getDate() + \" \" + currentDate.getHours() }");
        QVERIFY(dates);
        const auto *calendar = qobject_cast<CalendarDates *>(dates.get());
        QCOMPARE(calendar->firstDayDate().day(), one.first);
        QCOMPARE(calendar->currentDay(), one.day);
        // and it gives the first moment that the day has
        QCOMPARE(dates->property("given").toString(),
                 QStringLiteral("%1 %2").arg(one.day.day()).arg(one.start));
    }
}

// Every day of some years goes in and out as an app of QML writes and reads it
void tst_CalendarDates::inZone()
{
    qInfo().noquote() << "zone:" << qgetenv("TZ");
    const auto dates = create(
            "CalendarDates { id: dates; firstDate: new Date(1990, 0, 1)\n"
            "lastDate: new Date(2040, 0, 1)\n"
            "property var given: []\n"
            "selectableDayPredicate: date => { given = [date.getFullYear(), date.getMonth(),\n"
            "    date.getDate()]; return true }\n"
            "onDateChosen: date => given = [date.getFullYear(), date.getMonth(), date.getDate()]\n"
            "function said(date) { return date.getFullYear() * 10000 + (date.getMonth() + 1)"
            " * 100\n"
            "    + date.getDate() }\n"
            // what comes back, from the start, the middle and the end of the day
            "function through(year, month, day, noMidnight) {\n"
            "    let wrong = 0\n"
            "    const wanted = year * 10000 + (month + 1) * 100 + day\n"
            "    for (const time of [[0, 0], [23, 59], [12, 0]]) {\n"
            "        const given = new Date(year, month, day, time[0], time[1])\n"
            // Where the engine makes another day of the ends, that is the one that was given:
            // dayWithoutMidnight() says which, and noon is always this day
            "        const expected = noMidnight && time[0] !== 12 ? said(given) : wanted\n"
            "        currentDate = given\n"
            "        wrong += said(currentDate) !== expected\n"
            "        initialDate = given\n"
            "        reset()\n"
            "        wrong += said(selectedDate) !== expected\n"
            "        wrong += selectedDay !== today\n"
            "    }\n"
            "    allows(today, selectableDayPredicate)\n"
            "    wrong += given[0] * 10000 + (given[1] + 1) * 100 + given[2] !== wanted\n"
            "    given = []\n"
            "    chooseDay(today)\n"
            "    wrong += given[0] * 10000 + (given[1] + 1) * 100 + given[2] !== wanted\n"
            "    return wrong\n"
            "} }");
    QVERIFY(dates);
    const QByteArray here = qgetenv("TZ");
    const bool apia = here == "Pacific/Apia";
    const QDate end(2013, 1, 1);
    for (QDate day(2009, 1, 1); day < end; day = day.addDays(1)) {
        // no moment of this one is a local time there
        if (apia && day == QDate(2011, 12, 30))
            continue;
        const bool moved = day.startOfDay().time().hour() > 0
                || std::any_of(std::begin(withoutMidnight), std::end(withoutMidnight),
                               [&](const WithoutMidnight &one) {
                                   return here == one.zone && day == one.day;
                               });
        QVariant wrong;
        QVERIFY(QMetaObject::invokeMethod(dates.get(), "through", Q_RETURN_ARG(QVariant, wrong),
                                          Q_ARG(QVariant, day.year()),
                                          Q_ARG(QVariant, day.month() - 1),
                                          Q_ARG(QVariant, day.day()),
                                          Q_ARG(QVariant, moved)));
        QVERIFY2(wrong.toInt() == 0, qPrintable(day.toString(Qt::ISODate)));
    }
}

// A moment that C++ gives in UTC, with an offset or in a zone of its own is the day it is in
// local time, whether C++ sets it on the property or a date of JavaScript brings it, and for
// every property
void tst_CalendarDates::momentOfCpp()
{
    const QByteArray here = qgetenv("TZ");
    const QDate day(2026, 3, 14);
    struct Moment
    {
        const char *name;
        QDateTime moment;
        int berlin;
        int newYork;
        int kiritimati; // UTC+14
    };
    const Moment moments[] = {
        { "late in UTC", QDateTime(day, QTime(23, 30), QTimeZone::UTC), 15, 14, 15 },
        { "start of the day in UTC", QDateTime(day, QTime(0, 0), QTimeZone::UTC), 14, 13, 14 },
        { "late in India",
          QDateTime(day, QTime(23, 30), QTimeZone::fromSecondsAheadOfUtc(19800)), 14, 14, 15 },
        { "late by an offset in the west",
          QDateTime(day, QTime(23, 30), QTimeZone::fromSecondsAheadOfUtc(-28800)), 15, 15, 15 },
        { "early in Tokyo", QDateTime(day, QTime(1, 0), QTimeZone("Asia/Tokyo")), 13, 13, 14 },
    };
    const auto range = u"id: dates; firstDate: new Date(2001, 0, 1)\n"
                       "lastDate: new Date(2031, 0, 1)\n"
                       "function take(name, moment) { dates[name] = new Date(moment.getTime()) }"_s;
    const struct
    {
        QString type;
        QList<QByteArray> properties;
    } pickers[] = {
        { u"CalendarDates"_s, { "firstDate", "lastDate", "currentDate", "initialDate" } },
        { u"CalendarYears"_s, { "firstDate", "lastDate", "currentDate", "selectedDate" } },
    };
    for (const Moment &one : moments) {
        QVERIFY2(one.moment.isValid(), one.name);
        const QDate local = one.moment.toLocalTime().date();
        // the days are written down for three of the zones
        if (here == "Europe/Berlin")
            QCOMPARE(local.day(), one.berlin);
        if (here == "America/New_York")
            QCOMPARE(local.day(), one.newYork);
        if (here == "Pacific/Kiritimati")
            QCOMPARE(local.day(), one.kiritimati);
        for (const auto &picker : pickers) {
            for (const QByteArray &property : picker.properties) {
                const auto made = [&] {
                    return create((picker.type + u" { "_s + range + u" }"_s).toUtf8());
                };
                const std::unique_ptr<QObject> byCpp = made();
                const std::unique_ptr<QObject> byScript = made();
                QVERIFY(byCpp && byScript);
                QVERIFY(byCpp->setProperty(property, one.moment));
                QVERIFY(QMetaObject::invokeMethod(byScript.get(), "take",
                                                  Q_ARG(QVariant, QString::fromLatin1(property)),
                                                  Q_ARG(QVariant, one.moment)));
                const auto shown = [&](const QObject *of) {
                    return QStringLiteral("%1, %2.%3: %4")
                            .arg(QLatin1String(one.name), picker.type,
                                 QLatin1String(property),
                                 of->property(property).toDateTime().date().toString(
                                         Qt::ISODate));
                };
                const auto expected = QStringLiteral("%1, %2.%3: %4")
                                              .arg(QLatin1String(one.name), picker.type,
                                                   QLatin1String(property),
                                                   local.toString(Qt::ISODate));
                QCOMPARE(shown(byScript.get()), expected);
                QCOMPARE(shown(byCpp.get()), expected);
            }
        }
    }
    // A QDate that C++ sets on the property itself is the start of the day in local time
    const auto dates = create("CalendarDates { firstDate: new Date(2001, 0, 1)\n"
                              "lastDate: new Date(2031, 0, 1) }");
    QVERIFY(dates);
    QVERIFY(dates->setProperty("currentDate", day));
    QCOMPARE(dates->property("currentDate").toDateTime().date(), day);
}

// A QDate comes as the start of the day in UTC, which is the day before west of Greenwich. That is
// what the head of CalendarDatePicker.qml tells, and the ways out of it.
void tst_CalendarDates::dateOfCpp()
{
    Backend backend;
    m_engine.setObjectOwnership(&backend, QJSEngine::CppOwnership);
    m_engine.globalObject().setProperty(u"backend"_s, m_engine.newQObject(&backend));
    const auto dates = create("CalendarDates { firstDate: backend.day; lastDate: backend.start\n"
                              "currentDate: new Date(backend.day.getUTCFullYear(),\n"
                              "    backend.day.getUTCMonth(), backend.day.getUTCDate()) }");
    m_engine.globalObject().deleteProperty(u"backend"_s);
    QVERIFY(dates);
    const auto *calendar = qobject_cast<CalendarDates *>(dates.get());
    const QByteArray zone = qgetenv("TZ");
    if (zone == "America/New_York")
        QCOMPARE(calendar->firstDayDate(), QDate(2016, 3, 13));
    if (zone == "Asia/Kolkata" || zone == "UTC")
        QCOMPARE(calendar->firstDayDate(), QDate(2016, 3, 14));
    QCOMPARE(calendar->lastDayDate(), QDate(2016, 3, 14));
    QCOMPARE(calendar->currentDay(), QDate(2016, 3, 14));
}

void tst_CalendarDates::months()
{
    const int january = 2016 * 12;
    QCOMPARE(CalendarDates::daysIn(january), 31);
    QCOMPARE(CalendarDates::daysIn(january + 1), 29);
    QCOMPARE(CalendarDates::daysIn(2015 * 12 + 1), 28);
    QCOMPARE(CalendarDates::daysIn(1900 * 12 + 1), 28);
    QCOMPARE(CalendarDates::daysIn(2000 * 12 + 1), 29);
    QCOMPARE(QDate::fromJulianDay(CalendarDates::firstDayOf(january + 11)), QDate(2016, 12, 1));
    // the first of January 2016 is a Friday
    QCOMPARE(CalendarDates::freePlaces(january, QLocale(u"en_US"_s)), 5);
    QCOMPARE(CalendarDates::freePlaces(january, QLocale(u"de_DE"_s)), 4);
    // the first of February 2015 is a Sunday
    QCOMPARE(CalendarDates::freePlaces(2015 * 12 + 1, QLocale(u"en_US"_s)), 0);
    QCOMPARE(CalendarDates::freePlaces(2015 * 12 + 1, QLocale(u"de_DE"_s)), 6);
}

void tst_CalendarDates::weekdays()
{
    const QLocale english(u"en_US"_s);
    const QLocale german(u"de_DE"_s);
    QString en;
    QString de;
    for (int i = 0; i < 7; ++i) {
        en += CalendarDates::weekdayText(i, english);
        de += CalendarDates::weekdayText(i, german);
        QCOMPARE(CalendarDates::weekdayAt(i, english), i == 0 ? 7 : i);
        QCOMPARE(CalendarDates::weekdayAt(i, german), i + 1);
    }
    QCOMPARE(en, u"SMTWTFS"_s);
    QCOMPARE(de, u"MDMDFSS"_s);
}

// material_localizations.dart:860-895 in English
void tst_CalendarDates::texts()
{
    const QLocale english(u"en_US"_s);
    const int day = int(QDate(2016, 1, 23).toJulianDay());
    QCOMPARE(CalendarDates::monthText(2016 * 12, english), u"January 2016"_s);
    QCOMPARE(CalendarDates::fullText(day, english), u"Saturday, January 23, 2016"_s);
    QCOMPARE(CalendarDates::numberText(2016, english), u"2016"_s);
    QCOMPARE(CalendarDates::monthText(2016 * 12 + 2, QLocale(u"de_DE"_s)), u"M\u00e4rz 2016"_s);
    QCOMPARE(CalendarDates::numberText(15, QLocale(u"ar_EG"_s)), u"\u0661\u0665"_s);
}

QTEST_MAIN(tst_CalendarDates)
#include "tst_calendardates.moc"
