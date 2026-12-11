// SPDX-License-Identifier: BSD-3-Clause
#include "state/statelayers.h"

#include <QtTest/QTest>
#include <QtCore/QMetaProperty>

using Material3::StateLayers;

// Every opacity against the source, as the constant C++ code reads and as the property
// QML reads.
class tst_StateLayers : public QObject
{
    Q_OBJECT

private slots:
    void values_data();
    void values();
    void nothingElse();
};

void tst_StateLayers::values_data()
{
    QTest::addColumn<qreal>("constant");
    QTest::addColumn<qreal>("expected");

    // filled_button_defaults_m3.g.dart:50
    QTest::newRow("hoverOpacity") << StateLayers::hoverOpacity << 0.08;
    // filled_button_defaults_m3.g.dart:53
    QTest::newRow("focusOpacity") << StateLayers::focusOpacity << 0.1;
    // filled_button_defaults_m3.g.dart:47
    QTest::newRow("pressedOpacity") << StateLayers::pressedOpacity << 0.1;
    // filled_button_defaults_m3.g.dart:38
    QTest::newRow("disabledContentOpacity") << StateLayers::disabledContentOpacity << 0.38;
    // filled_button_defaults_m3.g.dart:29
    QTest::newRow("disabledContainerOpacity") << StateLayers::disabledContainerOpacity << 0.12;
}

void tst_StateLayers::values()
{
    QFETCH(qreal, constant);
    QFETCH(qreal, expected);

    QCOMPARE(constant, expected);
    // the row is named like the property
    const StateLayers object;
    const QVariant property = object.property(QTest::currentDataTag());
    QCOMPARE(property.metaType(), QMetaType::fromType<qreal>());
    QCOMPARE(property.toReal(), expected);
}

// A property that is added gets its row above.
void tst_StateLayers::nothingElse()
{
    const QMetaObject &type = StateLayers::staticMetaObject;
    QCOMPARE(type.propertyCount() - type.propertyOffset(), 5);
    for (int i = type.propertyOffset(); i < type.propertyCount(); ++i)
        QVERIFY2(type.property(i).isConstant(), type.property(i).name());
}

QTEST_APPLESS_MAIN(tst_StateLayers)

#include "tst_statelayers.moc"
