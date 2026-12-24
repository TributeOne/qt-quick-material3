// SPDX-License-Identifier: BSD-3-Clause
#include "draggablescrollablesheet/draggablesheetextent.h"
#include "theme/theme.h"

#include <QtTest/QTest>

#include <cmath>

using Material3::DraggableSheetExtent;
using Material3::Theme;

// The numbers of the DraggableScrollableSheet against the source's rules (flutter 3.47.9:
// widgets/draggable_scrollable_sheet.dart:499-646 _DraggableSheetExtent, 668-689
// _impliedSnapSizes, 904-927 and 939-945 of its scroll position, 1129-1212
// _SnappingSimulation; widgets/scroll_physics.dart:439-445 the tolerance;
// gestures/monodrag.dart:942-960 the velocity of a release, with the limits of the platform's
// scroll physics, widgets/scrollable.dart:800-802, widgets/scroll_configuration.dart:243-256,
// widgets/scroll_physics.dart:469-472, 780, 807-810).
//
// The expected numbers were computed by hand from the source's formulas; each test says
// which.
class tst_DraggableSheetExtent : public QObject
{
    Q_OBJECT

private slots:
    void constants();
    void impliedSnapSizes();
    void pixelsAndSizes();
    void replacedSize();
    void takesUserOffset();
    void tolerance();
    void currentSnapSize();
    void flingVelocity_data();
    void flingVelocity();
    void settlesOnRelease();
    void snapTarget_data();
    void snapTarget();
    void snapVelocity();
    void snapPosition();
    void snapMilliseconds();
};

void tst_DraggableSheetExtent::constants()
{
    QCOMPARE(DraggableSheetExtent::minimumSpeed, 1600.0); // :1156
}

// draggable_scrollable_sheet.dart:680-688: the smallest and the largest size are put
// around the given ones unless they are their ends already
void tst_DraggableSheetExtent::impliedSnapSizes()
{
    using Sizes = QList<qreal>;
    QCOMPARE(DraggableSheetExtent::impliedSnapSizes({}, 0.25, 1.0), Sizes({ 0.25, 1.0 }));
    QCOMPARE(DraggableSheetExtent::impliedSnapSizes({ 0.5 }, 0.25, 1.0),
             Sizes({ 0.25, 0.5, 1.0 }));
    QCOMPARE(DraggableSheetExtent::impliedSnapSizes({ 0.25, 0.5 }, 0.25, 1.0),
             Sizes({ 0.25, 0.5, 1.0 }));
    QCOMPARE(DraggableSheetExtent::impliedSnapSizes({ 0.5, 0.8 }, 0.25, 0.8),
             Sizes({ 0.25, 0.5, 0.8 }));
    QCOMPARE(DraggableSheetExtent::impliedSnapSizes({ 0.25, 1.0 }, 0.25, 1.0),
             Sizes({ 0.25, 1.0 }));
    QCOMPARE(DraggableSheetExtent::impliedSnapSizes({ 0.3, 0.6 }, 0.1, 0.9),
             Sizes({ 0.1, 0.3, 0.6, 0.9 }));
}

// availablePixels = maxChildSize * the room's height (:715); pixels / availablePixels *
// maxSize and size / maxSize * availablePixels (:607-613)
void tst_DraggableSheetExtent::pixelsAndSizes()
{
    QCOMPARE(DraggableSheetExtent::availablePixels(1.0, 800.0), 800.0);
    QCOMPARE(DraggableSheetExtent::availablePixels(0.8, 1000.0), 800.0);
    // the largest size 1 in a room of 800
    QCOMPARE(DraggableSheetExtent::sizeToPixels(0.5, 800.0, 1.0), 400.0);
    QCOMPARE(DraggableSheetExtent::pixelsToSize(200.0, 800.0, 1.0), 0.25);
    // the largest size 0.8 in a room of 1000: 0.4 / 0.8 * 800, and 100 / 800 * 0.8
    QCOMPARE(DraggableSheetExtent::sizeToPixels(0.4, 800.0, 0.8), 400.0);
    QVERIFY(qAbs(DraggableSheetExtent::pixelsToSize(100.0, 800.0, 0.8) - 0.1) < 1e-12);
    QCOMPARE(DraggableSheetExtent::pixelsToSize(-80.0, 800.0, 0.8), -0.08);
    // a sheet without room or without a largest size has no pixels; the source does not
    // divide then either (:580-582)
    QCOMPARE(DraggableSheetExtent::pixelsToSize(100.0, 0.0, 1.0), 0.0);
    QCOMPARE(DraggableSheetExtent::sizeToPixels(0.0, 0.0, 0.0), 0.0);

    // :592
    QCOMPARE(DraggableSheetExtent::clampedSize(0.1, 0.25, 1.0), 0.25);
    QCOMPARE(DraggableSheetExtent::clampedSize(0.6, 0.25, 1.0), 0.6);
    QCOMPARE(DraggableSheetExtent::clampedSize(1.2, 0.25, 0.9), 0.9);
}

