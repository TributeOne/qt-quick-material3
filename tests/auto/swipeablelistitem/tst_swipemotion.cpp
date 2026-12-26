// SPDX-License-Identifier: BSD-3-Clause
#include "swipeablelistitem/swipemotion.h"

#include <QtTest/QTest>

#include <algorithm>
#include <cmath>
#include <utility>

// The numbers of the swipeable list item against material-components-android 1.14.0 and what
// it inherits (the references are in swipemotion.h): the decision table of a release, the
// slide's duration and curve, the content's fade and the reveal of the buttons.
using Material3::SwipeMotion;
using Material3::SwipeVelocity;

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
    void fullSwipeContinuesFromTheZonesEnd_data();
    void fullSwipeContinuesFromTheZonesEnd();
    void disabledModeNeverGrowsThePrimary();
    void narrowContentKeepsTheShare();
    void edgesOnDevicePixels_data();
    void edgesOnDevicePixels();
    void restStatesAreTheOriginals_data();
    void restStatesAreTheOriginals();
    void velocityOfASteadyDrag();
    void velocityKeptUntilTheStoppedTime();
    void velocityOfAHeldPointerIsZero();
    void moveAfterAStopBeginsAnew();
    void velocityOnlyWithinTheHorizon();
    void velocityOfTwoSamplesIsTheirSlope();
    void velocityOfJitteredPixels();
};

void tst_SwipeMotion::constants()
{
    QCOMPARE(SwipeMotion::settlingDuration, 350);
    QCOMPARE(SwipeMotion::settlingCurve(), (QList<qreal> { 0.42, 1.67, 0.21, 0.9, 1.0, 1.0 }));
    QCOMPARE(SwipeMotion::maxSwipeOvershoot, 16.0);
    QCOMPARE(SwipeMotion::minChildWidth, 6.0);
    QCOMPARE(SwipeMotion::childInset, 4.0);
    QCOMPARE(SwipeMotion::childIconSize, 20.0);
    // 500 device pixels a second at the density 3.0 of the reference emulator
    QCOMPARE(SwipeMotion::significantVelocity, 500.0 / 3.0);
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
    // The threshold itself is no fling (> and <, LIL:504, 513)
    QTest::newRow("threshold is slow")
            << 20.0 << 500.0 / 3.0 << direct << closed << closed;
    QTest::newRow("-threshold is slow")
            << 380.0 << -500.0 / 3.0 << indirect << primary << primary;
    // Between the threshold, about 167 logical pixels a second, and 500: a fling, where the
    // place alone would decide otherwise. Outward from closed the place closes, inward from
    // open it opens.
    QTest::newRow("300 outward is a fling") << 20.0 << 300.0 << indirect << closed << open;
    QTest::newRow("167 outward is a fling") << 20.0 << 167.0 << indirect << closed << open;
    QTest::newRow("300 inward is a fling") << 90.0 << -300.0 << indirect << open << closed;
    QTest::newRow("167 inward is a fling") << 90.0 << -167.0 << indirect << open << closed;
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
    // 64 * 50 / 136 = 23.53 between the left edges 0.74 and 25.74, rounded, less the gap of
    // 1.47 at the share at which the second edge is at 26, rounded
    QCOMPARE(places(50, 400, SwipeMotion::Indirect).at(1), 24.0);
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
    // 152 / 136 * 64 = 71.53: the left edges at 2 and 77.53, rounded; the last child ends before
    // the room after it, at the content
    QCOMPARE(places(152, 400, SwipeMotion::Indirect),
             (QList<qreal> { 2, 72, 1, 78, 72, 1 }));
}

