// SPDX-License-Identifier: BSD-3-Clause
#include "timepicker/timeformat.h"
#include "timepicker/timeofday.h"

#include <QtGui/QGuiApplication>
#include <QtQml/QQmlComponent>
#include <QtQml/QQmlEngine>
#include <QtTest/QTest>
#include <QtCore/QProcess>

#include <memory>

using namespace Qt::StringLiterals;

using Material3::TimeFormat;
using Material3::TimeOfDay;

// What an app of C++ hands to QML and gets back
class Backend : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QTime time MEMBER m_time CONSTANT)

public:
    Q_INVOKABLE void take(int hour, int minute) { m_taken = QTime(hour, minute); }

    QTime m_time;
    QTime m_taken;
};

// The value type timeOfDay (timeofday.h; time.dart) and how a language writes a time
// (timeformat.h; flutter: flutter_localizations/lib/src/material_localizations.dart)
class tst_TimeOfDay : public QObject
{
    Q_OBJECT

private slots:
    void numbers();
    void inQml_data();
    void inQml();
    void ofADate();
    void ofAText();
    void compared();
    void zones_data();
    void zones();
    void inZone();
    void formats_data();
    void formats();
    void always24();
    void texts();

private:
    std::unique_ptr<QObject> create(const QByteArray &code);

    QQmlEngine m_engine;
};

std::unique_ptr<QObject> tst_TimeOfDay::create(const QByteArray &code)
{
    QQmlComponent component(&m_engine);
    component.setData("import QtQml\nimport Material3\nQtObject { " + code + " }", QUrl());
    std::unique_ptr<QObject> object(component.create());
    if (!object)
        qWarning().noquote() << component.errorString();
    return object;
}

void tst_TimeOfDay::numbers()
{
    QVERIFY(TimeOfDay().isValid());
    QCOMPARE(TimeOfDay().toTime(), QTime(0, 0));
    QCOMPARE(TimeOfDay(0, 5).hourOfPeriod(), 12);
    QCOMPARE(TimeOfDay(12, 5).hourOfPeriod(), 12);
    QCOMPARE(TimeOfDay(13, 5).hourOfPeriod(), 1);
    QVERIFY(!TimeOfDay(11, 59).isPm());
    QVERIFY(TimeOfDay(12, 0).isPm());
    for (int minute = 0; minute < 24 * 60; ++minute) {
        const QTime time(minute / 60, minute % 60);
        QCOMPARE(TimeOfDay::fromTime(time).toTime(), time);
    }
    // without the seconds
    QCOMPARE(TimeOfDay::fromTime(QTime(23, 59, 59, 999)), TimeOfDay(23, 59));
    QVERIFY(!TimeOfDay::fromTime(QTime()).isValid());
    QVERIFY(!TimeOfDay(24, 0).isValid());
    QVERIFY(!TimeOfDay(-1, 0).isValid());
    QVERIFY(!TimeOfDay(0, 60).isValid());
    QVERIFY(!TimeOfDay(24, 0).toTime().isValid());
}

void tst_TimeOfDay::inQml_data()
{
    QTest::addColumn<QByteArray>("code");
    QTest::addColumn<int>("hour");
    QTest::addColumn<int>("minute");
    QTest::newRow("both") << "({ hour: 7, minute: 15 })"_ba << 7 << 15;
    QTest::newRow("last") << "({ hour: 23, minute: 59 })"_ba << 23 << 59;
    // what is left out is 0
    QTest::newRow("hour") << "({ hour: 7 })"_ba << 7 << 0;
    QTest::newRow("minute") << "({ minute: 15 })"_ba << 0 << 15;
    QTest::newRow("undefined") << "({ hour: undefined, minute: 15 })"_ba << 0 << 15;
    // a text that is a number is one
    QTest::newRow("text") << "({ hour: \"7\", minute: 15 })"_ba << 7 << 15;
    // what a clock does not have
    QTest::newRow("24") << "({ hour: 24, minute: 0 })"_ba << -1 << 0;
    QTest::newRow("60") << "({ hour: 0, minute: 60 })"_ba << 0 << -1;
    QTest::newRow("negative") << "({ hour: -1, minute: 5 })"_ba << -1 << 5;
    QTest::newRow("fraction") << "({ hour: 7.5, minute: 15 })"_ba << -1 << 15;
    QTest::newRow("small fraction") << "({ hour: 7, minute: 59.5 })"_ba << 7 << -1;
    QTest::newRow("nan") << "({ hour: NaN, minute: 15 })"_ba << -1 << 15;
    QTest::newRow("infinity") << "({ hour: 7, minute: Infinity })"_ba << 7 << -1;
    QTest::newRow("huge") << "({ hour: 1e300, minute: 0 })"_ba << -1 << 0;
}