// copyWith (:636-640): a sheet that has not changed yet takes the initial size, one that
// has keeps its size within the new ends
void tst_DraggableSheetExtent::replacedSize()
{
    QCOMPARE(DraggableSheetExtent::replacedSize(0.5, false, 0.3, 0.25, 1.0), 0.3);
    QCOMPARE(DraggableSheetExtent::replacedSize(0.7, true, 0.3, 0.25, 1.0), 0.7);
    QCOMPARE(DraggableSheetExtent::replacedSize(0.7, true, 0.3, 0.25, 0.6), 0.6);
    QCOMPARE(DraggableSheetExtent::replacedSize(0.3, true, 0.5, 0.4, 1.0), 0.4);
}

// applyUserOffset (:904-914) for a list that is at its top: the sheet takes the move
// between its ends, upward at its smallest size and downward at its largest. The delta is
// the pointer's, downward positive.
void tst_DraggableSheetExtent::takesUserOffset()
{
    QVERIFY(DraggableSheetExtent::takesUserOffset(0.5, 0.25, 1.0, 3.0));
    QVERIFY(DraggableSheetExtent::takesUserOffset(0.5, 0.25, 1.0, -3.0));
    QVERIFY(DraggableSheetExtent::takesUserOffset(0.25, 0.25, 1.0, -3.0));
    QVERIFY(!DraggableSheetExtent::takesUserOffset(0.25, 0.25, 1.0, 3.0));
    QVERIFY(DraggableSheetExtent::takesUserOffset(1.0, 0.25, 1.0, 3.0));
    QVERIFY(!DraggableSheetExtent::takesUserOffset(1.0, 0.25, 1.0, -3.0));
    // a sheet of one size is at both ends
    QVERIFY(DraggableSheetExtent::takesUserOffset(0.5, 0.5, 0.5, 3.0));
    QVERIFY(DraggableSheetExtent::takesUserOffset(0.5, 0.5, 0.5, -3.0));
}

// scroll_physics.dart:439-445: 1 / (0.050 * ratio) px/s and 1 / ratio px
void tst_DraggableSheetExtent::tolerance()
{
    QCOMPARE(DraggableSheetExtent::toleranceVelocity(1.0), 20.0);
    QCOMPARE(DraggableSheetExtent::toleranceVelocity(2.0), 10.0);
    QCOMPARE(DraggableSheetExtent::toleranceDistance(1.0), 1.0);
    QCOMPARE(DraggableSheetExtent::toleranceDistance(2.0), 0.5);
    QVERIFY(qAbs(DraggableSheetExtent::toleranceDistance(3.0) - 1.0 / 3.0) < 1e-15);
}

// _getCurrentSnapSize (:918-923): the first snap size the size is no farther from than
// the tolerance, as a size; none is NaN
void tst_DraggableSheetExtent::currentSnapSize()
{
    const QList<qreal> sizes { 0.25, 0.5, 1.0 };
    // 1 px in a room of 800 with the largest size 1: 0.00125
    const qreal tolerance = DraggableSheetExtent::pixelsToSize(1.0, 800.0, 1.0);
    QCOMPARE(tolerance, 0.00125);
    QCOMPARE(DraggableSheetExtent::currentSnapSize(0.5, sizes, tolerance), 0.5);
    QCOMPARE(DraggableSheetExtent::currentSnapSize(0.501, sizes, tolerance), 0.5);
    QCOMPARE(DraggableSheetExtent::currentSnapSize(0.249, sizes, tolerance), 0.25);
    QVERIFY(std::isnan(DraggableSheetExtent::currentSnapSize(0.502, sizes, tolerance)));
    QVERIFY(std::isnan(DraggableSheetExtent::currentSnapSize(0.75, sizes, tolerance)));
}

