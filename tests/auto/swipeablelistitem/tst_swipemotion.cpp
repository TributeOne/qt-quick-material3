// SPDX-License-Identifier: BSD-3-Clause
#include "swipeablelistitem/swipemotion.h"

#include <QtTest/QTest>

#include <cmath>

// The numbers of the swipeable list item against material-components-android 1.14.0 and what
// it inherits (the references are in swipemotion.h): the decision table of a release, the
// slide's duration and curve, the content's fade and the reveal of the buttons.
using Material3::SwipeMotion;

class tst_SwipeMotion : public QObject
{
    Q_OBJECT

private slots:
    void constants();
    void flingVelocity_data();
    void flingVelocity();
    void releaseState_data();
    void releaseState();
    void settleDuration_data();
    void settleDuration();
    void contentOpacity_data();
    void contentOpacity();
    void intrinsicWidth();
    void childrenKeepTheirShare();
    void iconsFadeInBetweenAQuarterAndAHalf_data();
    void iconsFadeInBetweenAQuarterAndAHalf();
    void sharesGoOnUpToTheOvershoot();
    void primaryChildGrowsBeyond();
    void disabledModeNeverGrowsThePrimary();
    void narrowContentKeepsTheShare();
};

void tst_SwipeMotion::constants()
{
    QCOMPARE(SwipeMotion::settlingDuration, 350);
    QCOMPARE(SwipeMotion::settlingCurve(), (QList<qreal> { 0.42, 1.67, 0.21, 0.9, 1.0, 1.0 }));
    QCOMPARE(SwipeMotion::maxSwipeOvershoot, 16.0);
    QCOMPARE(SwipeMotion::minChildWidth, 6.0);
    QCOMPARE(SwipeMotion::childInset, 4.0);
    QCOMPARE(SwipeMotion::childIconSize, 20.0);
    QCOMPARE(SwipeMotion::significantVelocity, 500.0);
    QCOMPARE(SwipeMotion::baseSettleDuration, 256);
    QCOMPARE(SwipeMotion::maxSettleDuration, 600);
    QCOMPARE(SwipeMotion::minFlingVelocity, 50.0);
    QCOMPARE(SwipeMotion::maxFlingVelocity, 8000.0);
    // the numbers of the states and the modes are the library's
    QCOMPARE(int(SwipeMotion::Dragging), 1);
    QCOMPARE(int(SwipeMotion::Settling), 2);
    QCOMPARE(int(SwipeMotion::Closed), 3);
    QCOMPARE(int(SwipeMotion::Open), 4);
    QCOMPARE(int(SwipeMotion::SwipePrimaryAction), 5);
    QCOMPARE(int(SwipeMotion::Disabled), 0);
    QCOMPARE(int(SwipeMotion::Indirect), 1);
    QCOMPARE(int(SwipeMotion::Direct), 2);
}

void tst_SwipeMotion::flingVelocity_data()
{
    QTest::addColumn<qreal>("velocity");
    QTest::addColumn<qreal>("expected");
    QTest::newRow("zero") << 0.0 << 0.0;
    QTest::newRow("below the minimum") << 49.9 << 0.0;
    QTest::newRow("below the minimum, back") << -49.9 << 0.0;
    QTest::newRow("the minimum") << 50.0 << 50.0;
    QTest::newRow("between") << -700.0 << -700.0;
    QTest::newRow("the maximum") << 8000.0 << 8000.0;
    QTest::newRow("above the maximum") << 9000.0 << 8000.0;
    QTest::newRow("above the maximum, back") << -9000.0 << -8000.0;
}

void tst_SwipeMotion::flingVelocity()
{
    QFETCH(qreal, velocity);
    QFETCH(qreal, expected);
    QCOMPARE(SwipeMotion::flingVelocity(velocity), expected);
}

