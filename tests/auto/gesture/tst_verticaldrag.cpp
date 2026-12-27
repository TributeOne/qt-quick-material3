// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include "gesture/pointervelocity.h"

#include <QtGui/QPointingDevice>
#include <QtGui/QWheelEvent>
#include <QtTest/QSignalSpy>

using Material3::ReleaseVelocity;

// VerticalDrag's velocity of a release with Jetpack Compose's tracker (tracker:
// ReleaseVelocity.Compose), as Compose's drag feeds it: the press, and then the events from
// the one on with which the drag begins; what the pointer did between the two never reaches
// the tracker (compose foundation 1.12.0: gestures/Draggable.kt:970-971, 1102-1110, 1132-1150).
// The numbers expected were computed outside of this project's code, by the transliteration
// of the Kotlin tracker that tst_composevelocity.cpp names, from the samples Compose feeds.
class tst_VerticalDrag : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void movesBeforeTheDragAreNotFed_data();
    void movesBeforeTheDragAreNotFed();
    void pressThatBecomesNoDragHasNoVelocity();
    void androidsTrackerHasEveryMove();
    void fluttersTracker_data();
    void fluttersTracker();
    void noVelocityOfAnEarlierReleaseAfterATouchpadPan();
};

static QByteArray scene(const QByteArray &properties)
{
    return "Item { width: 200; height: 400\n"
           "VerticalDrag { objectName: \"drag\"; watching: true\n"
            + properties + " } }";
}

struct Sample
{
    int delay;
    int x;
    int y;
};
using Samples = QList<Sample>;

// A press at (100, 100) and the moves, each after its delay; the lift at the last place
// after liftDelay
static void play(QWindow *window, const Samples &moves, int liftDelay)
{
    QTest::mousePress(window, Qt::LeftButton, Qt::NoModifier, QPoint(100, 100));
    QPoint last(100, 100);
    for (const Sample &move : moves) {
        last = QPoint(move.x, move.y);
        QTest::mouseMove(window, last, move.delay);
    }
    QTest::mouseRelease(window, Qt::LeftButton, Qt::NoModifier, last, liftDelay);
}

// The first window of the program is not the active one at once
void tst_VerticalDrag::initTestCase()
{
    SteppedScene stepped(scene(""));
    QVERIFY(stepped.isValid());
    QTRY_COMPARE(QGuiApplication::applicationState(), Qt::ApplicationActive);
}

void tst_VerticalDrag::movesBeforeTheDragAreNotFed_data()
{
    QTest::addColumn<Samples>("moves");
    QTest::addColumn<float>("expected");
    // Sideways first, by a little, which begins no drag up and down, then downwards. (Qt's
    // handler begins a drag along one axis only when the way goes mostly along it.) Fed: the
    // press at (0, 100) and (40, 110), (48, 125), (56, 145). With the four moves at 100
    // between them the fit would give 2313.99194.
    QTest::newRow("sideways, then a flick")
            << Samples { { 8, 101, 100 }, { 8, 102, 100 }, { 8, 103, 100 }, { 8, 104, 100 },
                         { 8, 104, 110 }, { 8, 104, 125 }, { 8, 104, 145 } }
            << 2744.448f;
    // the same and two moves more; with all of them 3759.4707
    QTest::newRow("sideways, then a longer flick")
            << Samples { { 8, 101, 100 }, { 8, 102, 100 }, { 8, 103, 100 }, { 8, 104, 100 },
                         { 8, 104, 110 }, { 8, 104, 125 }, { 8, 104, 145 }, { 8, 104, 170 },
                         { 8, 104, 200 } }
            << 3965.41406f;
    // 100 ms sideways: the press is older than the horizon when the pointer lifts, and three
    // samples are left. With the moves at the press's height 1591.65344.
    QTest::newRow("a long wait sideways, then a flick")
            << Samples { { 20, 101, 100 }, { 20, 102, 100 }, { 20, 103, 100 }, { 20, 104, 100 },
                         { 20, 104, 112 }, { 8, 104, 130 },  { 8, 104, 154 } }
            << 3375.00342f;
    // a drag from the first move on: every event is fed, 10 every 10 ms
    QTest::newRow("downwards at once")
            << Samples { { 10, 100, 110 }, { 10, 100, 120 }, { 10, 100, 130 }, { 10, 100, 140 },
                         { 10, 100, 150 }, { 10, 100, 160 } }
            << 999.998352f;
}

