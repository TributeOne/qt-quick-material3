// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include "buttongroup/buttongroupmeasure.h"
#include "spring/springs.h"
#include "spring/springsimulation.h"
#include "theme/theme.h"

#include <QtQml/qqml.h>

#include <algorithm>
#include <cmath>
#include <memory>

using Material3::ButtonGroupPress;
using Material3::SpringDescription;
using Material3::Springs;
using Material3::SpringSimulation;
using Material3::Theme;

// What moves in a MaterialButtonGroup, as numbers on the stepped clock (ink/steppedscene.h):
// a pressed child grows and its neighbors give way by the fast spatial spring of the theme's
// motion scheme, and goes back by it once it is beyond three quarters of its way
// (compose material3: ButtonGroup.kt:138, 718-769, 1015-1042); the buttons of a connected
// group go from one shape to the next by that spring, as the origin's toggle button does
// (compose material3: ToggleButton.kt:176, 1699-1720; internal/AnimatedShape.kt:81-121). The
// numbers expected are those of the part's SpringSimulation for the springs of Springs.
class tst_ButtonGroupSpring : public QObject
{
    Q_OBJECT

private slots:
    void pressedChildGrows_data();
    void pressedChildGrows();
    void middleChildTakesFromBoth();
    void goesBackAndBeyond();
    void letGoEarlyItStillGrows();
    void pressedAgainOnItsWayBack();
    void pressedAgainWhileItWaits();
    void waitsNoLongerThanASecond();
    void schemeOfTheNextWay();
    void unseenIsThereAtOnce();
    void destroyedOnTheWay();
    void childGoesOnTheWay();
    void lastChildTakesFromTheOneBefore();
    void mirroredGrowth();
    void pressedBesideWhatDoesNotFit();
    void anotherOrder();

    void connectedPressBendsTheInnerCorners_data();
    void connectedPressBendsTheInnerCorners();
    void connectedTurnsRound();
    void connectedCheckedFromWhatIsShown();
    void connectedMiddleAndTrailing();
    void connectedMirrored();
    void connectedDestroyedOnTheWay();
};

static const QByteArray expressive = "Theme.styleVariant: Theme.Material3Expressive; ";
static const QByteArray expressiveStandard =
        "Theme.styleVariant: Theme.Material3Expressive; "
        "Theme.motionScheme: Theme.StandardMotion; ";
static const QByteArray materialThree = "";
static const QByteArray materialThreeStandard = "Theme.motionScheme: Theme.StandardMotion; ";

#define COMPARE_NEAR(actual, expected)                                                        \
    do {                                                                                      \
        const double a = (actual);                                                            \
        const double e = (expected);                                                          \
        QVERIFY2(std::abs(a - e) < 1e-9,                                                      \
                 qPrintable(QStringLiteral("%1, expected %2").arg(a, 0, 'g', 12)              \
                                    .arg(e, 0, 'g', 12)));                                    \
    } while (false)

static const int steps[] = { 8, 8, 9, 16, 33, 1, 25, 50 };

// Three boxes of 60, 80 and 40, each with a property down
struct Boxes
{
    explicit Boxes(const QByteArray &theme, const QByteArray &more = QByteArray())
        : scene("Item { id: page; width: 500; height: 200; " + theme
                + "\nMaterialButtonGroup { objectName: \"group\"; x: 10; y: 20; " + more
                + "\nItem { property bool down: false; implicitWidth: 60; implicitHeight: 40 }\n"
                  "Item { property bool down: false; implicitWidth: 80; implicitHeight: 40 }\n"
                  "Item { property bool down: false; implicitWidth: 40; implicitHeight: 40 }"
                  " } }")
        , group(scene.find(QStringLiteral("group")))
    {
        scene.step(0);
        scene.step(16);
    }
    QQuickItem *child(int index) const { return group->childItems().at(index); }
    void press(int index, bool down = true) const { child(index)->setProperty("down", down); }
    double width(int index) const { return child(index)->width(); }
    double x(int index) const { return child(index)->x(); }
    bool moving() const { return group->property("moving").toBool(); }
    Theme *theme() const
    {
        return qobject_cast<Theme *>(qmlAttachedPropertiesObject<Theme>(scene.root(), true));
    }

