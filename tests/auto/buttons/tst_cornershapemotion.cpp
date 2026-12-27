// SPDX-License-Identifier: BSD-3-Clause
#include "buttons/cornershapemotion.h"
#include "spring/springs.h"
#include "spring/springsimulation.h"

#include <QtTest/QTest>

#include <array>
#include <cmath>

using Material3::CornerShape;
using Material3::CornerShapeMotion;
using Material3::CornerSize;
using Material3::SpringDescription;
using Material3::Springs;
using Material3::SpringSimulation;

// CornerShapeMotion, a shape of four corners on its way: the origin's AnimatedShapeState
// (compose material3: internal/AnimatedShape.kt:47-122) with the corner sizes of Compose
// Foundation (compose foundation 1.12.0: shape/CornerSize.kt, shape/RoundedCornerShape.kt,
// shape/CornerBasedShape.kt), against the part's SpringSimulation.
class tst_CornerShapeMotion : public QObject
{
    Q_OBJECT

private slots:
    void cornerSizes();
    void radiiFitTheBox();
    void goesByTheProgress_data();
    void goesByTheProgress();
    void sameShapeAgain();
    void turnsRound();
    void anotherShapeFromWhatIsShown();
    void fromRestIsAFreshWay();
    void jumps();
    void noSpringIsThereAtOnce();
};

static const CornerShape rest { CornerSize::full(), CornerSize::dp(8), CornerSize::dp(8),
                                CornerSize::full() };
static const CornerShape pressed { CornerSize::full(), CornerSize::dp(4), CornerSize::dp(4),
                                   CornerSize::full() };
static const CornerShape checked = CornerShape::all(CornerSize::full());

static double lerp(double a, double b, double t)
{
    return a + (b - a) * t;
}

#define COMPARE_NEAR(actual, expected)                                                        \
    do {                                                                                      \
        const double a = (actual);                                                            \
        const double e = (expected);                                                          \
        QVERIFY2(std::abs(a - e) < 1e-12,                                                     \
                 qPrintable(QStringLiteral("%1, expected %2").arg(a, 0, 'g', 14)              \
                                    .arg(e, 0, 'g', 14)));                                    \
    } while (false)

// DpCornerSize and PercentCornerSize (shape/CornerSize.kt:49-50, 90-99) and what lies
// between two (shape/RoundedCornerShape.kt:142-148)
void tst_CornerShapeMotion::cornerSizes()
{
    QCOMPARE(CornerSize::dp(8).in(40), 8.0);
    QCOMPARE(CornerSize::dp(8).in(96), 8.0);
    QCOMPARE(CornerSize::full().in(40), 20.0);
    QCOMPARE(CornerSize::full().in(96), 48.0);
    const CornerSize between = CornerSize::lerp(CornerSize::dp(8), CornerSize::full(), 0.25);
    // the mean of what each is in the box, whatever the box
    QCOMPARE(between.in(40), lerp(8, 20, 0.25));
    QCOMPARE(between.in(96), lerp(8, 48, 0.25));
    QCOMPARE(CornerSize::lerp(CornerSize::dp(8), CornerSize::dp(4), 1.25).in(40), 3.0);
    QVERIFY(CornerSize::dp(8) == CornerSize::dp(8));
    QVERIFY(!(CornerSize::dp(8) == CornerSize::full()));
}

// shape/CornerBasedShape.kt:52-62
void tst_CornerShapeMotion::radiiFitTheBox()
{
    using Radii = std::array<double, 4>;
    QCOMPARE(rest.radiiIn(120, 40), (Radii { 20, 8, 8, 20 }));
    QCOMPARE(rest.radiiIn(30, 40), (Radii { 15, 8, 8, 15 }));
    // the two corners of the start edge are together longer than the shorter side
    const CornerShape large { CornerSize::dp(30), CornerSize::dp(8), CornerSize::dp(8),
                              CornerSize::dp(10) };
    QCOMPARE(large.radiiIn(120, 20), (Radii { 15, 8, 8, 5 }));
    const CornerShape end { CornerSize::dp(2), CornerSize::dp(30), CornerSize::dp(30),
                            CornerSize::dp(2) };
    QCOMPARE(end.radiiIn(120, 40), (Radii { 2, 20, 20, 2 }));
    // beyond its end by a spring: no corner is less than none
    const CornerShape beyond = CornerShape::lerp(CornerShape::all(CornerSize::dp(1)),
                                                 CornerShape::all(CornerSize::dp(0)), 1.5);
    QCOMPARE(beyond.radiiIn(120, 40), (Radii { 0, 0, 0, 0 }));
    QCOMPARE(rest.radiiIn(0, 0), (Radii { 0, 0, 0, 0 }));
}

