// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include "menu/menumotion.h"
#include "spring/springmotion.h"
#include "spring/springs.h"
#include "spring/springsimulation.h"
#include "theme/theme.h"

#include <QtQml/qqml.h>
#include <QtQuick/QQuickWindow>
#include <QtTest/QSignalSpy>

#include <algorithm>

using Material3::MenuMotion;
using Material3::SpringDescription;
using Material3::SpringMotion;
using Material3::Springs;
using Material3::SpringSimulation;
using Material3::Theme;

// The style's Menu of Material 3 Expressive on the stepped clock (ink/steppedscene.h): the
// time by which the surface grows and the entries come is the fast spatial spring's of the
// theme's motion scheme, and the opacity of the surface its fast effects spring's (compose
// material3: Menu.kt:1829-1840), where the menu of Material 3 has its 300 ms. The numbers
// expected are those of the part's SpringSimulation for the springs of Springs, through the
// source's rules for the size and the entries (MenuMotion).
class tst_MenuSpring : public QObject
{
    Q_OBJECT

private slots:
    void opensByItsSprings_data();
    void opensByItsSprings();
    void openedWhenTheSpringsRest_data();
    void openedWhenTheSpringsRest();
    void sizeStaysWithinTheMenu();
    void closesByItsSprings_data();
    void closesByItsSprings();
    void closedWhenNothingIsSeen();
    void closedOnTheWayTurnsRoundWithItsVelocity();
    void openingWhileClosingIsNotTaken();
    void levelChangesAtRunTime();
    void levelChangesOnTheWay();
    void destroyedOnTheWay();
    void backToMaterialThreeOnTheWay();
    void surfaceItemIsTheDrawnSurface();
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

static QByteArray menuScene(const QByteArray &theme)
{
    return "import QtQuick.Controls\n"
           "Item { id: root; width: 240; height: 240\n"
           "function openMenu() { menu.popup(anchor, 0, 0) }\n"
           "function closeMenu() { menu.close() }\n"
           "function openAgain() { menu.open() }\n"
           "function dropMenu() { menu.destroy() }\n"
           "Item { id: anchor; x: 16; y: 16; width: 40; height: 40 }\n"
           "Menu { id: menu; objectName: \"menu\"\n"
           "Theme.brightness: Theme.Light; Theme.platform: Theme.MacOS\n"
            + theme
            + "\nMenuItem { objectName: \"item0\"; text: \"Item 1\" }\n"
              "MenuItem { objectName: \"item1\"; text: \"Item 2\" }\n"
              "MenuItem { objectName: \"item2\"; text: \"Item 3\" }\n"
              "} }";
}

// The menu of a scene and what it shows
struct Menu
{
    explicit Menu(const SteppedScene &scene)
        : scene(scene), popup(scene.find<QObject>(QStringLiteral("menu")))
    {
    }
    void call(const char *function) const
    {
        QVERIFY(QMetaObject::invokeMethod(scene.root(), function));
    }
    double time() const { return popup->property("motionTime").toDouble(); }
    double opacity() const { return popup->property("opacity").toDouble(); }
    bool sprung() const { return popup->property("sprung").toBool(); }
    bool visible() const { return popup->property("visible").toBool(); }
    bool opened() const { return popup->property("opened").toBool(); }
    double height() const { return popup->property("height").toDouble(); }
    double entryOpacity(int index) const
    {
        return scene.find<QQuickItem>(QStringLiteral("item%1").arg(index))->opacity();
    }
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

static const int steps[] = { 8, 8, 9, 16, 33, 1, 25, 50 };

void tst_MenuSpring::opensByItsSprings_data()
{
    schemes();
}

void tst_MenuSpring::opensByItsSprings()
{
    QFETCH(QByteArray, theme);
    QFETCH(SpringDescription, spatial);
    QFETCH(SpringDescription, effects);
    SteppedScene scene(menuScene(theme));
    QVERIFY(scene.isValid());
    const Menu menu(scene);
    QVERIFY(menu.popup);
    QVERIFY(!menu.sprung());
    menu.call("openMenu");
    scene.step(0);
    QVERIFY(menu.sprung());
    QVERIFY(menu.visible());
    QCOMPARE(menu.time(), 0.0);
    QCOMPARE(menu.opacity(), 0.0);
    const SpringSimulation size(spatial, 0.0, 1.0, 0.0, true);
    const SpringSimulation alpha(effects, 0.0, 1.0, 0.0, true);
    const double full = menu.popup->property("fullHeight").toDouble();
    QVERIFY(full > 100);
    int at = 0;
    for (int step : steps) {
        scene.step(step);
        at += step;
        const double time = clamped(size.x(at / 1000.0));
        QCOMPARE(menu.time(), time);
        QCOMPARE(menu.opacity(), clamped(alpha.x(at / 1000.0)));
        // the source's rules, at the spring's time
        QCOMPARE(menu.height(), full * MenuMotion::heightFactor(time, 3));
        QCOMPARE(menu.entryOpacity(1), MenuMotion::entryOpacity(time, 1, 3));
    }
}

void tst_MenuSpring::openedWhenTheSpringsRest_data()
{
    schemes();
}

// The opening has the time of the springs: opened() comes when both rest
void tst_MenuSpring::openedWhenTheSpringsRest()
{
    QFETCH(QByteArray, theme);
    QFETCH(SpringDescription, spatial);
    QFETCH(SpringDescription, effects);
    SteppedScene scene(menuScene(theme));
    QVERIFY(scene.isValid());
    const Menu menu(scene);
    QSignalSpy opened(menu.popup, SIGNAL(opened()));
    menu.call("openAgain");
    scene.step(0);
    const int done = std::max(SpringMotion::restTime(spatial, 0.0, 1.0, 0.0),
                              SpringMotion::restTime(effects, 0.0, 1.0, 0.0));
    QVERIFY2(done > 150 && done < 700, qPrintable(QString::number(done)));
    for (int i = 0; i < done - 1; ++i)
        scene.step(1);
    QCOMPARE(opened.count(), 0);
    QVERIFY(!menu.opened());
    scene.step(1);
    scene.step(0);
    QCOMPARE(opened.count(), 1);
    QCOMPARE(menu.time(), 1.0);
    QCOMPARE(menu.opacity(), 1.0);
    QCOMPARE(menu.entryOpacity(2), 1.0);
}

// The surface has no size beyond the menu's, and none below nothing: the time the source's
// rules read is kept between 0 and 1, and the opacity too
void tst_MenuSpring::sizeStaysWithinTheMenu()
{
    SteppedScene scene(menuScene(expressive));
    QVERIFY(scene.isValid());
    const Menu menu(scene);
    menu.call("openMenu");
    scene.step(0);
    const double full = menu.popup->property("fullHeight").toDouble();
    const SpringSimulation size(Springs::expressiveFastSpatial, 0.0, 1.0, 0.0, true);
    int beyond = 0;
    for (int i = 1; i <= 500; ++i) {
        scene.step(1);
        QVERIFY(menu.time() <= 1.0);
        QVERIFY(menu.height() <= full);
        QVERIFY(menu.opacity() <= 1.0);
        if (size.x(i / 1000.0) > 1.0) {
            ++beyond;
            QCOMPARE(menu.time(), 1.0);
        }
    }
    QVERIFY(beyond > 20);
}

void tst_MenuSpring::closesByItsSprings_data()
{
    schemes();
}

void tst_MenuSpring::closesByItsSprings()
{
    QFETCH(QByteArray, theme);
    QFETCH(SpringDescription, spatial);
    QFETCH(SpringDescription, effects);
    SteppedScene scene(menuScene(theme));
    QVERIFY(scene.isValid());
    const Menu menu(scene);
    menu.call("openMenu");
    scene.step(0);
    scene.step(1500);
    scene.step(0);
    QVERIFY(menu.opened());
    menu.call("closeMenu");
    scene.step(0);
    QCOMPARE(menu.time(), 1.0);
    const SpringSimulation size(spatial, 1.0, 0.0, 0.0, true);
    const SpringSimulation alpha(effects, 1.0, 0.0, 0.0, true);
    int at = 0;
    // from the first moment on: the 100 ms in which the source's menu stays are its curve's
    for (int step : { 8, 8, 9, 16, 33, 1 }) {
        scene.step(step);
        at += step;
        QCOMPARE(menu.time(), clamped(size.x(at / 1000.0)));
        QCOMPARE(menu.opacity(), clamped(alpha.x(at / 1000.0)));
        QVERIFY(menu.visible());
    }
}

// closed() comes when the surface has no size and no opacity any more: what the spatial
// spring does around nothing after that nobody sees
void tst_MenuSpring::closedWhenNothingIsSeen()
{
    SteppedScene scene(menuScene(expressive));
    QVERIFY(scene.isValid());
    const Menu menu(scene);
    menu.call("openMenu");
    scene.step(0);
    scene.step(1500);
    scene.step(0);
    QSignalSpy closed(menu.popup, SIGNAL(closed()));
    menu.call("closeMenu");
    scene.step(0);
    const int gone = std::max(
            SpringMotion::passTime(Springs::expressiveFastSpatial, 1.0, 0.0, 0.0),
            SpringMotion::restTime(Springs::expressiveFastEffects, 1.0, 0.0, 0.0));
    const int rest = SpringMotion::restTime(Springs::expressiveFastSpatial, 1.0, 0.0, 0.0);
    QVERIFY2(gone > 60 && gone < rest, qPrintable(QStringLiteral("%1 %2").arg(gone).arg(rest)));
    for (int i = 0; i < gone - 1; ++i)
        scene.step(1);
    QCOMPARE(closed.count(), 0);
    QVERIFY(menu.visible());
    scene.step(1);
    scene.step(0);
    QCOMPARE(closed.count(), 1);
    QVERIFY(!menu.visible());
    QCOMPARE(menu.time(), 0.0);
    // and it opens from nothing again
    menu.call("openMenu");
    scene.step(0);
    QCOMPARE(menu.time(), 0.0);
    QCOMPARE(menu.opacity(), 0.0);
    const SpringSimulation size(Springs::expressiveFastSpatial, 0.0, 1.0, 0.0, true);
    scene.step(40);
    QCOMPARE(menu.time(), size.x(0.040));
}

// Closed while it opens: both springs go back from where they are with the velocity they
// have, and nothing steps
void tst_MenuSpring::closedOnTheWayTurnsRoundWithItsVelocity()
{
    SteppedScene scene(menuScene(expressive));
    QVERIFY(scene.isValid());
    const Menu menu(scene);
    menu.call("openMenu");
    scene.step(0);
    scene.step(40);
    const SpringSimulation size(Springs::expressiveFastSpatial, 0.0, 1.0, 0.0, true);
    const SpringSimulation alpha(Springs::expressiveFastEffects, 0.0, 1.0, 0.0, true);
    QCOMPARE(menu.time(), size.x(0.040));
    menu.call("closeMenu");
    scene.step(0);
    QCOMPARE(menu.time(), size.x(0.040));
    QCOMPARE(menu.opacity(), alpha.x(0.040));
    const SpringSimulation back(Springs::expressiveFastSpatial, size.x(0.040), 0.0,
                                size.dx(0.040), true);
    const SpringSimulation fade(Springs::expressiveFastEffects, alpha.x(0.040), 0.0,
                                alpha.dx(0.040), true);
    scene.step(8);
    QCOMPARE(menu.time(), clamped(back.x(0.008)));
    QCOMPARE(menu.opacity(), clamped(fade.x(0.008)));
    // it still grows for a moment
    QVERIFY(menu.time() > size.x(0.040));
    scene.step(1500);
    scene.step(0);
    QVERIFY(!menu.visible());
}

// Qt takes no opening of a menu while it closes (6.11.3), with either level: the springs go
// on to closed, and nothing steps
void tst_MenuSpring::openingWhileClosingIsNotTaken()
{
    SteppedScene scene(menuScene(expressive));
    QVERIFY(scene.isValid());
    const Menu menu(scene);
    menu.call("openMenu");
    scene.step(0);
    scene.step(1500);
    scene.step(0);
    menu.call("closeMenu");
    scene.step(0);
    scene.step(30);
    const SpringSimulation size(Springs::expressiveFastSpatial, 1.0, 0.0, 0.0, true);
    const SpringSimulation alpha(Springs::expressiveFastEffects, 1.0, 0.0, 0.0, true);
    QCOMPARE(menu.time(), size.x(0.030));
    QSignalSpy opened(menu.popup, SIGNAL(opened()));
    QSignalSpy closed(menu.popup, SIGNAL(closed()));
    menu.call("openAgain");
    scene.step(0);
    QCOMPARE(menu.time(), size.x(0.030));
    QCOMPARE(menu.opacity(), alpha.x(0.030));
    scene.step(8);
    QCOMPARE(menu.time(), size.x(0.038));
    QCOMPARE(menu.opacity(), alpha.x(0.038));
    scene.step(1500);
    scene.step(0);
    QCOMPARE(opened.count(), 0);
    QCOMPARE(closed.count(), 1);
    QVERIFY(!menu.visible());
}

// The level and the scheme are asked when the menu is opened or closed
void tst_MenuSpring::levelChangesAtRunTime()
{
    SteppedScene scene(menuScene(materialThree));
    QVERIFY(scene.isValid());
    const Menu menu(scene);
    menu.call("openMenu");
    scene.step(0);
    QVERIFY(!menu.sprung());
    scene.step(150);
    QCOMPARE(menu.time(), 0.5);
    scene.step(150);
    scene.step(0);
    QVERIFY(menu.opened());

    menu.theme()->setStyleVariant(Theme::Material3Expressive);
    QVERIFY(!menu.sprung());
    menu.call("closeMenu");
    scene.step(0);
    QVERIFY(menu.sprung());
    const SpringSimulation back(Springs::standardFastSpatial, 1.0, 0.0, 0.0, true);
    scene.step(24);
    QCOMPARE(menu.time(), back.x(0.024));
    scene.step(1500);
    scene.step(0);
    QVERIFY(!menu.visible());

    menu.theme()->setMotionScheme(Theme::ExpressiveMotion);
    menu.call("openMenu");
    scene.step(0);
    const SpringSimulation size(Springs::expressiveFastSpatial, 0.0, 1.0, 0.0, true);
    scene.step(40);
    QCOMPARE(menu.time(), size.x(0.040));
    scene.step(1500);
    scene.step(0);

    menu.theme()->setStyleVariant(Theme::Material3);
    menu.call("closeMenu");
    scene.step(0);
    QVERIFY(!menu.sprung());
    // 100 ms of nothing, then the opening backwards in 200 ms
    scene.step(100);
    QCOMPARE(menu.time(), 1.0);
    scene.step(100);
    QCOMPARE(menu.time(), 0.5);
    QCOMPARE(menu.opacity(), 1.0);
    scene.step(100);
    scene.step(0);
    QVERIFY(!menu.visible());
}

// The level changes while the menu of Material 3 opens, and the menu is closed then: the
// springs begin with the time and the opacity that are shown
void tst_MenuSpring::levelChangesOnTheWay()
{
    SteppedScene scene(menuScene(materialThree));
    QVERIFY(scene.isValid());
    const Menu menu(scene);
    menu.call("openMenu");
    scene.step(0);
    scene.step(60);
    QCOMPARE(menu.time(), 0.2);
    const double opacity = menu.opacity();
    QVERIFY(opacity > 0.5 && opacity < 0.7);
    const double height = menu.height();
    menu.theme()->setStyleVariant(Theme::Material3Expressive);
    menu.call("closeMenu");
    scene.step(0);
    QVERIFY(menu.sprung());
    QCOMPARE(menu.time(), 0.2);
    QCOMPARE(menu.opacity(), opacity);
    QCOMPARE(menu.height(), height);
    const SpringSimulation back(Springs::standardFastSpatial, 0.2, 0.0, 0.0, true);
    const SpringSimulation fade(Springs::standardFastEffects, opacity, 0.0, 0.0, true);
    scene.step(16);
    QCOMPARE(menu.time(), clamped(back.x(0.016)));
    QCOMPARE(menu.opacity(), clamped(fade.x(0.016)));
}

void tst_MenuSpring::destroyedOnTheWay()
{
    SteppedScene scene(menuScene(expressive));
    QVERIFY(scene.isValid());
    const Menu menu(scene);
    menu.call("openMenu");
    scene.step(0);
    scene.step(30);
    QVERIFY(menu.sprung());
    menu.call("dropMenu");
    scene.step(16);
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    scene.step(16);
    scene.step(600);
}

// With Material 3 a motion scheme changes nothing, and no spring is made
void tst_MenuSpring::materialThreeHasNoSprings()
{
    SteppedScene scene(menuScene(materialThree));
    QVERIFY(scene.isValid());
    const Menu menu(scene);
    menu.call("openMenu");
    scene.step(0);
    int at = 0;
    for (int step : { 15, 45, 60, 80, 99 }) {
        scene.step(step);
        at += step;
        QVERIFY(!menu.sprung());
        QCOMPARE(menu.time(), at / 300.0);
        QCOMPARE(menu.opacity(), MenuMotion::surfaceOpacity(at / 300.0));
    }
    scene.step(1);
    scene.step(0);
    QVERIFY(menu.opened());
    QVERIFY(menu.popup->findChildren<SpringMotion *>().isEmpty());
    menu.call("closeMenu");
    scene.step(0);
    scene.step(300);
    scene.step(0);
    QVERIFY(!menu.visible());
    QVERIFY(menu.popup->findChildren<SpringMotion *>().isEmpty());
    QVERIFY(!menu.sprung());
}

// The level goes back to Material 3 while a way of Material 3 Expressive runs, and the value
// changes then: the way that began with springs ends with springs, from what is shown and
// with the velocity it has. At rest the springs are gone, and the next way is Material 3's.
void tst_MenuSpring::backToMaterialThreeOnTheWay()
{
    SteppedScene scene(menuScene(expressive));
    QVERIFY(scene.isValid());
    const Menu menu(scene);
    menu.call("openMenu");
    scene.step(0);
    scene.step(40);
    const SpringSimulation size(Springs::expressiveFastSpatial, 0.0, 1.0, 0.0, true);
    const SpringSimulation alpha(Springs::expressiveFastEffects, 0.0, 1.0, 0.0, true);
    QCOMPARE(menu.time(), size.x(0.040));
    menu.theme()->setStyleVariant(Theme::Material3);
    menu.call("closeMenu");
    scene.step(0);
    QVERIFY(menu.sprung());
    QCOMPARE(menu.time(), size.x(0.040));
    QCOMPARE(menu.opacity(), alpha.x(0.040));
    const SpringSimulation back(Springs::expressiveFastSpatial, size.x(0.040), 0.0,
                                size.dx(0.040), true);
    const SpringSimulation fade(Springs::expressiveFastEffects, alpha.x(0.040), 0.0,
                                alpha.dx(0.040), true);
    scene.step(8);
    QCOMPARE(menu.time(), clamped(back.x(0.008)));
    QCOMPARE(menu.opacity(), clamped(fade.x(0.008)));
    scene.step(1500);
    scene.step(0);
    QVERIFY(!menu.visible());
    menu.call("openMenu");
    scene.step(0);
    QVERIFY(!menu.sprung());
    scene.step(150);
    QCOMPARE(menu.time(), 0.5);
}

// The part surfaceItem: the rectangle in the menu's surface color, with the place and the
// size of background, which grow with the reveal
void tst_MenuSpring::surfaceItemIsTheDrawnSurface()
{
    SteppedScene scene(menuScene(materialThree));
    QVERIFY(scene.isValid());
    const Menu menu(scene);
    QQuickItem *surface = menu.popup->property("surfaceItem").value<QQuickItem *>();
    QQuickItem *background = menu.popup->property("background").value<QQuickItem *>();
    QVERIFY(surface && background);
    // surfaceContainer of the light baseline scheme (popup_menu_defaults_m3.g.dart:31)
    QCOMPARE(surface->property("color").value<QColor>(), QColor(0xf3, 0xed, 0xf7));
    menu.call("openMenu");
    scene.step(0);
    double last = 0.0;
    for (int at = 30; at <= 300; at += 30) {
        scene.step(30);
        QCOMPARE(surface->mapRectToScene(QRectF(0, 0, surface->width(), surface->height())),
                 background->mapRectToScene(QRectF(0, 0, background->width(),
                                                   background->height())));
        QVERIFY(surface->height() >= last);
        last = surface->height();
    }
    QVERIFY(last > 100);
    QCOMPARE(surface->height(), menu.popup->property("fullHeight").toDouble());
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_MenuSpring>(argc, argv);
}

#include "tst_menuspring.moc"
