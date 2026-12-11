// SPDX-License-Identifier: BSD-3-Clause
#include "motion/durations.h"

#include <QtTest/QTest>
#include <QtCore/QMetaProperty>

using Material3::Durations;

// Every duration against the source, as the constant C++ code reads and as the property
// QML reads.
class tst_Durations : public QObject
{
    Q_OBJECT

private slots:
    void values_data();
    void values();
    void nothingElse();
};

void tst_Durations::values_data()
{
    QTest::addColumn<int>("constant");
    QTest::addColumn<int>("milliseconds");

    QTest::newRow("short1") << Durations::short1 << 50; // motion_defaults_m3.g.dart:23
    QTest::newRow("short2") << Durations::short2 << 100; // motion_defaults_m3.g.dart:31
    QTest::newRow("short3") << Durations::short3 << 150; // motion_defaults_m3.g.dart:39
    QTest::newRow("short4") << Durations::short4 << 200; // motion_defaults_m3.g.dart:47
    QTest::newRow("medium1") << Durations::medium1 << 250; // motion_defaults_m3.g.dart:55
    QTest::newRow("medium2") << Durations::medium2 << 300; // motion_defaults_m3.g.dart:63
    QTest::newRow("medium3") << Durations::medium3 << 350; // motion_defaults_m3.g.dart:71
    QTest::newRow("medium4") << Durations::medium4 << 400; // motion_defaults_m3.g.dart:79
    QTest::newRow("long1") << Durations::long1 << 450; // motion_defaults_m3.g.dart:87
    QTest::newRow("long2") << Durations::long2 << 500; // motion_defaults_m3.g.dart:95
    QTest::newRow("long3") << Durations::long3 << 550; // motion_defaults_m3.g.dart:103
    QTest::newRow("long4") << Durations::long4 << 600; // motion_defaults_m3.g.dart:111
    QTest::newRow("extralong1") << Durations::extralong1 << 700; // motion_defaults_m3.g.dart:119
    QTest::newRow("extralong2") << Durations::extralong2 << 800; // motion_defaults_m3.g.dart:127
    QTest::newRow("extralong3") << Durations::extralong3 << 900; // motion_defaults_m3.g.dart:135
    QTest::newRow("extralong4") << Durations::extralong4 << 1000; // motion_defaults_m3.g.dart:143
}

void tst_Durations::values()
{
    QFETCH(int, constant);
    QFETCH(int, milliseconds);

    QCOMPARE(constant, milliseconds);
    // the row is named like the property
    const Durations durations;
    const QVariant property = durations.property(QTest::currentDataTag());
    QCOMPARE(property.metaType(), QMetaType::fromType<int>());
    QCOMPARE(property.toInt(), milliseconds);
}

// A property that is added gets its row above.
void tst_Durations::nothingElse()
{
    const QMetaObject &type = Durations::staticMetaObject;
    QCOMPARE(type.propertyCount() - type.propertyOffset(), 16);
    for (int i = type.propertyOffset(); i < type.propertyCount(); ++i)
        QVERIFY2(type.property(i).isConstant(), type.property(i).name());
}

QTEST_APPLESS_MAIN(tst_Durations)

#include "tst_durations.moc"
