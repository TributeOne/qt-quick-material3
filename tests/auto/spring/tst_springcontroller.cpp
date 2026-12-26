// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include "motion/motionclock.h"
#include "spring/springcontroller.h"
#include "spring/springs.h"
#include "spring/springsimulation.h"

#include <algorithm>

using Material3::MotionClock;
using Material3::SpringController;
using Material3::Springs;
using Material3::SpringSimulation;

// A spring on the clock of the small motions, stepped (ink/steppedscene.h). The numbers of
// the original are those of tools/spring_reference, as in tst_springsimulation.cpp.
class tst_SpringController : public QObject
{
    Q_OBJECT

private slots:
    void restsWhereItIsMade();
    void followsTheSimulation();
    void settlesAtTheTargetAndRests();
    void overshootIsNotClamped();
    void retargetKeepsPlaceAndVelocity();
    void retargetedAtRestStartsWithoutVelocity();
    void stopKeepsThePlace();
    void setValueJumps();
    void snapsToTheEndWhenAsked();
    void startsAgainAfterItRested();
    void restsNearTheEndNotOnIt();
    void severalEndsInOneTickKeepPlaceAndVelocity();
    void noTimeChangesNothing();
    void hugeStepEndsAtTheEnd();
    void noSpringIsAtTheEndAtOnce_data();
    void noSpringIsAtTheEndAtOnce();
    void valueThatIsNoNumberEndsAtTheEnd();
};

static const QByteArray scene = "Item { width: 20; height: 20 }";

// What a motion object of a component is: a client of the clock that owns its springs
class Mover : public MotionClock::Client
{
public:
    explicit Mover(const Material3::SpringDescription &description, double value = 0.0)
        : spring(description, value)
    {
    }

    void animateTo(double target)
    {
        spring.animateTo(target);
        MotionClock::run(this);
    }

    SpringController spring;
    QList<double> times;
    QList<double> values;

private:
    void advance(double milliseconds) override
    {
        spring.advance(milliseconds);
        times << milliseconds;
        values << spring.value();
    }
    bool isRunning() const override { return spring.isRunning(); }
};

void tst_SpringController::restsWhereItIsMade()
{
    const SpringController spring(Springs::expressiveFastSpatial, 0.25);
    QCOMPARE(spring.value(), 0.25);
    QCOMPARE(spring.velocity(), 0.0);
    QVERIFY(!spring.isRunning());
    QCOMPARE(SpringController(Springs::expressiveFastSpatial).value(), 0.0);
}

// The place and the velocity of the simulation at the time that passed since animateTo(),
// whatever the steps (flutter: animation/animation_controller.dart:408-415, 935-939)
void tst_SpringController::followsTheSimulation()
{
    SteppedScene stepped(scene);
    Mover mover(Springs::expressiveFastSpatial);
    mover.animateTo(1.0);
    // the place of the simulation at its start, at once
    // (flutter: animation/animation_controller.dart:860)
    QCOMPARE(mover.spring.value(), 0.0);
    QVERIFY(mover.spring.isRunning());
    QCOMPARE(mover.spring.target(), 1.0);
    const SpringSimulation simulation(Springs::expressiveFastSpatial, 0.0, 1.0, 0.0);
    QCOMPARE(mover.spring.velocity(), simulation.dx(0.0));

    stepped.step(0);
    int elapsed = 0;
    for (int step : { 8, 8, 9, 16, 33, 1, 25 }) {
        stepped.step(step);
        elapsed += step;
        QCOMPARE(mover.spring.value(), simulation.x(elapsed / 1000.0));
        QCOMPARE(mover.spring.velocity(), simulation.dx(elapsed / 1000.0));
    }
    QCOMPARE(mover.times, (QList<double> { 8.0, 8.0, 9.0, 16.0, 33.0, 1.0, 25.0 }));
    // 100 ms: the original's numbers there (the case "expressiveFastSpatial")
    QCOMPARE(elapsed, 100);
    QVERIFY(qAbs(mover.spring.value() - 1.0110907347249007) < 1e-12);
    QVERIFY(qAbs(mover.spring.velocity() - 4.988007335288376) < 1e-11);
}

