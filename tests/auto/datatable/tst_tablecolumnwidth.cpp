// SPDX-License-Identifier: BSD-3-Clause
#include "datatable/tablecolumnwidth.h"

#include <QtTest/QTest>

#include <cmath>
#include <limits>

using Material3::TableColumn;
using Material3::TableColumnWidth;
using Material3::TableColumnWidths;
using Material3::tableColumnWidths;

// How a table gives its columns their widths (flutter: rendering/table.dart, _computeColumnWidths):
// the numbers follow from the four steps written there.
class tst_TableColumnWidth : public QObject
{
    Q_OBJECT

private slots:
    void kinds();
    void flexes();
    void computes_data();
    void computes();
    void asksForTheLeastOnlyWhereItIsTooWide();
};

static const qreal unbounded = std::numeric_limits<qreal>::infinity();
static const TableColumnWidths make;

void tst_TableColumnWidth::kinds()
{
    QCOMPARE(make.intrinsic().width(70, 400), 70.0);
    QCOMPARE(make.fixed(50).width(70, 400), 50.0);
    QCOMPARE(make.fraction(0.25).width(70, 400), 100.0);
    QCOMPARE(make.fraction(0.25).width(70, unbounded), 0.0);
    QCOMPARE(make.flex(2).width(70, 400), 0.0);
    QCOMPARE(make.max(make.fixed(50), make.intrinsic()).width(70, 400), 70.0);
    QCOMPARE(make.min(make.fixed(50), make.intrinsic()).width(70, 400), 50.0);
    QVERIFY(!TableColumnWidth().isSet());
    QVERIFY(make.fixed(50) == make.fixed(50));
    QVERIFY(make.fixed(50) != make.fixed(51));
    QVERIFY(make.max(make.fixed(1), make.fixed(2)) != make.max(make.fixed(1), make.fixed(3)));
}

void tst_TableColumnWidth::flexes()
{
    QVERIFY(!make.intrinsic().flex());
    QVERIFY(!make.fixed(50).flex());
    QCOMPARE(make.intrinsic(3).flex().value(), 3.0);
    QCOMPARE(make.flex(2).flex().value(), 2.0);
    QCOMPARE(make.max(make.fixed(50), make.flex(2)).flex().value(), 2.0);
    QCOMPARE(make.max(make.flex(3), make.flex(2)).flex().value(), 3.0);
    QCOMPARE(make.min(make.flex(3), make.flex(2)).flex().value(), 2.0);
}

void tst_TableColumnWidth::computes_data()
{
    QTest::addColumn<QList<TableColumnWidth>>("kinds");
    QTest::addColumn<QList<qreal>>("contents");
    QTest::addColumn<QList<qreal>>("least");
    QTest::addColumn<qreal>("minimum");
    QTest::addColumn<qreal>("maximum");
    QTest::addColumn<QList<qreal>>("expected");

    const TableColumnWidth own = make.intrinsic();
    const TableColumnWidth rest = make.intrinsic(1);
    using Kinds = QList<TableColumnWidth>;
    using Widths = QList<qreal>;
    QTest::newRow("as wide as they want")
            << Kinds { own, rest } << Widths { 70, 50 } << Widths { 10, 10 } << 0.0 << unbounded
            << Widths { 70, 50 };
    QTest::newRow("one gets what is left")
            << Kinds { own, rest } << Widths { 70, 50 } << Widths { 10, 10 } << 300.0 << 300.0
            << Widths { 70, 230 };
    QTest::newRow("a loose table with a flex fills its room")
            << Kinds { own, rest } << Widths { 70, 50 } << Widths { 10, 10 } << 0.0 << 300.0
            << Widths { 70, 230 };
    QTest::newRow("shares of what is left")
            << Kinds { make.fixed(100), make.flex(1), make.flex(3) } << Widths { 0, 0, 0 }
            << Widths { 0, 0, 0 } << 300.0 << 300.0 << Widths { 100, 50, 150 };
    QTest::newRow("a share that is less than the content")
            << Kinds { rest, rest } << Widths { 120, 20 } << Widths { 10, 10 } << 200.0 << 200.0
            // the second is 100 before both shrink by 20: a column takes its share of what the one
            // before it has left, again and again (flutter: rendering/table.dart:1187-1208)
            << Widths { 320.0 / 3, 280.0 / 3 };
    QTest::newRow("without a flex all grow alike")
            << Kinds { own, own } << Widths { 70, 50 } << Widths { 10, 10 } << 200.0 << 200.0
            << Widths { 110, 90 };
    QTest::newRow("too wide, the one with a flex shrinks first")
            << Kinds { own, rest } << Widths { 100, 200 } << Widths { 40, 50 } << 200.0 << 200.0
            << Widths { 100, 100 };
    QTest::newRow("then the others")
            << Kinds { own, rest } << Widths { 100, 200 } << Widths { 40, 120 } << 200.0 << 200.0
            << Widths { 80, 120 };
    QTest::newRow("alike down to the least")
            << Kinds { own, own } << Widths { 100, 200 } << Widths { 80, 20 } << 200.0 << 200.0
            << Widths { 80, 120 };
    QTest::newRow("never below the least")
            << Kinds { own, own } << Widths { 100, 200 } << Widths { 80, 60 } << 50.0 << 50.0
            << Widths { 80, 60 };
    QTest::newRow("a fixed one keeps its width")
            << Kinds { make.fixed(100), own } << Widths { 0, 200 } << Widths { 0, 20 } << 150.0
            << 150.0 << Widths { 100, 50 };
}

void tst_TableColumnWidth::computes()
{
    QFETCH(QList<TableColumnWidth>, kinds);
    QFETCH(QList<qreal>, contents);
    QFETCH(QList<qreal>, least);
    QFETCH(qreal, minimum);
    QFETCH(qreal, maximum);
    QFETCH(QList<qreal>, expected);

    QList<TableColumn> columns;
    for (qsizetype i = 0; i < kinds.size(); ++i)
        columns.append({ kinds.at(i), contents.at(i) });
    const QList<qreal> widths = tableColumnWidths(columns, minimum, maximum,
                                                  [&](int column) { return least.at(column); });
    QCOMPARE(widths.size(), expected.size());
    for (qsizetype i = 0; i < widths.size(); ++i) {
        QVERIFY2(std::abs(widths.at(i) - expected.at(i)) < 1e-6,
                 qPrintable(QStringLiteral("%1: %2 and not %3").arg(i).arg(widths.at(i))
                                    .arg(expected.at(i))));
    }
}

void tst_TableColumnWidth::asksForTheLeastOnlyWhereItIsTooWide()
{
    int asked = 0;
    const QList<TableColumn> columns { { make.intrinsic(), 100 }, { make.intrinsic(1), 100 } };
    const auto least = [&asked](int) {
        ++asked;
        return 10.0;
    };
    tableColumnWidths(columns, 0, unbounded, least);
    tableColumnWidths(columns, 300, 300, least);
    QCOMPARE(asked, 0);
    tableColumnWidths(columns, 150, 150, least);
    QCOMPARE(asked, 2);
}

QTEST_APPLESS_MAIN(tst_TableColumnWidth)

#include "tst_tablecolumnwidth.moc"
