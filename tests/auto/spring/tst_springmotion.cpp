// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include "spring/springmotion.h"
#include "spring/springs.h"
#include "spring/springsimulation.h"
#include "theme/theme.h"

#include <QtQml/qqml.h>
#include <QtCore/QPointer>
#include <QtQuick/QQuickWindow>
#include <QtTest/QSignalSpy>

#include <functional>

using Material3::SpringDescription;
using Material3::SpringMotion;
using Material3::Springs;
using Material3::SpringSimulation;
using Material3::Theme;

// SpringMotion, a spring's number for a part of the style written in QML, on the stepped
// clock (ink/steppedscene.h), against the simulation of the part (tst_springsimulation.cpp
// compares that with the original), and Springs::expressiveScheme(), which tells a motion
// object the scheme of its theme.
class tst_SpringMotion : public QObject
{
    Q_OBJECT

private slots:
    void restsWhereItIsMade();
    void followsTheSimulation_data();
    void followsTheSimulation();
    void restsOnTheEndItself();
    void keepsTheEndOfTheSimulationWhenAsked();
    void retargetKeepsPlaceAndVelocity();
    void takesTheVelocityHandedOver();
    void valueWrittenIsThereAtOnce();
    void restTimeIsTheTimeOfTheLastStep_data();
    void restTimeIsTheTimeOfTheLastStep();
    void noSpringIsAtTheEndAtOnce();
    void finishedOnlyWhenItRests();
    void finishedAtOnceWhenTheGuardEndsTheWay();
    void noFinishedForWhatIsStoppedOrWritten();
    void mayGoInItsOwnTick_data();
    void mayGoInItsOwnTick();
    void stopsWhereItReachesItsEnd_data();
    void stopsWhereItReachesItsEnd();
    void stopAtEndIsOfTheWayItBeganWith();
    void stopAtEndNeverBeyondWithoutSnapping();
    void passTimeIsWhereItIsFirstThere_data();
    void passTimeIsWhereItIsFirstThere();
    void schemeThroughWhatIsAround_data();
    void schemeThroughWhatIsAround();
    void schemeOfTheWindow();
    void madeFromQmlOnNeed();
    void schemeOfTheThemeAround();
    void schemeIsAskedNotMade();
};

static const QByteArray scene = "Item { width: 20; height: 20 }";

void tst_SpringMotion::restsWhereItIsMade()
{
    const SpringMotion motion;
    QCOMPARE(motion.value(), 0.0);
    QCOMPARE(motion.target(), 0.0);
    QCOMPARE(motion.velocity(), 0.0);
    QVERIFY(!motion.isMoving());
    QVERIFY(motion.snapToEnd());
    QCOMPARE(motion.spring(), SpringDescription());
}

void tst_SpringMotion::followsTheSimulation_data()
{
    QTest::addColumn<SpringDescription>("spring");
    QTest::newRow("standardDefaultSpatial") << Springs::standardDefaultSpatial;
    QTest::newRow("expressiveDefaultSpatial") << Springs::expressiveDefaultSpatial;
    QTest::newRow("standardFastEffects") << Springs::standardFastEffects;
    QTest::newRow("expressiveFastSpatial") << Springs::expressiveFastSpatial;
}

void tst_SpringMotion::followsTheSimulation()
{
    QFETCH(SpringDescription, spring);
    SteppedScene stepped(scene);
    SpringMotion motion;
    QSignalSpy values(&motion, &SpringMotion::valueChanged);
    QSignalSpy running(&motion, &SpringMotion::runningChanged);
    QSignalSpy targets(&motion, &SpringMotion::targetChanged);
    motion.setSpring(spring);
    motion.animateTo(3.0);
    QVERIFY(motion.isMoving());
    QCOMPARE(running.size(), 1);
    QCOMPARE(targets.size(), 1);
    QCOMPARE(motion.target(), 3.0);
    QCOMPARE(motion.value(), 0.0);

    const SpringSimulation simulation(spring, 0.0, 3.0, 0.0, true);
    stepped.step(0);
    int elapsed = 0;
    for (int step : { 8, 8, 9, 16, 33, 1, 25 }) {
        const qsizetype told = values.size();
        stepped.step(step);
        elapsed += step;
        QCOMPARE(motion.value(), simulation.x(elapsed / 1000.0));
        QCOMPARE(motion.velocity(), simulation.dx(elapsed / 1000.0));
        QCOMPARE(values.size(), told + 1);
    }
}