// LIL:504-543 case by case, with an open offset of 100 and a primary offset of 400
//
// Measured on the original for reference: material-components-android 1.14.0 catalog,
// SwipeableListDemoFragment, Indirect end side, from Closed, Android emulator 1080x2400 at
// 480 dpi, row 1032 px wide, state read 0.45 s after the release:
//
//  start x | end (share of row) | released in motion after 100/150/300/600 ms | after a 200 ms hold
//  900  | 40%  | Open Open Open Open | Open
//  900  | 60%  | Open Open Open Open | Open
//  900  | 80%  | Open Open Open Open | SwipePrimaryAction
//  900  | 100% | Open Open Open Open | SwipePrimaryAction
//  1050 | 40%-100% | same as start 900 | same as start 900
//
// 3 of about 51 injected fast swipes ended in SwipePrimaryAction, never reproducibly; the
// injected last events were delayed, so the velocity read as about zero and the place decided.
void tst_SwipeMotion::releaseState_data()
{
    QTest::addColumn<qreal>("offset");
    QTest::addColumn<qreal>("velocity");
    QTest::addColumn<int>("mode");
    QTest::addColumn<int>("lastStable");
    QTest::addColumn<int>("expected");
    const int closed = SwipeMotion::Closed;
    const int open = SwipeMotion::Open;
    const int primary = SwipeMotion::SwipePrimaryAction;
    const int disabled = SwipeMotion::Disabled;
    const int indirect = SwipeMotion::Indirect;
    const int direct = SwipeMotion::Direct;

    // 1. a fast fling toward the side
    QTest::newRow("1 disabled") << 20.0 << 501.0 << disabled << closed << open;
    QTest::newRow("1 disabled, from open") << 90.0 << 501.0 << disabled << open << open;
    QTest::newRow("1 indirect, from closed") << 20.0 << 501.0 << indirect << closed << open;
    QTest::newRow("1 indirect, from closed, at the full offset")
            << 400.0 << 501.0 << indirect << closed << open;
    QTest::newRow("1 indirect, from closed, beyond the full offset")
            << 416.0 << 501.0 << indirect << closed << open;
    QTest::newRow("1 indirect, from open") << 120.0 << 501.0 << indirect << open << primary;
    QTest::newRow("1 direct, from closed") << 20.0 << 501.0 << direct << closed << primary;
    QTest::newRow("1 direct, from open") << 120.0 << 501.0 << direct << open << primary;
    // 2. a fast fling back
    QTest::newRow("2 disabled") << 90.0 << -501.0 << disabled << open << closed;
    QTest::newRow("2 indirect, from open") << 90.0 << -501.0 << indirect << open << closed;
    QTest::newRow("2 indirect, from primary") << 380.0 << -501.0 << indirect << primary << open;
    QTest::newRow("2 direct, from primary") << 380.0 << -501.0 << direct << primary << closed;
    // 500 itself is no fling (> and <, LIL:504, 513)
    QTest::newRow("500 is slow") << 20.0 << 500.0 << direct << closed << closed;
    QTest::newRow("-500 is slow") << 380.0 << -500.0 << indirect << primary << primary;
    // 3. slow, nearer to the primary offset than to the open offset
    // after a hold, beyond the middle between open and full: the primary action
    QTest::newRow("3 indirect") << 251.0 << 0.0 << indirect << closed << primary;
    QTest::newRow("3 direct") << 251.0 << 0.0 << direct << open << primary;
    QTest::newRow("3 disabled has no primary") << 116.0 << 0.0 << disabled << open << open;
    // 4. slow, nearer to the target than to closed
    QTest::newRow("4 indirect, past the middle of open") << 51.0 << 0.0 << indirect << closed
                                                          << open;
    QTest::newRow("4 indirect, before the primary") << 249.0 << 0.0 << indirect << closed
                                                    << open;
    QTest::newRow("4 disabled") << 51.0 << 0.0 << disabled << closed << open;
    QTest::newRow("4 direct, past the middle of the full swipe")
            << 201.0 << 0.0 << direct << closed << primary;
    // 5. else closed
    QTest::newRow("5 indirect") << 49.0 << 0.0 << indirect << open << closed;
    QTest::newRow("5 disabled") << 49.0 << 0.0 << disabled << open << closed;
    QTest::newRow("5 direct, before the middle") << 199.0 << 0.0 << direct << closed << closed;
    // DIRECT never stops at open after a release
    QTest::newRow("direct at open") << 100.0 << 0.0 << direct << closed << closed;
}