void tst_TimeOfDay::inQml()
{
    QFETCH(QByteArray, code);
    QFETCH(int, hour);
    QFETCH(int, minute);
    const auto object = create("property timeOfDay time: " + code
                               + "\nreadonly property var read: [time.hour, time.minute,"
                                 " time.valid]");
    QVERIFY(object);
    const auto time = object->property("time").value<TimeOfDay>();
    QCOMPARE(time.hour(), hour);
    QCOMPARE(time.minute(), minute);
    const QVariantList read = object->property("read").toList();
    QCOMPARE(read.at(0).toDouble(), double(hour));
    QCOMPARE(read.at(1).toDouble(), double(minute));
    QCOMPARE(read.at(2).toBool(), hour >= 0 && minute >= 0);
}

// What the head of timeofday.h says of a Date: it is 0:00, and without a warning. When this fails
// Qt has changed and the sentence has to.
void tst_TimeOfDay::ofADate()
{
    const auto object = create("property date now: new Date(2026, 2, 14, 7, 15)\n"
                               "property timeOfDay wrong: now\n"
                               "property timeOfDay right: ({ hour: now.getHours(),"
                               " minute: now.getMinutes() })");
    QVERIFY(object);
    QCOMPARE(object->property("wrong").value<TimeOfDay>(), TimeOfDay(0, 0));
    QCOMPARE(object->property("right").value<TimeOfDay>(), TimeOfDay(7, 15));
}

// A text that is no number is none here either
void tst_TimeOfDay::ofAText()
{
    const auto object = create("property timeOfDay time: ({ hour: \"seven\", minute: 15 })");
    QVERIFY(object);
    const TimeOfDay time = object->property("time").value<TimeOfDay>();
    QVERIFY(!time.isValid());
    QCOMPARE(time.hour(), -1);
    QCOMPARE(time.minute(), 15);
}

void tst_TimeOfDay::compared()
{
    QVERIFY(TimeOfDay(7, 15) == TimeOfDay(7, 15));
    QVERIFY(TimeOfDay(7, 15) != TimeOfDay(7, 16));
    QVERIFY(TimeOfDay(7, 15) != TimeOfDay(8, 15));
    // a property tells no change to the same time
    const auto object = create("property timeOfDay time: ({ hour: 7, minute: 15 })\n"
                               "property int told: 0; onTimeChanged: told++\n"
                               "Component.onCompleted: { told = 0; time = { hour: 7, minute: 15 };"
                               " time = { hour: 7, minute: 16 } }");
    QVERIFY(object);
    QCOMPARE(object->property("told").toInt(), 1);
}

void tst_TimeOfDay::zones_data()
{
    QTest::addColumn<QByteArray>("zone");
    // also those whose offset was another one in 1970, and that of Liberia then, 44:30
    for (const char *zone :
         { "UTC", "America/New_York", "Pacific/Kiritimati", "Asia/Kolkata", "Europe/London",
           "Africa/Cairo", "Africa/Monrovia", "Pacific/Apia" })
        QTest::newRow(zone) << QByteArray(zone);
}

// The zone of a program is that of its start
void tst_TimeOfDay::zones()
{
    QFETCH(QByteArray, zone);
    QProcess program;
    QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
    environment.insert(QStringLiteral("TZ"), QString::fromLatin1(zone));
    program.setProcessEnvironment(environment);
    program.setProcessChannelMode(QProcess::MergedChannels);
    program.start(QCoreApplication::applicationFilePath(), { u"inZone"_s });
    QVERIFY(program.waitForFinished(60000));
    const QByteArray output = program.readAll();
    QVERIFY2(program.exitStatus() == QProcess::NormalExit && program.exitCode() == 0,
             output.constData());
    QVERIFY2(output.contains("zone: " + zone), output.constData());
}

// A QTime of C++ goes into QML and back as docs/components.md says
void tst_TimeOfDay::inZone()
{
    qInfo().noquote() << "zone:" << qgetenv("TZ");
    Backend backend;
    for (const QTime time : { QTime(0, 0), QTime(7, 15), QTime(12, 0), QTime(23, 59) }) {
        backend.m_time = time;
        const auto object = create(
                "property QtObject backend\n"
                "property timeOfDay time\n"
                "function read() { time = { hour: backend.time.getHours(),"
                " minute: backend.time.getMinutes() } }\n"
                "function write() { backend.take(time.hour, time.minute) }");
        QVERIFY(object);
        object->setProperty("backend", QVariant::fromValue(&backend));
        QVERIFY(QMetaObject::invokeMethod(object.get(), "read"));
        QCOMPARE(object->property("time").value<TimeOfDay>(), TimeOfDay::fromTime(time));
        QVERIFY(QMetaObject::invokeMethod(object.get(), "write"));
        QCOMPARE(backend.m_taken, time);
    }
}

