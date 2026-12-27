// SPDX-License-Identifier: BSD-3-Clause
#include "fabmenu/fabmenustagger.h"
#include "spring/springs.h"
#include "spring/springsimulation.h"

#include <QtTest/QTest>

#include <cmath>
#include <limits>

using Material3::FabMenuStagger;
using Material3::SpringDescription;
using Material3::Springs;
using Material3::SpringSimulation;

// The count by which a FloatingActionButtonMenu shows its items one after the other, as
// numbers: an animation of Compose over whole numbers (compose material3:
// FloatingActionButtonMenu.kt:205-218, 253-261). What is expected is counted here from the
// closed form of the spring (spring/springsimulation.h) and from what the origin does with it:
// the number is cut towards zero (compose animation core 1.12.0: VectorConverters.kt:84-85),
// the way is over, on its end, at the whole millisecond of its estimated duration for the
// threshold 1 (FloatAnimationSpec.kt:176-187; Animation.kt:81-83, 262-283), and a new end
// begins at the whole number that is shown, with the velocity cut to a whole number
// (Animatable.kt:230, 233-240).
class tst_FabMenuStagger : public QObject
{
    Q_OBJECT

private slots:
    void durationIsWhereTheWayIsLastOneFromItsEnd_data();
    void durationIsWhereTheWayIsLastOneFromItsEnd();
    void durationOfNoWay();
    void durationOfOtherSprings_data();
    void durationOfOtherSprings();
    void countsUpCutTowardsZero_data();
    void countsUpCutTowardsZero();
    void lastTwoComeTogether();
    void countsDown();
    void turnsRoundFromTheWholeNumber();
    void setValueRests();
};

// How far from its end a spring is at a time
static double distance(const SpringDescription &spring, double from, double to, double velocity,
                       double milliseconds)
{
    return std::abs(SpringSimulation(spring, from, to, velocity).x(milliseconds / 1000.0) - to);
}

void tst_FabMenuStagger::durationIsWhereTheWayIsLastOneFromItsEnd_data()
{
    QTest::addColumn<SpringDescription>("spring");
    QTest::addColumn<int>("from");
    QTest::addColumn<int>("to");

    // MotionSchemeKeyTokens.SlowEffects (FloatingActionButtonMenu.kt:208), the same spring in
    // both schemes
    const std::pair<const char *, SpringDescription> springs[] = {
        { "standard", Springs::standardSlowEffects },
        { "expressive", Springs::expressiveSlowEffects },
    };
    for (const auto &[name, spring] : springs) {
        for (int count : { 1, 2, 3, 6, 12 }) {
            QTest::addRow("%s, 0 to %d", name, count) << spring << 0 << count;
            QTest::addRow("%s, %d to 0", name, count) << spring << count << 0;
        }
    }
}

// The estimate is the time at which the spring is last 1 from its end, cut to whole
// milliseconds (SpringEstimation.kt:36-88, 305-335): a millisecond later it is nearer
void tst_FabMenuStagger::durationIsWhereTheWayIsLastOneFromItsEnd()
{
    QFETCH(SpringDescription, spring);
    QFETCH(int, from);
    QFETCH(int, to);
    const qint64 duration = FabMenuStagger::durationMillis(spring, from, to, 0);
    QVERIFY(duration >= 0);
    if (std::abs(from - to) == 1) {
        // already 1 from its end: over at once
        QCOMPARE(duration, 0);
        return;
    }
    // Newton's steps end when one is shorter than a millisecond, so within one of the place
    QVERIFY2(distance(spring, from, to, 0, double(duration) - 1.0) > 1.0,
             qPrintable(QString::number(duration)));
    QVERIFY2(distance(spring, from, to, 0, double(duration) + 2.0) < 1.0,
             qPrintable(QString::number(duration)));
}

void tst_FabMenuStagger::durationOfNoWay()
{
    // SpringEstimation.kt:314-316
    QCOMPARE(FabMenuStagger::durationMillis(Springs::standardSlowEffects, 3, 3, 0), 0);
    // what is no spring is over at once
    QCOMPARE(FabMenuStagger::durationMillis(SpringDescription(), 0, 3, 0), 0);
    // a spring without damping never rests (SpringEstimation.kt:32, 43-46)
    QCOMPARE(FabMenuStagger::durationMillis(SpringDescription(1.0, 800.0, 0.0), 0, 3, 0),
             std::numeric_limits<qint64>::max() / 1000000);
}

