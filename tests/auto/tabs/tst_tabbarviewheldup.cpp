// SPDX-License-Identifier: BSD-3-Clause
#include "../gesture/timedtouch.h"
#include "../ink/steppedscene.h"

#include "tabs/tabpages.h"

#include <QtCore/QElapsedTimer>
#include <QtQuick/QQuickWindow>
#include <QtTest/QSignalSpy>

using Material3::TabPages;

// The program stands still while a finger swipes the pages, and then hears all that has come
// meanwhile in one go. The page turned is that of the source's TabBarView, read from it with the
// same strokes: its clock runs from the last move to the lift (flutter 3.47.9:
// gestures/velocity_tracker.dart:164-181, 350, 423), so a hold-up before that costs nothing, and
// one between the two takes the velocity.
class tst_TabBarViewHeldUp : public QObject
{
    Q_OBJECT

private slots:
    void swipe_data();
    void swipe();
};

void tst_TabBarViewHeldUp::swipe_data()
{
    QTest::addColumn<QByteArray>("platform");
    QTest::addColumn<int>("moves");
    // the hold-up begins after so many moves, and lasts
    QTest::addColumn<int>("after");
    QTest::addColumn<int>("stands");
    QTest::addColumn<bool>("turns");
    for (const char *platform : { "Android", "IOS", "MacOS" }) {
        const auto row = [&](const char *name, int moves, int after, int stands, bool turns) {
            QTest::addRow("%s, %s", platform, name)
                    << QByteArray(platform) << moves << after << stands << turns;
        };
        row("not held up", 10, 10, 0, true);
        row("before the last moves, 60 ms", 10, 5, 60, true);
        row("before the last moves, 100 ms", 10, 5, 100, true);
        row("before the last move, 100 ms", 10, 9, 100, true);
        row("in the middle, 30 ms", 10, 4, 30, true);
        row("in the middle, 60 ms", 14, 4, 60, true);
        row("before the lift, 60 ms", 10, 10, 60, false);
        row("before the lift, 100 ms", 10, 10, 100, false);
    }
}

void tst_TabBarViewHeldUp::swipe()
{
    QFETCH(QByteArray, platform);
    QFETCH(int, moves);
    QFETCH(int, after);
    QFETCH(int, stands);
    QFETCH(bool, turns);
    for (int attempt = 0; attempt < 20; ++attempt) {
        SteppedScene scene("Item { width: 300; height: 248; Theme.brightness: Theme.Light\n"
                           "Theme.platform: Theme." + platform + "\n"
                           "property alias pages: view; property alias index: bar.currentIndex\n"
                           "TabBar { id: bar; width: 300; currentIndex: 1\n"
                           "TabButton { text: \"0\" } TabButton { text: \"1\" }\n"
                           "TabButton { text: \"2\" } }\n"
                           "TabBarView { id: view; y: 48; width: 300; height: 200; bar: bar\n"
                           "Item { } Item { } Item { } } }");
        QVERIFY(scene.isValid());
        QQuickWindow *window = scene.root()->window();
        const auto frame = [window] {
            QSignalSpy spy(window, &QQuickWindow::afterAnimating);
            window->update();
            const bool drawn = spy.wait(5000);
            QCoreApplication::processEvents();
            return drawn;
        };
        QVERIFY(frame() && frame());

        // 10 px every 8 ms, less than half a page in all. What is due while the program stands
        // still waits for its end, without a frame between.
        constexpr int every = 8;
        const int from = after * every + 1;
        const auto served = [&](int time) {
            return time >= from && time < from + stands ? from + stands : time;
        };
        const int lift = moves * every + 2;
        QElapsedTimer clock;
        QElapsedTimer sinceMove;
        QElapsedTimer sinceServed;
        clock.start();
        touchAt(window, 1000, QEventPoint::Pressed, QPointF(250, 150));
        for (int i = 1; i <= moves + 1; ++i) {
            const int time = i <= moves ? i * every : lift;
            const bool waited = served(time) != time;
            // It stands still from the last event it has served, also where a busy machine was
            // late with that one
            while (clock.elapsed() < served(time)
                   || (waited && sinceServed.elapsed() < stands)) {
                if (!waited)
                    QTest::qWait(1);
            }
            const QPointF at(250 - 10 * qMin(i, moves), 150);
            if (i > moves) {
                touchAt(window, 1000 + ulong(time), QEventPoint::Released, at);
                break;
            }
            sinceMove.start();
            touchAt(window, 1000 + ulong(time), QEventPoint::Updated, at);
            if (!waited)
                sinceServed.start();
            const int next = i < moves ? (i + 1) * every : lift;
            if (served(next) > served(time) && served(next) == next)
                QVERIFY(frame());
        }
        if (turns && sinceMove.elapsed() > 40)
            continue;
        SKIP_IF_ACTIVATION_LOST(scene);
        QVERIFY(!scene.root()->property("pages").value<TabPages *>()->isDragging());
        for (int i = 0; i < 60; ++i)
            scene.step(16);
        QCOMPARE(scene.root()->property("index").toInt(), turns ? 2 : 1);
        return;
    }
    QSKIP("The machine is too busy for a lift within 40 ms.");
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_TabBarViewHeldUp>(argc, argv);
}

#include "tst_tabbarviewheldup.moc"
