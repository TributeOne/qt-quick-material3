// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include "spring/springmotion.h"
#include "spring/springs.h"
#include "spring/springsimulation.h"
#include "theme/theme.h"
#include "tooltip/tooltipmotion.h"

#include <QtQml/qqml.h>
#include <QtTest/QSignalSpy>

#include <algorithm>

using Material3::SpringDescription;
using Material3::SpringMotion;
using Material3::Springs;
using Material3::SpringSimulation;
using Material3::Theme;
using Material3::TooltipMotion;

// The Tooltip of Material 3 Expressive on the stepped clock (ink/steppedscene.h): its opacity
// is the fast effects spring's of the theme's motion scheme (compose material3:
// Tooltip.kt:215, 227-233), where the tooltip of Material 3 has its 150 ms and its 75 ms. The
// numbers expected are those of the part's SpringSimulation for the springs of Springs.
class tst_TooltipSpring : public QObject
{
    Q_OBJECT

private slots:
    void fadesByItsSpring_data();
    void fadesByItsSpring();
    void openedAndClosedWhenTheSpringRests_data();
    void openedAndClosedWhenTheSpringRests();
    void hiddenOnTheWayTurnsRoundWithItsVelocity();
    void shownAgainWhileItFades();
    void isNotScaled();
    void levelChangesAtRunTime();
    void levelChangesOnTheWay();
    void destroyedOnTheWay();
    void backToMaterialThreeOnTheWay();
    void materialThreeHasNoSpring();
};

static const QByteArray expressive = "Theme.styleVariant: Theme.Material3Expressive; ";
static const QByteArray expressiveStandard =
        "Theme.styleVariant: Theme.Material3Expressive; "
        "Theme.motionScheme: Theme.StandardMotion; ";
static const QByteArray materialThree = "Theme.motionScheme: Theme.StandardMotion; ";

static void schemes()
{
    QTest::addColumn<QByteArray>("theme");
    QTest::addColumn<SpringDescription>("effects");
    QTest::newRow("expressive") << expressive << Springs::expressiveFastEffects;
    QTest::newRow("standard") << expressiveStandard << Springs::standardFastEffects;
}

static QByteArray tipScene(const QByteArray &theme)
{
    return "Item { id: root; width: 360; height: 240\n"
           "Theme.platform: Theme.MacOS\n"
           "function dropTip() { tip.destroy() }\n"
           "Rectangle { x: 160; y: 30; width: 40; height: 40; color: \"transparent\"\n"
           "Tooltip { id: tip; objectName: \"tooltip\"; message: \"Settings\"; "
            + theme + " } }\n}";
}

// The tooltip of a scene and what it shows
struct Tip
{
    explicit Tip(const SteppedScene &scene)
        : scene(scene), popup(scene.find<QObject>(QStringLiteral("tooltip")))
    {
    }
    void call(const char *function) const { QVERIFY(QMetaObject::invokeMethod(popup, function)); }
    double opacity() const { return popup->property("opacity").toDouble(); }
    bool visible() const { return popup->property("visible").toBool(); }
    bool hasSpring() const { return !popup->findChildren<SpringMotion *>().isEmpty(); }
    Theme *theme() const
    {
        return qobject_cast<Theme *>(qmlAttachedPropertiesObject<Theme>(popup, false));
    }

    const SteppedScene &scene;
    QObject *popup;
};

static double clamped(double value)
{
    return std::clamp(value, 0.0, 1.0);
}

void tst_TooltipSpring::fadesByItsSpring_data()
{
    schemes();
}

void tst_TooltipSpring::fadesByItsSpring()
{
    QFETCH(QByteArray, theme);
    QFETCH(SpringDescription, effects);
    SteppedScene scene(tipScene(theme));
    QVERIFY(scene.isValid());
    const Tip tip(scene);
    QVERIFY(tip.popup);
    QVERIFY(!tip.hasSpring());
    tip.call("open");
    scene.step(0);
    QVERIFY(tip.hasSpring());
    QVERIFY(tip.visible());
    QCOMPARE(tip.opacity(), 0.0);
    const SpringSimulation in(effects, 0.0, 1.0, 0.0, true);
    int at = 0;
    for (int step : { 8, 8, 9, 16, 33, 1 }) {
        scene.step(step);
        at += step;
        QCOMPARE(tip.opacity(), clamped(in.x(at / 1000.0)));
    }
    scene.step(1500);
    scene.step(0);
    QCOMPARE(tip.opacity(), 1.0);

    tip.call("close");
    scene.step(0);
    const SpringSimulation out(effects, 1.0, 0.0, 0.0, true);
    at = 0;
    for (int step : { 8, 8, 9, 16, 33, 1 }) {
        scene.step(step);
        at += step;
        QCOMPARE(tip.opacity(), clamped(out.x(at / 1000.0)));
    }
}

