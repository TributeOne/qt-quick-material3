// SPDX-License-Identifier: BSD-3-Clause
#include "gesture/touchpadpan.h"

#include <QtQuick/QQuickWindow>
#include <QtTest/QSignalSpy>
#include <QtTest/QTest>
#include <QtGui/QPointingDevice>
#include <QtGui/QWheelEvent>

using Material3::TouchpadPan;

// TouchpadPan: two fingers on a touchpad as the vertical drag of the source's recognizers
// sees them (flutter 3.47.9: gestures/monodrag.dart:441-448, 654-727, 875-899, with the slop
// of gestures/events.dart:2552-2563), from Qt's wheel events with a scroll phase. The events
// are made here with their phases and times, in the three orders in which Qt's macOS plugin
// sends them (gesture/touchpadpan.h), and marked as that plugin marks the events of a
// touchpad, Qt::MouseEventSynthesizedBySystem:
// - fingers that lift at rest: begin, updates, end;
// - fingers that lift in the move: begin, updates, the first event of the system's momentum
//   as one more update, momentum events, and the end only when the momentum has died out;
// - the same when the plugin does not see the momentum coming: begin, updates, end, and then
//   the momentum as a begin with a delta, momentum events and an end.
//
// The window is 200 x 400. Under the pan, which fills it unless a test says otherwise, lies an
// item that takes every wheel event that comes to it and keeps its phase.
class WheelCatcher : public QQuickItem
{
    Q_OBJECT

public:
    using QQuickItem::QQuickItem;

    QList<Qt::ScrollPhase> phases;

protected:
    void wheelEvent(QWheelEvent *event) override
    {
        phases.append(event->phase());
        event->accept();
    }
};

class tst_TouchpadPan : public QObject
{
    Q_OBJECT

private slots:
    void init();
    void cleanup();
    void mouseWheelIsNotTaken();
    void beginIsAPress();
    void dragsAfterTheSlop();
    void slopCountsBothWays();
    void endBeforeTheSlopReleases();
    void velocityOfTheEnd();
    void noVelocityAfterARest();
    void liftInTheMoveEndsAtTheMomentum();
    void liftInTheMoveBeforeTheSlop();
    void momentumBeginsNoDrag();
    void momentumAfterAnEnd();
    void panAfterAnEnd();
    void restingFingersAfterAnEnd();
    void momentumOfAnotherIsNotTaken();
    void blockedAtTheBegin();
    void updateWithoutBegin();
    void disabledTakesNothing();
    void panStaysWhenTheItemLeavesTheCursor();
    void momentumAfterAnEndAwayFromTheItem();
    void panElsewhereAfterAnEnd();
    void hiddenWithinAPan_data();
    void hiddenWithinAPan();
    void disabledBeforeTheSlop();
    void windowLostWithinAPan();
    void destroyedWithinAPan();

private:
    bool wheel(int dy, Qt::ScrollPhase phase, quint64 time, qreal y = 300);
    void dragUpward();

    std::unique_ptr<QQuickWindow> m_window;
    WheelCatcher *m_below = nullptr;
    QQuickItem *m_holder = nullptr;
    TouchpadPan *m_pan = nullptr;
};

static const QPointingDevice *touchpad()
{
    static const QPointingDevice device(QStringLiteral("test touchpad"), 4711,
                                        QInputDevice::DeviceType::TouchPad,
                                        QPointingDevice::PointerType::Finger,
                                        QInputDevice::Capability::Position
                                                | QInputDevice::Capability::PixelScroll,
                                        2, 1);
    return &device;
}

void tst_TouchpadPan::init()
{
    m_window = std::make_unique<QQuickWindow>();
    m_window->resize(200, 400);
    m_below = new WheelCatcher(m_window->contentItem());
    m_below->setSize(QSizeF(200, 400));
    m_holder = new QQuickItem(m_window->contentItem());
    m_holder->setSize(QSizeF(200, 400));
    m_pan = new TouchpadPan(m_holder);
    m_pan->setSize(QSizeF(200, 400));
    m_window->show();
    QVERIFY(QTest::qWaitForWindowExposed(m_window.get()));
}

