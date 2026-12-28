// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include "drawer/drawermotion.h"
#include "spring/springs.h"
#include "spring/springsimulation.h"

#include <QtTest/QSignalSpy>

#include <algorithm>
#include <cmath>

using Material3::DrawerMotion;
using Material3::SpringDescription;
using Material3::Springs;
using Material3::SpringSimulation;

// How far a drawer is out and what moves it, as numbers on the stepped clock
// (ink/steppedscene.h): the flings of the source's DrawerController (drawer.dart:608-691;
// flutter: animation/animation_controller.dart:40-45, 780-790, 860), and with Material 3
// Expressive the springs Compose's drawer opens and closes by (compose material3:
// NavigationDrawer.kt:354-355, 270-281).
class tst_DrawerMotion : public QObject
{
    Q_OBJECT

private slots:
    void opensByTheFling();
    void closesByTheFling();
    void settles_data();
    void settles();
    void heldAndMoved();
    void letGoFromClosed();
    void letGoShutTakesNoTime();
    void tellsWhetherItIsOpen();
    void expressiveSprings_data();
    void expressiveSprings();
    void expressiveCarriesItsVelocity();
    void expressiveClosesFromBeyondOpen();
    void expressiveSettlesAsMaterialThree();
    void resets();
};

struct Scene
{
    explicit Scene(const char *theme = "")
        : stepped(QByteArray("Item { width: 20; height: 20; ") + theme + " }")
        , motion(stepped.root())
    {
    }
    void step(int milliseconds) { stepped.step(milliseconds); }

    SteppedScene stepped;
    DrawerMotion motion;
};

// The source's spring, critically damped, w = sqrt(500), written out here: from x with the
// velocity v to 0.01 beyond the end
static double fling(double x, double v, bool opens, int milliseconds)
{
    const double t = milliseconds / 1000.0;
    const double end = opens ? 1.01 : -0.01;
    const double w = std::sqrt(500.0);
    const double c1 = x - end;
    const double c2 = v + w * c1;
    return std::clamp(end + (c1 + c2 * t) * std::exp(-w * t), 0.0, 1.0);
}

static bool near(double a, double b)
{
    // The source's damping, 44.72..., is above the critical one by the last bit of a double, so its
    // solution is the difference of two numbers of the size 1e7
    return std::abs(a - b) < 1e-7;
}

void tst_DrawerMotion::opensByTheFling()
{
    Scene s;
    s.motion.open();
    QCOMPARE(s.motion.duration(), 296);
    QVERIFY(s.motion.isDrawerOpen());
    s.step(0);
    QCOMPARE(s.motion.value(), 0.0);
    int elapsed = 0;
    for (int step : { 8, 42, 50, 50, 100 }) {
        s.step(step);
        elapsed += step;
        QVERIFY2(near(s.motion.value(), fling(0.0, 1.0, true, elapsed)),
                 qPrintable(QString::number(s.motion.value(), 'g', 12)));
    }
    QVERIFY(s.motion.isMoving());
    s.step(46);
    QCOMPARE(s.motion.value(), 1.0);
    QVERIFY(!s.motion.isMoving());
}

void tst_DrawerMotion::closesByTheFling()
{
    Scene s;
    s.motion.move(1.0);
    s.motion.close();
    QCOMPARE(s.motion.duration(), 296);
    QVERIFY(!s.motion.isDrawerOpen());
    s.step(0);
    s.step(100);
    QVERIFY(near(s.motion.value(), fling(1.0, -1.0, false, 100)));
    s.step(196);
    QCOMPARE(s.motion.value(), 0.0);
    QVERIFY(!s.motion.isMoving());
}

void tst_DrawerMotion::settles_data()
{
    QTest::addColumn<double>("from");
    QTest::addColumn<double>("velocity"); // px a second, on a drawer of 304
    QTest::addColumn<bool>("opens");
    QTest::addColumn<double>("handed"); // to the fling, in shares a second
    QTest::newRow("flung open") << 0.1 << 365.0 << true << 365.0 / 304.0;
    QTest::newRow("flung closed") << 0.9 << -365.0 << false << -365.0 / 304.0;
    QTest::newRow("too slow to open") << 0.49 << 364.0 << false << -1.0;
    QTest::newRow("too slow to close") << 0.51 << -364.0 << true << 1.0;
    QTest::newRow("the half") << 0.5 << 0.0 << true << 1.0;
    QTest::newRow("a press below") << 0.3 << 0.0 << false << -1.0;
}