void tst_VerticalDrag::movesBeforeTheDragAreNotFed()
{
    QFETCH(Samples, moves);
    QFETCH(float, expected);
    SteppedScene stepped(scene("tracker: ReleaseVelocity.Compose"));
    QVERIFY(stepped.isValid());
    QQuickItem *drag = stepped.find(QStringLiteral("drag"));
    QVERIFY(drag);
    const QSignalSpy ended(drag, SIGNAL(ended(double)));
    play(stepped.root()->window(), moves, 0);
    SKIP_IF_ACTIVATION_LOST(stepped);
    QCOMPARE(ended.size(), 1);
    const double velocity = drag->property("trackedVelocity").toDouble();
    QVERIFY2(float(velocity) == expected, qPrintable(QString::number(velocity, 'g', 10)));
}

// Compose's tracker is fed when a drag begins: a press that is lifted without one has none
void tst_VerticalDrag::pressThatBecomesNoDragHasNoVelocity()
{
    SteppedScene stepped(scene("tracker: ReleaseVelocity.Compose"));
    QVERIFY(stepped.isValid());
    QQuickItem *drag = stepped.find(QStringLiteral("drag"));
    QVERIFY(drag);
    play(stepped.root()->window(),
         { { 8, 101, 100 }, { 8, 125, 100 }, { 8, 145, 100 }, { 8, 170, 100 } }, 0);
    SKIP_IF_ACTIVATION_LOST(stepped);
    QCOMPARE(drag->property("trackedVelocity").toDouble(), 0.0);
}

// Android's tracker, of the side sheet and the sheet that scrolls, is fed every move of the
// press as before (pointervelocity.h)
void tst_VerticalDrag::androidsTrackerHasEveryMove()
{
    SteppedScene stepped(scene(""));
    QVERIFY(stepped.isValid());
    QQuickItem *drag = stepped.find(QStringLiteral("drag"));
    QVERIFY(drag);
    const Samples moves { { 8, 101, 100 }, { 8, 102, 100 }, { 8, 103, 100 }, { 8, 104, 100 },
                          { 8, 104, 110 }, { 8, 104, 125 }, { 8, 104, 145 } };
    play(stepped.root()->window(), moves, 0);
    SKIP_IF_ACTIVATION_LOST(stepped);
    Material3::PointerVelocity tracker;
    tracker.press(0, 100.0);
    qint64 time = 0;
    for (const Sample &move : moves)
        tracker.move(time += move.delay, move.y);
    QCOMPARE(drag->property("trackedVelocity").toDouble(), tracker.release(time));
    QVERIFY(tracker.release(time) > 1000.0);
}

void tst_VerticalDrag::fluttersTracker_data()
{
    QTest::addColumn<Samples>("moves");
    QTest::addColumn<int>("liftDelay");
    QTest::addColumn<float>("expected");
    // Every move from the press on is fed (flutter: gestures/monodrag.dart:656-666), also
    // those before the drag: the numbers that Compose's feeding does not give
    QTest::newRow("sideways, then a flick")
            << Samples { { 8, 101, 100 }, { 8, 102, 100 }, { 8, 103, 100 }, { 8, 104, 100 },
                         { 8, 104, 110 }, { 8, 104, 125 }, { 8, 104, 145 } }
            << 0 << 2313.99194f;
    QTest::newRow("a long wait sideways, then a flick")
            << Samples { { 20, 101, 100 }, { 20, 102, 100 }, { 20, 103, 100 }, { 20, 104, 100 },
                         { 20, 104, 112 }, { 8, 104, 130 },  { 8, 104, 154 } }
            << 0 << 1591.65344f;
    QTest::newRow("800 a second")
            << Samples { { 10, 100, 108 }, { 10, 100, 116 }, { 10, 100, 124 }, { 10, 100, 132 },
                         { 10, 100, 140 }, { 10, 100, 148 }, { 10, 100, 156 }, { 10, 100, 164 } }
            << 0 << 799.991455f;
    // fewer than three samples (flutter: gestures/velocity_tracker.dart:147, 220)
    QTest::newRow("two samples") << Samples { { 10, 100, 130 } } << 0 << 0.0f;
    // no fling: not faster than 50 a second, 40 here (flutter: gestures/monodrag.dart:942-947,
    // gestures/constants.dart:90)
    QTest::newRow("slower than a fling")
            << Samples { { 25, 100, 101 }, { 25, 100, 102 }, { 25, 100, 103 }, { 25, 100, 104 } }
            << 0 << 0.0f;
    // no fling: no further than the hit slop of a mouse, 1, within the samples that count
    // (gestures/constants.dart:103); 100 a second
    QTest::newRow("no further than the slop")
            << Samples { { 5, 100, 100 }, { 5, 100, 101 } } << 0 << 0.0f;
    // at most 8000 a second (gestures/constants.dart:95, monodrag.dart:954-955); 9000 here
    QTest::newRow("faster than the fastest fling")
            << Samples { { 10, 100, 190 }, { 10, 100, 280 }, { 10, 100, 370 } } << 0 << 8000.0f;
    // a rest of more than 40 ms before the lift (velocity_tracker.dart:173-180)
    QTest::newRow("a rest before the lift")
            << Samples { { 10, 100, 108 }, { 10, 100, 116 }, { 10, 100, 124 }, { 10, 100, 132 } }
            << 41 << 0.0f;
}