    SteppedScene scene;
    QQuickItem *group;
};

void tst_ButtonGroupSpring::pressedChildGrows_data()
{
    QTest::addColumn<QByteArray>("theme");
    QTest::addColumn<SpringDescription>("spring");
    // MotionSchemeKeyTokens.FastSpatial (ButtonGroup.kt:138), in both levels of the style
    QTest::newRow("expressive") << expressive << Springs::expressiveFastSpatial;
    QTest::newRow("expressive, standard scheme")
            << expressiveStandard << Springs::standardFastSpatial;
    // where nobody has set a scheme, Material 3 has the standard one (compose material3:
    // MaterialTheme.kt:178)
    QTest::newRow("material 3") << materialThree << Springs::standardFastSpatial;
    QTest::newRow("material 3, expressive scheme")
            << QByteArray("Theme.motionScheme: Theme.ExpressiveMotion; ")
            << Springs::expressiveFastSpatial;
    QTest::newRow("material 3, standard scheme")
            << materialThreeStandard << Springs::standardFastSpatial;
}

void tst_ButtonGroupSpring::pressedChildGrows()
{
    QFETCH(QByteArray, theme);
    QFETCH(SpringDescription, spring);
    Boxes b(theme);
    QVERIFY(b.group);
    QCOMPARE(b.width(0), 60.0);
    QVERIFY(!b.moving());
    b.press(0);
    QVERIFY(b.moving());
    // nothing has moved in the moment of the press
    QCOMPARE(b.width(0), 60.0);
    // min(0.15 * 60, 24) = 9, from the next child (ButtonGroup.kt:740-751)
    const SpringSimulation grow(spring, 0.0, 1.0, 0.0, true);
    b.scene.step(0);
    int at = 0;
    for (int step : steps) {
        b.scene.step(step);
        at += step;
        const double growth = 9.0 * grow.x(at / 1000.0);
        COMPARE_NEAR(b.width(0), 60.0 + growth);
        COMPARE_NEAR(b.width(1), 80.0 - growth);
        COMPARE_NEAR(b.width(2), 40.0);
        COMPARE_NEAR(b.x(1), 72.0 + growth);
        COMPARE_NEAR(b.x(2), 164.0);
    }
    b.scene.step(1500);
    QVERIFY(!b.moving());
    QCOMPARE(b.width(0), 69.0);
    QCOMPARE(b.width(1), 71.0);
    QCOMPARE(b.group->implicitWidth(), 204.0);
}

// min(0.15 * 80 / 2, 24, 24) = 6 from each side (ButtonGroup.kt:724-738)
void tst_ButtonGroupSpring::middleChildTakesFromBoth()
{
    Boxes b(expressive);
    b.press(1);
    const SpringSimulation grow(Springs::expressiveFastSpatial, 0.0, 1.0, 0.0, true);
    b.scene.step(0);
    int at = 0;
    for (int step : steps) {
        b.scene.step(step);
        at += step;
        const double growth = 6.0 * grow.x(at / 1000.0);
        COMPARE_NEAR(b.width(0), 60.0 - growth);
        COMPARE_NEAR(b.width(1), 80.0 + 2.0 * growth);
        COMPARE_NEAR(b.width(2), 40.0 - growth);
        COMPARE_NEAR(b.x(1), 72.0 - growth);
        COMPARE_NEAR(b.x(2), 164.0 + growth);
    }
}