void tst_DrawerMotion::settles()
{
    QFETCH(double, from);
    QFETCH(double, velocity);
    QFETCH(bool, opens);
    QFETCH(double, handed);
    Scene s;
    s.motion.move(from);
    QCOMPARE(s.motion.settle(velocity, 304.0), opens);
    QCOMPARE(s.motion.isDrawerOpen(), opens);
    s.step(0);
    s.step(40);
    QVERIFY2(near(s.motion.value(), fling(from, handed, opens, 40)),
             qPrintable(QString::number(s.motion.value(), 'g', 12)));
    s.step(400);
    QCOMPARE(s.motion.value(), opens ? 1.0 : 0.0);
}

void tst_DrawerMotion::heldAndMoved()
{
    Scene s;
    s.motion.open();
    s.step(0);
    s.step(100);
    const double held = s.motion.value();
    s.motion.hold();
    QVERIFY(!s.motion.isMoving());
    s.step(100);
    QCOMPARE(s.motion.value(), held);
    s.motion.move(-0.2);
    QCOMPARE(s.motion.value(), held - 0.2);
    // between closed and open
    s.motion.move(5.0);
    QCOMPARE(s.motion.value(), 1.0);
    s.motion.move(-5.0);
    QCOMPARE(s.motion.value(), 0.0);
}

// _settle does nothing for a drawer that is closed (drawer.dart:654-656)
void tst_DrawerMotion::letGoFromClosed()
{
    Scene s;
    QVERIFY(!s.motion.settle(2000.0, 304.0));
    QVERIFY(!s.motion.isMoving());
    QCOMPARE(s.motion.duration(), 0);
    QCOMPARE(s.motion.value(), 0.0);
}

// A drag that took it back in ends there: nothing of the way that brought it out is left
// (drawer.dart:654-656)
void tst_DrawerMotion::letGoShutTakesNoTime()
{
    Scene s;
    s.motion.open();
    s.step(0);
    s.step(400);
    QCOMPARE(s.motion.duration(), 296);
    s.motion.move(-1.0);
    QVERIFY(!s.motion.settle(-2000.0, 304.0));
    QVERIFY(!s.motion.isMoving());
    QCOMPARE(s.motion.duration(), 0);
}

// drawerCallback (drawer.dart:646-650, 668, 682, 690)
void tst_DrawerMotion::tellsWhetherItIsOpen()
{
    Scene s;
    QSignalSpy spy(&s.motion, &DrawerMotion::drawerOpenChanged);
    s.motion.move(0.5);
    QVERIFY(!s.motion.isDrawerOpen());
    s.motion.move(0.01);
    QVERIFY(s.motion.isDrawerOpen());
    s.motion.move(0.2);
    QCOMPARE(spy.count(), 1);
    s.motion.move(-0.4);
    QVERIFY(!s.motion.isDrawerOpen());
    s.motion.open();
    QVERIFY(s.motion.isDrawerOpen());
    s.motion.close();
    QVERIFY(!s.motion.isDrawerOpen());
    QCOMPARE(spy.count(), 4);
}

void tst_DrawerMotion::expressiveSprings_data()
{
    QTest::addColumn<QByteArray>("theme");
    QTest::addColumn<SpringDescription>("opening");
    QTest::addColumn<SpringDescription>("closing");
    QTest::addColumn<bool>("beyond");
    QTest::newRow("expressive") << QByteArray("Theme.styleVariant: Theme.Material3Expressive")
                                << Springs::expressiveDefaultSpatial
                                << Springs::expressiveFastEffects << true;
    QTest::newRow("standard") << QByteArray("Theme.styleVariant: Theme.Material3Expressive; "
                                            "Theme.motionScheme: Theme.StandardMotion")
                              << Springs::standardDefaultSpatial << Springs::standardFastEffects
                              << false;
}

