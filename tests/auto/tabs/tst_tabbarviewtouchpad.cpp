// SPDX-License-Identifier: BSD-3-Clause
#include "../gesture/timedtouch.h"
#include "../ink/steppedscene.h"

#include "tabs/tabpages.h"

#include <QtQuick/QQuickWindow>

using Material3::TabPages;

// Two fingers on a touchpad that let the pages go in the move, with the system's momentum after
// them, in the two orders in which Qt's macOS plugin sends it (gesture/touchpadpan.h). The
// momentum is no fling of its own: the pages take the page they are nearest to when it has died
// out, and not the one after it.
class tst_TabBarViewTouchpad : public QObject
{
    Q_OBJECT

private slots:
    void momentumIsNoFling_data();
    void momentumIsNoFling();
};

void tst_TabBarViewTouchpad::momentumIsNoFling_data()
{
    QTest::addColumn<bool>("inTheScroll");
    QTest::newRow("momentum in the fingers' scroll") << true;
    QTest::newRow("momentum as a scroll of its own") << false;
}

void tst_TabBarViewTouchpad::momentumIsNoFling()
{
    QFETCH(bool, inTheScroll);
    SteppedScene scene("Item { width: 300; height: 248; Theme.brightness: Theme.Light\n"
                       "Theme.platform: Theme.MacOS\n"
                       "property alias pages: view; property alias index: bar.currentIndex\n"
                       "TabBar { id: bar; width: 300; currentIndex: 1\n"
                       "Repeater { model: 5; TabButton { text: \"t\" } } }\n"
                       "TabBarView { id: view; y: 48; width: 300; height: 200; bar: bar\n"
                       "Repeater { model: 5; Item { } } } }");
    QVERIFY(scene.isValid());
    auto *view = scene.root()->property("pages").value<TabPages *>();
    QVERIFY(view);
    scene.step(16);

    quint64 time = 1000;
    const auto wheel = [&](Qt::ScrollPhase phase, int dx) {
        panAt(scene.root()->window(), time, phase, QPoint(dx, 0), QPointF(150, 150));
        time += 8;
    };
    wheel(Qt::ScrollBegin, 0);
    for (int i = 0; i < 8; ++i)
        wheel(Qt::ScrollUpdate, -8);
    QVERIFY(view->isDragging());
    if (!inTheScroll)
        wheel(Qt::ScrollEnd, 0);
    wheel(inTheScroll ? Qt::ScrollUpdate : Qt::ScrollBegin, -16);
    // 64 px of the fingers and about 300 of the momentum: 1.2 pages
    for (int i = 0; i < 19; ++i)
        wheel(Qt::ScrollMomentum, -15);
    wheel(Qt::ScrollEnd, 0);
    QVERIFY(!view->isDragging());
    for (int i = 0; i < 60; ++i)
        scene.step(16);
    QCOMPARE(scene.root()->property("index").toInt(), 2);
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_TabBarViewTouchpad>(argc, argv);
}

#include "tst_tabbarviewtouchpad.moc"
