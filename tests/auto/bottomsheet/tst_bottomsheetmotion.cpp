// SPDX-License-Identifier: BSD-3-Clause
#include "bottomsheet/bottomsheetmotion.h"

#include <QtTest/QTest>

using Material3::BottomSheetMotion;

// The modal bottom sheet's motion as numbers, against the source's rules
// (bottom_sheet.dart:29-34, 317-352, 643-655, 721-726, 775-797, 1260-1270; flutter 3.47.9:
// animation/curves.dart:213-259, animation/animations.dart:428-465, widgets/routes.dart:1869).
//
// The expected numbers of the curves were computed outside of this project's code, by the
// framework's rule for a Cubic (flutter 3.47.9: animation/curves.dart): bisection until x
// is closer to the time than 0.001. legacyDecelerate is Cubic(0.0, 0.0, 0.2, 1.0)
// (motion_defaults_m3.g.dart:210), ease Cubic(0.25, 0.1, 0.25, 1.0) (flutter 3.47.9:
// animation/curves.dart:1522).
class tst_BottomSheetMotion : public QObject
{
    Q_OBJECT

private slots:
    void constants();
    void curve_data();
    void curve();
    void linearWhileDragged_data();
    void linearWhileDragged();
    void splitAfterARelease_data();
    void splitAfterARelease();
    void ends();
    void barrierShare_data();
    void barrierShare();
    void closesOnRelease_data();
    void closesOnRelease();
    void durations();
};

static constexpr qreal computedTolerance = 1e-9;

void tst_BottomSheetMotion::constants()
{
    QCOMPARE(BottomSheetMotion::enterDuration, 250); // bottom_sheet.dart:29
    QCOMPARE(BottomSheetMotion::exitDuration, 200); // bottom_sheet.dart:30
    QCOMPARE(BottomSheetMotion::minFlingVelocity, 700.0); // bottom_sheet.dart:32
    QCOMPARE(BottomSheetMotion::closeProgressThreshold, 0.5); // bottom_sheet.dart:33
    QCOMPARE(BottomSheetMotion::scrollControlDisabledMaxHeightRatio, 9.0 / 16.0); // :34
    QCOMPARE(BottomSheetMotion::maxWidth, 640.0); // bottom_sheet_defaults_m3.g.dart:18
}

void tst_BottomSheetMotion::curve_data()
{
    QTest::addColumn<qreal>("progress");
    QTest::addColumn<qreal>("expected");
    QTest::newRow("0.1") << 0.1 << 0.305466652;
    QTest::newRow("0.2") << 0.2 << 0.5;
    QTest::newRow("0.4") << 0.4 << 0.755372480;
    QTest::newRow("0.6") << 0.6 << 0.902295038;
    QTest::newRow("0.8") << 0.8 << 0.977711504;
}

// Before any drag the route's value is bent by legacyDecelerate, the curve of both
// directions (bottom_sheet.dart:31, 721-725): the split 0 is that curve
void tst_BottomSheetMotion::curve()
{
    QFETCH(qreal, progress);
    QFETCH(qreal, expected);
    QVERIFY(qAbs(BottomSheetMotion::value(progress, 0.0) - expected) < computedTolerance);
}

void tst_BottomSheetMotion::linearWhileDragged_data()
{
    QTest::addColumn<qreal>("progress");
    QTest::newRow("0.1") << 0.1;
    QTest::newRow("0.5") << 0.5;
    QTest::newRow("0.93") << 0.93;
}

// While a drag goes on the sheet follows the route's value itself
// (bottom_sheet.dart:764-773): the split 1
void tst_BottomSheetMotion::linearWhileDragged()
{
    QFETCH(qreal, progress);
    QCOMPARE(BottomSheetMotion::value(progress, 1.0), progress);
}

void tst_BottomSheetMotion::splitAfterARelease_data()
{
    QTest::addColumn<qreal>("progress");
    QTest::addColumn<qreal>("expected");
    // released at 0.6: linear below, legacyDecelerate over the rest above
    QTest::newRow("0.3") << 0.3 << 0.3;
    QTest::newRow("0.6") << 0.6 << 0.6;
    QTest::newRow("0.7") << 0.7 << 0.831523305;
    QTest::newRow("0.8") << 0.8 << 0.935733080;
    QTest::newRow("0.9") << 0.9 << 0.985763788;
}