void tst_DrawerMotion::expressiveSprings()
{
    QFETCH(QByteArray, theme);
    QFETCH(SpringDescription, opening);
    QFETCH(SpringDescription, closing);
    QFETCH(bool, beyond);
    Scene s(theme.constData());
    s.motion.open();
    QVERIFY(s.motion.isDrawerOpen());
    const SpringSimulation out(opening, 0.0, 1.0, 0.0);
    s.step(0);
    double highest = 0.0;
    int elapsed = 0;
    while (s.motion.isMoving() && elapsed < 2000) {
        s.step(8);
        elapsed += 8;
        if (s.motion.isMoving())
            QCOMPARE(s.motion.value(), out.x(elapsed / 1000.0));
        highest = std::max(highest, s.motion.value());
        QVERIFY(s.motion.position() <= 1.0);
    }
    QCOMPARE(s.motion.value(), 1.0);
    QVERIFY(elapsed - s.motion.duration() >= 0 && elapsed - s.motion.duration() < 8);
    QCOMPARE(highest > 1.01, beyond);

    s.motion.close();
    const SpringSimulation in(closing, 1.0, 0.0, 0.0);
    s.step(0);
    s.step(24);
    QCOMPARE(s.motion.value(), in.x(0.024));
    s.step(500);
    QCOMPARE(s.motion.value(), 0.0);
    QVERIFY(!s.motion.isMoving());
}

// lastVelocity (compose material3: NavigationDrawer.kt:270)
void tst_DrawerMotion::expressiveCarriesItsVelocity()
{
    Scene s("Theme.styleVariant: Theme.Material3Expressive");
    s.motion.open();
    s.step(0);
    s.step(80);
    const SpringSimulation out(Springs::expressiveDefaultSpatial, 0.0, 1.0, 0.0);
    const double at = out.x(0.08);
    QCOMPARE(s.motion.value(), at);
    s.motion.close();
    const SpringSimulation in(Springs::expressiveFastEffects, at, 0.0, out.dx(0.08));
    s.step(0);
    s.step(16);
    QCOMPARE(s.motion.value(), in.x(0.016));
}

// currentOffset (compose material3: NavigationDrawer.kt:275-281)
void tst_DrawerMotion::expressiveClosesFromBeyondOpen()
{
    Scene s("Theme.styleVariant: Theme.Material3Expressive");
    s.motion.open();
    s.step(0);
    const SpringSimulation out(Springs::expressiveDefaultSpatial, 0.0, 1.0, 0.0);
    int elapsed = 0;
    while (elapsed < 1000 && !(out.x(elapsed / 1000.0) > 1.01)) {
        s.step(8);
        elapsed += 8;
    }
    const double at = out.x(elapsed / 1000.0);
    QVERIFY(at > 1.01);
    QCOMPARE(s.motion.value(), at);
    s.motion.close();
    const SpringSimulation in(Springs::expressiveFastEffects, at, 0.0, out.dx(elapsed / 1000.0));
    s.step(0);
    s.step(1);
    QVERIFY(in.x(0.001) > 1.0);
    QCOMPARE(s.motion.value(), in.x(0.001));
    QCOMPARE(s.motion.position(), 1.0);
}

void tst_DrawerMotion::expressiveSettlesAsMaterialThree()
{
    Scene s("Theme.styleVariant: Theme.Material3Expressive");
    s.motion.move(0.6);
    QVERIFY(s.motion.settle(0.0, 304.0));
    s.step(0);
    s.step(40);
    QVERIFY(near(s.motion.value(), fling(0.6, 1.0, true, 40)));
}

void tst_DrawerMotion::resets()
{
    Scene s;
    s.motion.open();
    s.step(0);
    s.step(60);
    s.motion.reset();
    QCOMPARE(s.motion.value(), 0.0);
    QVERIFY(!s.motion.isDrawerOpen());
    QVERIFY(!s.motion.isMoving());
    s.step(60);
    QCOMPARE(s.motion.value(), 0.0);
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_DrawerMotion>(argc, argv);
}

#include "tst_drawermotion.moc"