// Let go at rest it goes back by the same spring, which with the expressive scheme takes it
// beyond its width at rest for a moment: the origin's number has no bounds
// (ButtonGroup.kt:1000, 1037)
void tst_ButtonGroupSpring::goesBackAndBeyond()
{
    Boxes b(expressive);
    b.press(0);
    b.scene.step(0);
    b.scene.step(1500);
    QCOMPARE(b.width(0), 69.0);
    b.press(0, false);
    QCOMPARE(b.width(0), 69.0);
    const SpringSimulation back(Springs::expressiveFastSpatial, 1.0, 0.0, 0.0, true);
    b.scene.step(0);
    int at = 0;
    double least = 60.0;
    // the way is over with the first step at which the spring is done, as the source's
    // controller ends it
    bool done = false;
    for (int i = 0; i < 60; ++i) {
        b.scene.step(8);
        at += 8;
        done = done || back.isDone(at / 1000.0);
        const double value = done ? 0.0 : back.x(at / 1000.0);
        COMPARE_NEAR(b.width(0), 60.0 + 9.0 * value);
        COMPARE_NEAR(b.width(1), 80.0 - 9.0 * value);
        least = std::min(least, b.width(0));
    }
    QVERIFY(done);
    QVERIFY2(least < 59.5, qPrintable(QString::number(least)));
    b.scene.step(1500);
    QVERIFY(!b.moving());
    QCOMPARE(b.width(0), 60.0);
    QCOMPARE(b.width(1), 80.0);
}

// waitUntil { pressedAnimatable.value > 0.75f } (ButtonGroup.kt:1036): a child that is let
// go early goes on towards its pressed width and turns round, with its velocity, once it is
// beyond three quarters of the way
void tst_ButtonGroupSpring::letGoEarlyItStillGrows()
{
    Boxes b(expressive);
    b.press(0);
    const SpringSimulation grow(Springs::expressiveFastSpatial, 0.0, 1.0, 0.0, true);
    b.scene.step(0);
    b.scene.step(16);
    QVERIFY(grow.x(0.016) < 0.75);
    b.press(0, false);
    QVERIFY(b.moving());
    COMPARE_NEAR(b.width(0), 60.0 + 9.0 * grow.x(0.016));
    int at = 16;
    while (true) {
        b.scene.step(8);
        at += 8;
        COMPARE_NEAR(b.width(0), 60.0 + 9.0 * grow.x(at / 1000.0));
        if (grow.x(at / 1000.0) > 0.75)
            break;
        QVERIFY(at < 1000);
    }
    QVERIFY(at > 24);
    const SpringSimulation back(Springs::expressiveFastSpatial, grow.x(at / 1000.0), 0.0,
                                grow.dx(at / 1000.0), true);
    QVERIFY(grow.dx(at / 1000.0) > 0.0);
    int since = 0;
    for (int step : steps) {
        b.scene.step(step);
        since += step;
        COMPARE_NEAR(b.width(0), 60.0 + 9.0 * back.x(since / 1000.0));
    }
    b.scene.step(1500);
    QCOMPARE(b.width(0), 60.0);
    QVERIFY(!b.moving());
}

// From what is shown, at rest: the press ends the way back (collectLatest, ButtonGroup.kt:
// 1032-1037), and a way that is ended leaves its number without a velocity (compose animation
// core 1.12.0: Animatable.kt:324-326, 354-357), where a child that is let go while it grows
// keeps the one it has: the growth is not ended before the way back begins. The scene
// press_again_on_the_way_back of tools/compose_reference shows it in the running original.
void tst_ButtonGroupSpring::pressedAgainOnItsWayBack()
{
    Boxes b(expressive);
    b.press(0);
    b.scene.step(0);
    b.scene.step(1500);
    b.press(0, false);
    const SpringSimulation back(Springs::expressiveFastSpatial, 1.0, 0.0, 0.0, true);
    b.scene.step(0);
    b.scene.step(40);
    const double shown = b.width(0);
    COMPARE_NEAR(shown, 60.0 + 9.0 * back.x(0.040));
    b.press(0);
    COMPARE_NEAR(b.width(0), shown);
    QVERIFY(back.dx(0.040) < -1.0);
    const SpringSimulation again(Springs::expressiveFastSpatial, back.x(0.040), 1.0, 0.0, true);
    b.scene.step(8);
    COMPARE_NEAR(b.width(0), 60.0 + 9.0 * again.x(0.008));
    // it grows from the first step on
    QVERIFY(b.width(0) > shown);
    b.scene.step(1500);
    QCOMPARE(b.width(0), 69.0);
}

