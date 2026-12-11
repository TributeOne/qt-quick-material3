// SPDX-License-Identifier: BSD-3-Clause
#include "elevation/elevations.h"

#include <QtTest/QTest>
#include <QtCore/QMetaProperty>

using Material3::Elevations;

// Every elevation level against the source, as the constant C++ code reads and as the
// property QML reads.
class tst_Elevations : public QObject
{
    Q_OBJECT

private slots:
    void values_data();
    void values();
    void nothingElse();
};

void tst_Elevations::values_data()
{
    QTest::addColumn<qreal>("constant");
    QTest::addColumn<qreal>("expected");

    // elevation_overlay.dart:164, app_bar_defaults_m3.g.dart:13
    QTest::newRow("level0") << Elevations::level0 << 0.0;
    // elevation_overlay.dart:165, card_defaults_m3.g.dart:12
    QTest::newRow("level1") << Elevations::level1 << 1.0;
    // elevation_overlay.dart:166, app_bar_defaults_m3.g.dart:14
    QTest::newRow("level2") << Elevations::level2 << 3.0;
    // elevation_overlay.dart:167, dialog_defaults_m3.g.dart:14
    QTest::newRow("level3") << Elevations::level3 << 6.0;
    // elevation_overlay.dart:168, fab_defaults_m3.g.dart:15
    QTest::newRow("level4") << Elevations::level4 << 8.0;
    QTest::newRow("level5") << Elevations::level5 << 12.0; // elevation_overlay.dart:169
}

void tst_Elevations::values()
{
    QFETCH(qreal, constant);
    QFETCH(qreal, expected);

    QCOMPARE(constant, expected);
    // the row is named like the property
    const Elevations object;
    const QVariant property = object.property(QTest::currentDataTag());
    QCOMPARE(property.metaType(), QMetaType::fromType<qreal>());
    QCOMPARE(property.toReal(), expected);
}

// A property that is added gets its row above.
void tst_Elevations::nothingElse()
{
    const QMetaObject &type = Elevations::staticMetaObject;
    QCOMPARE(type.propertyCount() - type.propertyOffset(), 6);
    for (int i = type.propertyOffset(); i < type.propertyCount(); ++i)
        QVERIFY2(type.property(i).isConstant(), type.property(i).name());
}

QTEST_APPLESS_MAIN(tst_Elevations)

#include "tst_elevations.moc"