// Done as the original is done, at the first tick at which the simulation says so; then it
// has no velocity and the clock no longer moves it
// (flutter: animation/animation_controller.dart:940-945)
void tst_SpringController::settlesAtTheTargetAndRests()
{
    SteppedScene stepped(scene);
    Mover mover(Springs::expressiveFastSpatial);
    mover.animateTo(1.0);
    stepped.step(0);
    int elapsed = 0;
    while (mover.spring.isRunning() && elapsed < 2000) {
        stepped.step(1);
        ++elapsed;
    }
    // the first whole millisecond at which the original's simulation is done
    QCOMPARE(elapsed, 416);
    QCOMPARE(mover.times.size(), 416);
    QVERIFY(!mover.spring.isRunning());
    QCOMPARE(mover.spring.velocity(), 0.0);
    // where the simulation is then, nearer to the end than its tolerance: nothing snaps
    const SpringSimulation simulation(Springs::expressiveFastSpatial, 0.0, 1.0, 0.0);
    QCOMPARE(mover.spring.value(), simulation.x(0.416));
    QVERIFY(mover.spring.value() != 1.0);
    QVERIFY(qAbs(mover.spring.value() - 1.0) < SpringSimulation::tolerance);

    stepped.step(8);
    stepped.step(8);
    QCOMPARE(mover.times.size(), 416);
    mover.spring.advance(8.0);
    QCOMPARE(mover.spring.value(), simulation.x(0.416));
}

// The value is the simulation's, beyond its end too: the source's controller would keep it
// between its bounds (flutter: animation/animation_controller.dart:939), this one has none
void tst_SpringController::overshootIsNotClamped()
{
    SteppedScene stepped(scene);
    Mover mover(Springs::expressiveFastSpatial);
    mover.animateTo(1.0);
    stepped.step(0);
    for (int i = 0; i < 60; ++i)
        stepped.step(8);
    const double highest = *std::max_element(mover.values.constBegin(), mover.values.constEnd());
    QVERIFY2(highest > 1.05, qPrintable(QString::number(highest)));
    // and below the start on the way back
    Mover back(Springs::expressiveFastSpatial, 1.0);
    back.animateTo(0.0);
    stepped.step(0);
    for (int i = 0; i < 60; ++i)
        stepped.step(8);
    const double lowest = *std::min_element(back.values.constBegin(), back.values.constEnd());
    QVERIFY2(lowest < -0.05, qPrintable(QString::number(lowest)));
}

// Another end while it is on its way: it goes on from where it is with the velocity it has,
// read before the old simulation is stopped
void tst_SpringController::retargetKeepsPlaceAndVelocity()
{
    SteppedScene stepped(scene);
    Mover mover(Springs::expressiveFastSpatial);
    mover.animateTo(1.0);
    stepped.step(0);
    stepped.step(100);
    const double place = mover.spring.value();
    const double velocity = mover.spring.velocity();
    QVERIFY(velocity > 4.0);

    mover.animateTo(0.0);
    QCOMPARE(mover.spring.target(), 0.0);
    QVERIFY(mover.spring.isRunning());
    QCOMPARE(mover.spring.value(), place);
    QVERIFY(qAbs(mover.spring.velocity() - velocity) < 1e-12);

    // the original's numbers of the case "expressiveFastSpatial retargeted back", 8 and 16 ms
    // after the new end
    stepped.step(8);
    QVERIFY2(qAbs(mover.spring.value() - 1.0221460513509661) < 1e-11,
             qPrintable(QString::number(mover.spring.value(), 'g', 17)));
    QVERIFY2(qAbs(mover.spring.velocity() - -1.9230577375399598) < 1e-10,
             qPrintable(QString::number(mover.spring.velocity(), 'g', 17)));
    stepped.step(8);
    QVERIFY2(qAbs(mover.spring.value() - 0.9849370426426038) < 1e-11,
             qPrintable(QString::number(mover.spring.value(), 'g', 17)));
    // the clock moved it once for each step, the new end began no second run
    QCOMPARE(mover.times, (QList<double> { 100.0, 8.0, 8.0 }));
}