// Pressed again before it turned round, it never does
void tst_ButtonGroupSpring::pressedAgainWhileItWaits()
{
    Boxes b(expressive);
    b.press(0);
    const SpringSimulation grow(Springs::expressiveFastSpatial, 0.0, 1.0, 0.0, true);
    b.scene.step(0);
    b.scene.step(16);
    b.press(0, false);
    b.scene.step(8);
    b.press(0);
    int at = 24;
    for (int step : steps) {
        b.scene.step(step);
        at += step;
        COMPARE_NEAR(b.width(0), 60.0 + 9.0 * grow.x(at / 1000.0));
    }
    b.scene.step(1500);
    QCOMPARE(b.width(0), 69.0);
    QVERIFY(!b.moving());
}

// MAX_WAIT_TIME_MILLIS (ButtonGroup.kt:1287-1294, 1437), with a spring so weak that it is
// not at three quarters after a second
void tst_ButtonGroupSpring::waitsNoLongerThanASecond()
{
    const SpringDescription weak(1.0, 0.25, 1.0);
    const SpringSimulation grow(weak, 0.0, 1.0, 0.0, true);
    QVERIFY(grow.x(1.1) < 0.75);
    ButtonGroupPress press;
    QCOMPARE(press.value(), 0.0);
    QVERIFY(!press.isRunning());
    press.setPressed(true, weak);
    QVERIFY(press.isRunning());
    press.advance(100);
    press.setPressed(false, weak);
    for (int i = 0; i < 9; ++i) {
        press.advance(100);
        QCOMPARE(press.value(), grow.x((200 + i * 100) / 1000.0));
    }
    // 1000 ms after it was let go: not longer than that
    QCOMPARE(press.value(), grow.x(1.0));
    press.advance(100);
    QCOMPARE(press.value(), grow.x(1.1));
    // the first step after more than a second turns it round, from where it is then
    press.advance(100);
    QCOMPARE(press.value(), grow.x(1.2));
    QVERIFY(grow.x(1.2) < 0.75);
    const SpringSimulation back(weak, grow.x(1.2), 0.0, grow.dx(1.2), true);
    press.advance(100);
    QCOMPARE(press.value(), back.x(0.1));
    QVERIFY(press.isRunning());
}

// The scheme is asked when a way begins
void tst_ButtonGroupSpring::schemeOfTheNextWay()
{
    Boxes b(expressive);
    b.press(0);
    b.scene.step(0);
    b.scene.step(16);
    b.theme()->setMotionScheme(Theme::StandardMotion);
    const SpringSimulation grow(Springs::expressiveFastSpatial, 0.0, 1.0, 0.0, true);
    b.scene.step(16);
    COMPARE_NEAR(b.width(0), 60.0 + 9.0 * grow.x(0.032));
    b.scene.step(1500);
    b.press(0, false);
    const SpringSimulation back(Springs::standardFastSpatial, 1.0, 0.0, 0.0, true);
    b.scene.step(0);
    b.scene.step(24);
    COMPARE_NEAR(b.width(0), 60.0 + 9.0 * back.x(0.024));
    // the standard scheme hardly goes beyond
    double least = 60.0;
    for (int i = 0; i < 100; ++i) {
        b.scene.step(8);
        least = std::min(least, b.width(0));
    }
    QVERIFY2(least > 59.9, qPrintable(QString::number(least)));
}

void tst_ButtonGroupSpring::unseenIsThereAtOnce()
{
    Boxes b(expressive, "visible: false; ");
    b.press(0);
    QVERIFY(!b.moving());
    b.group->setVisible(true);
    b.scene.step(0);
    QCOMPARE(b.width(0), 69.0);
    QCOMPARE(b.width(1), 71.0);
}