void tst_FabMenuStagger::durationOfOtherSprings_data()
{
    QTest::addColumn<SpringDescription>("spring");
    QTest::addColumn<double>("velocity");
    QTest::addColumn<bool>("envelope");

    // an underdamped spring: the estimate is where the envelope of its swing is 1
    // (SpringEstimation.kt:128-141)
    QTest::newRow("underdamped") << Springs::expressiveFastSpatial << 0.0 << true;
    QTest::newRow("underdamped, moving") << Springs::expressiveFastSpatial << 40.0 << true;
    // an overdamped one, which no spring of Material is (SpringEstimation.kt:227-301)
    QTest::newRow("overdamped") << SpringDescription(1.0, 800.0, 90.0) << 0.0 << false;
    // the critical one with a velocity away from its end and towards it
    QTest::newRow("critical, away") << Springs::standardSlowEffects << -30.0 << false;
    QTest::newRow("critical, towards") << Springs::standardSlowEffects << 30.0 << false;
}

void tst_FabMenuStagger::durationOfOtherSprings()
{
    QFETCH(SpringDescription, spring);
    QFETCH(double, velocity);
    QFETCH(bool, envelope);
    const qint64 duration = FabMenuStagger::durationMillis(spring, 0, 6, velocity);
    QVERIFY(duration > 0);
    if (envelope) {
        // c e^(rt) = 1 with r = -damping / 2 and c from the start (SpringEstimation.kt:135-140)
        const double r = -spring.damping() / 2.0;
        const double w = std::sqrt(4.0 * spring.stiffness() - spring.damping() * spring.damping())
                / 2.0;
        const double c1 = 6.0;
        // the way counts from the end: a velocity towards it is negative there
        const double c2 = (-velocity - r * c1) / w;
        const double seconds = std::log(1.0 / std::sqrt(c1 * c1 + c2 * c2)) / r;
        QCOMPARE(duration, qint64(seconds * 1000.0));
        // and the spring is never further than 1 from its end after it
        for (int later = 1; later < 400; ++later)
            QVERIFY(distance(spring, 0, 6, velocity, double(duration + later)) <= 1.0);
        return;
    }
    QVERIFY(distance(spring, 0, 6, velocity, double(duration) - 1.0) > 1.0);
    for (int later = 2; later < 400; ++later)
        QVERIFY(distance(spring, 0, 6, velocity, double(duration + later)) < 1.0);
}

void tst_FabMenuStagger::countsUpCutTowardsZero_data()
{
    QTest::addColumn<SpringDescription>("spring");
    QTest::addColumn<int>("count");
    for (int count : { 2, 3, 6 }) {
        QTest::addRow("standard, %d", count) << Springs::standardSlowEffects << count;
        QTest::addRow("expressive, %d", count) << Springs::expressiveSlowEffects << count;
    }
}

void tst_FabMenuStagger::countsUpCutTowardsZero()
{
    QFETCH(SpringDescription, spring);
    QFETCH(int, count);
    FabMenuStagger stagger;
    QCOMPARE(stagger.value(), 0);
    QVERIFY(!stagger.isRunning());
    stagger.animateTo(count, spring);
    QVERIFY(stagger.isRunning());
    QCOMPARE(stagger.target(), count);
    QCOMPARE(stagger.value(), 0);
    const SpringSimulation simulation(spring, 0.0, count, 0.0);
    const qint64 duration = FabMenuStagger::durationMillis(spring, 0, count, 0);
    int before = 0;
    for (int at = 1; at <= duration + 40; ++at) {
        stagger.advance(1.0);
        const int expected =
                at >= duration ? count : int(std::trunc(simulation.x(at / 1000.0)));
        QCOMPARE(stagger.value(), expected);
        QCOMPARE(stagger.isRunning(), at < duration);
        // never back
        QVERIFY(stagger.value() >= before);
        before = stagger.value();
    }
    QCOMPARE(stagger.velocity(), 0);
}