void tst_DraggableSheetExtent::flingVelocity_data()
{
    QTest::addColumn<Theme::Platform>("platform");
    QTest::addColumn<qreal>("minimum");
    QTest::addColumn<qreal>("maximum");
    // ClampingScrollPhysics has the limits of ScrollPhysics, kMinFlingVelocity and
    // kMaxFlingVelocity (scroll_physics.dart:469-472, gestures/constants.dart:90, 95)
    QTest::newRow("android") << Theme::Android << 50.0 << 8000.0;
    QTest::newRow("fuchsia") << Theme::Fuchsia << 50.0 << 8000.0;
    QTest::newRow("linux") << Theme::Linux << 50.0 << 8000.0;
    QTest::newRow("windows") << Theme::Windows << 50.0 << 8000.0;
    // BouncingScrollPhysics: twice the minimum (scroll_physics.dart:780)
    QTest::newRow("ios") << Theme::IOS << 100.0 << 8000.0;
    // and with the fast deceleration of the desktop eight times the maximum
    // (scroll_configuration.dart:230-233, scroll_physics.dart:807-810)
    QTest::newRow("macos") << Theme::MacOS << 100.0 << 64000.0;
}

// considerFling of the vertical drag (flutter 3.47.9: gestures/monodrag.dart:942-960) with
// the limits the Scrollable gives it from the scroll physics of the platform
// (widgets/scrollable.dart:800-802, widgets/scroll_configuration.dart:243-256): no velocity
// up to the minimum, at most the maximum
void tst_DraggableSheetExtent::flingVelocity()
{
    QFETCH(Theme::Platform, platform);
    QFETCH(qreal, minimum);
    QFETCH(qreal, maximum);
    QCOMPARE(DraggableSheetExtent::flingVelocity(0.0, platform), 0.0);
    QCOMPARE(DraggableSheetExtent::flingVelocity(minimum, platform), 0.0);
    QCOMPARE(DraggableSheetExtent::flingVelocity(-minimum, platform), 0.0);
    QCOMPARE(DraggableSheetExtent::flingVelocity(minimum + 0.5, platform), minimum + 0.5);
    QCOMPARE(DraggableSheetExtent::flingVelocity(-(minimum + 0.5), platform), -(minimum + 0.5));
    QCOMPARE(DraggableSheetExtent::flingVelocity(-700.0, platform), -700.0);
    QCOMPARE(DraggableSheetExtent::flingVelocity(maximum, platform), maximum);
    QCOMPARE(DraggableSheetExtent::flingVelocity(maximum + 1000.0, platform), maximum);
    QCOMPARE(DraggableSheetExtent::flingVelocity(-maximum - 1000.0, platform), -maximum);
}

// goBallistic (:940-945) for a list at its top, the velocity upward positive as there: a
// release without velocity moves the sheet only when it has to snap, an upward one not at
// the largest size
void tst_DraggableSheetExtent::settlesOnRelease()
{
    QVERIFY(!DraggableSheetExtent::settlesOnRelease(0.0, false, false));
    QVERIFY(DraggableSheetExtent::settlesOnRelease(0.0, true, false));
    QVERIFY(DraggableSheetExtent::settlesOnRelease(300.0, false, false));
    QVERIFY(!DraggableSheetExtent::settlesOnRelease(300.0, false, true));
    QVERIFY(!DraggableSheetExtent::settlesOnRelease(300.0, true, true));
    QVERIFY(DraggableSheetExtent::settlesOnRelease(-300.0, false, true));
    QVERIFY(DraggableSheetExtent::settlesOnRelease(-300.0, false, false));
}

void tst_DraggableSheetExtent::snapTarget_data()
{
    QTest::addColumn<qreal>("position");
    QTest::addColumn<qreal>("velocity");
    QTest::addColumn<qreal>("expected");
    // the snap sizes 200, 400 and 800 px, the velocity tolerance 20 px/s
    QTest::newRow("still, nearer to the one below") << 290.0 << 0.0 << 200.0;
    QTest::newRow("still, nearer to the one above") << 310.0 << 0.0 << 400.0;
    // position - previous < next - position is false in the middle (:1200)
    QTest::newRow("still, in the middle") << 300.0 << 0.0 << 400.0;
    QTest::newRow("at the tolerance, upward") << 290.0 << 20.0 << 200.0;
    QTest::newRow("at the tolerance, downward") << 310.0 << -20.0 << 400.0;
    QTest::newRow("above the tolerance, upward") << 210.0 << 20.5 << 400.0;
    QTest::newRow("above the tolerance, downward") << 390.0 << -20.5 << 200.0;
    QTest::newRow("fast, upward") << 450.0 << 3000.0 << 800.0;
    QTest::newRow("fast, downward") << 450.0 << -3000.0 << 400.0;
    // :1193-1196: a position that is a snap size stays, whatever the velocity
    QTest::newRow("at a snap size") << 400.0 << -3000.0 << 400.0;
    QTest::newRow("at the largest") << 800.0 << -3000.0 << 800.0;
    // :1189-1191
    QTest::newRow("at the smallest") << 200.0 << 3000.0 << 200.0;
    QTest::newRow("below the smallest") << 150.0 << 3000.0 << 200.0;
}