void tst_ButtonGroupSpring::destroyedOnTheWay()
{
    auto b = std::make_unique<Boxes>(expressive);
    b->press(0);
    b->press(2);
    b->scene.step(0);
    b->scene.step(16);
    delete b->group;
    b->group = nullptr;
    b->scene.step(16);
    b->scene.step(1500);
    // and the clock goes on for another group
    Boxes next(expressive);
    next.press(0);
    next.scene.step(0);
    next.scene.step(1500);
    QCOMPARE(next.width(0), 69.0);
}

// A pressed child that goes takes its growth with it
void tst_ButtonGroupSpring::childGoesOnTheWay()
{
    Boxes b(expressive);
    b.press(0);
    b.scene.step(0);
    b.scene.step(16);
    QQuickItem *second = b.child(1);
    delete b.child(0);
    b.scene.step(16);
    // the children are placed anew with the next picture, as after every change of them
    QMetaObject::invokeMethod(b.group, "forceLayout");
    QCOMPARE(b.group->childItems().size(), 2);
    QCOMPARE(second->width(), 80.0);
    QCOMPARE(second->x(), 0.0);
    QVERIFY(!b.moving());
    b.scene.step(1500);
    QCOMPARE(second->width(), 80.0);
}

// min(0.15 * 40, 24) = 6, from the child before it (ButtonGroup.kt:752-764)
void tst_ButtonGroupSpring::lastChildTakesFromTheOneBefore()
{
    Boxes b(expressive);
    b.press(2);
    const SpringSimulation grow(Springs::expressiveFastSpatial, 0.0, 1.0, 0.0, true);
    b.scene.step(0);
    int at = 0;
    for (int step : steps) {
        b.scene.step(step);
        at += step;
        const double growth = 6.0 * grow.x(at / 1000.0);
        COMPARE_NEAR(b.width(0), 60.0);
        COMPARE_NEAR(b.width(1), 80.0 - growth);
        COMPARE_NEAR(b.width(2), 40.0 + growth);
        COMPARE_NEAR(b.x(1), 72.0);
        COMPARE_NEAR(b.x(2), 164.0 - growth);
    }
}

// In a mirrored layout the children begin on the right, and the first one grows to the left
void tst_ButtonGroupSpring::mirroredGrowth()
{
    Boxes b(expressive, "LayoutMirroring.enabled: true; ");
    QCOMPARE(b.x(0), 144.0);
    QCOMPARE(b.x(1), 52.0);
    QCOMPARE(b.x(2), 0.0);
    b.press(0);
    const SpringSimulation grow(Springs::expressiveFastSpatial, 0.0, 1.0, 0.0, true);
    b.scene.step(0);
    int at = 0;
    for (int step : steps) {
        b.scene.step(step);
        at += step;
        const double growth = 9.0 * grow.x(at / 1000.0);
        COMPARE_NEAR(b.width(0), 60.0 + growth);
        COMPARE_NEAR(b.width(1), 80.0 - growth);
        COMPARE_NEAR(b.x(0), 144.0 - growth);
        COMPARE_NEAR(b.x(1), 52.0);
        COMPARE_NEAR(b.x(2), 0.0);
    }
}

// A group of 150 shows the first child only (150 - 48 for the indicator). Pressed, it is
// the first child, and it grows by what the next one would give, although that is in the
// menu: the origin goes through the children that are shown with the widths of all
// (ButtonGroup.kt:718-751). The indicator keeps its place.
void tst_ButtonGroupSpring::pressedBesideWhatDoesNotFit()
{
    Boxes b(expressive, "width: 150; ");
    QCOMPARE(b.group->property("visibleCount").toInt(), 1);
    auto *indicator = b.group->property("overflowItem").value<QQuickItem *>();
    QVERIFY(indicator);
    QCOMPARE(indicator->x(), 72.0);
    QVERIFY(!b.child(1)->isVisible());
    b.press(0);
    const SpringSimulation grow(Springs::expressiveFastSpatial, 0.0, 1.0, 0.0, true);
    b.scene.step(0);
    int at = 0;
    for (int step : steps) {
        b.scene.step(step);
        at += step;
        COMPARE_NEAR(b.width(0), 60.0 + 9.0 * grow.x(at / 1000.0));
        COMPARE_NEAR(indicator->x(), 72.0);
        QVERIFY(!b.child(1)->isVisible());
        QCOMPARE(b.group->property("visibleCount").toInt(), 1);
    }
}

