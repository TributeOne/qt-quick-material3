// SPDX-License-Identifier: BSD-3-Clause
#include "sidesheet/sidesheetmotion.h"

#include <QtTest/QTest>

using Material3::SideSheetMotion;

// The side sheet's numbers and rules (sidesheet/sidesheetmotion.h) against its origins,
// decision 0025: mdc-android 1.14.0 (lib/java/com/google/android/material/sidesheet/,
// "SS" below), the ViewDragHelper of androidx customview 1.2.0 that its behavior drags
// with ("VDH"), the Android framework's defaults that the drag helper reads, and the Material
// site for the layout inside the sheet that the library leaves to the app.
//
// The expected numbers were computed by hand from the rules as they are written there.
class tst_SideSheetMotion : public QObject
{
    Q_OBJECT

private slots:
    void tokens();
    void dragging();
    void layout();
    void clampVelocity_data();
    void clampVelocity();
    void release_data();
    void release();
    void slideDuration_data();
    void slideDuration();
    void settleDuration_data();
    void settleDuration();
    void slideCurve_data();
    void slideCurve();
    void emphasizedCurve();
};

static constexpr qreal computedTolerance = 1e-9;

void tst_SideSheetMotion::tokens()
{
    QCOMPARE(SideSheetMotion::sheetWidth, 256.0); // SS/res/values/tokens.xml:30
    QCOMPARE(SideSheetMotion::detachedMargin, 16.0); // SS/res/values/dimens.xml:19
    QCOMPARE(SideSheetMotion::cornerSize, 16.0); // SS/res/values/tokens.xml:29, 33
    QCOMPARE(SideSheetMotion::standardElevation, 0.0); // SS/res/values/tokens.xml:27
    QCOMPARE(SideSheetMotion::modalElevation, 1.0); // SS/res/values/tokens.xml:26
    QCOMPARE(SideSheetMotion::scrimOpacity, 0.32); // dialog/res/values/tokens.xml:34
    QCOMPARE(SideSheetMotion::modalDuration, 275); // SS/res/anim/m3_side_sheet_enter_from_right.xml
}

void tst_SideSheetMotion::dragging()
{
    // SS/SideSheetBehavior.java:87, 500 device pixels a second, at the density 3.0
    // (docs/decisions/0025)
    QCOMPARE(SideSheetMotion::significantVelocity, 500.0 / 3.0);
    QCOMPARE(SideSheetMotion::hideThreshold, 0.5); // SS/SideSheetBehavior.java:89
    QCOMPARE(SideSheetMotion::hideFriction, 0.1); // SS/SideSheetBehavior.java:91
    QCOMPARE(SideSheetMotion::minFlingVelocity, 50.0); // ViewConfiguration.java:240
    QCOMPARE(SideSheetMotion::maxFlingVelocity, 8000.0); // ViewConfiguration.java:245
    QCOMPARE(SideSheetMotion::baseSettleDuration, 256); // VDH:112
    QCOMPARE(SideSheetMotion::maxSettleDuration, 600); // VDH:113
}

void tst_SideSheetMotion::layout()
{
    // m3.material.io/components/side-sheets/specs, read 2026-12-19
    QCOMPARE(SideSheetMotion::contentPadding, 24.0);
    QCOMPARE(SideSheetMotion::iconPadding, 16.0);
    QCOMPARE(SideSheetMotion::topSpacing, 12.0);
    QCOMPARE(SideSheetMotion::actionsHeight, 72.0);
    QCOMPARE(SideSheetMotion::actionsTopPadding, 16.0);
    QCOMPARE(SideSheetMotion::actionsBottomPadding, 24.0);
    QCOMPARE(SideSheetMotion::maxWidth, 400.0);
    // the nearest part of the pinned source: the actions of a dialog (dialog.dart:899)
    QCOMPARE(SideSheetMotion::actionsSpacing, 8.0);
}

void tst_SideSheetMotion::clampVelocity_data()
{
    QTest::addColumn<qreal>("velocity");
    QTest::addColumn<qreal>("expected");
    // VDH:1558-1563: below the minimum fling velocity 0, above the maximum the maximum
    QTest::newRow("0") << 0.0 << 0.0;
    QTest::newRow("30") << 30.0 << 0.0;
    QTest::newRow("-49.9") << -49.9 << 0.0;
    QTest::newRow("50") << 50.0 << 50.0;
    QTest::newRow("-700") << -700.0 << -700.0;
    QTest::newRow("8000") << 8000.0 << 8000.0;
    QTest::newRow("9000") << 9000.0 << 8000.0;
    QTest::newRow("-9000") << -9000.0 << -8000.0;
}