void tst_TooltipSpring::openedAndClosedWhenTheSpringRests_data()
{
    schemes();
}

void tst_TooltipSpring::openedAndClosedWhenTheSpringRests()
{
    QFETCH(QByteArray, theme);
    QFETCH(SpringDescription, effects);
    SteppedScene scene(tipScene(theme));
    QVERIFY(scene.isValid());
    const Tip tip(scene);
    QSignalSpy opened(tip.popup, SIGNAL(opened()));
    QSignalSpy closed(tip.popup, SIGNAL(closed()));
    tip.call("open");
    scene.step(0);
    const int done = SpringMotion::restTime(effects, 0.0, 1.0, 0.0);
    QVERIFY2(done > 50 && done < 300, qPrintable(QString::number(done)));
    for (int i = 0; i < done - 1; ++i)
        scene.step(1);
    QCOMPARE(opened.count(), 0);
    QVERIFY(tip.opacity() < 1.0);
    scene.step(1);
    scene.step(0);
    QCOMPARE(opened.count(), 1);
    QCOMPARE(tip.opacity(), 1.0);

    tip.call("close");
    scene.step(0);
    for (int i = 0; i < done - 1; ++i)
        scene.step(1);
    QCOMPARE(closed.count(), 0);
    QVERIFY(tip.visible());
    QVERIFY(tip.opacity() > 0.0);
    scene.step(1);
    scene.step(0);
    QCOMPARE(closed.count(), 1);
    QVERIFY(!tip.visible());
}

void tst_TooltipSpring::hiddenOnTheWayTurnsRoundWithItsVelocity()
{
    SteppedScene scene(tipScene(expressive));
    QVERIFY(scene.isValid());
    const Tip tip(scene);
    tip.call("open");
    scene.step(0);
    scene.step(20);
    const SpringSimulation in(Springs::expressiveFastEffects, 0.0, 1.0, 0.0, true);
    QCOMPARE(tip.opacity(), in.x(0.020));
    tip.call("close");
    scene.step(0);
    QCOMPARE(tip.opacity(), in.x(0.020));
    const SpringSimulation out(Springs::expressiveFastEffects, in.x(0.020), 0.0, in.dx(0.020),
                               true);
    scene.step(8);
    QCOMPARE(tip.opacity(), clamped(out.x(0.008)));
    // it still rises for a moment
    QVERIFY(tip.opacity() > in.x(0.020));
    scene.step(1500);
    scene.step(0);
    QVERIFY(!tip.visible());
}

void tst_TooltipSpring::shownAgainWhileItFades()
{
    SteppedScene scene(tipScene(expressive));
    QVERIFY(scene.isValid());
    const Tip tip(scene);
    tip.call("open");
    scene.step(0);
    scene.step(1500);
    scene.step(0);
    tip.call("close");
    scene.step(0);
    scene.step(20);
    const SpringSimulation out(Springs::expressiveFastEffects, 1.0, 0.0, 0.0, true);
    QCOMPARE(tip.opacity(), out.x(0.020));
    QSignalSpy opened(tip.popup, SIGNAL(opened()));
    tip.call("open");
    scene.step(0);
    QCOMPARE(tip.opacity(), out.x(0.020));
    const SpringSimulation in(Springs::expressiveFastEffects, out.x(0.020), 1.0, out.dx(0.020),
                              true);
    scene.step(8);
    QCOMPARE(tip.opacity(), clamped(in.x(0.008)));
    const int done = SpringMotion::restTime(Springs::expressiveFastEffects, out.x(0.020), 1.0,
                                            out.dx(0.020));
    for (int i = 8; i < done - 1; ++i)
        scene.step(1);
    QCOMPARE(opened.count(), 0);
    scene.step(1);
    scene.step(0);
    QCOMPARE(opened.count(), 1);
    QCOMPARE(tip.opacity(), 1.0);
}

// Compose scales its tooltip from 0.8 (Tooltip.kt:219-225); the source's has its size at
// once, and so has this one
void tst_TooltipSpring::isNotScaled()
{
    SteppedScene scene(tipScene(expressive));
    QVERIFY(scene.isValid());
    const Tip tip(scene);
    tip.call("open");
    scene.step(0);
    scene.step(20);
    QQuickItem *background = tip.popup->property("background").value<QQuickItem *>();
    QVERIFY(background);
    const QSizeF size = background->size();
    QVERIFY(size.width() > 20);
    QCOMPARE(background->scale(), 1.0);
    QCOMPARE(background->parentItem()->scale(), 1.0);
    scene.step(1500);
    scene.step(0);
    QCOMPARE(background->size(), size);
}