// Beyond the open place and its overshoot, E = 136 + 16 = 152, every child goes linearly from
// its width at E, as the share lays it out there, to the original's full swipe, with
// progress = (revealed - E) / (400 - E) (docs/components.md, "Full swipe from the zone's end"). At
// E the share is 152 / 136: the first child 71.53 wide, the last one 71.53 and the 0.94 that the
// margins, at their own width, leave of the share.
void tst_SwipeMotion::primaryChildGrowsBeyond()
{
    // progress (268 - 152) / 248 = 0.468. The primary child: lerp(71.53, 400 - (6 + 8) = 386,
    // 0.468) = 218.62, the other one lerp(72.47, 6, 0.468) = 41.38, its icon 1 - 0.468: the
    // left edges at 2 and 224.62, rounded, the last child ends at the content less 2
    QCOMPARE(places(268, 400, SwipeMotion::Indirect, 0),
             (QList<qreal> { 2, 219, 1, 225, 41, 1.0 - 116.0 / 248.0 }));
    // the primary child last, as in a layout at the end side: the other one lerp(71.53, 6,
    // 0.468) = 40.88, the left edges at 2 and 46.88, rounded
    QCOMPARE(places(268, 400, SwipeMotion::Direct, 1),
             (QList<qreal> { 2, 41, 1.0 - 116.0 / 248.0, 47, 219, 1 }));
    // the full swipe: the primary child fills the content's width less the margins
    QCOMPARE(places(400, 400, SwipeMotion::Indirect, 0),
             (QList<qreal> { 2, 386, 1, 392, 6, 0 }));
    // just past the overshoot: the primary child 71.53 + 314.47 / 248 = 72.80 wide, the left
    // edges at 2 and 78.80, rounded, the other child ends at 151; from 152, { 2, 72, 1, 78, 72,
    // 1 }, nothing moves by more than a pixel
    QCOMPARE(places(153, 400, SwipeMotion::Indirect, 0),
             (QList<qreal> { 2, 73, 1, 79, 72, 1.0 - 1.0 / 248.0 }));
}

// The app's buttons, 64 wide with 2 at each side, on a content 430 wide at the ratio 3, around
// E = 152 (456 device pixels) and at the full swipe (1290): the places in device pixels as
// (x, width, icon) triples. The original jumps from 456 to 457, the primary child from 214 to
// 251 and the other one from 214 to 182, its icon from 1 to 0.94 (docs/components.md, "Full swipe
// from the zone's end"); here each moves by a device pixel at most.
void tst_SwipeMotion::fullSwipeContinuesFromTheZonesEnd_data()
{
    QTest::addColumn<int>("primaryIndex");
    QTest::addColumn<int>("mode");
    QTest::addColumn<int>("k");
    QTest::addColumn<QList<qreal>>("expected");
    // 456: the share 152 / 136, the left edges at 6 and 232.59, rounded; the last child ends
    // at 450
    QTest::newRow("start, 456") << 0 << int(SwipeMotion::Indirect) << 456
                                << QList<qreal> { 6, 215, 1, 233, 217, 1 };
    // 457: progress 1/3 / 278; the primary child 71.53 + 344.47 / 834 = 71.94 wide, the left
    // edges at 6 and 233.83, rounded
    QTest::newRow("start, 457") << 0 << int(SwipeMotion::Indirect) << 457
                                << QList<qreal> { 6, 216, 1, 234, 217, 1.0 - 1.0 / 834.0 };
    QTest::newRow("start, 1290") << 0 << int(SwipeMotion::Indirect) << 1290
                                 << QList<qreal> { 6, 1248, 1, 1266, 18, 0 };
    // the primary child last, Direct: at 457 the first child 71.53 - 65.53 / 834 = 71.45 wide
    QTest::newRow("end, 456") << 1 << int(SwipeMotion::Direct) << 456
                              << QList<qreal> { 6, 215, 1, 233, 217, 1 };
    QTest::newRow("end, 457") << 1 << int(SwipeMotion::Direct) << 457
                              << QList<qreal> { 6, 214, 1.0 - 1.0 / 834.0, 232, 219, 1 };
    QTest::newRow("end, 1290") << 1 << int(SwipeMotion::Direct) << 1290
                               << QList<qreal> { 6, 18, 0, 36, 1248, 1 };
}

