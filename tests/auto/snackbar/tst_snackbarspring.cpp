// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include "snackbar/snackbarmotion.h"
#include "spring/springmotion.h"
#include "spring/springs.h"
#include "spring/springsimulation.h"
#include "theme/theme.h"

#include <QtQml/qqml.h>
#include <QtTest/QSignalSpy>

#include <algorithm>

using Material3::SnackBarMotion;
using Material3::SpringDescription;
using Material3::SpringMotion;
using Material3::Springs;
using Material3::SpringSimulation;
using Material3::Theme;

// The SnackBar of Material 3 Expressive on the stepped clock (ink/steppedscene.h): the share
// of its height that its box has is the fast spatial spring's of the theme's motion scheme,
// and the opacity of a floating bar its fast effects spring's (compose material3:
// SnackbarHost.kt:339-357, 401-420), where the bar of Material 3 has its 250 ms. The numbers
// expected are those of the part's SpringSimulation for the springs of Springs.
class tst_SnackBarSpring : public QObject
{
    Q_OBJECT

private slots:
    void entersByItsSprings_data();
    void entersByItsSprings();
    void openedWhenTheSpringsRest_data();
    void openedWhenTheSpringsRest();
    void boxStaysWithinTheBar();
    void fixedBarLeavesByTheSpatialSpring_data();
    void fixedBarLeavesByTheSpatialSpring();
    void floatingBarFadesAndKeepsItsHeight_data();
    void floatingBarFadesAndKeepsItsHeight();
    void closedOnTheWayTurnsRoundWithItsVelocity();
    void shownAgainWhileLeaving();
    void levelChangesAtRunTime();
    void levelChangesOnTheWay();
    void destroyedOnTheWay();
    void backToMaterialThreeOnTheWay();
    void materialThreeHasNoSprings();
};

static const QByteArray expressive = "Theme.styleVariant: Theme.Material3Expressive; ";
static const QByteArray expressiveStandard =
        "Theme.styleVariant: Theme.Material3Expressive; "
        "Theme.motionScheme: Theme.StandardMotion; ";
static const QByteArray materialThree = "Theme.motionScheme: Theme.StandardMotion; ";

static void schemes()
{
    QTest::addColumn<QByteArray>("theme");
    QTest::addColumn<SpringDescription>("spatial");
    QTest::addColumn<SpringDescription>("effects");
    QTest::newRow("expressive") << expressive << Springs::expressiveFastSpatial
                                << Springs::expressiveFastEffects;
    QTest::newRow("standard") << expressiveStandard << Springs::standardFastSpatial
                              << Springs::standardFastEffects;
}

static QByteArray barScene(const QByteArray &theme, bool floating)
{
    return "Item { id: root; width: 360; height: 200\n"
           "function openBar() { bar.open() }\n"
           "function closeBar() { bar.close() }\n"
           "function dropBar() { bar.destroy() }\n"
           "SnackBar { id: bar; objectName: \"bar\"; content: \"Supporting text\"\n"
           "duration: 100000\n"
           "Theme.platform: Theme.MacOS; Theme.brightness: Theme.Light\n"
            + theme + QByteArray(floating ? "\nbehavior: SnackBar.Floating" : "") + "\n} }";
}