void tst_CornerShapeMotion::goesByTheProgress_data()
{
    QTest::addColumn<SpringDescription>("spring");
    QTest::newRow("expressive fast spatial") << Springs::expressiveFastSpatial;
    QTest::newRow("standard fast spatial") << Springs::standardFastSpatial;
    QTest::newRow("expressive default effects") << Springs::expressiveDefaultEffects;
}

// One number from 0 to 1 by the spring, and the shape between the two at that number
// (AnimatedShape.kt:53, 66-79)
void tst_CornerShapeMotion::goesByTheProgress()
{
    QFETCH(SpringDescription, spring);
    CornerShapeMotion motion(rest);
    QVERIFY(!motion.isRunning());
    QCOMPARE(motion.progress(), 1.0);
    QVERIFY(motion.shown() == rest);
    motion.animateTo(pressed, spring);
    QVERIFY(motion.isRunning());
    QVERIFY(motion.target() == pressed);
    QCOMPARE(motion.progress(), 0.0);
    QVERIFY(motion.shown() == rest);
    const SpringSimulation progress(spring, 0.0, 1.0, 0.0, true);
    int at = 0;
    bool beyond = false;
    for (int step : { 8, 8, 9, 16, 33, 1, 25, 50, 8, 8, 8, 8 }) {
        motion.advance(step);
        at += step;
        const double p = progress.x(at / 1000.0);
        QCOMPARE(motion.progress(), p);
        const std::array<double, 4> radii = motion.shown().radiiIn(120, 40);
        COMPARE_NEAR(radii[0], 20.0);
        COMPARE_NEAR(radii[1], lerp(8, 4, p));
        COMPARE_NEAR(radii[2], lerp(8, 4, p));
        COMPARE_NEAR(radii[3], 20.0);
        beyond = beyond || radii[1] < 3.9;
    }
    // only the expressive scheme's spatial spring goes beyond the shape by more than a trace
    QCOMPARE(beyond, spring == Springs::expressiveFastSpatial);
    motion.advance(2000);
    QVERIFY(!motion.isRunning());
    QCOMPARE(motion.progress(), 1.0);
    QVERIFY(motion.shown() == pressed);
}

// AnimatedShape.kt:82
void tst_CornerShapeMotion::sameShapeAgain()
{
    CornerShapeMotion motion(rest);
    motion.animateTo(rest, Springs::expressiveFastSpatial);
    QVERIFY(!motion.isRunning());
    motion.animateTo(pressed, Springs::expressiveFastSpatial);
    motion.advance(24);
    const double before = motion.progress();
    motion.animateTo(pressed, Springs::standardFastSpatial);
    QCOMPARE(motion.progress(), before);
    const SpringSimulation progress(Springs::expressiveFastSpatial, 0.0, 1.0, 0.0, true);
    motion.advance(8);
    QCOMPARE(motion.progress(), progress.x(0.032));
}

// Back to the shape the way began with: the shapes change places and the progress is what
// was left (AnimatedShape.kt:84-95), from rest. The origin's code hands on the velocity
// turned, but the running original has none to hand on: the way before was cancelled, which
// leaves its number without a velocity (compose animation core 1.12.0: Animatable.kt:324-326,
// 354-357). What is shown never goes on towards the shape it was going to.
void tst_CornerShapeMotion::turnsRound()
{
    const SpringDescription spring = Springs::expressiveFastSpatial;
    CornerShapeMotion motion(rest);
    motion.animateTo(pressed, spring);
    motion.advance(24);
    const SpringSimulation progress(spring, 0.0, 1.0, 0.0, true);
    const double p = progress.x(0.024);
    QVERIFY(progress.dx(0.024) > 1.0);
    const double shown = motion.shown().radiiIn(120, 40)[1];
    COMPARE_NEAR(shown, lerp(8, 4, p));
    motion.animateTo(rest, spring);
    QVERIFY(motion.target() == rest);
    COMPARE_NEAR(motion.progress(), 1.0 - p);
    COMPARE_NEAR(motion.shown().radiiIn(120, 40)[1], shown);
    const SpringSimulation back(spring, 1.0 - p, 1.0, 0.0, true);
    int at = 0;
    double before = shown;
    for (int step : { 8, 8, 9, 16, 33 }) {
        motion.advance(step);
        at += step;
        QCOMPARE(motion.progress(), back.x(at / 1000.0));
        const double corner = motion.shown().radiiIn(120, 40)[1];
        COMPARE_NEAR(corner, lerp(4, 8, back.x(at / 1000.0)));
        // from the first step on it goes back, and never on towards the pressed shape
        QVERIFY2(corner > before,
                 qPrintable(QStringLiteral("%1 after %2").arg(corner).arg(before)));
        before = corner;
    }
    // and round again on its way back, from rest again
    const double q = back.x(at / 1000.0);
    QVERIFY(back.dx(at / 1000.0) > 1.0);
    motion.animateTo(pressed, spring);
    COMPARE_NEAR(motion.progress(), 1.0 - q);
    const SpringSimulation again(spring, 1.0 - q, 1.0, 0.0, true);
    motion.advance(8);
    QCOMPARE(motion.progress(), again.x(0.008));
    COMPARE_NEAR(motion.shown().radiiIn(120, 40)[1], lerp(8, 4, again.x(0.008)));
    QVERIFY(motion.shown().radiiIn(120, 40)[1] < before);
}