void tst_SideSheetMotion::clampVelocity()
{
    QFETCH(qreal, velocity);
    QFETCH(qreal, expected);
    QCOMPARE(SideSheetMotion::clampVelocity(velocity), expected);
}

void tst_SideSheetMotion::release_data()
{
    // SS/SideSheetBehavior.java:855-885 with SS/RightSheetDelegate.java:62-79, 138-140 and
    // SS/SheetUtils.java:32-34, the threshold 500 / 3 (SS/RightSheetDelegate.java:70-73,
    // docs/decisions/0025). A sheet of 256 at the right edge of a parent 360 wide: at
    // the progress p its left is 360 - 256 p and its right, the edge distance, 616 - 256 p.
    QTest::addColumn<qreal>("progress");
    QTest::addColumn<qreal>("hideVelocity");
    QTest::addColumn<qreal>("verticalVelocity");
    QTest::addColumn<qreal>("edgeDistance");
    QTest::addColumn<bool>("expands");
    // 1. toward the outside of the parent, however slowly and wherever
    QTest::newRow("1 outward") << 0.1 << -60.0 << 0.0 << 591.4 << true;
    QTest::newRow("1 outward, vertical") << 0.1 << -60.0 << 900.0 << 591.4 << true;
    // 2. the edge distance is far from 0: hidden when fast and mostly horizontal, or past
    // the middle
    QTest::newRow("2 fast") << 0.9 << 200.0 << 0.0 << 385.6 << false;
    QTest::newRow("2 fast, mostly vertical") << 0.9 << 200.0 << 300.0 << 385.6 << true;
    QTest::newRow("2 fast, as vertical") << 0.9 << 200.0 << 200.0 << 385.6 << true;
    QTest::newRow("2 at 500 / 3") << 0.9 << 500.0 / 3.0 << 0.0 << 385.6 << true;
    QTest::newRow("2 slow") << 0.8 << 150.0 << 0.0 << 411.2 << true;
    QTest::newRow("2 still, past the middle") << 0.4 << 0.0 << 0.0 << 513.6 << false;
    QTest::newRow("2 still, in the middle") << 0.5 << 0.0 << 0.0 << 488.0 << true;
    QTest::newRow("2 still, before the middle") << 0.6 << 0.0 << 0.0 << 462.4 << true;
    QTest::newRow("2 slow, past the middle") << 0.3 << 100.0 << 0.0 << 539.2 << false;
    // 3. the edge distance and a tenth of the velocity within 0.5 of 0, the velocity 0 or
    // mostly vertical: the nearer state, hidden at the same distance
    QTest::newRow("3 nearer expanded") << 0.6 << 0.0 << 0.0 << 0.2 << true;
    QTest::newRow("3 nearer hidden") << 0.4 << 0.0 << 0.0 << 0.2 << false;
    QTest::newRow("3 in the middle") << 0.5 << 0.0 << 0.0 << 0.2 << false;
    QTest::newRow("3 mostly vertical") << 0.6 << 100.0 << 200.0 << -10.0 << true;
    // 4. otherwise hidden
    QTest::newRow("4 horizontal") << 0.9 << 100.0 << 0.0 << -10.0 << false;
}

void tst_SideSheetMotion::release()
{
    QFETCH(qreal, progress);
    QFETCH(qreal, hideVelocity);
    QFETCH(qreal, verticalVelocity);
    QFETCH(qreal, edgeDistance);
    QFETCH(bool, expands);
    QCOMPARE(SideSheetMotion::expandsOnRelease(progress, hideVelocity, verticalVelocity,
                                               edgeDistance),
             expands);
}

void tst_SideSheetMotion::slideDuration_data()
{
    // VDH:748-768 with the velocity 0: (int) ((|dx| / range + 1) * 256), at most 600
    QTest::addColumn<qreal>("distance");
    QTest::addColumn<qreal>("range");
    QTest::addColumn<int>("expected");
    QTest::newRow("whole") << 256.0 << 256.0 << 512;
    QTest::newRow("half") << 128.0 << 256.0 << 384;
    QTest::newRow("100") << 100.0 << 256.0 << 356;
    QTest::newRow("detached whole") << 272.0 << 272.0 << 512;
    QTest::newRow("capped") << 400.0 << 256.0 << 600;
    QTest::newRow("none") << 0.0 << 256.0 << 0;
}

void tst_SideSheetMotion::slideDuration()
{
    QFETCH(qreal, distance);
    QFETCH(qreal, range);
    QFETCH(int, expected);
    QCOMPARE(SideSheetMotion::slideDuration(distance, range), expected);
    QCOMPARE(SideSheetMotion::slideDuration(-distance, range), expected);
}