// tracker: ReleaseVelocity.Flutter, the velocity of a drag's end as the source's drag
// recognizer tells it: its tracker (flutter: gestures/velocity_tracker.dart), which is the
// fit of Compose's in doubles, fed every event of the press, and none for what it does not
// count as a fling. The numbers expected are those of the same fit in single precision,
// which the estimator of this part computes in (composevelocity.h); the source's own, from a
// probe with its solver, differ in the sixth digit (2313.98810, 1591.65121, 800.000000).
void tst_VerticalDrag::fluttersTracker()
{
    QFETCH(Samples, moves);
    QFETCH(int, liftDelay);
    QFETCH(float, expected);
    SteppedScene stepped(scene("tracker: ReleaseVelocity.Flutter"));
    QVERIFY(stepped.isValid());
    QQuickItem *drag = stepped.find(QStringLiteral("drag"));
    QVERIFY(drag);
    play(stepped.root()->window(), moves, liftDelay);
    SKIP_IF_ACTIVATION_LOST(stepped);
    const double velocity = drag->property("trackedVelocity").toDouble();
    QVERIFY2(float(velocity) == expected, qPrintable(QString::number(velocity, 'g', 10)));
}

// Two fingers on a touchpad are no press that the tracker follows: after such a pan the
// velocity is not that of a release before it
void tst_VerticalDrag::noVelocityOfAnEarlierReleaseAfterATouchpadPan()
{
    SteppedScene stepped(scene("tracker: ReleaseVelocity.Compose; touchpad: true"));
    QVERIFY(stepped.isValid());
    QQuickItem *drag = stepped.find(QStringLiteral("drag"));
    QVERIFY(drag);
    QWindow *window = stepped.root()->window();
    play(window, { { 10, 100, 110 }, { 10, 100, 120 }, { 10, 100, 130 }, { 10, 100, 140 } }, 0);
    SKIP_IF_ACTIVATION_LOST(stepped);
    QVERIFY(drag->property("trackedVelocity").toDouble() > 500.0);

    static const QPointingDevice touchpad(
            QStringLiteral("test touchpad"), 4711, QInputDevice::DeviceType::TouchPad,
            QPointingDevice::PointerType::Finger,
            QInputDevice::Capability::Position | QInputDevice::Capability::PixelScroll, 2, 1);
    const QSignalSpy started(drag, SIGNAL(started()));
    const QSignalSpy ended(drag, SIGNAL(ended(double)));
    const auto wheel = [window](int dy, Qt::ScrollPhase phase, quint64 time) {
        const QPointF position(100, 100);
        QWheelEvent event(position, window->mapToGlobal(position), QPoint(0, dy),
                          QPoint(0, dy * 2), Qt::NoButton, Qt::NoModifier, phase, false,
                          Qt::MouseEventSynthesizedBySystem, &touchpad);
        event.setTimestamp(time);
        QCoreApplication::sendEvent(window, &event);
    };
    wheel(0, Qt::ScrollBegin, 5000);
    for (int i = 1; i <= 5; ++i)
        wheel(10, Qt::ScrollUpdate, 5000 + 10 * i);
    QCOMPARE(started.size(), 1);
    QCOMPARE(drag->property("trackedVelocity").toDouble(), 0.0);
    wheel(0, Qt::ScrollEnd, 5060);
    QCOMPARE(ended.size(), 1);
    QCOMPARE(drag->property("trackedVelocity").toDouble(), 0.0);
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_VerticalDrag>(argc, argv);
}

#include "tst_verticaldrag.moc"
