// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include "navigationbar/navigationmotion.h"

#include <cmath>

using Material3::NavigationMotion;

// The indicator of a NavigationDrawerDestination at moments after a choice, on the stepped
// clock (ink/steppedscene.h): 500 ms from 0.4 of its width (navigation_drawer.dart:170;
// navigation_bar.dart:866-885) and 100 ms until the one before is gone (:887-906), and the same
// with Material 3 Expressive, where Compose's item moves nothing (compose material3:
// NavigationDrawer.kt:1287-1307).
class tst_NavigationDrawerAnimation : public QObject
{
    Q_OBJECT

private slots:
    void indicatorGrows_data();
    void indicatorGrows();
    void chosenWhenMade();
};

static QByteArray scene(const char *theme)
{
    return QByteArray("Item { id: root; width: 400; height: 300; property int chosen: 0\n"
                      "property Item first: first.indicatorItem\n"
                      "property Item second: second.indicatorItem\n"
                      "Component.onCompleted: drawer.open()\n"
                      "NavigationDrawer { id: drawer; selectedIndex: root.chosen\n")
            + theme
            + "\nNavigationDrawerDestination { id: first; text: \"A\"; icon.name: \"home\" }\n"
              "NavigationDrawerDestination { id: second; text: \"B\"; icon.name: \"star\" } } }";
}

static QQuickItem *indicator(const SteppedScene &scene, const char *name)
{
    return scene.root()->property(name).value<QQuickItem *>();
}

// A Scale is in single precision
static bool near(qreal a, qreal b)
{
    return std::abs(a - b) < 1e-3;
}

static qreal drawnWidth(QQuickItem *item)
{
    return item->mapRectToScene(QRectF(0, 0, item->width(), item->height())).width();
}

void tst_NavigationDrawerAnimation::indicatorGrows_data()
{
    QTest::addColumn<QByteArray>("theme");
    QTest::newRow("material 3") << QByteArray();
    QTest::newRow("expressive") << QByteArray("Theme.styleVariant: Theme.Material3Expressive");
}

void tst_NavigationDrawerAnimation::indicatorGrows()
{
    QFETCH(QByteArray, theme);
    SteppedScene scene(::scene(theme.constData()));
    QVERIFY(scene.isValid());
    scene.step(2000);
    QVERIFY(near(drawnWidth(indicator(scene, "first")), 280.0));
    QVERIFY(!indicator(scene, "second"));
    scene.root()->setProperty("chosen", 1);
    scene.step(0);
    scene.step(50);
    QVERIFY(indicator(scene, "second"));
    QVERIFY(near(drawnWidth(indicator(scene, "second")), 280.0 * NavigationMotion::indicatorScaleAt(0.1)));
    QCOMPARE(indicator(scene, "second")->opacity(), 1.0);
    QVERIFY(near(drawnWidth(indicator(scene, "first")), 280.0 * NavigationMotion::indicatorScaleAt(0.9)));
    scene.step(50);
    QVERIFY(!indicator(scene, "first"));
    scene.step(150);
    QVERIFY(near(drawnWidth(indicator(scene, "second")), 280.0 * NavigationMotion::indicatorScaleAt(0.5)));
    scene.step(250);
    QVERIFY(near(drawnWidth(indicator(scene, "second")), 280.0));
}

void tst_NavigationDrawerAnimation::chosenWhenMade()
{
    SteppedScene scene(::scene("").replace("property int chosen: 0", "property int chosen: 1"));
    QVERIFY(scene.isValid());
    QVERIFY(!indicator(scene, "first"));
    QVERIFY(indicator(scene, "second"));
    QCOMPARE(indicator(scene, "second")->width() > 0, true);
    scene.step(2000);
    QVERIFY(near(drawnWidth(indicator(scene, "second")), 280.0));
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_NavigationDrawerAnimation>(argc, argv);
}

#include "tst_navigationdraweranimation.moc"