// What is drawn reads the end: a whole pixel, an opacity of 0. The clock lets go of it then.
void tst_SpringMotion::restsOnTheEndItself()
{
    SteppedScene stepped(scene);
    SpringMotion motion;
    QSignalSpy finished(&motion, &SpringMotion::finished);
    QSignalSpy values(&motion, &SpringMotion::valueChanged);
    motion.setSpring(Springs::expressiveFastSpatial);
    motion.animateTo(400.0);
    stepped.step(0);
    int elapsed = 0;
    double highest = 0.0;
    while (motion.isMoving() && elapsed < 3000) {
        stepped.step(8);
        elapsed += 8;
        highest = std::max(highest, motion.value());
    }
    // the fast spatial spring of the expressive scheme is done after 832 ms over 400
    // (springcontroller.h)
    QCOMPARE(elapsed, 832);
    QCOMPARE(motion.value(), 400.0);
    QCOMPARE(motion.velocity(), 0.0);
    QCOMPARE(finished.size(), 1);
    // it went beyond the end on its way: the value has no bounds
    QVERIFY2(highest > 430.0 && highest < 440.0, qPrintable(QString::number(highest)));

    const qsizetype told = values.size();
    stepped.step(8);
    stepped.step(8);
    QCOMPARE(values.size(), told);
    QCOMPARE(finished.size(), 1);
}

void tst_SpringMotion::keepsTheEndOfTheSimulationWhenAsked()
{
    SteppedScene stepped(scene);
    SpringMotion motion;
    motion.setSnapToEnd(false);
    motion.setSpring(Springs::expressiveFastSpatial);
    motion.animateTo(400.0);
    stepped.step(0);
    for (int elapsed = 0; motion.isMoving() && elapsed < 3000; elapsed += 8)
        stepped.step(8);
    QVERIFY(motion.value() != 400.0);
    QVERIFY(qAbs(motion.value() - 400.0) < SpringSimulation::tolerance);
}

// Another end on the way bends the motion: from the place and with the velocity of that
// moment
void tst_SpringMotion::retargetKeepsPlaceAndVelocity()
{
    SteppedScene stepped(scene);
    SpringMotion motion;
    motion.setSpring(Springs::expressiveFastSpatial);
    motion.animateTo(1.0);
    stepped.step(0);
    stepped.step(48);
    const SpringSimulation first(Springs::expressiveFastSpatial, 0.0, 1.0, 0.0, true);
    const double place = first.x(0.048);
    const double velocity = first.dx(0.048);
    QCOMPARE(motion.value(), place);
    QVERIFY(velocity > 1.0);

    motion.setSpring(Springs::standardFastEffects);
    motion.animateTo(0.0);
    QCOMPARE(motion.value(), place);
    QCOMPARE(motion.velocity(), velocity);
    const SpringSimulation second(Springs::standardFastEffects, place, 0.0, velocity, true);
    stepped.step(2);
    QCOMPARE(motion.value(), second.x(0.002));
    // still upwards for a moment, with the velocity it had
    QVERIFY(motion.value() > place);
    stepped.step(78);
    QCOMPARE(motion.value(), second.x(0.080));
}

// What a drag hands over when it lets go
void tst_SpringMotion::takesTheVelocityHandedOver()
{
    SteppedScene stepped(scene);
    SpringMotion motion;
    motion.setSpring(Springs::standardDefaultSpatial);
    motion.setValue(0.6);
    motion.animateTo(1.0, -2.5);
    QCOMPARE(motion.velocity(), -2.5);
    const SpringSimulation simulation(Springs::standardDefaultSpatial, 0.6, 1.0, -2.5, true);
    stepped.step(0);
    stepped.step(4);
    QCOMPARE(motion.value(), simulation.x(0.004));
    // against the spring for a moment, with the velocity it was given
    QVERIFY(motion.value() < 0.6);
    stepped.step(220);
    QCOMPARE(motion.value(), simulation.x(0.224));
}

void tst_SpringMotion::valueWrittenIsThereAtOnce()
{
    SteppedScene stepped(scene);
    SpringMotion motion;
    motion.setSpring(Springs::expressiveFastSpatial);
    motion.animateTo(1.0);
    stepped.step(0);
    stepped.step(40);
    QSignalSpy running(&motion, &SpringMotion::runningChanged);
    motion.setValue(0.25);
    QCOMPARE(motion.value(), 0.25);
    QCOMPARE(motion.target(), 0.25);
    QCOMPARE(motion.velocity(), 0.0);
    QVERIFY(!motion.isMoving());
    QCOMPARE(running.size(), 1);
    stepped.step(40);
    QCOMPARE(motion.value(), 0.25);
}