void tst_TimeOfDay::formats_data()
{
    QTest::addColumn<QString>("format");
    QTest::addColumn<bool>("twelve");
    QTest::addColumn<bool>("periodFirst");
    QTest::addColumn<bool>("twoDigits");
    QTest::addColumn<QString>("separator");
    QTest::newRow("en_US") << u"h:mm\u202fAP"_s << true << false << false << u":"_s;
    QTest::newRow("de_DE") << u"HH:mm"_s << false << false << true << u":"_s;
    QTest::newRow("es") << u"H:mm"_s << false << false << false << u":"_s;
    QTest::newRow("fi") << u"H.mm"_s << false << false << false << u"."_s;
    QTest::newRow("ko") << u"AP h:mm"_s << true << true << false << u":"_s;
    QTest::newRow("zh_TW") << u"APh:mm"_s << true << true << false << u":"_s;
    QTest::newRow("en_IN") << u"hh:mm ap"_s << true << false << true << u":"_s;
    // as, gu and kn, of which the source has none
    QTest::newRow("as") << u"AP h.mm"_s << true << true << false << u"."_s;
    QTest::newRow("gu") << u"hh:mm AP"_s << true << false << true << u":"_s;
    QTest::newRow("a") << u"h:mm a"_s << true << false << false << u":"_s;
    // text of the format, with the spaces around it
    QTest::newRow("fr_CA") << u"HH 'h' mm"_s << false << false << true << u"h"_s;
    QTest::newRow("bg") << u"H:mm '\u0447'."_s << false << false << false << u":"_s;
    QTest::newRow("quote") << u"HH''mm"_s << false << false << true << u"'"_s;
    QTest::newRow("quoted letters") << u"'at' HH:mm 'h'"_s << false << false << true << u":"_s;
    // h counts to 12 only with AM and PM
    QTest::newRow("h alone") << u"h:mm"_s << false << false << false << u":"_s;
    QTest::newRow("H with AP") << u"H:mm AP"_s << false << false << false << u":"_s;
    // marks of the writing direction are not seen
    QTest::newRow("marks") << u"\u200fHH\u200f:\u200fmm"_s << false << false << true << u":"_s;
    QTest::newRow("nothing between") << u"HHmm"_s << false << false << true << u":"_s;
    QTest::newRow("seconds") << u"HH:mm:ss"_s << false << false << true << u":"_s;
    QTest::newRow("open quote") << u"HH:mm 'x"_s << false << false << true << u":"_s;
    QTest::newRow("empty") << QString() << false << false << false << u":"_s;
}

void tst_TimeOfDay::formats()
{
    QFETCH(QString, format);
    const TimeFormat read = TimeFormat::read(format);
    QTEST(read.twelveHour, "twelve");
    QTEST(read.periodFirst, "periodFirst");
    QTEST(read.twoDigits, "twoDigits");
    QTEST(read.separator, "separator");
}

// flutter_localizations/lib/src/material_localizations.dart:709-720
void tst_TimeOfDay::always24()
{
    const TimeFormat english = TimeFormat::of(QLocale(u"en_US"_s), true);
    QVERIFY(!english.twelveHour);
    QVERIFY(english.twoDigits);
    const TimeFormat korean = TimeFormat::of(QLocale(u"ko_KR"_s), true);
    QVERIFY(!korean.twelveHour);
    QVERIFY(!korean.periodFirst);
    // one of 24 hours stays as it is
    const TimeFormat spanish = TimeFormat::of(QLocale(u"es_ES"_s), true);
    QVERIFY(!spanish.twoDigits);
}

void tst_TimeOfDay::texts()
{
    const QLocale english(u"en_US"_s);
    TimeFormat format;
    format.twelveHour = true;
    QCOMPARE(format.hourText(0, english), u"12"_s);
    QCOMPARE(format.hourText(7, english), u"7"_s);
    QCOMPARE(format.hourText(19, english), u"7"_s);
    format.twoDigits = true;
    QCOMPARE(format.hourText(19, english), u"07"_s);
    format.twelveHour = false;
    QCOMPARE(format.hourText(0, english), u"00"_s);
    QCOMPARE(format.hourText(19, english), u"19"_s);
    format.twoDigits = false;
    QCOMPARE(format.hourText(0, english), u"0"_s);
    QCOMPARE(TimeFormat::minuteText(5, english), u"05"_s);
    QCOMPARE(TimeFormat::minuteText(15, english), u"15"_s);
    QCOMPARE(TimeFormat::minuteText(5, QLocale(u"ar_EG"_s)), u"\u0660\u0665"_s);
}

QTEST_MAIN(tst_TimeOfDay)
#include "tst_timeofday.moc"
