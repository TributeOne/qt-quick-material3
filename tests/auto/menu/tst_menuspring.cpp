// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include "menu/menumotion.h"
#include "spring/springmotion.h"
#include "spring/springs.h"
#include "spring/springsimulation.h"
#include "theme/theme.h"

#include <QtQml/qqml.h>
#include <QtGui/QTransform>
#include <QtQuick/QQuickWindow>
#include <QtTest/QSignalSpy>
#include <QtCore/QLineF>

#include <algorithm>

using Material3::MenuMotion;
using Material3::SpringDescription;
using Material3::SpringMotion;
using Material3::Springs;
using Material3::SpringSimulation;
using Material3::Theme;

// The style's Menu of Material 3 Expressive on the stepped clock (ink/steppedscene.h): the
// menu is scaled from 0.8 to 1 by the fast spatial spring of the theme's motion scheme and fades
// by its fast effects spring (compose material3: Menu.kt:1882-1908, 2402-2405), where the menu of
// Material 3 grows from its corner in 300 ms. The numbers expected are those of the part's
// SpringSimulation for the springs of Springs.
class tst_MenuSpring : public QObject
{
    Q_OBJECT

private slots:
    void opensByItsSprings_data();
    void opensByItsSprings();
    void openedWhenTheSpringsRest_data();
    void openedWhenTheSpringsRest();
    void scaleGoesBeyondTheEnd();
    void pivot_data();
    void pivot();
    void scaledFromItsAnchor();
    void closesByItsSprings_data();
    void closesByItsSprings();
    void closedWhenNothingIsSeen();
    void shownUntilTheFadeEnds();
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
    // what the popup's own item, which holds all of the menu, is scaled by
    double scale() const
    {
        const QQuickItem *item = popup->property("contentItem").value<QQuickItem *>()->parentItem();
        bool ok = false;
        const QTransform transform = item->itemTransform(item->parentItem(), &ok);
        return ok && qFuzzyCompare(transform.m11(), transform.m22()) ? transform.m11() : -1.0;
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

// Qt keeps a transform in single precision
#define COMPARE_SCALE(actual, expected) QVERIFY2(qAbs((actual) - (expected)) < 1e-6, \
    qPrintable(QStringLiteral("%1 is not %2").arg(actual, 0, 'g', 9).arg(expected, 0, 'g', 9)))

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
        // the whole menu is scaled: it has its size, and its entries come with it
        COMPARE_SCALE(menu.scale(), 0.8 + 0.2 * size.x(at / 1000.0));
        QCOMPARE(menu.height(), full);
        QCOMPARE(menu.entryOpacity(1), 1.0);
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

// The expressive spring takes the scale beyond 1 and back; the opacity stays within its range
void tst_MenuSpring::scaleGoesBeyondTheEnd()
{
    SteppedScene scene(menuScene(expressive));
    QVERIFY(scene.isValid());
    const Menu menu(scene);
    menu.call("openMenu");
    scene.step(0);
    COMPARE_SCALE(menu.scale(), 0.8);
    const SpringSimulation size(Springs::expressiveFastSpatial, 0.0, 1.0, 0.0, true);
    const int rest = SpringMotion::restTime(Springs::expressiveFastSpatial, 0.0, 1.0, 0.0);
    int beyond = 0;
    for (int i = 1; i <= 500; ++i) {
        scene.step(1);
        COMPARE_SCALE(menu.scale(), i < rest ? 0.8 + 0.2 * size.x(i / 1000.0) : 1.0);
        QVERIFY(menu.opacity() <= 1.0);
        QVERIFY(menu.time() <= 1.0);
        beyond += menu.scale() > 1.0 ? 1 : 0;
    }
    QVERIFY(beyond > 20);
    QCOMPARE(menu.scale(), 1.0);
}

void tst_MenuSpring::pivot_data()
{
    QTest::addColumn<QRectF>("anchor");
    QTest::addColumn<QRectF>("menu");
    QTest::addColumn<QPointF>("expected");
    // compose material3: Menu.kt:2216-2242
    const QRectF anchor(100, 100, 40, 40);
    QTest::newRow("under it, from its start")
            << anchor << QRectF(100, 140, 120, 200) << QPointF(20.0 / 120.0, 0.0);
    QTest::newRow("under it, to its end")
            << anchor << QRectF(20, 140, 120, 200) << QPointF(100.0 / 120.0, 0.0);
    QTest::newRow("above it") << anchor << QRectF(100, 0, 120, 100) << QPointF(20.0 / 120.0, 1.0);
    QTest::newRow("beside it, behind") << anchor << QRectF(140, 100, 100, 80) << QPointF(0.0, 0.25);
    QTest::newRow("beside it, before") << anchor << QRectF(0, 100, 100, 80) << QPointF(1.0, 0.25);
    QTest::newRow("over it") << anchor << QRectF(100, 100, 120, 200) << QPointF(20.0 / 120.0, 0.1);
    QTest::newRow("within it") << QRectF(0, 0, 500, 500) << QRectF(100, 100, 120, 200)
                               << QPointF(0.5, 0.5);
    QTest::newRow("no size") << anchor << QRectF(110, 110, 0, 0) << QPointF(0.0, 0.0);
}

void tst_MenuSpring::pivot()
{
    QFETCH(QRectF, anchor);
    QFETCH(QRectF, menu);
    QFETCH(QPointF, expected);
    QCOMPARE(MenuMotion::pivot(anchor, menu), expected);
}

// The box the menu belongs to is the anchor, also where the window's edge has moved the menu
void tst_MenuSpring::scaledFromItsAnchor()
{
    SteppedScene scene("import QtQuick.Controls\n"
                       "Item { width: 240; height: 240; " + expressive + "\n"
                       "function openMenu() { menu.popup(anchor, 0, 40) }\n"
                       "Item { id: anchor; x: 190; y: 16; width: 40; height: 40\n"
                       "Menu { id: menu; objectName: \"menu\"; MenuItem { text: \"One\" } } } }");
    QVERIFY(scene.isValid());
    const Menu menu(scene);
    menu.call("openMenu");
    scene.step(0);
    scene.step(24);
    // 120 wide and 8 from the right edge: from 112 to 232, the anchor from 190 to 230
    const QQuickItem *item = menu.popup->property("contentItem").value<QQuickItem *>()->parentItem();
    const double scale = menu.scale();
    QVERIFY(scale > 0.8 && scale < 1.0);
    const QPointF still((210.0 - 112.0), 0.0);
    QVERIFY(QLineF(item->mapToScene(still), QPointF(210, 56)).length() < 1e-4);
    QVERIFY(qAbs(item->mapToScene(QPointF(0, 0)).x() - (210.0 - 98.0 * scale)) < 1e-4);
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

// closed() comes when the menu has no opacity any more: what the spatial spring does after that
// nobody sees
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
    const int gone = SpringMotion::restTime(Springs::expressiveFastEffects, 1.0, 0.0, 0.0);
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

// The expressive spring takes the scale below 0.8 before the fade has ended, and the menu is
// shown at that scale until then (compose material3: Menu.kt:1884-1908: a scale and an opacity,
// and nothing else)
void tst_MenuSpring::shownUntilTheFadeEnds()
{
    SteppedScene scene(menuScene(expressive));
    QVERIFY(scene.isValid());
    const Menu menu(scene);
    const auto *surface = menu.popup->property("background").value<QQuickItem *>();
    QVERIFY(surface);
    menu.call("openMenu");
    scene.step(0);
    scene.step(1500);
    scene.step(0);
    menu.call("closeMenu");
    scene.step(0);
    const SpringSimulation size(Springs::expressiveFastSpatial, 1.0, 0.0, 0.0, true);
    const SpringSimulation alpha(Springs::expressiveFastEffects, 1.0, 0.0, 0.0, true);
    const int gone = SpringMotion::restTime(Springs::expressiveFastEffects, 1.0, 0.0, 0.0);
    const int below = SpringMotion::passTime(Springs::expressiveFastSpatial, 1.0, 0.0, 0.0);
    QVERIFY2(below < 104 && gone > 104, qPrintable(QStringLiteral("%1 %2").arg(below).arg(gone)));
    for (int at = 1; at < gone; ++at) {
        scene.step(1);
        QVERIFY2(surface->isVisible(), qPrintable(QStringLiteral("no surface at %1 ms").arg(at)));
        const QQuickItem *entry = scene.find<QQuickItem>(QStringLiteral("item1"));
        QVERIFY(entry->isVisible());
        QCOMPARE(entry->opacity(), 1.0);
        QCOMPARE(menu.opacity(), clamped(alpha.x(at / 1000.0)));
        COMPARE_SCALE(menu.scale(), 0.8 + 0.2 * size.x(at / 1000.0));
        if (at == 104) {
            QVERIFY(menu.scale() < 0.8);
            QVERIFY(menu.opacity() > 0.005 && menu.opacity() < 0.03);
        }
    }
    scene.step(1);
    scene.step(0);
    QVERIFY(!menu.visible());
    QVERIFY(!surface->isVisible());
    // the next opening begins with nothing to see
    menu.call("openMenu");
    scene.step(0);
    QVERIFY(!surface->isVisible());
    COMPARE_SCALE(menu.scale(), 0.8);
    scene.step(8);
    QVERIFY(surface->isVisible());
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
// springs begin with the time and the opacity that are shown, and the menu, which has the other
// look now, has its full size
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
    menu.theme()->setStyleVariant(Theme::Material3Expressive);
    menu.call("closeMenu");
    scene.step(0);
    QVERIFY(menu.sprung());
    QCOMPARE(menu.time(), 0.2);
    QCOMPARE(menu.opacity(), opacity);
    QCOMPARE(menu.height(), menu.popup->property("fullHeight").toDouble());
    COMPARE_SCALE(menu.scale(), 0.8 + 0.2 * 0.2);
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
    QCOMPARE(menu.scale(), 1.0);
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