// The threshold of 1 ends the way where the spring is 1 from its end, which is where the cut
// number would turn count - 1: so the last two items come in the same millisecond or one
// apart, and none waits for the long tail of the spring (FloatingActionButtonMenu.kt:210-217)
void tst_FabMenuStagger::lastTwoComeTogether()
{
    const SpringDescription spring = Springs::standardSlowEffects;
    FabMenuStagger stagger;
    stagger.animateTo(3, spring);
    int firstAt = -1;
    int secondAt = -1;
    int thirdAt = -1;
    for (int at = 1; at <= 400; ++at) {
        stagger.advance(1.0);
        if (firstAt < 0 && stagger.value() >= 1)
            firstAt = at;
        if (secondAt < 0 && stagger.value() >= 2)
            secondAt = at;
        if (thirdAt < 0 && stagger.value() >= 3)
            thirdAt = at;
    }
    // a spring of the stiffness 800 from 0 to 3 is 2 from its end after 42.03 ms and 1 from it
    // after 80.94 ms, which is cut to 80
    QCOMPARE(firstAt, 43);
    QCOMPARE(secondAt, 80);
    QCOMPARE(thirdAt, 80);
    // the tail of the spring, which the default threshold would wait for, is far longer
    QVERIFY(distance(spring, 0, 3, 0, 200.0) > 0.01);
}

void tst_FabMenuStagger::countsDown()
{
    const SpringDescription spring = Springs::expressiveSlowEffects;
    FabMenuStagger stagger;
    stagger.setValue(4);
    stagger.animateTo(0, spring);
    const SpringSimulation simulation(spring, 4.0, 0.0, 0.0);
    const qint64 duration = FabMenuStagger::durationMillis(spring, 4, 0, 0);
    // the first item goes with the first step: 3.99 is 3
    stagger.advance(1.0);
    QCOMPARE(stagger.value(), 3);
    for (int at = 2; at <= duration + 5; ++at) {
        stagger.advance(1.0);
        QCOMPARE(stagger.value(),
                 at >= duration ? 0 : int(std::trunc(simulation.x(at / 1000.0))));
    }
    QVERIFY(!stagger.isRunning());
}

// A new end on the way: from the whole number that is shown, with the velocity as a whole
// number, both cut towards zero, since the origin's animation is one of Int
// (Animatable.kt:230, 233-240; VectorConverters.kt:84-85). The velocity is kept: animateTo
// is called from a coroutine that nothing cancels, and reads it before the running animation
// is stopped (FloatingActionButtonMenu.kt:257-259).
void tst_FabMenuStagger::turnsRoundFromTheWholeNumber()
{
    const SpringDescription spring = Springs::standardSlowEffects;
    FabMenuStagger stagger;
    stagger.animateTo(6, spring);
    const SpringSimulation up(spring, 0.0, 6.0, 0.0);
    for (int at = 1; at <= 40; ++at)
        stagger.advance(1.0);
    const int shown = int(std::trunc(up.x(0.040)));
    const int velocity = int(std::trunc(up.dx(0.040)));
    QVERIFY(shown >= 1 && shown < 6);
    QVERIFY(velocity > 1);
    QVERIFY(up.x(0.040) - shown > 0.05); // the cut is seen
    QCOMPARE(stagger.value(), shown);
    QCOMPARE(stagger.velocity(), velocity);
    stagger.animateTo(0, spring);
    QCOMPARE(stagger.value(), shown);
    QCOMPARE(stagger.target(), 0);
    const SpringSimulation down(spring, shown, 0.0, velocity);
    const qint64 duration = FabMenuStagger::durationMillis(spring, shown, 0, velocity);
    QVERIFY(duration > 0);
    for (int at = 1; at <= duration + 5; ++at) {
        stagger.advance(1.0);
        QCOMPARE(stagger.value(),
                 at >= duration ? 0 : int(std::trunc(down.x(at / 1000.0))));
    }
    // the same end again changes nothing
    stagger.animateTo(0, spring);
    QVERIFY(!stagger.isRunning());
}

void tst_FabMenuStagger::setValueRests()
{
    FabMenuStagger stagger;
    stagger.animateTo(5, Springs::standardSlowEffects);
    stagger.advance(20.0);
    stagger.setValue(2);
    QVERIFY(!stagger.isRunning());
    QCOMPARE(stagger.value(), 2);
    QCOMPARE(stagger.target(), 2);
    QCOMPARE(stagger.velocity(), 0);
    stagger.advance(20.0);
    QCOMPARE(stagger.value(), 2);
}

QTEST_APPLESS_MAIN(tst_FabMenuStagger)

#include "tst_fabmenustagger.moc"
