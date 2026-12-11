// SPDX-License-Identifier: BSD-3-Clause
#include "shape/shapes.h"

#include <QtTest/QTest>
#include <QtCore/QMetaProperty>

using Material3::Shapes;

// Every corner radius against the source, as the constant C++ code reads and as the
// property QML reads. That Shapes.full draws a stadium is tested in tst_shapes.qml.
class tst_Shapes : public QObject
{
    Q_OBJECT

private slots:
    void values_data();
    void values();
    void nothingElse();
};

void tst_Shapes::values_data()
{
    QTest::addColumn<qreal>("constant");
    QTest::addColumn<qreal>("expected");

    // list_tile_defaults_m3.g.dart:16: a RoundedRectangleBorder without a radius
    QTest::newRow("none") << Shapes::none << 0.0;
    QTest::newRow("extraSmall") << Shapes::extraSmall << 4.0; // menu_defaults_m3.g.dart:19
    QTest::newRow("small") << Shapes::small << 8.0; // chip_defaults_m3.g.dart:14
    QTest::newRow("medium") << Shapes::medium << 12.0; // card_defaults_m3.g.dart:28
    QTest::newRow("large") << Shapes::large << 16.0; // fab_defaults_m3.g.dart:47
    QTest::newRow("extraLarge") << Shapes::extraLarge << 28.0; // dialog_defaults_m3.g.dart:15
    // filled_button_defaults_m3.g.dart:122: a StadiumBorder, which has no number. The
    // value is this project's: larger than half of any item.
    QTest::newRow("full") << Shapes::full << 1000000.0;
    QTest::newRow("extraSmallTop") << Shapes::extraSmallTop << 4.0; // input_border.dart:156
    // bottom_sheet_defaults_m3.g.dart:16
    QTest::newRow("extraLargeTop") << Shapes::extraLargeTop << 28.0;
    QTest::newRow("largeStart") << Shapes::largeStart << 16.0; // drawer_defaults_m3.g.dart:40
    QTest::newRow("largeEnd") << Shapes::largeEnd << 16.0; // drawer_defaults_m3.g.dart:32
}

void tst_Shapes::values()
{
    QFETCH(qreal, constant);
    QFETCH(qreal, expected);

    QCOMPARE(constant, expected);
    // the row is named like the property
    const Shapes object;
    const QVariant property = object.property(QTest::currentDataTag());
    QCOMPARE(property.metaType(), QMetaType::fromType<qreal>());
    QCOMPARE(property.toReal(), expected);
}

// A property that is added gets its row above.
void tst_Shapes::nothingElse()
{
    const QMetaObject &type = Shapes::staticMetaObject;
    QCOMPARE(type.propertyCount() - type.propertyOffset(), 11);
    for (int i = type.propertyOffset(); i < type.propertyCount(); ++i)
        QVERIFY2(type.property(i).isConstant(), type.property(i).name());
}

QTEST_APPLESS_MAIN(tst_Shapes)

#include "tst_shapes.moc"