void tst_TouchpadPan::cleanup()
{
    m_window.reset();
}

// A wheel event at (100, y) of the window; whether it was accepted
bool tst_TouchpadPan::wheel(int dy, Qt::ScrollPhase phase, quint64 time, qreal y)
{
    const QPointF position(100, y);
    QWheelEvent event(position, m_window->mapToGlobal(position), QPoint(0, dy), QPoint(0, dy * 2),
                      Qt::NoButton, Qt::NoModifier, phase, false,
                      Qt::MouseEventSynthesizedBySystem, touchpad());
    event.setTimestamp(time);
    event.ignore();
    QCoreApplication::sendEvent(m_window.get(), &event);
    return event.isAccepted();
}

// Fingers that come down at 1000 and go 80 px upward until 1080, 10 px every 10 ms
void tst_TouchpadPan::dragUpward()
{
    wheel(0, Qt::ScrollBegin, 1000);
    for (int i = 1; i <= 8; ++i)
        wheel(-10, Qt::ScrollUpdate, 1000 + 10 * i);
}

// A mouse wheel has no phase: in the source it is a pointer signal and no drag (flutter
// 3.47.9: widgets/scrollable.dart:954-965)
void tst_TouchpadPan::mouseWheelIsNotTaken()
{
    QSignalSpy pressed(m_pan, &TouchpadPan::pressed);
    QSignalSpy moved(m_pan, &TouchpadPan::moved);
    wheel(-120, Qt::NoScrollPhase, 1000);
    wheel(-120, Qt::NoScrollPhase, 1010);
    QCOMPARE(m_below->phases.size(), 2);
    QCOMPARE(pressed.count(), 0);
    QCOMPARE(moved.count(), 0);
}

// PointerPanZoomStart is a pointer coming down (gestures/monodrag.dart:441-448, 786-794)
void tst_TouchpadPan::beginIsAPress()
{
    QSignalSpy pressed(m_pan, &TouchpadPan::pressed);
    QVERIFY(wheel(0, Qt::ScrollBegin, 1000));
    QCOMPARE(pressed.count(), 1);
    QCOMPARE(pressed.first().at(0).toReal(), 100.0);
    QCOMPARE(pressed.first().at(1).toReal(), 300.0);
    // a second begin of one gesture is none (flutter 3.47.9: engine/src/flutter/
    // shell/platform/darwin/macos/framework/Source/FlutterViewController.mm:648-658)
    QVERIFY(wheel(0, Qt::ScrollBegin, 1005));
    QCOMPARE(pressed.count(), 1);
    QVERIFY(m_below->phases.isEmpty());
}

// The drag begins beyond kTouchSlop, 18 px, which is the slop of a trackpad too
// (gestures/events.dart:2552-2563), and the way up to there is not counted
// (gestures/monodrag.dart:797-812)
void tst_TouchpadPan::dragsAfterTheSlop()
{
    QSignalSpy started(m_pan, &TouchpadPan::started);
    QSignalSpy moved(m_pan, &TouchpadPan::moved);
    wheel(0, Qt::ScrollBegin, 1000);
    QVERIFY(wheel(-10, Qt::ScrollUpdate, 1010));
    QVERIFY(wheel(-8, Qt::ScrollUpdate, 1020));
    QCOMPARE(started.count(), 0); // 18 is not beyond 18
    QVERIFY(wheel(-5, Qt::ScrollUpdate, 1030));
    QCOMPARE(started.count(), 1);
    QCOMPARE(moved.count(), 0);
    QVERIFY(wheel(-7, Qt::ScrollUpdate, 1040));
    QVERIFY(wheel(4, Qt::ScrollUpdate, 1050));
    QCOMPARE(started.count(), 1);
    QCOMPARE(moved.count(), 2);
    // the pixel delta is the way of the fingers, downward positive, as the source's pan
    // (FlutterViewController.mm:716-726)
    QCOMPARE(moved.at(0).at(0).toReal(), -7.0);
    QCOMPARE(moved.at(1).at(0).toReal(), 4.0);
    QVERIFY(m_below->phases.isEmpty());
}