void tst_SpringMotion::restTimeIsTheTimeOfTheLastStep_data()
{
    QTest::addColumn<SpringDescription>("spring");
    QTest::addColumn<double>("from");
    QTest::addColumn<double>("to");
    QTest::addColumn<double>("velocity");
    QTest::newRow("expressiveFastSpatial") << Springs::expressiveFastSpatial << 0.0 << 1.0 << 0.0;
    QTest::newRow("standardDefaultSpatial") << Springs::standardDefaultSpatial << 0.0 << 1.0
                                            << 0.0;
    QTest::newRow("expressiveDefaultSpatial, thrown")
            << Springs::expressiveDefaultSpatial << 0.7 << 1.0 << -3.0;
    QTest::newRow("standardFastEffects, down") << Springs::standardFastEffects << 1.0 << 0.0
                                               << 0.0;
}

// For the transition of a popup, which Qt ends by a duration: the number is the time at
// which the clock, stepped by milliseconds, lets go
void tst_SpringMotion::restTimeIsTheTimeOfTheLastStep()
{
    QFETCH(SpringDescription, spring);
    QFETCH(double, from);
    QFETCH(double, to);
    QFETCH(double, velocity);
    SteppedScene stepped(scene);
    SpringMotion motion;
    motion.setSpring(spring);
    motion.setValue(from);
    const int expected = motion.restTime(from, to, velocity);
    QCOMPARE(expected, SpringMotion::restTime(spring, from, to, velocity));
    QVERIFY(expected > 50 && expected < 2000);
    motion.animateTo(to, velocity);
    stepped.step(0);
    int elapsed = 0;
    while (motion.isMoving() && elapsed < 3000) {
        stepped.step(1);
        ++elapsed;
    }
    QCOMPARE(elapsed, expected);
    QCOMPARE(motion.value(), to);
}

// The guard of SpringController: what is no spring would never be done
void tst_SpringMotion::noSpringIsAtTheEndAtOnce()
{
    SpringMotion motion;
    QSignalSpy values(&motion, &SpringMotion::valueChanged);
    motion.animateTo(1.0);
    QCOMPARE(motion.value(), 1.0);
    QVERIFY(!motion.isMoving());
    QCOMPARE(values.size(), 1);
    QCOMPARE(motion.restTime(0.0, 1.0, 0.0), 0);
}

// finished() tells that the number rests after a way: a handler that sends it on its way
// again in the tick of the rest gets none for the way that ended, and one for the next
void tst_SpringMotion::finishedOnlyWhenItRests()
{
    SteppedScene stepped(scene);
    SpringMotion motion;
    QSignalSpy finished(&motion, &SpringMotion::finished);
    motion.setSpring(Springs::standardFastEffects);
    bool again = true;
    connect(&motion, &SpringMotion::runningChanged, &motion, [&] {
        if (!motion.isMoving() && again) {
            again = false;
            motion.animateTo(0.0);
        }
    });
    motion.animateTo(1.0);
    stepped.step(0);
    int elapsed = 0;
    while (again && elapsed < 3000) {
        stepped.step(1);
        ++elapsed;
    }
    QVERIFY(!again);
    QVERIFY(motion.isMoving());
    QCOMPARE(motion.target(), 0.0);
    QCOMPARE(finished.size(), 0);
    stepped.step(3000);
    QVERIFY(!motion.isMoving());
    QCOMPARE(motion.value(), 0.0);
    QCOMPARE(finished.size(), 1);

    // the same from a handler of valueChanged
    bool turned = false;
    connect(&motion, &SpringMotion::valueChanged, &motion, [&] {
        if (!turned && !motion.isMoving() && motion.value() == 1.0) {
            turned = true;
            motion.animateTo(0.5);
        }
    });
    motion.animateTo(1.0);
    stepped.step(0);
    for (elapsed = 0; !turned && elapsed < 3000; ++elapsed)
        stepped.step(1);
    QVERIFY(turned);
    QCOMPARE(finished.size(), 1);
    stepped.step(3000);
    QCOMPARE(motion.value(), 0.5);
    QCOMPARE(finished.size(), 2);
}