// The bar of a scene and what it shows
struct Bar
{
    explicit Bar(const SteppedScene &scene)
        : scene(scene), popup(scene.find<QObject>(QStringLiteral("bar")))
    {
    }
    void call(const char *function) const
    {
        QVERIFY(QMetaObject::invokeMethod(scene.root(), function));
    }
    // the share of the full box that the popup has
    double factor() const
    {
        return popup->property("height").toDouble() / popup->property("implicitHeight").toDouble();
    }
    double opacity() const { return popup->property("opacity").toDouble(); }
    bool visible() const { return popup->property("visible").toBool(); }
    bool opened() const { return popup->property("opened").toBool(); }
    bool hasSprings() const { return !popup->findChildren<SpringMotion *>().isEmpty(); }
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

#define COMPARE_SHARE(actual, expected)                                                       \
    do {                                                                                      \
        const double a = (actual);                                                            \
        const double e = (expected);                                                          \
        QVERIFY2(std::abs(a - e) < 1e-9,                                                      \
                 qPrintable(QStringLiteral("%1, expected %2")                                 \
                                    .arg(a, 0, 'g', 12)                                       \
                                    .arg(e, 0, 'g', 12)));                                    \
    } while (false)

static const int steps[] = { 8, 8, 9, 16, 33, 1, 25, 50 };

void tst_SnackBarSpring::entersByItsSprings_data()
{
    schemes();
}

void tst_SnackBarSpring::entersByItsSprings()
{
    QFETCH(QByteArray, theme);
    QFETCH(SpringDescription, spatial);
    QFETCH(SpringDescription, effects);
    const SpringSimulation size(spatial, 0.0, 1.0, 0.0, true);
    const SpringSimulation alpha(effects, 0.0, 1.0, 0.0, true);
    for (bool floating : { false, true }) {
        SteppedScene scene(barScene(theme, floating));
        QVERIFY(scene.isValid());
        const Bar bar(scene);
        QVERIFY(bar.popup);
        QVERIFY(!bar.hasSprings());
        bar.call("openBar");
        scene.step(0);
        QVERIFY(bar.hasSprings());
        COMPARE_SHARE(bar.factor(), 0.0);
        int at = 0;
        for (int step : steps) {
            scene.step(step);
            at += step;
            COMPARE_SHARE(bar.factor(), clamped(size.x(at / 1000.0)));
            // the fixed bar does not fade (snack_bar.dart:888-895)
            COMPARE_SHARE(bar.opacity(), floating ? clamped(alpha.x(at / 1000.0)) : 1.0);
        }
    }
}

void tst_SnackBarSpring::openedWhenTheSpringsRest_data()
{
    schemes();
}

void tst_SnackBarSpring::openedWhenTheSpringsRest()
{
    QFETCH(QByteArray, theme);
    QFETCH(SpringDescription, spatial);
    SteppedScene scene(barScene(theme, true));
    QVERIFY(scene.isValid());
    const Bar bar(scene);
    QSignalSpy opened(bar.popup, SIGNAL(opened()));
    bar.call("openBar");
    scene.step(0);
    const int done = SpringMotion::restTime(spatial, 0.0, 1.0, 0.0);
    QVERIFY2(done > 150 && done < 700, qPrintable(QString::number(done)));
    for (int i = 0; i < done - 1; ++i)
        scene.step(1);
    QCOMPARE(opened.count(), 0);
    scene.step(1);
    scene.step(0);
    QCOMPARE(opened.count(), 1);
    QCOMPARE(bar.factor(), 1.0);
    QCOMPARE(bar.opacity(), 1.0);
}

// The box is never higher than the bar: the share is kept between 0 and 1
void tst_SnackBarSpring::boxStaysWithinTheBar()
{
    SteppedScene scene(barScene(expressive, false));
    QVERIFY(scene.isValid());
    const Bar bar(scene);
    bar.call("openBar");
    scene.step(0);
    const SpringSimulation size(Springs::expressiveFastSpatial, 0.0, 1.0, 0.0, true);
    int beyond = 0;
    for (int i = 1; i <= 500; ++i) {
        scene.step(1);
        QVERIFY(bar.factor() <= 1.0);
        if (size.x(i / 1000.0) > 1.0) {
            ++beyond;
            QCOMPARE(bar.factor(), 1.0);
        }
    }
    QVERIFY(beyond > 20);
}

void tst_SnackBarSpring::fixedBarLeavesByTheSpatialSpring_data()
{
    schemes();
}

// It sinks by the spring, and closed() comes when it is out of sight
void tst_SnackBarSpring::fixedBarLeavesByTheSpatialSpring()
{
    QFETCH(QByteArray, theme);
    QFETCH(SpringDescription, spatial);
    SteppedScene scene(barScene(theme, false));
    QVERIFY(scene.isValid());
    const Bar bar(scene);
    bar.call("openBar");
    scene.step(0);
    scene.step(1500);
    scene.step(0);
    QVERIFY(bar.opened());
    QSignalSpy closed(bar.popup, SIGNAL(closed()));
    bar.call("closeBar");
    scene.step(0);
    const SpringSimulation size(spatial, 1.0, 0.0, 0.0, true);
    const int out = SpringMotion::passTime(spatial, 1.0, 0.0, 0.0);
    QVERIFY2(out > 60 && out < SpringMotion::restTime(spatial, 1.0, 0.0, 0.0),
             qPrintable(QString::number(out)));
    for (int at = 1; at < out; ++at) {
        scene.step(1);
        COMPARE_SHARE(bar.factor(), clamped(size.x(at / 1000.0)));
        QCOMPARE(bar.opacity(), 1.0);
        QCOMPARE(closed.count(), 0);
    }
    scene.step(1);
    scene.step(0);
    QCOMPARE(closed.count(), 1);
    QVERIFY(!bar.visible());
}

void tst_SnackBarSpring::floatingBarFadesAndKeepsItsHeight_data()
{
    schemes();
}

// The box of a floating bar that leaves keeps its height, the source's rule
// (snack_bar.dart:605-609); the bar fades by the effects spring, and closed() comes when
// that rests
void tst_SnackBarSpring::floatingBarFadesAndKeepsItsHeight()
{
    QFETCH(QByteArray, theme);
    QFETCH(SpringDescription, effects);
    SteppedScene scene(barScene(theme, true));
    QVERIFY(scene.isValid());
    const Bar bar(scene);
    bar.call("openBar");
    scene.step(0);
    scene.step(1500);
    scene.step(0);
    QSignalSpy closed(bar.popup, SIGNAL(closed()));
    bar.call("closeBar");
    scene.step(0);
    const SpringSimulation alpha(effects, 1.0, 0.0, 0.0, true);
    const int done = SpringMotion::restTime(effects, 1.0, 0.0, 0.0);
    QVERIFY2(done > 50 && done < 300, qPrintable(QString::number(done)));
    for (int at = 1; at < done; ++at) {
        scene.step(1);
        QCOMPARE(bar.factor(), 1.0);
        COMPARE_SHARE(bar.opacity(), clamped(alpha.x(at / 1000.0)));
        QCOMPARE(closed.count(), 0);
    }
    scene.step(1);
    scene.step(0);
    QCOMPARE(closed.count(), 1);
    QVERIFY(!bar.visible());
}

void tst_SnackBarSpring::closedOnTheWayTurnsRoundWithItsVelocity()
{
    SteppedScene scene(barScene(expressive, false));
    QVERIFY(scene.isValid());
    const Bar bar(scene);
    bar.call("openBar");
    scene.step(0);
    scene.step(40);
    const SpringSimulation size(Springs::expressiveFastSpatial, 0.0, 1.0, 0.0, true);
    COMPARE_SHARE(bar.factor(), size.x(0.040));
    bar.call("closeBar");
    scene.step(0);
    COMPARE_SHARE(bar.factor(), size.x(0.040));
    const SpringSimulation back(Springs::expressiveFastSpatial, size.x(0.040), 0.0,
                                size.dx(0.040), true);
    scene.step(8);
    COMPARE_SHARE(bar.factor(), clamped(back.x(0.008)));
    // it still rises for a moment
    QVERIFY(bar.factor() > size.x(0.040));
    scene.step(1500);
    scene.step(0);
    QVERIFY(!bar.visible());
}

// Shown again while it leaves: the springs take it from what is shown, where the bar of the
// other level begins anew
void tst_SnackBarSpring::shownAgainWhileLeaving()
{
    SteppedScene scene(barScene(expressive, false));
    QVERIFY(scene.isValid());
    const Bar bar(scene);
    bar.call("openBar");
    scene.step(0);
    scene.step(1500);
    scene.step(0);
    bar.call("closeBar");
    scene.step(0);
    scene.step(30);
    const SpringSimulation size(Springs::expressiveFastSpatial, 1.0, 0.0, 0.0, true);
    COMPARE_SHARE(bar.factor(), size.x(0.030));
    QSignalSpy opened(bar.popup, SIGNAL(opened()));
    bar.call("openBar");
    scene.step(0);
    COMPARE_SHARE(bar.factor(), size.x(0.030));
    const SpringSimulation again(Springs::expressiveFastSpatial, size.x(0.030), 1.0,
                                 size.dx(0.030), true);
    scene.step(8);
    COMPARE_SHARE(bar.factor(), clamped(again.x(0.008)));
    const int done = SpringMotion::restTime(Springs::expressiveFastSpatial, size.x(0.030), 1.0,
                                            size.dx(0.030));
    for (int i = 8; i < done - 1; ++i)
        scene.step(1);
    QCOMPARE(opened.count(), 0);
    scene.step(1);
    scene.step(0);
    QCOMPARE(opened.count(), 1);
    QCOMPARE(bar.factor(), 1.0);
}

void tst_SnackBarSpring::levelChangesAtRunTime()
{
    SteppedScene scene(barScene(materialThree, false));
    QVERIFY(scene.isValid());
    const Bar bar(scene);
    bar.call("openBar");
    scene.step(0);
    QVERIFY(!bar.hasSprings());
    scene.step(125);
    COMPARE_SHARE(bar.factor(), SnackBarMotion::heightFactor(0.5, false, false));
    scene.step(125);
    scene.step(0);
    QVERIFY(bar.opened());

    bar.theme()->setStyleVariant(Theme::Material3Expressive);
    QVERIFY(!bar.hasSprings());
    bar.call("closeBar");
    scene.step(0);
    QVERIFY(bar.hasSprings());
    const SpringSimulation back(Springs::standardFastSpatial, 1.0, 0.0, 0.0, true);
    scene.step(24);
    COMPARE_SHARE(bar.factor(), back.x(0.024));
    scene.step(1500);
    scene.step(0);
    QVERIFY(!bar.visible());

    bar.theme()->setMotionScheme(Theme::ExpressiveMotion);
    bar.call("openBar");
    scene.step(0);
    const SpringSimulation size(Springs::expressiveFastSpatial, 0.0, 1.0, 0.0, true);
    scene.step(40);
    COMPARE_SHARE(bar.factor(), size.x(0.040));
    scene.step(1500);
    scene.step(0);

    bar.theme()->setStyleVariant(Theme::Material3);
    bar.call("closeBar");
    scene.step(0);
    scene.step(125);
    COMPARE_SHARE(bar.factor(), SnackBarMotion::heightFactor(0.5, false, true));
    scene.step(125);
    scene.step(0);
    QVERIFY(!bar.visible());
}

// The level changes while the bar of Material 3 enters, and the bar is closed then: the
// springs begin with the share and the opacity that are shown
void tst_SnackBarSpring::levelChangesOnTheWay()
{
    SteppedScene scene(barScene(materialThree, true));
    QVERIFY(scene.isValid());
    const Bar bar(scene);
    bar.call("openBar");
    scene.step(0);
    scene.step(130);
    const double factor = bar.factor();
    const double opacity = bar.opacity();
    QVERIFY2(factor > 0.2 && factor < 0.95, qPrintable(QString::number(factor)));
    QVERIFY2(opacity > 0.02 && opacity < 0.9, qPrintable(QString::number(opacity)));
    bar.theme()->setStyleVariant(Theme::Material3Expressive);
    bar.call("closeBar");
    scene.step(0);
    QVERIFY(bar.hasSprings());
    COMPARE_SHARE(bar.factor(), factor);
    COMPARE_SHARE(bar.opacity(), opacity);
    const SpringSimulation fade(Springs::standardFastEffects, opacity, 0.0, 0.0, true);
    scene.step(16);
    // a floating bar that leaves keeps the height it has
    COMPARE_SHARE(bar.factor(), factor);
    COMPARE_SHARE(bar.opacity(), clamped(fade.x(0.016)));
}

void tst_SnackBarSpring::destroyedOnTheWay()
{
    SteppedScene scene(barScene(expressive, true));
    QVERIFY(scene.isValid());
    const Bar bar(scene);
    bar.call("openBar");
    scene.step(0);
    scene.step(30);
    QVERIFY(bar.hasSprings());
    bar.call("dropBar");
    scene.step(16);
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    scene.step(16);
    scene.step(600);
}

void tst_SnackBarSpring::materialThreeHasNoSprings()
{
    for (bool floating : { false, true }) {
        SteppedScene scene(barScene(materialThree, floating));
        QVERIFY(scene.isValid());
        const Bar bar(scene);
        bar.call("openBar");
        scene.step(0);
        int at = 0;
        for (int step : { 15, 45, 60, 80, 49 }) {
            scene.step(step);
            at += step;
            COMPARE_SHARE(bar.factor(), SnackBarMotion::heightFactor(at / 250.0, floating, false));
            COMPARE_SHARE(bar.opacity(), SnackBarMotion::opacity(at / 250.0, floating));
        }
        scene.step(1);
        scene.step(0);
        QVERIFY(bar.opened());
        bar.call("closeBar");
        scene.step(0);
        scene.step(250);
        scene.step(0);
        QVERIFY(!bar.visible());
        QVERIFY(!bar.hasSprings());
    }
}

// The level goes back to Material 3 while a way of Material 3 Expressive runs, and the value
// changes then: the way that began with springs ends with springs, from what is shown and
// with the velocity it has. At rest the springs are gone, and the next way is Material 3's.
void tst_SnackBarSpring::backToMaterialThreeOnTheWay()
{
    SteppedScene scene(barScene(expressive, false));
    QVERIFY(scene.isValid());
    const Bar bar(scene);
    bar.call("openBar");
    scene.step(0);
    scene.step(40);
    const SpringSimulation size(Springs::expressiveFastSpatial, 0.0, 1.0, 0.0, true);
    COMPARE_SHARE(bar.factor(), size.x(0.040));
    bar.theme()->setStyleVariant(Theme::Material3);
    bar.call("closeBar");
    scene.step(0);
    COMPARE_SHARE(bar.factor(), size.x(0.040));
    const SpringSimulation back(Springs::expressiveFastSpatial, size.x(0.040), 0.0,
                                size.dx(0.040), true);
    scene.step(8);
    COMPARE_SHARE(bar.factor(), clamped(back.x(0.008)));
    scene.step(1500);
    scene.step(0);
    QVERIFY(!bar.visible());
    bar.call("openBar");
    scene.step(0);
    scene.step(125);
    COMPARE_SHARE(bar.factor(), SnackBarMotion::heightFactor(0.5, false, false));
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_SnackBarSpring>(argc, argv);
}

#include "tst_snackbarspring.moc"