void tst_SpringController::retargetedAtRestStartsWithoutVelocity()
{
    SteppedScene stepped(scene);
    Mover mover(Springs::standardDefaultEffects, 1.0);
    mover.animateTo(0.0);
    QCOMPARE(mover.spring.value(), 1.0);
    QCOMPARE(mover.spring.velocity(), 0.0);
    stepped.step(0);
    stepped.step(50);
    // the mirror of the original's number of the case "standardDefaultEffects" at 50 ms
    QVERIFY2(qAbs(mover.spring.value() - (1.0 - 0.5939941502901619)) < 1e-12,
             qPrintable(QString::number(mover.spring.value(), 'g', 17)));
}

// stop(): where it is, without a velocity (flutter: animation/animation_controller.dart:
// 408-415, 886-895); the clock lets go of it with its next tick
void tst_SpringController::stopKeepsThePlace()
{
    SteppedScene stepped(scene);
    Mover mover(Springs::expressiveDefaultSpatial);
    mover.animateTo(1.0);
    stepped.step(0);
    stepped.step(50);
    const double place = mover.spring.value();
    QVERIFY(place > 0.0 && place < 1.0);

    mover.spring.stop();
    QVERIFY(!mover.spring.isRunning());
    QCOMPARE(mover.spring.velocity(), 0.0);
    QCOMPARE(mover.spring.value(), place);
    stepped.step(8);
    stepped.step(8);
    QCOMPARE(mover.spring.value(), place);
    QCOMPARE(mover.values.last(), place);
    QVERIFY(mover.times.size() <= 2);
}

// setValue(): there at once and at rest, on its way or not
void tst_SpringController::setValueJumps()
{
    SteppedScene stepped(scene);
    Mover mover(Springs::expressiveDefaultSpatial);
    mover.spring.setValue(3.5);
    QCOMPARE(mover.spring.value(), 3.5);
    QVERIFY(!mover.spring.isRunning());

    mover.animateTo(1.0);
    stepped.step(0);
    stepped.step(50);
    mover.spring.setValue(-2.0);
    QCOMPARE(mover.spring.value(), -2.0);
    QCOMPARE(mover.spring.velocity(), 0.0);
    QVERIFY(!mover.spring.isRunning());
    stepped.step(8);
    QCOMPARE(mover.spring.value(), -2.0);

    // and from there on its way again, without the velocity it had
    mover.animateTo(0.0);
    QCOMPARE(mover.spring.velocity(), 0.0);
    QCOMPARE(mover.spring.value(), -2.0);
}

// snapToEnd of the simulation (flutter: physics/spring_simulation.dart:242-246): the end
// itself once it is done
void tst_SpringController::snapsToTheEndWhenAsked()
{
    SteppedScene stepped(scene);
    Mover mover(Springs::expressiveFastSpatial);
    mover.spring.snapToEnd = true;
    mover.animateTo(1.0);
    stepped.step(0);
    for (int i = 0; i < 51; ++i)
        stepped.step(8);
    QVERIFY(mover.spring.isRunning());
    QVERIFY(mover.spring.value() != 1.0);
    stepped.step(8);
    QVERIFY(!mover.spring.isRunning());
    QCOMPARE(mover.spring.value(), 1.0);
}

void tst_SpringController::startsAgainAfterItRested()
{
    SteppedScene stepped(scene);
    Mover mover(Springs::standardFastEffects);
    mover.animateTo(1.0);
    stepped.step(0);
    for (int i = 0; i < 40 && mover.spring.isRunning(); ++i)
        stepped.step(8);
    QVERIFY(!mover.spring.isRunning());
    const qsizetype ticks = mover.times.size();
    // 222 ms is the original's first done millisecond: the first step of 8 at or after it
    QCOMPARE(ticks, 28);

    mover.animateTo(0.0);
    stepped.step(0);
    stepped.step(8);
    QCOMPARE(mover.times.size(), ticks + 1);
    QVERIFY(mover.spring.value() < 1.0);
    QVERIFY(mover.spring.velocity() < 0.0);
}