// Another order of the children is not told (wrap/childlayout.h): forceLayout() places them
void tst_ButtonGroupSpring::anotherOrder()
{
    Boxes b(expressive);
    QQuickItem *first = b.child(0);
    QQuickItem *last = b.child(2);
    last->stackBefore(first);
    QMetaObject::invokeMethod(b.group, "forceLayout");
    QCOMPARE(last->x(), 0.0);
    QCOMPARE(first->x(), 52.0);
    QCOMPARE(b.child(2)->x(), 124.0);
    // the pressed child is now the middle one: 0.15 * 60 / 2 from each side
    first->setProperty("down", true);
    b.scene.step(0);
    b.scene.step(1500);
    QCOMPARE(first->width(), 69.0);
    QCOMPARE(last->width(), 35.5);
    QCOMPARE(b.child(2)->width(), 75.5);
}

// Three toggle buttons in a connected group
struct Connected
{
    explicit Connected(const QByteArray &theme)
        : scene("Item { width: 500; height: 200; " + theme
                + "\nMaterialButtonGroup { objectName: \"group\"; x: 10; y: 20; connected: true\n"
                  "FilledButton { text: \"Bold\"; checkable: true }\n"
                  "FilledButton { text: \"Italic\"; checkable: true }\n"
                  "FilledButton { text: \"Underlined\"; checkable: true } } }")
        , group(scene.find(QStringLiteral("group")))
    {
        scene.step(0);
        scene.step(16);
    }
    QQuickItem *button(int index) const { return group->childItems().at(index); }
    QQuickItem *container(int index) const
    {
        return button(index)->property("background").value<QQuickItem *>();
    }
    void press(int index, bool down = true) const { button(index)->setProperty("down", down); }
    void check(int index, bool checked = true) const
    {
        button(index)->setProperty("checked", checked);
    }
    double corner(int index, const char *name) const
    {
        return container(index)->property(name).toDouble();
    }

    SteppedScene scene;
    QQuickItem *group;
};

static double lerp(double a, double b, double t)
{
    return a + (b - a) * t;
}

void tst_ButtonGroupSpring::connectedPressBendsTheInnerCorners_data()
{
    QTest::addColumn<QByteArray>("theme");
    QTest::addColumn<SpringDescription>("spring");
    // MotionSchemeKeyTokens.FastSpatial (ToggleButton.kt:176)
    QTest::newRow("expressive") << expressive << Springs::expressiveFastSpatial;
    QTest::newRow("expressive, standard scheme")
            << expressiveStandard << Springs::standardFastSpatial;
    // where nobody has set a scheme, Material 3 has the standard one (compose material3:
    // MaterialTheme.kt:178)
    QTest::newRow("material 3") << materialThree << Springs::standardFastSpatial;
    QTest::newRow("material 3, expressive scheme")
            << QByteArray("Theme.motionScheme: Theme.ExpressiveMotion; ")
            << Springs::expressiveFastSpatial;
    QTest::newRow("material 3, standard scheme")
            << materialThreeStandard << Springs::standardFastSpatial;
}