// A way that the guard ends at once (what is no spring) is finished before animateTo()
// returns: who waits for finished() does not wait for ever
void tst_SpringMotion::finishedAtOnceWhenTheGuardEndsTheWay()
{
    SpringMotion motion;
    QSignalSpy finished(&motion, &SpringMotion::finished);
    motion.animateTo(1.0);
    QVERIFY(!motion.isMoving());
    QCOMPARE(motion.value(), 1.0);
    QCOMPARE(finished.size(), 1);
    motion.animateTo(2.0, 5.0);
    QCOMPARE(finished.size(), 2);

    // a spring that is at its end already is on its way until the first tick finds that out
    SteppedScene stepped(scene);
    motion.setSpring(Springs::standardFastEffects);
    motion.animateTo(2.0);
    QVERIFY(motion.isMoving());
    QCOMPARE(finished.size(), 2);
    stepped.step(0);
    stepped.step(8);
    QVERIFY(!motion.isMoving());
    QCOMPARE(finished.size(), 3);
}

void tst_SpringMotion::noFinishedForWhatIsStoppedOrWritten()
{
    SteppedScene stepped(scene);
    SpringMotion motion;
    QSignalSpy finished(&motion, &SpringMotion::finished);
    motion.setSpring(Springs::expressiveFastSpatial);
    motion.animateTo(1.0);
    stepped.step(0);
    stepped.step(40);
    motion.stop();
    QVERIFY(!motion.isMoving());
    motion.animateTo(1.0);
    stepped.step(40);
    motion.setValue(0.0);
    stepped.step(100);
    QCOMPARE(finished.size(), 0);
}

void tst_SpringMotion::mayGoInItsOwnTick_data()
{
    QTest::addColumn<int>("when");
    QTest::newRow("on a value") << 0;
    QTest::newRow("when it rests") << 1;
    QTest::newRow("when it is finished") << 2;
}

// The clock promises that a client may go at any time, also while it is moved: a handler
// that destroys the number in its own tick
void tst_SpringMotion::mayGoInItsOwnTick()
{
    QFETCH(int, when);
    SteppedScene stepped(scene);
    QPointer<SpringMotion> motion = new SpringMotion;
    motion->setSpring(Springs::standardFastEffects);
    int told = 0;
    if (when == 0) {
        connect(motion, &SpringMotion::valueChanged, this, [&] {
            if (motion->value() > 0.5)
                delete motion.data();
            ++told;
        });
    } else if (when == 1) {
        connect(motion, &SpringMotion::runningChanged, this, [&] {
            if (!motion->isMoving())
                delete motion.data();
            ++told;
        });
    } else {
        connect(motion, &SpringMotion::finished, this, [&] {
            delete motion.data();
            ++told;
        });
    }
    motion->animateTo(1.0);
    stepped.step(0);
    for (int elapsed = 0; motion && elapsed < 3000; ++elapsed)
        stepped.step(1);
    QVERIFY(!motion);
    QVERIFY(told > 0);
    stepped.step(16);
    stepped.step(16);
}

void tst_SpringMotion::stopsWhereItReachesItsEnd_data()
{
    QTest::addColumn<SpringDescription>("spring");
    QTest::addColumn<double>("from");
    QTest::addColumn<double>("to");
    QTest::addColumn<double>("velocity");
    QTest::newRow("up, thrown") << Springs::expressiveDefaultSpatial << 0.6 << 1.0 << 3.0;
    QTest::newRow("up, against the throw") << Springs::expressiveDefaultSpatial << 0.6 << 1.0
                                           << -1.0;
    QTest::newRow("down") << Springs::standardDefaultSpatial << 0.4 << 0.0 << -0.5;
    QTest::newRow("no way beyond") << Springs::standardFastEffects << 1.0 << 0.0 << 0.0;
}