// Without snapToEnd the value rests where the simulation is done: nearer to the end than the
// tolerance, which is a way and not a share of the way, and not on it. The longer the way,
// the later that is. These are the numbers the header gives.
void tst_SpringController::restsNearTheEndNotOnIt()
{
    SteppedScene stepped(scene);
    Mover far(Springs::expressiveFastSpatial);
    far.animateTo(400.0);
    stepped.step(0);
    for (int i = 0; i < 400 && far.spring.isRunning(); ++i)
        stepped.step(8);
    QVERIFY(!far.spring.isRunning());
    QVERIFY(far.spring.value() != 400.0);
    QVERIFY(qAbs(far.spring.value() - 400.0) < SpringSimulation::tolerance);
    // 0 to 1 is done after 52 steps of 8 ms (416 ms)
    QCOMPARE(far.times.size(), 104);
    QVERIFY2(qAbs(far.spring.value() - 399.99971) < 1e-5,
             qPrintable(QString::number(far.spring.value(), 'g', 17)));

    Mover fade(Springs::standardDefaultEffects, 1.0);
    fade.animateTo(0.0);
    stepped.step(0);
    for (int i = 0; i < 400 && fade.spring.isRunning(); ++i)
        stepped.step(8);
    QVERIFY(!fade.spring.isRunning());
    QVERIFY(fade.spring.value() > 0.0);
    QCOMPARE(fade.times.size(), 42);
    QVERIFY2(qAbs(fade.spring.value() - 2.1e-5) < 1e-6,
             qPrintable(QString::number(fade.spring.value(), 'g', 17)));

    // with snapToEnd it rests on the end, at the same time
    Mover exact(Springs::standardDefaultEffects, 1.0);
    exact.spring.snapToEnd = true;
    exact.animateTo(0.0);
    stepped.step(0);
    for (int i = 0; i < 400 && exact.spring.isRunning(); ++i)
        stepped.step(8);
    QCOMPARE(exact.spring.value(), 0.0);
    QCOMPARE(exact.times.size(), fade.times.size());
}

// Ends that follow each other before the clock ticks: each new simulation starts where the
// value is with the velocity the one before had at its start, so nothing is lost or added
void tst_SpringController::severalEndsInOneTickKeepPlaceAndVelocity()
{
    SteppedScene stepped(scene);
    Mover mover(Springs::expressiveFastSpatial);
    mover.animateTo(1.0);
    stepped.step(0);
    stepped.step(100);
    const double place = mover.spring.value();
    const double velocity = mover.spring.velocity();

    mover.animateTo(0.0);
    mover.animateTo(2.0);
    QCOMPARE(mover.spring.value(), place);
    QVERIFY(qAbs(mover.spring.velocity() - velocity) < 1e-12);
    mover.animateTo(-3.0);
    mover.animateTo(0.5);
    mover.animateTo(0.0);
    QCOMPARE(mover.spring.value(), place);
    QVERIFY2(qAbs(mover.spring.velocity() - velocity) < 1e-12,
             qPrintable(QString::number(mover.spring.velocity() - velocity, 'g', 3)));
    QCOMPARE(mover.spring.target(), 0.0);

    // and on as if only the last end had been given: the original's number of the case
    // "expressiveFastSpatial retargeted back" 8 ms later
    stepped.step(8);
    QVERIFY2(qAbs(mover.spring.value() - 1.0221460513509661) < 1e-11,
             qPrintable(QString::number(mover.spring.value(), 'g', 17)));
    QCOMPARE(mover.times, (QList<double> { 100.0, 8.0 }));
}

void tst_SpringController::noTimeChangesNothing()
{
    SpringController spring(Springs::expressiveFastSpatial);
    spring.advance(0.0);
    QCOMPARE(spring.value(), 0.0);
    QVERIFY(!spring.isRunning());

    spring.animateTo(1.0);
    spring.advance(50.0);
    const double place = spring.value();
    const double velocity = spring.velocity();
    spring.advance(0.0);
    spring.advance(0.0);
    QCOMPARE(spring.value(), place);
    QCOMPARE(spring.velocity(), velocity);
    QVERIFY(spring.isRunning());
    // the time is where it was
    spring.advance(50.0);
    QCOMPARE(spring.value(), SpringSimulation(Springs::expressiveFastSpatial, 0.0, 1.0, 0.0).x(0.1));
}