void tst_SwipeMotion::fullSwipeContinuesFromTheZonesEnd()
{
    QFETCH(int, primaryIndex);
    QFETCH(int, mode);
    QFETCH(int, k);
    QFETCH(QList<qreal>, expected);
    const QList<qreal> at = SwipeMotion::childPlaces({ 64, 64 }, { 2, 2 }, { 2, 2 }, 0, 0,
                                                     primaryIndex, k / 3.0, 430, mode, 3);
    QCOMPARE(at.size(), 6);
    for (qsizetype i = 0; i < at.size(); ++i) {
        const qreal value = i % 3 == 2 ? at.at(i) : at.at(i) * 3;
        QVERIFY2(std::abs(value - expected.at(i)) < 1e-6,
                 qPrintable(QStringLiteral("%1: %2, expected %3")
                                    .arg(i)
                                    .arg(value, 0, 'g', 17)
                                    .arg(expected.at(i), 0, 'g', 17)));
    }
}

void tst_SwipeMotion::disabledModeNeverGrowsThePrimary()
{
    // the drag stops at 136 + 16 with Disabled; the share holds whatever comes. The margins
    // keep their own width beyond the open place, so the last child, which ends at the
    // content, is wider than the original's by what they leave: 8 * (268 / 136 - 1) = 7.76
    QCOMPARE(places(268, 400, SwipeMotion::Disabled),
             (QList<qreal> { 2, 126, 1, 132, 134, 1 }));
}

void tst_SwipeMotion::narrowContentKeepsTheShare()
{
    // a content not wider than the intrinsic width (RL:129-132): 75.29 wide, the left edges at
    // 2 and 81.29, rounded; the last child ends at the content, less the room of 2
    QCOMPARE(places(160, 136, SwipeMotion::Indirect),
             (QList<qreal> { 2, 75, 1, 81, 77, 1 }));
}

// On whole device pixels of the given ratio: a left edge is the unrounded one rounded, the gap
// before it its own size at the share at which that edge is there, rounded, and the last child
// ends at the content less the room after it
void tst_SwipeMotion::edgesOnDevicePixels_data()
{
    QTest::addColumn<qreal>("revealed");
    QTest::addColumn<qreal>("ratio");
    QTest::addColumn<QList<qreal>>("expected");
    // share 50 / 136: margins 0.735, widths 23.53; the left edges at 0.735 and 25.74
    QTest::newRow("50 at 1") << 50.0 << 1.0 << QList<qreal> { 1, 24, 26, 23 };
    QTest::newRow("50 at 2") << 50.0 << 2.0 << QList<qreal> { 0.5, 23.5, 25.5, 24 };
    QTest::newRow("50 at 3") << 50.0 << 3.0
                             << QList<qreal> { 2.0 / 3.0, 71.0 / 3.0, 77.0 / 3.0, 71.0 / 3.0 };
    // share 102 / 136 = 3/4: margins 1.5, widths 48; the left edges at 1.5 and 52.5, halves
    // rounded up
    QTest::newRow("102 at 1") << 102.0 << 1.0 << QList<qreal> { 2, 48, 53, 48 };
    QTest::newRow("102 at 3") << 102.0 << 3.0 << QList<qreal> { 5.0 / 3.0, 48, 158.0 / 3.0, 48 };
    // a ratio of 0 is taken as 1
    QTest::newRow("50 at 0") << 50.0 << 0.0 << QList<qreal> { 1, 24, 26, 23 };
}

