// SPDX-License-Identifier: BSD-3-Clause
#include "motion/curves.h"

#include <QtTest/QTest>

using Material3::Curves;

// The framework's curves that C++ code of several parts evaluates (motion/curves.h), against
// the source (flutter 3.47.9: animation/curves.dart:93-95, 453-528, 1781-1787).
//
// The expected numbers were computed outside of this project's code, by the framework's
// rules: ThreePointCubic splits the square at its midpoint (0.166666, 0.4) and evaluates each
// half as a Cubic, by bisection until x is closer to the time than 0.001.
// Curves.easeInOutCubicEmphasized is ThreePointCubic((0.05, 0), (0.133333, 0.06),
// (0.166666, 0.4), (0.208333, 0.82), (0.25, 1)).
class tst_Curves : public QObject
{
    Q_OBJECT

private slots:
    void easeInOutCubicEmphasized_data();
    void easeInOutCubicEmphasized();
};

static constexpr qreal computedTolerance = 1e-9;

void tst_Curves::easeInOutCubicEmphasized_data()
{
    QTest::addColumn<qreal>("t");
    QTest::addColumn<qreal>("expected");
    QTest::newRow("0") << 0.0 << 0.0;
    QTest::newRow("0.02") << 0.02 << 0.003242187;
    QTest::newRow("0.1") << 0.1 << 0.093717154;
    // on both sides of the midpoint
    QTest::newRow("0.16") << 0.16 << 0.339477539;
    QTest::newRow("0.2") << 0.2 << 0.634308252;
    QTest::newRow("0.5") << 0.5 << 0.950837326;
    QTest::newRow("0.9") << 0.9 << 0.998832078;
    QTest::newRow("1") << 1.0 << 1.0;
}

void tst_Curves::easeInOutCubicEmphasized()
{
    QFETCH(qreal, t);
    QFETCH(qreal, expected);
    const double value = Curves::easeInOutCubicEmphasized.transform(t);
    QVERIFY2(qAbs(value - expected) < computedTolerance,
             qPrintable(QString::number(value, 'g', 12)));
}

QTEST_APPLESS_MAIN(tst_Curves)

#include "tst_curves.moc"