// The way to the slop is a sum with its signs (gestures/monodrag.dart:697-703)
void tst_TouchpadPan::slopCountsBothWays()
{
    QSignalSpy started(m_pan, &TouchpadPan::started);
    wheel(0, Qt::ScrollBegin, 1000);
    wheel(-15, Qt::ScrollUpdate, 1010);
    wheel(15, Qt::ScrollUpdate, 1020);
    wheel(15, Qt::ScrollUpdate, 1030);
    QCOMPARE(started.count(), 0);
    wheel(4, Qt::ScrollUpdate, 1040);
    QCOMPARE(started.count(), 1);
}

// Fingers that lift at rest before the pan drags: a press given up
// (gestures/monodrag.dart:753-770)
void tst_TouchpadPan::endBeforeTheSlopReleases()
{
    QSignalSpy released(m_pan, &TouchpadPan::released);
    QSignalSpy ended(m_pan, &TouchpadPan::ended);
    wheel(0, Qt::ScrollBegin, 1000);
    wheel(-10, Qt::ScrollUpdate, 1010);
    QVERIFY(wheel(0, Qt::ScrollEnd, 1020));
    QCOMPARE(released.count(), 1);
    QCOMPARE(ended.count(), 0);
}

// The velocity of the end is that of the pan over the times of its events
// (gestures/monodrag.dart:656-667, 875-899): 10 px every 10 ms upward are -1000 px/s
void tst_TouchpadPan::velocityOfTheEnd()
{
    QSignalSpy released(m_pan, &TouchpadPan::released);
    QSignalSpy ended(m_pan, &TouchpadPan::ended);
    dragUpward();
    QVERIFY(wheel(0, Qt::ScrollEnd, 1085));
    QCOMPARE(released.count(), 0);
    QCOMPARE(ended.count(), 1);
    QVERIFY(qAbs(ended.first().at(0).toReal() + 1000.0) < 1e-6);
}

// Fingers that rest for more than 40 ms before they lift have no velocity
// (gestures/velocity_tracker.dart:142)
void tst_TouchpadPan::noVelocityAfterARest()
{
    QSignalSpy ended(m_pan, &TouchpadPan::ended);
    dragUpward();
    wheel(0, Qt::ScrollEnd, 1130);
    QCOMPARE(ended.count(), 1);
    QCOMPARE(ended.first().at(0).toReal(), 0.0);
}

// Fingers that lift in the move: Qt drops the end, sends the momentum's first event as an
// update and the end only after the momentum. The drag ends with the first momentum event,
// with the velocity of the fingers' moves, and the momentum moves nothing and goes no
// further (FlutterViewController.mm:617-625).
void tst_TouchpadPan::liftInTheMoveEndsAtTheMomentum()
{
    QSignalSpy moved(m_pan, &TouchpadPan::moved);
    QSignalSpy ended(m_pan, &TouchpadPan::ended);
    QSignalSpy released(m_pan, &TouchpadPan::released);
    QSignalSpy pressed(m_pan, &TouchpadPan::pressed);
    dragUpward();
    QCOMPARE(moved.count(), 6);
    // the momentum's first event, which nothing tells from a move of the fingers
    QVERIFY(wheel(-30, Qt::ScrollUpdate, 1088));
    QCOMPARE(ended.count(), 0);
    QVERIFY(wheel(-28, Qt::ScrollMomentum, 1096));
    QCOMPARE(ended.count(), 1);
    // of the eight moves of the fingers, not of the momentum's 30 px in 8 ms
    QVERIFY2(qAbs(ended.first().at(0).toReal() + 1000.0) < 1e-6,
             qPrintable(QString::number(ended.first().at(0).toReal())));
    const int movedAtTheLift = moved.count();
    for (int i = 1; i <= 20; ++i)
        QVERIFY(wheel(-20, Qt::ScrollMomentum, 1096 + 8 * i));
    // seconds later
    QVERIFY(wheel(0, Qt::ScrollEnd, 2500));
    QCOMPARE(moved.count(), movedAtTheLift);
    QCOMPARE(ended.count(), 1);
    QCOMPARE(released.count(), 0);
    QCOMPARE(pressed.count(), 1);
    QVERIFY(m_below->phases.isEmpty());
    // what comes then is nobody's
    wheel(-120, Qt::NoScrollPhase, 3000);
    wheel(-8, Qt::ScrollMomentum, 3010);
    QCOMPARE(m_below->phases.size(), 2);
}