void tst_SwipeMotion::edgesOnDevicePixels()
{
    QFETCH(qreal, revealed);
    QFETCH(qreal, ratio);
    QFETCH(QList<qreal>, expected);
    const QList<qreal> at = SwipeMotion::childPlaces({ 64, 64 }, { 2, 2 }, { 2, 2 }, 0, 0, 0,
                                                     revealed, 400, SwipeMotion::Indirect, ratio);
    QCOMPARE(at.size(), 6);
    const QList<qreal> places = { at.at(0), at.at(1), at.at(3), at.at(4) };
    for (qsizetype i = 0; i < places.size(); ++i)
        QVERIFY2(std::abs(places.at(i) - expected.at(i)) < 1e-9,
                 qPrintable(QStringLiteral("%1: %2, expected %3")
                                    .arg(i)
                                    .arg(places.at(i), 0, 'g', 17)
                                    .arg(expected.at(i), 0, 'g', 17)));
}

// The original's places, in ints of device pixels as it measures and lays out
// (ListItemRevealLayout.java:120-174, 245-357): each size floored on its own, the children one
// after the other
static QList<qreal> originalPlaces(const QList<qreal> &widths, qreal margin, int primaryIndex,
                                   qreal revealed, qreal fullWidth, int mode, qreal ratio)
{
    const auto px = [ratio](qreal dp) { return qint64(std::floor(dp * ratio)); };
    const qsizetype count = widths.size();
    qint64 intrinsic = 0;
    for (const qreal width : widths)
        intrinsic += px(width) + 2 * px(margin);
    const qint64 shown = px(revealed);
    const qint64 full = px(fullWidth);
    const qint64 minChild = px(SwipeMotion::minChildWidth);
    QList<qint64> childWidths;
    if (mode != SwipeMotion::Disabled && shown > intrinsic + px(SwipeMotion::maxSwipeOvershoot)
        && full > intrinsic) {
        const float progress = std::clamp(float(shown - intrinsic) / float(full - intrinsic),
                                          0.0f, 1.0f);
        // AnimationUtils.lerp of ints, at a progress of 0 or 1 only (rest states)
        const auto lerp = [](qint64 a, qint64 b, float t) {
            return t == 0.0f ? a : t == 1.0f ? b : qint64(-1);
        };
        qint64 rest = full;
        for (qsizetype i = 0; i < count; ++i) {
            rest -= 2 * px(margin);
            if (i != primaryIndex)
                rest -= minChild;
        }
        for (qsizetype i = 0; i < count; ++i)
            childWidths << (i == primaryIndex ? lerp(px(widths.at(i)), rest, progress)
                                              : lerp(std::max(px(widths.at(i)), minChild),
                                                     minChild, progress));
    } else {
        const float share = float(shown) / float(intrinsic);
        for (const qreal width : widths)
            childWidths << std::max(minChild, qint64(px(width) * share));
    }
    // onLayout (:139-174): the margins by the share, at most 1
    const float layoutShare = shown >= intrinsic ? 1.0f : float(shown) / float(intrinsic);
    QList<qreal> places;
    qint64 left = 0;
    for (qsizetype i = 0; i < count; ++i) {
        const qint64 adjusted = qint64(px(margin) * layoutShare);
        places << qreal(left + adjusted) / ratio << qreal(childWidths.at(i)) / ratio;
        left += 2 * adjusted + childWidths.at(i);
    }
    return places;
}

// At rest, with sizes in whole logical pixels, the edges added up and rounded are the
// original's floors: closed, open and the full swipe, at the ratios 1, 2 and 3, for one to
// three children 64 wide with 2 at each side or 48 and 40 wide without margins (IconButton's
// default where the tap targets are padded, and where they are not), the primary child first
// (the start side) or last (the end side)
void tst_SwipeMotion::restStatesAreTheOriginals_data()
{
    QTest::addColumn<qreal>("ratio");
    QTest::addColumn<qreal>("width");
    QTest::addColumn<qreal>("margin");
    QTest::addColumn<int>("count");
    QTest::addColumn<bool>("primaryFirst");
    QTest::addColumn<int>("state");
    for (const qreal ratio : { 1.0, 2.0, 3.0 }) {
        for (const auto &[width, margin] : { std::pair { 64.0, 2.0 }, std::pair { 48.0, 0.0 },
                                             std::pair { 40.0, 0.0 } }) {
            for (const int count : { 1, 2, 3 }) {
                for (const bool primaryFirst : { true, false }) {
                    for (const int state : { 3, 4, 5 }) {
                        QTest::addRow("dpr %g, %g+%g, %d, %s, %s", ratio, width, margin, count,
                                      primaryFirst ? "start" : "end",
                                      state == 3 ? "closed" : state == 4 ? "open" : "full")
                                << ratio << width << margin << count << primaryFirst << state;
                    }
                }
            }
        }
    }
}