// stopAtEnd: the way is over where the number first is at its end, on the end itself, with
// finished(), and never beyond it
void tst_SpringMotion::stopsWhereItReachesItsEnd()
{
    QFETCH(SpringDescription, spring);
    QFETCH(double, from);
    QFETCH(double, to);
    QFETCH(double, velocity);
    SteppedScene stepped(scene);
    SpringMotion motion;
    QVERIFY(!motion.property("stopAtEnd").toBool());
    QVERIFY(motion.setProperty("stopAtEnd", true));
    QSignalSpy finished(&motion, &SpringMotion::finished);
    motion.setSpring(spring);
    motion.setValue(from);
    motion.animateTo(to, velocity);
    const SpringSimulation simulation(spring, from, to, velocity, true);
    const int there = SpringMotion::passTime(spring, from, to, velocity);
    const double side = from < to ? 1.0 : -1.0;
    stepped.step(0);
    for (int elapsed = 1; elapsed < there; ++elapsed) {
        stepped.step(1);
        QCOMPARE(motion.value(), simulation.x(elapsed / 1000.0));
        QVERIFY(side * (motion.value() - to) < 0.0);
    }
    QCOMPARE(finished.size(), 0);
    stepped.step(1);
    QCOMPARE(motion.value(), to);
    QVERIFY(!motion.isMoving());
    QCOMPARE(motion.velocity(), 0.0);
    QCOMPARE(finished.size(), 1);
    stepped.step(200);
    QCOMPARE(motion.value(), to);
    QCOMPARE(finished.size(), 1);

    // a step that carries it beyond ends on the end too
    motion.setValue(from);
    motion.animateTo(to, velocity);
    stepped.step(0);
    stepped.step(there + 40);
    QCOMPARE(motion.value(), to);
    QVERIFY(!motion.isMoving());
    QCOMPARE(finished.size(), 2);
}

// stopAtEnd holds for the ways that begin after it is set: a way that is on its way keeps
// what it began with
void tst_SpringMotion::stopAtEndIsOfTheWayItBeganWith()
{
    SteppedScene stepped(scene);
    const SpringDescription spring = Springs::expressiveDefaultSpatial;
    const int there = SpringMotion::passTime(spring, 0.6, 1.0, 3.0);
    const SpringSimulation simulation(spring, 0.6, 1.0, 3.0, true);
    QVERIFY(simulation.x((there + 20) / 1000.0) > 1.0);

    // set on the way: this way still goes beyond
    SpringMotion free;
    free.setSpring(spring);
    free.setValue(0.6);
    free.animateTo(1.0, 3.0);
    stepped.step(0);
    stepped.step(20);
    free.setStopAtEnd(true);
    stepped.step(there);
    QVERIFY(free.isMoving());
    QCOMPARE(free.value(), simulation.x((there + 20) / 1000.0));
    QVERIFY(free.value() > 1.0);

    // taken away on the way: this way still stops
    SpringMotion held;
    held.setSpring(spring);
    held.setStopAtEnd(true);
    held.setValue(0.6);
    held.animateTo(1.0, 3.0);
    stepped.step(0);
    stepped.step(20);
    held.setStopAtEnd(false);
    stepped.step(there);
    QVERIFY(!held.isMoving());
    QCOMPARE(held.value(), 1.0);
}

// Never beyond the end, also when the spring is done in the step that carries it there and
// its end is not snapped to: a simulation that is done lies within the tolerance of its end,
// on either side
void tst_SpringMotion::stopAtEndNeverBeyondWithoutSnapping()
{
    SteppedScene stepped(scene);
    const SpringDescription spring = Springs::expressiveDefaultSpatial;
    const SpringSimulation simulation(spring, 0.6, 1.0, 3.0);
    // a time at which the simulation is done and beyond its end
    int time = SpringMotion::restTime(spring, 0.6, 1.0, 3.0);
    while (time < 5000 && !(simulation.isDone(time / 1000.0) && simulation.x(time / 1000.0) > 1.0))
        ++time;
    QVERIFY2(time < 5000, "no such time");
    SpringMotion motion;
    motion.setSnapToEnd(false);
    motion.setStopAtEnd(true);
    motion.setSpring(spring);
    motion.setValue(0.6);
    QSignalSpy finished(&motion, &SpringMotion::finished);
    motion.animateTo(1.0, 3.0);
    stepped.step(0);
    stepped.step(time);
    QVERIFY(!motion.isMoving());
    QCOMPARE(motion.value(), 1.0);
    QCOMPARE(finished.size(), 1);
}