// The same before the pan drags: a press given up, at the lift
void tst_TouchpadPan::liftInTheMoveBeforeTheSlop()
{
    QSignalSpy started(m_pan, &TouchpadPan::started);
    QSignalSpy released(m_pan, &TouchpadPan::released);
    QSignalSpy ended(m_pan, &TouchpadPan::ended);
    wheel(0, Qt::ScrollBegin, 1000);
    wheel(-6, Qt::ScrollUpdate, 1010);
    wheel(-6, Qt::ScrollUpdate, 1018);
    QCOMPARE(released.count(), 0);
    QVERIFY(wheel(-5, Qt::ScrollMomentum, 1026));
    QCOMPARE(released.count(), 1);
    QVERIFY(wheel(-4, Qt::ScrollMomentum, 1034));
    QVERIFY(wheel(0, Qt::ScrollEnd, 1500));
    QCOMPARE(released.count(), 1);
    QCOMPARE(started.count(), 0);
    QCOMPARE(ended.count(), 0);
}

// A drag that only the momentum's first event began is none of the fingers: it ends
// without a velocity
void tst_TouchpadPan::momentumBeginsNoDrag()
{
    QSignalSpy moved(m_pan, &TouchpadPan::moved);
    QSignalSpy ended(m_pan, &TouchpadPan::ended);
    wheel(0, Qt::ScrollBegin, 1000);
    wheel(-10, Qt::ScrollUpdate, 1010);
    wheel(-12, Qt::ScrollUpdate, 1018);
    wheel(-11, Qt::ScrollMomentum, 1026);
    QCOMPARE(ended.count(), 1);
    QCOMPARE(ended.first().at(0).toReal(), 0.0);
    QCOMPARE(moved.count(), 0);
}

// Fingers that lift in the move while Qt does not see the momentum coming: the end comes at
// the lift, and the momentum then begins anew, with a delta. It is no press and moves
// nothing.
void tst_TouchpadPan::momentumAfterAnEnd()
{
    QSignalSpy pressed(m_pan, &TouchpadPan::pressed);
    QSignalSpy moved(m_pan, &TouchpadPan::moved);
    QSignalSpy started(m_pan, &TouchpadPan::started);
    QSignalSpy ended(m_pan, &TouchpadPan::ended);
    QSignalSpy released(m_pan, &TouchpadPan::released);
    dragUpward();
    wheel(0, Qt::ScrollEnd, 1085);
    QCOMPARE(ended.count(), 1);
    QVERIFY(qAbs(ended.first().at(0).toReal() + 1000.0) < 1e-6);
    const int movedAtTheLift = moved.count();
    QVERIFY(wheel(-30, Qt::ScrollBegin, 1088));
    for (int i = 1; i <= 20; ++i)
        QVERIFY(wheel(-20, Qt::ScrollMomentum, 1088 + 8 * i));
    QVERIFY(wheel(0, Qt::ScrollEnd, 2500));
    QCOMPARE(pressed.count(), 1);
    QCOMPARE(started.count(), 1);
    QCOMPARE(moved.count(), movedAtTheLift);
    QCOMPARE(ended.count(), 1);
    QCOMPARE(released.count(), 0);
    QVERIFY(m_below->phases.isEmpty());
    // the next pan is one again
    QVERIFY(wheel(0, Qt::ScrollBegin, 3000));
    QCOMPARE(pressed.count(), 2);
}

