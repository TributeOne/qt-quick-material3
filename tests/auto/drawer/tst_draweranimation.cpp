// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include "drawer/drawermotion.h"
#include "spring/springs.h"
#include "spring/springsimulation.h"

#include <cmath>

using Material3::DrawerMotion;
using Material3::Springs;
using Material3::SpringSimulation;

// The Drawer at moments of its opening and closing, on the stepped clock
// (ink/steppedscene.h): where its surface and its content are and how dark the scrim is,
// at both sides, by the source's fling (drawer.dart:680-691, 757-759, 783-787) and with Material 3
// Expressive by Compose's springs (compose material3: NavigationDrawer.kt:354-355, 391,
// 867-899). The numbers of the motion are in tst_drawermotion.cpp.
class tst_DrawerAnimation : public QObject
{
    Q_OBJECT

private slots:
    void opening_data();
    void opening();
    void closing();
    void beyondOpen_data();
    void beyondOpen();
    void levelIsAskedWhenAWayBegins();
};

static QByteArray scene(const QByteArray &properties = {})
{
    return "Item { id: root; width: 400; height: 300\n"
           "function openDrawer() { drawer.open() }\n"
           "function closeDrawer() { drawer.close() }\n"
           "Drawer { id: drawer; objectName: \"drawer\"\n"
           "Theme.platform: Theme.Android; Theme.brightness: Theme.Light\n"
            + properties + "\nItem { objectName: \"content\"; anchors.fill: parent } } }";
}

static QObject *drawerOf(const SteppedScene &scene)
{
    return scene.find<QObject>(QStringLiteral("drawer"));
}

static QQuickItem *surfaceOf(QObject *drawer)
{
    return drawer->property("background").value<QQuickItem *>();
}

static qreal leftOf(QQuickItem *item)
{
    return item->mapToScene(QPointF(0, 0)).x();
}

static void call(const SteppedScene &scene, const char *function)
{
    QVERIFY(QMetaObject::invokeMethod(scene.root(), function));
}

// A Translate is in single precision
static constexpr double places = 1e-3;

// The critically damped spring of the source's fling, w = sqrt(500), from 0 with 1 a second
static double opened(int milliseconds)
{
    const double t = milliseconds / 1000.0;
    const double w = std::sqrt(500.0);
    return 1.01 + (-1.01 + (1.0 - w * 1.01) * t) * std::exp(-w * t);
}

void tst_DrawerAnimation::opening_data()
{
    QTest::addColumn<bool>("right");
    QTest::newRow("left") << false;
    QTest::newRow("right") << true;
}

void tst_DrawerAnimation::opening()
{
    QFETCH(bool, right);
    SteppedScene scene(::scene(right ? "alignment: Drawer.End" : ""));
    QVERIFY(scene.isValid());
    QObject *drawer = drawerOf(scene);
    call(scene, "openDrawer");
    scene.step(0);
    QCOMPARE(leftOf(surfaceOf(drawer)), right ? 400.0 : -304.0);
    int elapsed = 0;
    for (int step : { 50, 50, 100 }) {
        scene.step(step);
        elapsed += step;
        const double value = opened(elapsed);
        const double left = right ? 400.0 - 304.0 * value : -304.0 + 304.0 * value;
        QVERIFY2(std::abs(leftOf(surfaceOf(drawer)) - left) < places,
                 qPrintable(QString::number(leftOf(surfaceOf(drawer)))));
        QVERIFY(!drawer->property("opened").toBool());
        // the scrim, black at 0.32 of the position, over the white window
        const QImage image = scene.grab();
        QVERIFY(std::abs(SteppedScene::colorAt(image, right ? 5 : 395, 150).red()
                         - 255.0 * (1.0 - 0.32 * value))
                <= 1.0);
    }
    scene.step(96);
    QCOMPARE(leftOf(surfaceOf(drawer)), right ? 96.0 : 0.0);
    QVERIFY(drawer->property("opened").toBool());
}