// AnimatedShape.kt:96-120: to a third shape the way begins anew from what is shown, at rest,
// and what was a turn before is none now, since the shape the way began with lies between two
void tst_CornerShapeMotion::anotherShapeFromWhatIsShown()
{
    const SpringDescription spring = Springs::expressiveFastSpatial;
    CornerShapeMotion motion(rest);
    motion.animateTo(pressed, spring);
    motion.advance(24);
    const SpringSimulation progress(spring, 0.0, 1.0, 0.0, true);
    const double shown = lerp(8, 4, progress.x(0.024));
    motion.animateTo(checked, spring);
    QCOMPARE(motion.progress(), 0.0);
    COMPARE_NEAR(motion.shown().radiiIn(120, 40)[1], shown);
    motion.advance(16);
    QCOMPARE(motion.progress(), progress.x(0.016));
    COMPARE_NEAR(motion.shown().radiiIn(120, 40)[1], lerp(shown, 20, progress.x(0.016)));
    COMPARE_NEAR(motion.shown().radiiIn(120, 40)[0], 20.0);
    // back to the first shape: again a fresh way, from what is shown
    const double second = lerp(shown, 20, progress.x(0.016));
    motion.animateTo(rest, spring);
    QCOMPARE(motion.progress(), 0.0);
    motion.advance(16);
    COMPARE_NEAR(motion.shown().radiiIn(120, 40)[1], lerp(second, 8, progress.x(0.016)));
}

// At the end of a way the shape it began with is the one it came to (AnimatedShape.kt:105-108),
// so going back is a turn at the progress 0 without a velocity: the same as a fresh way
void tst_CornerShapeMotion::fromRestIsAFreshWay()
{
    const SpringDescription spring = Springs::standardFastSpatial;
    CornerShapeMotion motion(rest);
    motion.animateTo(pressed, spring);
    motion.advance(3000);
    QVERIFY(!motion.isRunning());
    motion.animateTo(rest, spring);
    QCOMPARE(motion.progress(), 0.0);
    const SpringSimulation progress(spring, 0.0, 1.0, 0.0, true);
    motion.advance(24);
    QCOMPARE(motion.progress(), progress.x(0.024));
    COMPARE_NEAR(motion.shown().radiiIn(120, 40)[1], lerp(4, 8, progress.x(0.024)));
    motion.advance(3000);
    motion.animateTo(checked, spring);
    motion.advance(24);
    COMPARE_NEAR(motion.shown().radiiIn(120, 40)[1], lerp(8, 20, progress.x(0.024)));
}

void tst_CornerShapeMotion::jumps()
{
    CornerShapeMotion motion(rest);
    motion.animateTo(pressed, Springs::expressiveFastSpatial);
    motion.advance(24);
    motion.jumpTo(checked);
    QVERIFY(!motion.isRunning());
    QVERIFY(motion.shown() == checked);
    QVERIFY(motion.target() == checked);
    motion.advance(100);
    QVERIFY(motion.shown() == checked);
}

// The port's guard (spring/springcontroller.h): what is no spring never moves anything
void tst_CornerShapeMotion::noSpringIsThereAtOnce()
{
    CornerShapeMotion motion(rest);
    motion.animateTo(pressed, SpringDescription());
    QVERIFY(!motion.isRunning());
    QVERIFY(motion.shown() == pressed);
}

QTEST_APPLESS_MAIN(tst_CornerShapeMotion)

#include "tst_cornershapemotion.moc"