// Fingers that come down in the move begin with a delta as well. What follows tells them
// from a momentum: an update. They are a press then, where they came down.
void tst_TouchpadPan::panAfterAnEnd()
{
    QSignalSpy pressed(m_pan, &TouchpadPan::pressed);
    QSignalSpy started(m_pan, &TouchpadPan::started);
    QSignalSpy moved(m_pan, &TouchpadPan::moved);
    dragUpward();
    wheel(0, Qt::ScrollEnd, 1200);
    moved.clear();
    QVERIFY(wheel(-5, Qt::ScrollBegin, 3000, 250));
    QCOMPARE(pressed.count(), 1);
    QVERIFY(wheel(-10, Qt::ScrollUpdate, 3010, 250));
    QCOMPARE(pressed.count(), 2);
    QCOMPARE(pressed.last().at(1).toReal(), 250.0);
    // the delta of a begin is dropped: 10 + 10 are beyond the slop
    QCOMPARE(started.count(), 1);
    QVERIFY(wheel(-10, Qt::ScrollUpdate, 3020, 250));
    QCOMPARE(started.count(), 2);
    QVERIFY(wheel(-10, Qt::ScrollUpdate, 3030, 250));
    QCOMPARE(moved.count(), 1);
    QVERIFY(m_below->phases.isEmpty());
}

// Fingers that come down at rest begin without a delta: a press at once
void tst_TouchpadPan::restingFingersAfterAnEnd()
{
    QSignalSpy pressed(m_pan, &TouchpadPan::pressed);
    dragUpward();
    wheel(0, Qt::ScrollEnd, 1085);
    QVERIFY(wheel(0, Qt::ScrollBegin, 1500));
    QCOMPARE(pressed.count(), 2);
}

void tst_TouchpadPan::momentumOfAnotherIsNotTaken()
{
    wheel(-9, Qt::ScrollMomentum, 1000);
    QCOMPARE(m_below->phases.size(), 1);
}

// Whoever uses the pan says at its press that it is not to drag: the whole pan goes on to
// what lies below, with its momentum
void tst_TouchpadPan::blockedAtTheBegin()
{
    QSignalSpy started(m_pan, &TouchpadPan::started);
    QSignalSpy released(m_pan, &TouchpadPan::released);
    QSignalSpy ended(m_pan, &TouchpadPan::ended);
    connect(m_pan, &TouchpadPan::pressed, m_pan, [this] { m_pan->setBlocked(true); });
    wheel(0, Qt::ScrollBegin, 1000);
    wheel(-30, Qt::ScrollUpdate, 1010);
    wheel(-30, Qt::ScrollUpdate, 1020);
    wheel(-30, Qt::ScrollUpdate, 1028);
    wheel(-9, Qt::ScrollMomentum, 1036);
    wheel(0, Qt::ScrollEnd, 1500);
    QCOMPARE(m_below->phases,
             QList<Qt::ScrollPhase>({ Qt::ScrollBegin, Qt::ScrollUpdate, Qt::ScrollUpdate,
                                      Qt::ScrollUpdate, Qt::ScrollMomentum, Qt::ScrollEnd }));
    QCOMPARE(started.count(), 0);
    QCOMPARE(ended.count(), 0);
    // the press that was told is given up
    QCOMPARE(released.count(), 1);
}

// A pan whose begin went to something else is none
void tst_TouchpadPan::updateWithoutBegin()
{
    QSignalSpy started(m_pan, &TouchpadPan::started);
    wheel(-30, Qt::ScrollUpdate, 1010);
    wheel(-30, Qt::ScrollUpdate, 1020);
    wheel(0, Qt::ScrollEnd, 1030);
    QCOMPARE(m_below->phases.size(), 3);
    QCOMPARE(started.count(), 0);
}

void tst_TouchpadPan::disabledTakesNothing()
{
    QSignalSpy pressed(m_pan, &TouchpadPan::pressed);
    m_pan->setEnabled(false);
    wheel(0, Qt::ScrollBegin, 1000);
    wheel(-30, Qt::ScrollUpdate, 1010);
    QCOMPARE(m_below->phases.size(), 2);
    QCOMPARE(pressed.count(), 0);
}