void tst_SwipeMotion::restStatesAreTheOriginals()
{
    QFETCH(qreal, ratio);
    QFETCH(qreal, width);
    QFETCH(qreal, margin);
    QFETCH(int, count);
    QFETCH(bool, primaryFirst);
    QFETCH(int, state);
    const QList<qreal> widths(count, width);
    const QList<qreal> margins(count, margin);
    const int primaryIndex = primaryFirst ? 0 : count - 1;
    const qreal intrinsic = SwipeMotion::intrinsicWidth(widths, margins, margins, 0, 0);
    const qreal fullWidth = 400.0;
    const qreal revealed = state == 3 ? 0.0 : state == 4 ? intrinsic : fullWidth;
    const QList<qreal> at = SwipeMotion::childPlaces(widths, margins, margins, 0, 0, primaryIndex,
                                                     revealed, fullWidth, SwipeMotion::Indirect,
                                                     ratio);
    const QList<qreal> original = originalPlaces(widths, margin, primaryIndex, revealed,
                                                 fullWidth, SwipeMotion::Indirect, ratio);
    QCOMPARE(at.size(), 3 * count);
    for (int i = 0; i < count; ++i) {
        QCOMPARE(at.at(3 * i), original.at(2 * i));
        QCOMPARE(at.at(3 * i + 1), original.at(2 * i + 1));
    }
}


// Android's VelocityTracker as ViewDragHelper uses it (swipemotion.h): positions at event
// times in milliseconds, a velocity in positions a second

// 300 a second, a move each 8 ms: the fit of a straight line is that line
static SwipeVelocity steady(qint64 *last, double speed = 300.0, int moves = 20, int every = 8)
{
    SwipeVelocity velocity;
    velocity.press(1000, 0.0);
    qint64 t = 1000;
    for (int i = 1; i <= moves; ++i) {
        t += every;
        velocity.move(t, speed * (t - 1000) / 1000.0);
    }
    *last = t;
    return velocity;
}

void tst_SwipeMotion::velocityOfASteadyDrag()
{
    qint64 last = 0;
    const SwipeVelocity velocity = steady(&last);
    // the least squares of an exact line, up to the rounding of doubles
    QVERIFY2(std::abs(velocity.release(last) - 300.0) < 1e-6,
             qPrintable(QString::number(velocity.release(last))));
    qint64 slowLast = 0;
    const SwipeVelocity slow = steady(&slowLast, -40.0, 5, 16);
    QVERIFY(std::abs(slow.release(slowLast) + 40.0) < 1e-6);
}

// A lift adds no movement and keeps the last velocity, unless it came more than 40 ms after
// the last move (ASSUME_POINTER_STOPPED_TIME)
void tst_SwipeMotion::velocityKeptUntilTheStoppedTime()
{
    qint64 last = 0;
    const SwipeVelocity velocity = steady(&last);
    QVERIFY(std::abs(velocity.release(last + 25) - 300.0) < 1e-6);
    QVERIFY(std::abs(velocity.release(last + 40) - 300.0) < 1e-6);
    QCOMPARE(velocity.release(last + 41), 0.0);
}

void tst_SwipeMotion::velocityOfAHeldPointerIsZero()
{
    qint64 last = 0;
    const SwipeVelocity velocity = steady(&last);
    QCOMPARE(velocity.release(last + 400), 0.0);
    // a press alone has no velocity
    SwipeVelocity pressed;
    pressed.press(5000, 10.0);
    QCOMPARE(pressed.release(5000), 0.0);
    QCOMPARE(pressed.release(5010), 0.0);
}