// Split(value at the release, endCurve: legacyDecelerate) (bottom_sheet.dart:775-797;
// flutter 3.47.9: animation/curves.dart:238-258)
void tst_BottomSheetMotion::splitAfterARelease()
{
    QFETCH(qreal, progress);
    QFETCH(qreal, expected);
    QVERIFY(qAbs(BottomSheetMotion::value(progress, 0.6) - expected) < computedTolerance);
}

// A curved animation is its parent's value at both ends (flutter 3.47.9:
// animation/animations.dart:449-465)
void tst_BottomSheetMotion::ends()
{
    for (const qreal split : { 0.0, 0.4, 1.0 }) {
        QCOMPARE(BottomSheetMotion::value(0.0, split), 0.0);
        QCOMPARE(BottomSheetMotion::value(1.0, split), 1.0);
        QCOMPARE(BottomSheetMotion::value(-0.5, split), 0.0);
        QCOMPARE(BottomSheetMotion::value(1.5, split), 1.0);
    }
}

void tst_BottomSheetMotion::barrierShare_data()
{
    QTest::addColumn<qreal>("progress");
    QTest::addColumn<qreal>("expected");
    QTest::newRow("0") << 0.0 << 0.0;
    QTest::newRow("0.1") << 0.1 << 0.095393139;
    QTest::newRow("0.4") << 0.4 << 0.681516769;
    QTest::newRow("0.8") << 0.8 << 0.975834042;
    QTest::newRow("1") << 1.0 << 1.0;
}

// The barrier's color is the route's value bent by barrierCurve, ease, also while a drag
// moves the value (bottom_sheet.dart:1264-1270; flutter 3.47.9: widgets/routes.dart:1869)
void tst_BottomSheetMotion::barrierShare()
{
    QFETCH(qreal, progress);
    QFETCH(qreal, expected);
    QVERIFY(qAbs(BottomSheetMotion::barrierShare(progress) - expected) < computedTolerance);
}

void tst_BottomSheetMotion::closesOnRelease_data()
{
    QTest::addColumn<qreal>("progress");
    QTest::addColumn<qreal>("velocity");
    QTest::addColumn<bool>("closes");
    QTest::newRow("open, still") << 0.9 << 0.0 << false;
    QTest::newRow("just above half") << 0.5 << 0.0 << false;
    QTest::newRow("below half") << 0.49 << 0.0 << true;
    QTest::newRow("below half, upward fling") << 0.3 << -3000.0 << true;
    QTest::newRow("above half, downward fling") << 0.9 << 701.0 << true;
    QTest::newRow("above half, at the fling velocity") << 0.9 << 700.0 << false;
    QTest::newRow("above half, upward fling") << 0.9 << -3000.0 << false;
}

// bottom_sheet.dart:330-345: a downward velocity above 700 closes, else a value below 0.5
void tst_BottomSheetMotion::closesOnRelease()
{
    QFETCH(qreal, progress);
    QFETCH(qreal, velocity);
    QFETCH(bool, closes);
    QCOMPARE(BottomSheetMotion::closesOnRelease(progress, velocity), closes);
}

// The route's controller runs the share of its duration that is left of the way
// (flutter 3.47.9: animation/animation_controller.dart:652-666)
void tst_BottomSheetMotion::durations()
{
    QCOMPARE(BottomSheetMotion::forwardDuration(0.0), 250);
    QCOMPARE(BottomSheetMotion::forwardDuration(0.6), 100);
    QCOMPARE(BottomSheetMotion::forwardDuration(1.0), 0);
    QCOMPARE(BottomSheetMotion::reverseDuration(1.0), 200);
    QCOMPARE(BottomSheetMotion::reverseDuration(0.25), 50);
    QCOMPARE(BottomSheetMotion::reverseDuration(0.0), 0);
    // in whole milliseconds, rounded: a progress a hair below 0.4 still runs 80 ms
    QCOMPARE(BottomSheetMotion::reverseDuration(0.4 - 1e-12), 80);
    QCOMPARE(BottomSheetMotion::forwardDuration(0.6 + 1e-12), 100);
}

QTEST_APPLESS_MAIN(tst_BottomSheetMotion)
#include "tst_bottomsheetmotion.moc"