void tst_SpringMotion::passTimeIsWhereItIsFirstThere_data()
{
    QTest::addColumn<SpringDescription>("spring");
    QTest::addColumn<double>("from");
    QTest::addColumn<double>("to");
    QTest::addColumn<double>("velocity");
    QTest::addColumn<bool>("goesBeyond");
    QTest::newRow("expressiveDefaultSpatial") << Springs::expressiveDefaultSpatial << 0.0 << 1.0
                                              << 0.0 << true;
    QTest::newRow("expressiveDefaultSpatial, thrown down")
            << Springs::expressiveDefaultSpatial << 0.4 << 0.0 << -0.3 << true;
    QTest::newRow("standardFastSpatial") << Springs::standardFastSpatial << 1.0 << 0.0 << 0.0
                                         << true;
    // a spring that does not go beyond its end is there when it rests
    QTest::newRow("standardFastEffects") << Springs::standardFastEffects << 1.0 << 0.0 << 0.0
                                         << false;
}

// passTime(): the first whole millisecond at which the spring is at its end or beyond it
void tst_SpringMotion::passTimeIsWhereItIsFirstThere()
{
    QFETCH(SpringDescription, spring);
    QFETCH(double, from);
    QFETCH(double, to);
    QFETCH(double, velocity);
    QFETCH(bool, goesBeyond);
    const int pass = SpringMotion::passTime(spring, from, to, velocity);
    const int rest = SpringMotion::restTime(spring, from, to, velocity);
    SpringMotion motion;
    motion.setSpring(spring);
    QCOMPARE(motion.passTime(from, to, velocity), pass);
    if (!goesBeyond) {
        QCOMPARE(pass, rest);
        return;
    }
    QVERIFY2(pass > 20 && pass < rest, qPrintable(QStringLiteral("%1 %2").arg(pass).arg(rest)));
    const SpringSimulation simulation(spring, from, to, velocity);
    const double sign = from < to ? 1.0 : -1.0;
    QVERIFY(sign * (simulation.x(pass / 1000.0) - to) >= 0.0);
    for (int milliseconds = 0; milliseconds < pass; ++milliseconds)
        QVERIFY(sign * (simulation.x(milliseconds / 1000.0) - to) < 0.0);
    QCOMPARE(SpringMotion::passTime(SpringDescription(), from, to, velocity), 0);
    QCOMPARE(SpringMotion::passTime(spring, to, to, 0.0),
             SpringMotion::restTime(spring, to, to, 0.0));
}

void tst_SpringMotion::schemeThroughWhatIsAround_data()
{
    QTest::addColumn<QByteArray>("qml");
    QTest::addColumn<bool>("open");
    const QByteArray asked = "QtObject { objectName: \"asked\" }";
    QTest::newRow("an item of a popup with the theme")
            << QByteArray("import QtQuick.Templates as T\nItem { width: 100; height: 100\n"
                          "T.Popup { objectName: \"popup\"; popupType: T.Popup.Item\n"
                          "Theme.styleVariant: Theme.Material3Expressive\n"
                          "Theme.motionScheme: Theme.StandardMotion\n"
                          "width: 20; height: 20; Item { Item { ")
                       + asked + " } } } }"
            << true;
    QTest::newRow("a popup in an item with the theme")
            << QByteArray("import QtQuick.Templates as T\nItem { width: 100; height: 100\n"
                          "Item { Theme.styleVariant: Theme.Material3Expressive\n"
                          "Theme.motionScheme: Theme.StandardMotion\n"
                          "T.Popup { objectName: \"popup\"; popupType: T.Popup.Item\n"
                          "width: 20; height: 20; Item { ")
                       + asked + " } } } }"
            << true;
    QTest::newRow("a delegate of a ListView")
            << QByteArray("Item { width: 100; height: 100\n"
                          "Theme.styleVariant: Theme.Material3Expressive\n"
                          "Theme.motionScheme: Theme.StandardMotion\n"
                          "ListView { anchors.fill: parent; model: 1\n"
                          "delegate: Item { width: 100; height: 20; Item { ")
                       + asked + " } } } }"
            << false;
    QTest::newRow("a delegate of a Repeater")
            << QByteArray("Item { width: 100; height: 100\n"
                          "Theme.styleVariant: Theme.Material3Expressive\n"
                          "Theme.motionScheme: Theme.StandardMotion\n"
                          "Column { Repeater { model: 1\n"
                          "Item { width: 100; height: 20; ")
                       + asked + " } } } }"
            << false;
    QTest::newRow("the item of a Loader")
            << QByteArray("Item { width: 100; height: 100\n"
                          "Theme.styleVariant: Theme.Material3Expressive\n"
                          "Theme.motionScheme: Theme.StandardMotion\n"
                          "Loader { sourceComponent: Component { Item { Item { ")
                       + asked + " } } } } }"
            << false;
    QTest::newRow("an item made for an object and put into an item")
            << QByteArray("Item { id: root; width: 100; height: 100\n"
                          "QtObject { id: maker }\n"
                          "Component { id: part; Item { ")
                       + asked
                       + " } }\n"
                         "Item { id: place; Theme.styleVariant: Theme.Material3Expressive\n"
                         "Theme.motionScheme: Theme.StandardMotion }\n"
                         "Component.onCompleted: part.createObject(maker).parent = place }"
            << false;
}

