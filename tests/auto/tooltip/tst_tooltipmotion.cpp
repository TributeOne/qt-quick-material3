// SPDX-License-Identifier: BSD-3-Clause
#include "tooltip/tooltipmotion.h"

#include <QtTest/QTest>

using Material3::TooltipMotion;

// The tooltip's numbers: its times, its fade and the rule of its place, against the
// source (tooltip.dart:426-433; flutter 3.47.9: widgets/raw_tooltip.dart:26-30,
// painting/geometry.dart:41-67, gestures/constants.dart:29, 65).
//
// The expected numbers of the curve were computed outside of this project's code, by the
// framework's rule for a Cubic (flutter 3.47.9: animation/curves.dart:396-427): bisection
// until x is closer to the time than 0.001.
class tst_TooltipMotion : public QObject
{
    Q_OBJECT

private slots:
    void constants();
    void opacity_data();
    void opacity();
    void position_data();
    void position();
};

void tst_TooltipMotion::constants()
{
    QCOMPARE(TooltipMotion::fadeInDuration, 150); // raw_tooltip.dart:28
    QCOMPARE(TooltipMotion::fadeOutDuration, 75); // raw_tooltip.dart:29
    QCOMPARE(TooltipMotion::waitDuration, 0); // tooltip.dart:431
    QCOMPARE(TooltipMotion::showDuration, 1500); // tooltip.dart:429
    QCOMPARE(TooltipMotion::exitDuration, 100); // tooltip.dart:430
    QCOMPARE(TooltipMotion::longPressTimeout, 500); // gestures/constants.dart:29
    QCOMPARE(TooltipMotion::touchSlop, 18.0); // gestures/constants.dart:65
    QCOMPARE(TooltipMotion::verticalOffset, 24.0); // tooltip.dart:426
    QCOMPARE(TooltipMotion::screenMargin, 10.0); // painting/geometry.dart:47
}

void tst_TooltipMotion::opacity_data()
{
    QTest::addColumn<qreal>("progress");
    QTest::addColumn<qreal>("expected");

    // Curves.fastOutSlowIn in both directions: the CurvedAnimation has no reverse curve
    // (raw_tooltip.dart:27, 552-556; flutter 3.47.9: animation/animations.dart:433-435)
    QTest::newRow("0") << 0.0 << 0.0;
    QTest::newRow("0.1") << 0.1 << 0.025724158;
    QTest::newRow("0.2") << 0.2 << 0.134864450;
    QTest::newRow("0.25") << 0.25 << 0.236986041;
    QTest::newRow("1/3") << 1.0 / 3.0 << 0.459025264;
    QTest::newRow("0.5") << 0.5 << 0.775580481;
    QTest::newRow("2/3") << 2.0 / 3.0 << 0.920695813;
    QTest::newRow("0.75") << 0.75 << 0.959560275;
    QTest::newRow("1") << 1.0 << 1.0;
    QTest::newRow("below") << -0.5 << 0.0;
    QTest::newRow("above") << 1.5 << 1.0;
}

void tst_TooltipMotion::opacity()
{
    QFETCH(qreal, progress);
    QFETCH(qreal, expected);
    QVERIFY2(qAbs(TooltipMotion::opacity(progress) - expected) < 1e-8,
             qPrintable(QString::number(TooltipMotion::opacity(progress), 'f', 9)));
}

void tst_TooltipMotion::position_data()
{
    QTest::addColumn<QSizeF>("size");
    QTest::addColumn<QSizeF>("childSize");
    QTest::addColumn<QPointF>("target");
    QTest::addColumn<bool>("preferBelow");
    QTest::addColumn<QPointF>("expected");

    const QSizeF window(360, 240);
    const QSizeF tooltip(100, 24);
    // 50 + 24 + 24 fits below (<= 230), 50 - 24 - 24 does not fit above (< 10)
    QTest::newRow("below") << window << tooltip << QPointF(180, 50) << true << QPointF(130, 74);
    QTest::newRow("only below, preferring above")
            << window << tooltip << QPointF(180, 50) << false << QPointF(130, 74);
    // 220 + 48 does not fit below, 220 - 48 fits above
    QTest::newRow("above") << window << tooltip << QPointF(180, 220) << true << QPointF(130, 172);
    // both fit: the preference decides
    QTest::newRow("both, below") << window << tooltip << QPointF(180, 120) << true
                                 << QPointF(130, 144);
    QTest::newRow("both, above") << window << tooltip << QPointF(180, 120) << false
                                 << QPointF(130, 72);
    // neither fits: the preference decides, and the place is clamped to the margin
    QTest::newRow("neither, below") << QSizeF(360, 60) << tooltip << QPointF(180, 30) << true
                                    << QPointF(130, 50);
    QTest::newRow("neither, above") << QSizeF(360, 60) << tooltip << QPointF(180, 30) << false
                                    << QPointF(130, 10);
    // centered on the target, but at least 10 from the window's left and right edges
    QTest::newRow("left edge") << window << tooltip << QPointF(20, 50) << true << QPointF(10, 74);
    QTest::newRow("right edge") << window << tooltip << QPointF(350, 50) << true
                                << QPointF(250, 74);
    // no room for the two margins beside it: centered in the window
    QTest::newRow("wide") << window << QSizeF(345, 24) << QPointF(20, 50) << true
                          << QPointF(7.5, 74);
    QTest::newRow("exactly the margins") << window << QSizeF(340, 24) << QPointF(20, 50) << true
                                         << QPointF(10, 74);
}

void tst_TooltipMotion::position()
{
    QFETCH(QSizeF, size);
    QFETCH(QSizeF, childSize);
    QFETCH(QPointF, target);
    QFETCH(bool, preferBelow);
    QFETCH(QPointF, expected);
    QCOMPARE(TooltipMotion::position(size, childSize, target, TooltipMotion::verticalOffset,
                                     preferBelow),
             expected);
}

QTEST_APPLESS_MAIN(tst_TooltipMotion)

#include "tst_tooltipmotion.moc"