void tst_SideSheetMotion::settleDuration_data()
{
    // After a release (VDH:649-658, 669-690, 727-768, 780-785, 804-808), for a sheet of 256 in
    // a parent 360 wide: the velocities cut to whole pixels a second and clamped; with an x
    // velocity 4 x round(1000 x distance / |vx|), where distance = 180 + 180 x
    // sin((min(1, |dx| / 360) - 0.5) x 0.3 x pi / 2); without one (|dx| / 256 + 1) x 256; at
    // most 600; then times |vx| / (|vx| + |vy|)
    QTest::addColumn<qreal>("distance");
    QTest::addColumn<qreal>("velocityX");
    QTest::addColumn<qreal>("velocityY");
    QTest::addColumn<int>("expected");
    // below the minimum fling velocity: the slide without a velocity
    QTest::newRow("slow") << 64.0 << 30.0 << 0.0 << 320;
    QTest::newRow("slow, vertical") << 64.0 << -49.0 << 900.0 << 320;
    // the distance of the sine, at the ratios 0.25, 0.5, 1 and beyond
    QTest::newRow("ratio 0.25") << 90.0 << 2000.0 << 0.0 << 316; // distance 158.843
    QTest::newRow("ratio 0.5") << 180.0 << 2000.0 << 0.0 << 360; // 180
    QTest::newRow("ratio 1") << 360.0 << 2000.0 << 0.0 << 444; // 222.020
    QTest::newRow("ratio above 1") << 500.0 << 2000.0 << 0.0 << 444;
    QTest::newRow("leftward") << 180.0 << -2000.0 << 0.0 << 360;
    // cut to whole pixels a second
    QTest::newRow("2000.9") << 180.0 << 2000.9 << 0.0 << 360;
    // the cap
    QTest::newRow("capped") << 180.0 << 1000.0 << 0.0 << 600;
    // the maximum velocity: 4 x round(22.5), Java's round half up
    QTest::newRow("9000") << 180.0 << 9000.0 << 0.0 << 92;
    // a vertical velocity shortens it; one below the minimum does not count
    QTest::newRow("as vertical") << 180.0 << 2000.0 << 2000.0 << 180;
    QTest::newRow("mostly vertical") << 180.0 << 2000.0 << -6000.0 << 90;
    QTest::newRow("vertical below 50") << 180.0 << 2000.0 << 40.0 << 360;
    QTest::newRow("none") << 0.0 << 2000.0 << 0.0 << 0;
}

void tst_SideSheetMotion::settleDuration()
{
    QFETCH(qreal, distance);
    QFETCH(qreal, velocityX);
    QFETCH(qreal, velocityY);
    QFETCH(int, expected);
    QCOMPARE(SideSheetMotion::settleDuration(distance, 256.0, 360.0, velocityX, velocityY),
             expected);
}

void tst_SideSheetMotion::slideCurve_data()
{
    // VDH:341-346: t -= 1; t^5 + 1
    QTest::addColumn<qreal>("t");
    QTest::addColumn<qreal>("expected");
    QTest::newRow("0") << 0.0 << 0.0;
    QTest::newRow("0.2") << 0.2 << 0.67232;
    QTest::newRow("0.5") << 0.5 << 0.96875;
    QTest::newRow("1") << 1.0 << 1.0;
    QTest::newRow("below") << -0.5 << 0.0;
    QTest::newRow("above") << 1.5 << 1.0;
}

void tst_SideSheetMotion::slideCurve()
{
    QFETCH(qreal, t);
    QFETCH(qreal, expected);
    const qreal value = SideSheetMotion::curveValue(SideSheetMotion::SlideCurve, t);
    QVERIFY2(qAbs(value - expected) < computedTolerance,
             qPrintable(QString::number(value, 'g', 12)));
}

// motionEasingEmphasizedInterpolator (mdc-android:
// lib/java/com/google/android/material/motion/res/values/tokens.xml:55) is the framework's
// Curves.easeInOutCubicEmphasized, evaluated as the pinned source does (motion/tst_curves.cpp)
void tst_SideSheetMotion::emphasizedCurve()
{
    QCOMPARE(SideSheetMotion::curveValue(SideSheetMotion::EmphasizedCurve, 0.0), 0.0);
    QVERIFY(qAbs(SideSheetMotion::curveValue(SideSheetMotion::EmphasizedCurve, 0.2) - 0.634308252)
            < computedTolerance);
    QVERIFY(qAbs(SideSheetMotion::curveValue(SideSheetMotion::EmphasizedCurve, 0.5) - 0.950837326)
            < computedTolerance);
    QCOMPARE(SideSheetMotion::curveValue(SideSheetMotion::EmphasizedCurve, 1.0), 1.0);
}

QTEST_APPLESS_MAIN(tst_SideSheetMotion)

#include "tst_sidesheetmotion.moc"