// The theme of an object is that of what it lies in, as Theme itself is handed on: through a
// popup to the item the popup belongs to, through the delegates of the views and a Loader
void tst_SpringMotion::schemeThroughWhatIsAround()
{
    QFETCH(QByteArray, qml);
    QFETCH(bool, open);
    SteppedScene stepped(qml);
    QVERIFY(stepped.isValid());
    if (open) {
        QObject *popup = stepped.find<QObject>(QStringLiteral("popup"));
        QVERIFY(popup);
        // before it is open
        QCOMPARE(Springs::expressiveScheme(
                         stepped.root()->findChild<QObject *>(QStringLiteral("asked"))),
                 Theme::StandardMotion);
        QVERIFY(QMetaObject::invokeMethod(popup, "open"));
    }
    stepped.step(0);
    stepped.step(16);
    QObject *asked = nullptr;
    const QList<QObject *> all = stepped.root()->window()->findChildren<QObject *>(
            QStringLiteral("asked"));
    if (!all.isEmpty())
        asked = all.first();
    if (!asked)
        asked = stepped.root()->findChild<QObject *>(QStringLiteral("asked"));
    if (!asked) {
        // an item that a view made is no child of the scene
        const std::function<QObject *(QQuickItem *)> find = [&](QQuickItem *item) -> QObject * {
            if (QObject *found = item->findChild<QObject *>(QStringLiteral("asked")))
                return found;
            for (QQuickItem *child : item->childItems()) {
                if (QObject *found = find(child))
                    return found;
            }
            return nullptr;
        };
        asked = find(stepped.root()->window()->contentItem());
    }
    QVERIFY(asked);
    QCOMPARE(Springs::expressiveScheme(asked), Theme::StandardMotion);
}

// What lies in a window without a theme of its own has the window's
void tst_SpringMotion::schemeOfTheWindow()
{
    SteppedScene stepped("Item {\n"
                         "    width: 20; height: 20\n"
                         "    Item { Item { QtObject { objectName: \"asked\" } } }\n"
                         "}");
    QVERIFY(stepped.isValid());
    QObject *asked = stepped.find<QObject>(QStringLiteral("asked"));
    QVERIFY(asked);
    QVERIFY(!Springs::expressiveScheme(asked));
    auto *theme = qobject_cast<Theme *>(
            qmlAttachedPropertiesObject<Theme>(stepped.root()->window(), true));
    QVERIFY(theme);
    theme->setStyleVariant(Theme::Material3Expressive);
    theme->setMotionScheme(Theme::StandardMotion);
    QCOMPARE(Springs::expressiveScheme(asked), Theme::StandardMotion);
    QCOMPARE(Springs::expressiveScheme(stepped.root()), Theme::StandardMotion);
    QVERIFY(!qmlAttachedPropertiesObject<Theme>(stepped.root(), false));
}

// As a component of Material 3 Expressive makes one when it first moves
void tst_SpringMotion::madeFromQmlOnNeed()
{
    SteppedScene stepped(
            "Item {\n"
            "    id: root\n"
            "    property SpringMotion motion: null\n"
            "    readonly property real shown: root.motion === null ? -1 : root.motion.value\n"
            "    function move() {\n"
            "        root.motion = SpringParts.motion.createObject(root) as SpringMotion;\n"
            "        root.motion.spring = Springs.spring(Theme.StandardMotion, "
            "Springs.FastSpatial);\n"
            "        root.motion.animateTo(10);\n"
            "    }\n"
            "    width: 20; height: 20\n"
            "}");
    QVERIFY(stepped.isValid());
    QQuickItem *root = stepped.root();
    QCOMPARE(root->property("shown").toDouble(), -1.0);
    QVERIFY(root->findChildren<SpringMotion *>().isEmpty());
    QVERIFY(QMetaObject::invokeMethod(root, "move"));
    QCOMPARE(root->findChildren<SpringMotion *>().size(), 1);
    stepped.step(0);
    stepped.step(32);
    const SpringSimulation simulation(Springs::standardFastSpatial, 0.0, 10.0, 0.0, true);
    QCOMPARE(root->property("shown").toDouble(), simulation.x(0.032));
}