// Qt sends a wheel event to what lies under the cursor, and the cursor stands still while
// what the pan moves goes away under it. The pan stays this item's until it ends, with its
// momentum, wherever the item is.
void tst_TouchpadPan::panStaysWhenTheItemLeavesTheCursor()
{
    QSignalSpy pressed(m_pan, &TouchpadPan::pressed);
    QSignalSpy moved(m_pan, &TouchpadPan::moved);
    QSignalSpy ended(m_pan, &TouchpadPan::ended);
    m_pan->setY(200);
    m_pan->setHeight(200);
    wheel(0, Qt::ScrollBegin, 1000);
    wheel(10, Qt::ScrollUpdate, 1010);
    wheel(10, Qt::ScrollUpdate, 1020);
    // the item is now below the cursor, which is at 300
    m_pan->setY(350);
    m_pan->setHeight(50);
    for (int i = 3; i <= 8; ++i)
        QVERIFY(wheel(10, Qt::ScrollUpdate, 1000 + 10 * i));
    QCOMPARE(moved.count(), 6);
    QVERIFY(wheel(10, Qt::ScrollUpdate, 1088));
    QVERIFY(wheel(9, Qt::ScrollMomentum, 1096));
    QCOMPARE(ended.count(), 1);
    QVERIFY(qAbs(ended.first().at(0).toReal() - 1000.0) < 1e-6);
    QVERIFY(wheel(8, Qt::ScrollMomentum, 1104));
    QVERIFY(wheel(0, Qt::ScrollEnd, 1500));
    QVERIFY(m_below->phases.isEmpty());
    // the next pan there is of what lies there
    wheel(0, Qt::ScrollBegin, 2000);
    wheel(10, Qt::ScrollUpdate, 2010);
    wheel(0, Qt::ScrollEnd, 2100);
    QCOMPARE(m_below->phases,
             QList<Qt::ScrollPhase>({ Qt::ScrollBegin, Qt::ScrollUpdate, Qt::ScrollEnd }));
    QCOMPARE(pressed.count(), 1);
    // and one on the item is the item's
    QVERIFY(wheel(0, Qt::ScrollBegin, 3000, 380));
    QCOMPARE(pressed.count(), 2);
}

// The momentum that begins anew after the end belongs to the pan as well
void tst_TouchpadPan::momentumAfterAnEndAwayFromTheItem()
{
    QSignalSpy pressed(m_pan, &TouchpadPan::pressed);
    QSignalSpy ended(m_pan, &TouchpadPan::ended);
    dragUpward();
    m_pan->setY(350);
    m_pan->setHeight(50);
    QVERIFY(wheel(0, Qt::ScrollEnd, 1085));
    QCOMPARE(ended.count(), 1);
    QVERIFY(wheel(-30, Qt::ScrollBegin, 1088));
    QVERIFY(wheel(-20, Qt::ScrollMomentum, 1096));
    QVERIFY(wheel(0, Qt::ScrollEnd, 1500));
    QVERIFY(m_below->phases.isEmpty());
    QCOMPARE(pressed.count(), 1);
}

// A pan that begins with a delta elsewhere after the end is held back for one event, until
// it is known for one, and then goes where it belongs, whole and in its order
void tst_TouchpadPan::panElsewhereAfterAnEnd()
{
    QSignalSpy pressed(m_pan, &TouchpadPan::pressed);
    dragUpward();
    m_pan->setY(350);
    m_pan->setHeight(50);
    wheel(0, Qt::ScrollEnd, 1200);
    wheel(-5, Qt::ScrollBegin, 3000);
    QVERIFY(m_below->phases.isEmpty());
    wheel(-10, Qt::ScrollUpdate, 3010);
    QCOMPARE(m_below->phases, QList<Qt::ScrollPhase>({ Qt::ScrollBegin, Qt::ScrollUpdate }));
    wheel(-10, Qt::ScrollUpdate, 3020);
    wheel(0, Qt::ScrollEnd, 3100);
    QCOMPARE(m_below->phases.size(), 4);
    QCOMPARE(pressed.count(), 1);
}