// One step far beyond the spring's time, as after a program that stood still: done, on the
// end, whose distance has become 0 in doubles
void tst_SpringController::hugeStepEndsAtTheEnd()
{
    for (const auto &description :
         { Springs::expressiveFastSpatial, Springs::standardDefaultEffects,
           Springs::standardSlowEffects }) {
        for (double step : { 1e5, 1e9, 1e15, qInf() }) {
            SpringController spring(description);
            spring.animateTo(1.0);
            spring.advance(8.0);
            spring.advance(step);
            QVERIFY2(!spring.isRunning(), qPrintable(QString::number(step)));
            QCOMPARE(spring.value(), 1.0);
            QCOMPARE(spring.velocity(), 0.0);
        }
    }
}

void tst_SpringController::noSpringIsAtTheEndAtOnce_data()
{
    QTest::addColumn<Material3::SpringDescription>("description");
    QTest::newRow("default constructed") << Material3::SpringDescription();
    QTest::newRow("no mass") << Material3::SpringDescription(0.0, 700.0, 40.0);
    QTest::newRow("negative mass") << Material3::SpringDescription(-1.0, 700.0, 40.0);
    QTest::newRow("no stiffness") << Material3::SpringDescription(1.0, 0.0, 40.0);
    QTest::newRow("negative stiffness") << Material3::SpringDescription(1.0, -700.0, 40.0);
    QTest::newRow("mass no number") << Material3::SpringDescription(qQNaN(), 700.0, 40.0);
    QTest::newRow("stiffness no number") << Material3::SpringDescription(1.0, qQNaN(), 40.0);
}

// The port's guard, not the source's: what is no spring moves nothing. The value is on the
// end at once, and the clock is not kept running by a value that never gets there.
void tst_SpringController::noSpringIsAtTheEndAtOnce()
{
    QFETCH(Material3::SpringDescription, description);
    SteppedScene stepped(scene);
    Mover mover(description, 0.25);
    mover.animateTo(1.0);
    QVERIFY(!mover.spring.isRunning());
    QCOMPARE(mover.spring.value(), 1.0);
    QCOMPARE(mover.spring.velocity(), 0.0);
    QCOMPARE(mover.spring.target(), 1.0);
    stepped.step(0);
    stepped.step(8);
    stepped.step(8);
    stepped.step(8);
    // the clock asked once and let go
    QVERIFY2(mover.times.size() <= 1, qPrintable(QString::number(mover.times.size())));
    QCOMPARE(mover.spring.value(), 1.0);

    // a spring again: it moves
    mover.spring.spring = Springs::expressiveFastSpatial;
    mover.animateTo(0.0);
    QVERIFY(mover.spring.isRunning());
}

// The same guard for a spring whose numbers overflow, and for a value that is none: the
// simulation gives no number, at its start or later, and the value is put on the end
void tst_SpringController::valueThatIsNoNumberEndsAtTheEnd()
{
    SteppedScene stepped(scene);
    // damping * damping and 4 * mass * stiffness are infinite: the place stays a number, the
    // velocity is none
    Mover overflowing(Material3::SpringDescription(1.0, 1e308, 1e200));
    overflowing.animateTo(1.0);
    stepped.step(0);
    stepped.step(8);
    stepped.step(8);
    QVERIFY(!overflowing.spring.isRunning());
    QCOMPARE(overflowing.spring.value(), 1.0);
    QCOMPARE(overflowing.spring.velocity(), 0.0);
    QVERIFY(overflowing.times.size() <= 1);

    Mover lost(Springs::expressiveFastSpatial);
    lost.spring.setValue(qInf());
    lost.animateTo(1.0);
    QVERIFY(!lost.spring.isRunning());
    QCOMPARE(lost.spring.value(), 1.0);

    Mover nowhere(Springs::expressiveFastSpatial);
    nowhere.spring.setValue(qQNaN());
    nowhere.animateTo(2.0);
    QVERIFY(!nowhere.spring.isRunning());
    QCOMPARE(nowhere.spring.value(), 2.0);
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_SpringController>(argc, argv);
}

#include "tst_springcontroller.moc"