// The leading button: its inner corners go from 8 to 4 by the progress of the spring, which
// with the expressive scheme takes them below 4 for a moment, and its outer ones stay full
// (ButtonGroup.kt:196-215; internal/AnimatedShape.kt:66-79)
void tst_ButtonGroupSpring::connectedPressBendsTheInnerCorners()
{
    QFETCH(QByteArray, theme);
    QFETCH(SpringDescription, spring);
    Connected c(theme);
    QVERIFY(c.group && c.container(0));
    // full is half of the container's height, which the level and the density decide
    const double full = c.container(0)->height() / 2.0;
    QVERIFY(full >= 16.0);
    QCOMPARE(c.corner(0, "topRightRadius"), 8.0);
    QCOMPARE(c.corner(0, "topLeftRadius"), full);
    const double width = c.button(0)->width();
    c.press(0);
    QCOMPARE(c.corner(0, "topRightRadius"), 8.0);
    const SpringSimulation progress(spring, 0.0, 1.0, 0.0, true);
    c.scene.step(0);
    int at = 0;
    for (int step : steps) {
        c.scene.step(step);
        at += step;
        const double inner = lerp(8.0, 4.0, progress.x(at / 1000.0));
        COMPARE_NEAR(c.corner(0, "topRightRadius"), inner);
        COMPARE_NEAR(c.corner(0, "bottomRightRadius"), inner);
        COMPARE_NEAR(c.corner(0, "topLeftRadius"), full);
        COMPARE_NEAR(c.corner(0, "bottomLeftRadius"), full);
        // the others keep their shape, and a connected group does not let a child grow
        COMPARE_NEAR(c.corner(1, "topLeftRadius"), 8.0);
        QCOMPARE(c.button(0)->width(), width);
    }
    c.scene.step(1500);
    QCOMPARE(c.corner(0, "topRightRadius"), 4.0);
    QCOMPARE(c.corner(0, "bottomRightRadius"), 4.0);
    QVERIFY(!c.group->property("moving").toBool());
}

// Let go on the way, without a check: back to the shape the way began with, the progress what
// was left of it (internal/AnimatedShape.kt:84-95), from rest, as the running original does it
// (buttons/cornershapemotion.h; the scene connected_release_mid_press of
// tools/compose_reference): from the first step after the release the corner goes back, and
// never on towards the pressed shape
void tst_ButtonGroupSpring::connectedTurnsRound()
{
    Connected c(expressive);
    c.press(0);
    const SpringSimulation progress(Springs::expressiveFastSpatial, 0.0, 1.0, 0.0, true);
    c.scene.step(0);
    c.scene.step(24);
    const double shown = c.corner(0, "topRightRadius");
    COMPARE_NEAR(shown, lerp(8.0, 4.0, progress.x(0.024)));
    c.press(0, false);
    COMPARE_NEAR(c.corner(0, "topRightRadius"), shown);
    QVERIFY(progress.dx(0.024) > 1.0);
    const SpringSimulation back(Springs::expressiveFastSpatial, 1.0 - progress.x(0.024), 1.0,
                                0.0, true);
    int since = 0;
    double before = shown;
    for (int step : { 8, 8, 8, 8, 16, 33, 1, 25, 50 }) {
        c.scene.step(step);
        since += step;
        const double corner = c.corner(0, "topRightRadius");
        COMPARE_NEAR(corner, lerp(4.0, 8.0, back.x(since / 1000.0)));
        if (since <= 32)
            QVERIFY2(corner > before, qPrintable(QString::number(corner)));
        before = corner;
    }
    c.scene.step(1500);
    QCOMPARE(c.corner(0, "topRightRadius"), 8.0);
}

// To another shape than the one the way began with: from what is shown, at rest
// (internal/AnimatedShape.kt:96-120). A click checks the button in the moment it is let go.
void tst_ButtonGroupSpring::connectedCheckedFromWhatIsShown()
{
    Connected c(expressive);
    c.press(0);
    const SpringSimulation progress(Springs::expressiveFastSpatial, 0.0, 1.0, 0.0, true);
    c.scene.step(0);
    c.scene.step(24);
    const double shown = lerp(8.0, 4.0, progress.x(0.024));
    c.press(0, false);
    c.check(0);
    COMPARE_NEAR(c.corner(0, "topRightRadius"), shown);
    // connectedButtonCheckedShape: full all round (ButtonGroup.kt:240)
    int since = 0;
    for (int step : steps) {
        c.scene.step(step);
        since += step;
        const double inner = lerp(shown, 20.0, progress.x(since / 1000.0));
        // a spring that is beyond its end gives corners larger than half the height, which
        // are drawn as that half (compose foundation 1.12.0: shape/CornerBasedShape.kt:52-62)
        const double outer = lerp(20.0, 20.0, progress.x(since / 1000.0));
        const double scale = inner + inner > 40.0 ? 40.0 / (inner + inner) : 1.0;
        COMPARE_NEAR(c.corner(0, "topRightRadius"), inner * scale);
        COMPARE_NEAR(c.corner(0, "bottomRightRadius"), inner * scale);
        COMPARE_NEAR(c.corner(0, "topLeftRadius"), outer);
    }
    c.scene.step(1500);
    QCOMPARE(c.corner(0, "topRightRadius"), 20.0);
    // and unchecked again, from rest
    c.check(0, false);
    c.scene.step(0);
    c.scene.step(24);
    COMPARE_NEAR(c.corner(0, "topRightRadius"), lerp(20.0, 8.0, progress.x(0.024)));
}