void tst_TouchpadPan::hiddenWithinAPan_data()
{
    QTest::addColumn<bool>("parent");
    QTest::newRow("the item") << false;
    QTest::newRow("its parent") << true;
}

// A pan whose item is hidden ends as a drag that is canceled, without a velocity (flutter
// 3.47.9: widgets/scrollable.dart:895-909, widgets/scroll_activity.dart:444-447), and keeps
// nothing: the item takes the next pan as any
void tst_TouchpadPan::hiddenWithinAPan()
{
    QFETCH(bool, parent);
    QQuickItem *hidden = parent ? m_holder : m_pan;
    QSignalSpy pressed(m_pan, &TouchpadPan::pressed);
    QSignalSpy moved(m_pan, &TouchpadPan::moved);
    QSignalSpy ended(m_pan, &TouchpadPan::ended);
    QSignalSpy released(m_pan, &TouchpadPan::released);
    dragUpward();
    QCOMPARE(moved.count(), 6);
    hidden->setVisible(false);
    QCOMPARE(ended.count(), 1);
    QCOMPARE(ended.first().at(0).toReal(), 0.0);
    wheel(-10, Qt::ScrollUpdate, 1090);
    wheel(0, Qt::ScrollEnd, 1200);
    QCOMPARE(m_below->phases.size(), 2);
    QCOMPARE(moved.count(), 6);
    QCOMPARE(ended.count(), 1);
    QCOMPARE(released.count(), 0);
    hidden->setVisible(true);
    QVERIFY(wheel(0, Qt::ScrollBegin, 2000));
    QCOMPARE(pressed.count(), 2);
}

// One that is disabled before it drags is a press given up
void tst_TouchpadPan::disabledBeforeTheSlop()
{
    QSignalSpy pressed(m_pan, &TouchpadPan::pressed);
    QSignalSpy released(m_pan, &TouchpadPan::released);
    QSignalSpy ended(m_pan, &TouchpadPan::ended);
    wheel(0, Qt::ScrollBegin, 1000);
    wheel(-10, Qt::ScrollUpdate, 1010);
    m_holder->setEnabled(false);
    QCOMPARE(released.count(), 1);
    wheel(-30, Qt::ScrollUpdate, 1020);
    wheel(0, Qt::ScrollEnd, 1100);
    QCOMPARE(m_below->phases.size(), 2);
    QCOMPARE(released.count(), 1);
    QCOMPARE(ended.count(), 0);
    m_holder->setEnabled(true);
    QVERIFY(wheel(0, Qt::ScrollBegin, 2000));
    QCOMPARE(pressed.count(), 2);
}

void tst_TouchpadPan::windowLostWithinAPan()
{
    QSignalSpy pressed(m_pan, &TouchpadPan::pressed);
    QSignalSpy moved(m_pan, &TouchpadPan::moved);
    QSignalSpy ended(m_pan, &TouchpadPan::ended);
    dragUpward();
    m_pan->setParentItem(nullptr);
    QCOMPARE(ended.count(), 1);
    QCOMPARE(ended.first().at(0).toReal(), 0.0);
    wheel(-10, Qt::ScrollUpdate, 1090);
    wheel(0, Qt::ScrollEnd, 1200);
    QCOMPARE(m_below->phases.size(), 2);
    QCOMPARE(moved.count(), 6);
    m_pan->setParentItem(m_holder);
    QVERIFY(wheel(0, Qt::ScrollBegin, 2000));
    QCOMPARE(pressed.count(), 2);
}

void tst_TouchpadPan::destroyedWithinAPan()
{
    dragUpward();
    delete m_pan;
    m_pan = nullptr;
    wheel(-10, Qt::ScrollUpdate, 1090);
    wheel(0, Qt::ScrollEnd, 1200);
    QCOMPARE(m_below->phases.size(), 2);
}

QTEST_MAIN(tst_TouchpadPan)
#include "tst_touchpadpan.moc"