void tst_DrawerAnimation::closing()
{
    SteppedScene scene(::scene());
    QVERIFY(scene.isValid());
    QObject *drawer = drawerOf(scene);
    call(scene, "openDrawer");
    scene.step(0);
    scene.step(400);
    call(scene, "closeDrawer");
    scene.step(0);
    scene.step(100);
    QVERIFY(std::abs(leftOf(surfaceOf(drawer)) + 304.0 * opened(100)) < places);
    QVERIFY(drawer->property("visible").toBool());
    scene.step(196);
    QVERIFY(!drawer->property("visible").toBool());
    QCOMPARE(drawer->property("position").toDouble(), 0.0);
}

void tst_DrawerAnimation::beyondOpen_data()
{
    opening_data();
}

// Beyond open the surface still begins at the window's edge, and the content has moved with it
void tst_DrawerAnimation::beyondOpen()
{
    QFETCH(bool, right);
    SteppedScene scene(::scene(QByteArray("Theme.styleVariant: Theme.Material3Expressive\n")
                               + (right ? "alignment: Drawer.End" : "")));
    QVERIFY(scene.isValid());
    QObject *drawer = drawerOf(scene);
    auto *content = scene.find(QStringLiteral("content"));
    if (!content)
        content = drawer->property("contentItem").value<QQuickItem *>()->findChild<QQuickItem *>(
                QStringLiteral("content"));
    QVERIFY(content);
    call(scene, "openDrawer");
    scene.step(0);
    const SpringSimulation spring(Springs::expressiveDefaultSpatial, 0.0, 1.0, 0.0);
    int elapsed = 0;
    bool beyond = false;
    bool done = false;
    for (int i = 0; i < 40; ++i) {
        scene.step(16);
        elapsed += 16;
        // at rest the first time the spring is, which could still leave its tolerance again
        for (int i = elapsed - 15; i <= elapsed; ++i)
            done = done || spring.isDone(i / 1000.0);
        const double value = done ? 1.0 : spring.x(elapsed / 1000.0);
        QQuickItem *surface = surfaceOf(drawer);
        const double near = right ? 400.0 - 304.0 * value : 304.0 * value;
        QVERIFY2(std::abs((right ? leftOf(surface) : leftOf(surface) + surface->width()) - near)
                         < places,
                 qPrintable(QString::number(elapsed)));
        const double contentLeft = right ? 400.0 - 304.0 * value : 304.0 * (value - 1.0);
        QVERIFY(std::abs(leftOf(content) - contentLeft) < places);
        QCOMPARE(content->width(), 304.0);
        if (value > 1.0) {
            beyond = true;
            QVERIFY(std::abs(right ? leftOf(surface) + surface->width() - 400.0 : leftOf(surface))
                    < places);
        }
        QVERIFY(drawer->property("position").toDouble() <= 1.0);
    }
    QVERIFY(beyond);
    scene.step(1000);
    QVERIFY(drawer->property("opened").toBool());
    QCOMPARE(surfaceOf(drawer)->width(), 304.0);
}

void tst_DrawerAnimation::levelIsAskedWhenAWayBegins()
{
    SteppedScene scene(::scene("Theme.styleVariant: root.variant")
                               .replace("function openDrawer",
                                        "property int variant: Theme.Material3\n"
                                        "function openDrawer"));
    QVERIFY(scene.isValid());
    QObject *drawer = drawerOf(scene);
    call(scene, "openDrawer");
    scene.step(0);
    scene.step(400);
    scene.root()->setProperty("variant", 1);
    call(scene, "closeDrawer");
    scene.step(0);
    scene.step(24);
    const SpringSimulation spring(Springs::expressiveFastEffects, 1.0, 0.0, 0.0);
    QVERIFY(std::abs(drawer->property("position").toDouble() - spring.x(0.024)) < 1e-9);
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_DrawerAnimation>(argc, argv);
}

#include "tst_draweranimation.moc"