void tst_SpringMotion::schemeOfTheThemeAround()
{
    SteppedScene stepped(
            "Item {\n"
            "    width: 20; height: 20\n"
            "    Item {\n"
            "        objectName: \"plain\"\n"
            "        QtObject { objectName: \"plainChild\" }\n"
            "    }\n"
            "    Item {\n"
            "        objectName: \"expressive\"\n"
            "        Theme.styleVariant: Theme.Material3Expressive\n"
            "        Item {\n"
            "            Item {\n"
            "                objectName: \"deep\"\n"
            "                QtObject { objectName: \"deepChild\" }\n"
            "            }\n"
            "        }\n"
            "        Item {\n"
            "            objectName: \"standard\"\n"
            "            Theme.motionScheme: Theme.StandardMotion\n"
            "            QtObject { objectName: \"standardChild\" }\n"
            "        }\n"
            "        Item {\n"
            "            objectName: \"back\"\n"
            "            Theme.styleVariant: Theme.Material3\n"
            "        }\n"
            "    }\n"
            "}");
    QVERIFY(stepped.isValid());
    const auto scheme = [&stepped](const char *name) {
        return Springs::expressiveScheme(stepped.find<QObject>(QLatin1String(name)));
    };
    QVERIFY(!Springs::expressiveScheme(nullptr));
    QVERIFY(!scheme("plain"));
    QVERIFY(!scheme("plainChild"));
    QCOMPARE(scheme("expressive"), Theme::ExpressiveMotion);
    QCOMPARE(scheme("deep"), Theme::ExpressiveMotion);
    QCOMPARE(scheme("deepChild"), Theme::ExpressiveMotion);
    QCOMPARE(scheme("standard"), Theme::StandardMotion);
    QCOMPARE(scheme("standardChild"), Theme::StandardMotion);
    QVERIFY(!scheme("back"));

    QObject *child = stepped.find<QObject>(QStringLiteral("deepChild"));
    QCOMPARE(Springs::expressiveSpring(child, Springs::FastSpatial),
             Springs::expressiveFastSpatial);
    QCOMPARE(Springs::expressiveSpring(stepped.find<QObject>(QStringLiteral("standardChild")),
                                       Springs::DefaultEffects),
             Springs::standardDefaultEffects);
    QVERIFY(!Springs::expressiveSpring(stepped.find<QObject>(QStringLiteral("plainChild")),
                                       Springs::FastSpatial));

    // a level that changes at run time holds from the next question on
    QQuickItem *expressive = stepped.find(QStringLiteral("expressive"));
    auto *theme = qobject_cast<Theme *>(qmlAttachedPropertiesObject<Theme>(expressive, false));
    QVERIFY(theme);
    theme->setStyleVariant(Theme::Material3);
    QVERIFY(!scheme("deepChild"));
    QVERIFY(!scheme("standardChild"));
    theme->setStyleVariant(Theme::Material3Expressive);
    QCOMPARE(scheme("deepChild"), Theme::ExpressiveMotion);
}

// Asking costs a component of Material 3 nothing: no Theme is made for the answer
void tst_SpringMotion::schemeIsAskedNotMade()
{
    SteppedScene stepped(
            "Item {\n"
            "    width: 20; height: 20\n"
            "    Item {\n"
            "        objectName: \"inner\"\n"
            "        QtObject { objectName: \"child\" }\n"
            "    }\n"
            "}");
    QVERIFY(stepped.isValid());
    QObject *child = stepped.find<QObject>(QStringLiteral("child"));
    QQuickItem *inner = stepped.find(QStringLiteral("inner"));
    QVERIFY(!Springs::expressiveScheme(child));
    QVERIFY(!qmlAttachedPropertiesObject<Theme>(child, false));
    QVERIFY(!qmlAttachedPropertiesObject<Theme>(inner, false));
    QVERIFY(!qmlAttachedPropertiesObject<Theme>(stepped.root(), false));
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_SpringMotion>(argc, argv);
}

#include "tst_springmotion.moc"