// A move more than 40 ms after the last one drops what came before: one sample, no velocity,
// and from the next one on only the new ones count
void tst_SwipeMotion::moveAfterAStopBeginsAnew()
{
    qint64 last = 0;
    SwipeVelocity velocity = steady(&last);
    velocity.move(last + 50, 1000.0);
    QCOMPARE(velocity.release(last + 50), 0.0);
    velocity.move(last + 60, 1001.0);
    QVERIFY(std::abs(velocity.release(last + 60) - 100.0) < 1e-6);
}

// Only the samples of the last 100 ms count, and at most 20
void tst_SwipeMotion::velocityOnlyWithinTheHorizon()
{
    SwipeVelocity velocity;
    velocity.press(0, 0.0);
    // fast first, 30 ms apart, so that no stop is assumed
    qint64 t = 0;
    double x = 0.0;
    for (int i = 0; i < 10; ++i) {
        t += 30;
        x += 30.0;
        velocity.move(t, x);
    }
    // then 200 a second for 120 ms: what was before is beyond the horizon
    for (int i = 0; i < 12; ++i) {
        t += 10;
        x += 2.0;
        velocity.move(t, x);
    }
    QVERIFY2(std::abs(velocity.release(t) - 200.0) < 1e-6,
             qPrintable(QString::number(velocity.release(t))));
    // 30 samples 1 ms apart, all within the horizon: only the last 20 count. The first 10 lie
    // far off the line of the last 20, 500 a second, and would bend the fit if they counted.
    SwipeVelocity dense;
    dense.press(0, 1000.0);
    for (int i = 1; i <= 30; ++i)
        dense.move(i, i <= 10 ? 1000.0 - 50.0 * i : i * 0.5);
    QVERIFY2(std::abs(dense.release(30) - 500.0) < 1e-6,
             qPrintable(QString::number(dense.release(30))));
}

// With two samples the degree falls to 1, the slope of the line through them
// (VelocityTracker.cpp:661-667)
void tst_SwipeMotion::velocityOfTwoSamplesIsTheirSlope()
{
    SwipeVelocity velocity;
    velocity.press(100, 10.0);
    velocity.move(116, 14.0);
    QVERIFY(std::abs(velocity.release(116) - 250.0) < 1e-6);
    // a move at the same time replaces the one before (VelocityTracker.cpp:400-408)
    velocity.move(116, 18.0);
    QVERIFY(std::abs(velocity.release(116) - 500.0) < 1e-6);
}

// Whole pixels at 300 a second, 8 ms apart, each off by +1, -1 or 0 in turn. The velocity is a
// weighted sum of the positions: for 13 samples 8 ms apart (the horizon of 100 ms holds 13)
// the weights of the quadratic fit's slope at the newest one add up to about 107.4 in absolute
// value, so an error of at most 1.5 in each position (0.5 of the rounding and the jitter of 1)
// moves the velocity by at most 1.5 * 107.4, about 161. This sequence gives about 332.
void tst_SwipeMotion::velocityOfJitteredPixels()
{
    SwipeVelocity velocity;
    velocity.press(0, 0.0);
    qint64 t = 0;
    for (int i = 1; i < 40; ++i) {
        t = i * 8;
        const int jitter = i % 3 == 0 ? 1 : i % 3 == 1 ? -1 : 0;
        velocity.move(t, std::round(0.3 * t) + jitter);
    }
    const double value = velocity.release(t);
    QVERIFY2(std::abs(value - 300.0) <= 161.0, qPrintable(QString::number(value)));
    QVERIFY2(std::abs(value - 332.23) < 0.01, qPrintable(QString::number(value)));
}

QTEST_APPLESS_MAIN(tst_SwipeMotion)

#include "tst_swipemotion.moc"