// The middle button is 8 all round and 4 while pressed, the trailing one the leading one
// turned (ButtonGroup.kt:218-237, 243-245, 261-275)
void tst_ButtonGroupSpring::connectedMiddleAndTrailing()
{
    Connected c(expressive);
    c.press(1);
    c.press(2);
    const SpringSimulation progress(Springs::expressiveFastSpatial, 0.0, 1.0, 0.0, true);
    c.scene.step(0);
    c.scene.step(24);
    const double inner = lerp(8.0, 4.0, progress.x(0.024));
    for (const char *name :
         { "topLeftRadius", "topRightRadius", "bottomLeftRadius", "bottomRightRadius" }) {
        COMPARE_NEAR(c.corner(1, name), inner);
    }
    COMPARE_NEAR(c.corner(2, "topLeftRadius"), inner);
    COMPARE_NEAR(c.corner(2, "bottomLeftRadius"), inner);
    COMPARE_NEAR(c.corner(2, "topRightRadius"), 20.0);
    COMPARE_NEAR(c.corner(2, "bottomRightRadius"), 20.0);
}

// Mirrored, the leading button is on the right and its inner corners are its left ones
void tst_ButtonGroupSpring::connectedMirrored()
{
    Connected c(expressive
                + "LayoutMirroring.enabled: true; LayoutMirroring.childrenInherit: true; ");
    QVERIFY(c.button(0)->x() > c.button(2)->x());
    QCOMPARE(c.corner(0, "topLeftRadius"), 8.0);
    QCOMPARE(c.corner(0, "topRightRadius"), 20.0);
    QCOMPARE(c.corner(2, "topLeftRadius"), 20.0);
    QCOMPARE(c.corner(2, "topRightRadius"), 8.0);
    c.press(0);
    c.press(2);
    const SpringSimulation progress(Springs::expressiveFastSpatial, 0.0, 1.0, 0.0, true);
    c.scene.step(0);
    int at = 0;
    for (int step : steps) {
        c.scene.step(step);
        at += step;
        const double inner = lerp(8.0, 4.0, progress.x(at / 1000.0));
        COMPARE_NEAR(c.corner(0, "topLeftRadius"), inner);
        COMPARE_NEAR(c.corner(0, "bottomLeftRadius"), inner);
        COMPARE_NEAR(c.corner(0, "topRightRadius"), 20.0);
        COMPARE_NEAR(c.corner(2, "topRightRadius"), inner);
        COMPARE_NEAR(c.corner(2, "bottomRightRadius"), inner);
        COMPARE_NEAR(c.corner(2, "bottomLeftRadius"), 20.0);
    }
}

void tst_ButtonGroupSpring::connectedDestroyedOnTheWay()
{
    auto c = std::make_unique<Connected>(expressive);
    c->press(0);
    c->check(1);
    c->scene.step(0);
    c->scene.step(16);
    // a button first, then the group
    delete c->button(1);
    c->scene.step(16);
    QCOMPARE(c->group->childItems().size(), 2);
    delete c->group;
    c->scene.step(16);
    c->scene.step(1500);
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_ButtonGroupSpring>(argc, argv);
}

#include "tst_buttongroupspring.moc"