void tst_SwipeMotion::releaseState()
{
    QFETCH(qreal, offset);
    QFETCH(qreal, velocity);
    QFETCH(int, mode);
    QFETCH(int, lastStable);
    QFETCH(int, expected);
    QCOMPARE(SwipeMotion::releaseState(offset, velocity, 100.0, 400.0, mode, lastStable),
             expected);
}

void tst_SwipeMotion::settleDuration_data()
{
    QTest::addColumn<qreal>("distance");
    QTest::addColumn<qreal>("range");
    QTest::addColumn<int>("expected");
    QTest::newRow("no way") << 0.0 << 200.0 << 0;
    // (100 / 200 + 1) * 256 = 384
    QTest::newRow("half the range") << 100.0 << 200.0 << 384;
    QTest::newRow("back") << -100.0 << 200.0 << 384;
    // (10 / 300 + 1) * 256 = 264.53
    QTest::newRow("whole milliseconds") << 10.0 << 300.0 << 264;
    // (300 / 200 + 1) * 256 = 640: at most 600
    QTest::newRow("at most 600") << 300.0 << 200.0 << 600;
    // no drag range: the original's int arithmetic of an infinite share gives the cap
    QTest::newRow("no drag range") << 10.0 << 0.0 << 600;
    QTest::newRow("no way, no drag range") << 0.0 << 0.0 << 0;
}

void tst_SwipeMotion::settleDuration()
{
    QFETCH(qreal, distance);
    QFETCH(qreal, range);
    QFETCH(int, expected);
    QCOMPARE(SwipeMotion::settleDuration(distance, range), expected);
}

void tst_SwipeMotion::contentOpacity_data()
{
    QTest::addColumn<qreal>("offset");
    QTest::addColumn<qreal>("open");
    QTest::addColumn<qreal>("primary");
    QTest::addColumn<qreal>("expected");
    // the threshold is the middle between open and primary: 250
    QTest::newRow("closed") << 0.0 << 100.0 << 400.0 << 1.0;
    QTest::newRow("at the threshold") << 250.0 << 100.0 << 400.0 << 1.0;
    QTest::newRow("before it, above 1") << 100.0 << 100.0 << 400.0 << 2.0;
    QTest::newRow("halfway") << 325.0 << 100.0 << 400.0 << 0.5;
    QTest::newRow("at the primary offset") << 400.0 << 100.0 << 400.0 << 0.0;
    QTest::newRow("past it, below 0") << 416.0 << 100.0 << 400.0 << -16.0 / 150.0;
    // equal offsets: the middle between closed and primary
    QTest::newRow("equal, at the threshold") << 200.0 << 400.0 << 400.0 << 1.0;
    QTest::newRow("equal, halfway") << 300.0 << 400.0 << 400.0 << 0.5;
}

void tst_SwipeMotion::contentOpacity()
{
    QFETCH(qreal, offset);
    QFETCH(qreal, open);
    QFETCH(qreal, primary);
    QFETCH(qreal, expected);
    QVERIFY(std::abs(SwipeMotion::contentOpacity(offset, open, primary) - expected) < 1e-9);
}

void tst_SwipeMotion::intrinsicWidth()
{
    // the catalog's buttons: 64 wide with 2 at each side, no padding
    QCOMPARE(SwipeMotion::intrinsicWidth({ 64, 64 }, { 2, 2 }, { 2, 2 }, 0, 0), 136.0);
    QCOMPARE(SwipeMotion::intrinsicWidth({ 64 }, { 2 }, { 2 }, 8, 4), 80.0);
    QCOMPARE(SwipeMotion::intrinsicWidth({}, {}, {}, 0, 0), 0.0);
}

// Places as (x, width, icon) triples
static QList<qreal> places(qreal revealed, qreal fullWidth, int mode, int primaryIndex = 0)
{
    return SwipeMotion::childPlaces({ 64, 64 }, { 2, 2 }, { 2, 2 }, 0, 0, primaryIndex,
                                    revealed, fullWidth, mode);
}