// _getSnapSize (:1187-1211)
void tst_DraggableSheetExtent::snapTarget()
{
    QFETCH(qreal, position);
    QFETCH(qreal, velocity);
    QFETCH(qreal, expected);
    QCOMPARE(DraggableSheetExtent::snapTarget(position, velocity, { 200.0, 400.0, 800.0 }, 20.0),
             expected);
}

// The constructor of _SnappingSimulation (:1139-1148): with a duration the way in that
// time, without one the velocity of the release but no slower than 1600 px/s toward the
// target
void tst_DraggableSheetExtent::snapVelocity()
{
    // (400 - 300) * 1000 / 250 and (200 - 300) * 1000 / 250
    QCOMPARE(DraggableSheetExtent::snapVelocity(300.0, 400.0, 3000.0, 250), 400.0);
    QCOMPARE(DraggableSheetExtent::snapVelocity(300.0, 200.0, 3000.0, 250), -400.0);
    // no duration, the target below: min(-1600, velocity)
    QCOMPARE(DraggableSheetExtent::snapVelocity(300.0, 200.0, -3000.0, 0), -3000.0);
    QCOMPARE(DraggableSheetExtent::snapVelocity(300.0, 200.0, -100.0, 0), -1600.0);
    QCOMPARE(DraggableSheetExtent::snapVelocity(300.0, 200.0, 10.0, 0), -1600.0);
    // the target above, or where the sheet is: max(1600, velocity)
    QCOMPARE(DraggableSheetExtent::snapVelocity(300.0, 400.0, 2500.0, 0), 2500.0);
    QCOMPARE(DraggableSheetExtent::snapVelocity(300.0, 400.0, 100.0, 0), 1600.0);
    QCOMPARE(DraggableSheetExtent::snapVelocity(300.0, 400.0, -10.0, 0), 1600.0);
    QCOMPARE(DraggableSheetExtent::snapVelocity(400.0, 400.0, -3000.0, 0), 1600.0);
}

// x(time) (:1174-1182): position + velocity * time, and the target once it is passed
void tst_DraggableSheetExtent::snapPosition()
{
    // 300 + 1600 * 0.03125 = 350; 300 + 1600 * 0.0625 = 400
    QCOMPARE(DraggableSheetExtent::snapPosition(300.0, 400.0, 1600.0, 0.0), 300.0);
    QCOMPARE(DraggableSheetExtent::snapPosition(300.0, 400.0, 1600.0, 0.03125), 350.0);
    QCOMPARE(DraggableSheetExtent::snapPosition(300.0, 400.0, 1600.0, 0.0625), 400.0);
    QCOMPARE(DraggableSheetExtent::snapPosition(300.0, 400.0, 1600.0, 1.0), 400.0);
    // 300 - 1600 * 0.05 = 220; 300 - 1600 * 0.1 = 140, past 200
    QCOMPARE(DraggableSheetExtent::snapPosition(300.0, 200.0, -1600.0, 0.05), 220.0);
    QCOMPARE(DraggableSheetExtent::snapPosition(300.0, 200.0, -1600.0, 0.1), 200.0);
    // at the target from the beginning
    QCOMPARE(DraggableSheetExtent::snapPosition(400.0, 400.0, 1600.0, 0.0), 400.0);
    QCOMPARE(DraggableSheetExtent::snapPosition(400.0, 400.0, 1600.0, 0.5), 400.0);
}

// How long the simulation runs until isDone (:1169-1171), in whole milliseconds, none of
// them cut off: |target - position| / |velocity|
void tst_DraggableSheetExtent::snapMilliseconds()
{
    QCOMPARE(DraggableSheetExtent::snapMilliseconds(300.0, 400.0, 1600.0), 63); // 62.5
    QCOMPARE(DraggableSheetExtent::snapMilliseconds(300.0, 200.0, -400.0), 250);
    QCOMPARE(DraggableSheetExtent::snapMilliseconds(200.0, 800.0, 1600.0), 375);
    QCOMPARE(DraggableSheetExtent::snapMilliseconds(400.0, 400.0, 1600.0), 0);
}

QTEST_APPLESS_MAIN(tst_DraggableSheetExtent)
#include "tst_draggablesheetextent.moc"