void tst_TooltipSpring::levelChangesAtRunTime()
{
    SteppedScene scene(tipScene(materialThree));
    QVERIFY(scene.isValid());
    const Tip tip(scene);
    tip.call("open");
    scene.step(0);
    QVERIFY(!tip.hasSpring());
    scene.step(75);
    QCOMPARE(tip.opacity(), TooltipMotion::opacity(0.5));
    scene.step(75);
    scene.step(0);

    tip.theme()->setStyleVariant(Theme::Material3Expressive);
    QVERIFY(!tip.hasSpring());
    tip.call("close");
    scene.step(0);
    QVERIFY(tip.hasSpring());
    const SpringSimulation out(Springs::standardFastEffects, 1.0, 0.0, 0.0, true);
    scene.step(24);
    QCOMPARE(tip.opacity(), out.x(0.024));
    scene.step(1500);
    scene.step(0);
    QVERIFY(!tip.visible());

    tip.theme()->setStyleVariant(Theme::Material3);
    tip.call("open");
    scene.step(0);
    scene.step(75);
    QCOMPARE(tip.opacity(), TooltipMotion::opacity(0.5));
    scene.step(75);
    scene.step(0);
    QCOMPARE(tip.opacity(), 1.0);
    tip.call("close");
    scene.step(0);
    scene.step(30);
    QCOMPARE(tip.opacity(), TooltipMotion::opacity(1.0 - 30.0 / 75.0));
}

// The level changes while the tooltip of Material 3 fades in, and it is hidden then: the
// spring begins with the opacity that is shown
void tst_TooltipSpring::levelChangesOnTheWay()
{
    SteppedScene scene(tipScene(materialThree));
    QVERIFY(scene.isValid());
    const Tip tip(scene);
    tip.call("open");
    scene.step(0);
    scene.step(60);
    const double shown = tip.opacity();
    QVERIFY2(shown > 0.2 && shown < 0.9, qPrintable(QString::number(shown)));
    tip.theme()->setStyleVariant(Theme::Material3Expressive);
    tip.call("close");
    scene.step(0);
    QVERIFY(tip.hasSpring());
    QCOMPARE(tip.opacity(), shown);
    const SpringSimulation out(Springs::standardFastEffects, shown, 0.0, 0.0, true);
    scene.step(16);
    QCOMPARE(tip.opacity(), clamped(out.x(0.016)));
}

void tst_TooltipSpring::destroyedOnTheWay()
{
    SteppedScene scene(tipScene(expressive));
    QVERIFY(scene.isValid());
    const Tip tip(scene);
    tip.call("open");
    scene.step(0);
    scene.step(20);
    QVERIFY(tip.hasSpring());
    QVERIFY(QMetaObject::invokeMethod(scene.root(), "dropTip"));
    scene.step(16);
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    scene.step(16);
    scene.step(600);
}

void tst_TooltipSpring::materialThreeHasNoSpring()
{
    SteppedScene scene(tipScene(materialThree));
    QVERIFY(scene.isValid());
    const Tip tip(scene);
    tip.call("open");
    scene.step(0);
    int at = 0;
    for (int step : { 15, 45, 60, 29 }) {
        scene.step(step);
        at += step;
        QCOMPARE(tip.opacity(), TooltipMotion::opacity(at / 150.0));
    }
    scene.step(1);
    scene.step(0);
    tip.call("close");
    scene.step(0);
    scene.step(75);
    scene.step(0);
    QVERIFY(!tip.visible());
    QVERIFY(!tip.hasSpring());
}

// The level goes back to Material 3 while a way of Material 3 Expressive runs, and the value
// changes then: the way that began with springs ends with springs, from what is shown and
// with the velocity it has. At rest the springs are gone, and the next way is Material 3's.
void tst_TooltipSpring::backToMaterialThreeOnTheWay()
{
    SteppedScene scene(tipScene(expressive));
    QVERIFY(scene.isValid());
    const Tip tip(scene);
    tip.call("open");
    scene.step(0);
    scene.step(20);
    const SpringSimulation in(Springs::expressiveFastEffects, 0.0, 1.0, 0.0, true);
    QCOMPARE(tip.opacity(), in.x(0.020));
    tip.theme()->setStyleVariant(Theme::Material3);
    tip.call("close");
    scene.step(0);
    QCOMPARE(tip.opacity(), in.x(0.020));
    const SpringSimulation out(Springs::expressiveFastEffects, in.x(0.020), 0.0, in.dx(0.020),
                               true);
    scene.step(8);
    QCOMPARE(tip.opacity(), clamped(out.x(0.008)));
    scene.step(1500);
    scene.step(0);
    QVERIFY(!tip.visible());
    tip.call("open");
    scene.step(0);
    scene.step(75);
    QCOMPARE(tip.opacity(), TooltipMotion::opacity(0.5));
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_TooltipSpring>(argc, argv);
}

#include "tst_tooltipspring.moc"