void tst_SwipeMotion::childrenKeepTheirShare()
{
    // intrinsic 136; at 68 the share is 1/2: widths floor(32), margins 1
    QCOMPARE(places(68, 400, SwipeMotion::Indirect),
             (QList<qreal> { 1, 32, 1, 35, 32, 1 }));
    // at 136, as they are
    QCOMPARE(places(136, 400, SwipeMotion::Indirect),
             (QList<qreal> { 2, 64, 1, 70, 64, 1 }));
    // round down: 64 * 50 / 136 = 23.53
    QCOMPARE(places(50, 400, SwipeMotion::Indirect).at(1), 23.0);
    // never below 6
    QCOMPARE(places(5, 400, SwipeMotion::Indirect).at(1), 6.0);
}

void tst_SwipeMotion::iconsFadeInBetweenAQuarterAndAHalf_data()
{
    QTest::addColumn<qreal>("revealed");
    QTest::addColumn<qreal>("expected");
    // intrinsic 136: a quarter 34, a half 68
    QTest::newRow("below a quarter") << 20.0 << 0.0;
    QTest::newRow("a quarter") << 34.0 << 0.0;
    QTest::newRow("between") << 51.0 << 0.5;
    QTest::newRow("a half") << 68.0 << 1.0;
    QTest::newRow("beyond") << 120.0 << 1.0;
}

void tst_SwipeMotion::iconsFadeInBetweenAQuarterAndAHalf()
{
    QFETCH(qreal, revealed);
    QFETCH(qreal, expected);
    const QList<qreal> at = places(revealed, 400, SwipeMotion::Indirect);
    QCOMPARE(at.at(2), expected);
    QCOMPARE(at.at(5), expected);
}

// Between the intrinsic width and the overshoot the share goes beyond 1, for the widths only
void tst_SwipeMotion::sharesGoOnUpToTheOvershoot()
{
    // 152 / 136 * 64 = 71.53
    QCOMPARE(places(152, 400, SwipeMotion::Indirect),
             (QList<qreal> { 2, 71, 1, 77, 71, 1 }));
}

void tst_SwipeMotion::primaryChildGrowsBeyond()
{
    // progress (268 - 136) / (400 - 136) = 1/2. The other child: lerp(64, 6, 1/2) = 35, its
    // icon 1/2. The primary one: lerp(64, 400 - (6 + 4) - 4 = 386, 1/2) = 225.
    QCOMPARE(places(268, 400, SwipeMotion::Indirect, 0),
             (QList<qreal> { 2, 225, 1, 231, 35, 0.5 }));
    // the primary child last, as in a layout at the end side
    QCOMPARE(places(268, 400, SwipeMotion::Direct, 1),
             (QList<qreal> { 2, 35, 0.5, 41, 225, 1 }));
    // the full swipe: the primary child fills the content's width less the margins
    QCOMPARE(places(400, 400, SwipeMotion::Indirect, 0),
             (QList<qreal> { 2, 386, 1, 392, 6, 0 }));
    // just past the overshoot
    const QList<qreal> justPast = places(153, 400, SwipeMotion::Indirect, 0);
    QVERIFY(std::abs(justPast.at(4) - (64.0 - 58.0 * 17.0 / 264.0)) < 1e-9);
}

void tst_SwipeMotion::disabledModeNeverGrowsThePrimary()
{
    // the drag stops at 136 + 16 with Disabled; the share holds whatever comes
    QCOMPARE(places(268, 400, SwipeMotion::Disabled),
             (QList<qreal> { 2, 126, 1, 132, 126, 1 }));
}

void tst_SwipeMotion::narrowContentKeepsTheShare()
{
    // a content not wider than the intrinsic width (RL:129-132)
    QCOMPARE(places(160, 136, SwipeMotion::Indirect),
             (QList<qreal> { 2, 75, 1, 81, 75, 1 }));
}

QTEST_APPLESS_MAIN(tst_SwipeMotion)

#include "tst_swipemotion.moc"
