// SPDX-License-Identifier: BSD-3-Clause
#include "timedtouch.h"

#include "gesture/pointervelocity.h"

#include <QtQuick/QQuickItem>
#include <QtQuick/QQuickWindow>
#include <QtTest/QTest>

#include <iterator>
#include <memory>
#include <utility>

using Material3::ReleaseVelocity;
using Material3::ScrollFling;

// Which finger's velocity ReleaseVelocity.ScrollView tells, and when: the arithmetic is
// tst_scrollfling's. The events have the times the test gives them, and go the platform's way.
class tst_ReleaseVelocityOfScrollViews : public QObject
{
    Q_OBJECT

private slots:
    void init();
    void cleanup();

    void swipe();
    void restIsTheProgramsClock();
    void timesAreTheEvents();
    void programStandsStill_data();
    void programStandsStill();
    void firstFingerLifts();
    void secondFingerLifts();
    void severalInOneEvent();
    void besideItInOneEvent();
    void releaseIsLost();
    void canceled();
    void pressedBesideIt();
    void hiddenAndDisabled();
    void scaledItem();
    void anotherWindow();
    void leavesItsWindow();
    void platformChanges();
    void newPressHasNone();
    void wayOfTheFinger();
    void wayOfAScrollView();
    void pen();
    void touchpad();
    void touchpadWithMomentum();
    void takesNothing();

private:
    void touch(ulong time, const QList<TimedFinger> &fingers, QQuickWindow *window = nullptr);
    void wheel(int dx, Qt::ScrollPhase phase, quint64 time);
    void swipeLeft(ulong from, QQuickWindow *window = nullptr);
    std::unique_ptr<QQuickWindow> open();

    static constexpr auto Pressed = QEventPoint::State::Pressed;
    static constexpr auto Updated = QEventPoint::State::Updated;
    static constexpr auto Released = QEventPoint::State::Released;
    static constexpr auto Stationary = QEventPoint::State::Stationary;

    std::unique_ptr<QQuickWindow> m_window;
    QQuickItem *m_item = nullptr;
    std::unique_ptr<ReleaseVelocity> m_release;
};

static bool near(double a, double b) { return std::abs(a - b) < 1e-6; }

std::unique_ptr<QQuickWindow> tst_ReleaseVelocityOfScrollViews::open()
{
    auto window = std::make_unique<QQuickWindow>();
    window->resize(400, 200);
    window->show();
    return QTest::qWaitForWindowExposed(window.get()) ? std::move(window) : nullptr;
}

void tst_ReleaseVelocityOfScrollViews::init()
{
    m_window = open();
    QVERIFY(m_window);
    m_item = new QQuickItem(m_window->contentItem());
    m_item->setSize(QSizeF(300, 200));
    m_release = std::make_unique<ReleaseVelocity>();
    m_release->setTracker(ReleaseVelocity::ScrollView);
    m_release->setItem(m_item);
}

void tst_ReleaseVelocityOfScrollViews::cleanup()
{
    m_release.reset();
    m_window.reset();
}

void tst_ReleaseVelocityOfScrollViews::touch(ulong time, const QList<TimedFinger> &fingers,
                                             QQuickWindow *window)
{
    touchAt(window ? window : m_window.get(), time, fingers);
}

void tst_ReleaseVelocityOfScrollViews::wheel(int dx, Qt::ScrollPhase phase, quint64 time)
{
    panAt(m_window.get(), time, phase, QPoint(dx, 0), QPointF(200, 100));
}

// 8 px to the left every 8 ms, six times: 1000 a second on every platform
void tst_ReleaseVelocityOfScrollViews::swipeLeft(ulong from, QQuickWindow *window)
{
    touch(from, { { Pressed, { 250, 100 } } }, window);
    for (int i = 1; i <= 6; ++i)
        touch(from + 8 * i, { { Updated, { 250.0 - 8 * i, 100 } } }, window);
}

// The program's own clock runs through these: a machine that stands still for 40 ms before the lift
// is a finger that rests, in the source as here, and the test begins anew
#define UNRESTED(steps)                                                                            \
    for (int attempt = 0;; ++attempt) {                                                            \
        QElapsedTimer clock;                                                                       \
        clock.start();                                                                             \
        steps;                                                                                     \
        if (clock.elapsed() <= 40)                                                                 \
            break;                                                                                 \
        if (attempt == 20)                                                                         \
            QSKIP("The machine is too busy for a lift within 40 ms.");                             \
    }

void tst_ReleaseVelocityOfScrollViews::swipe()
{
    UNRESTED(swipeLeft(1000); QCOMPARE(m_release->x(), 0.0);
             touch(1048, { { Released, { 202, 100 } } }))
    QVERIFY2(near(m_release->x(), -1000.0), qPrintable(QString::number(m_release->x(), 'g', 12)));
    QCOMPARE(m_release->y(), 0.0);
}

// The events say that the finger never rested, the clock says that it did
// (gestures/velocity_tracker.dart:181)
void tst_ReleaseVelocityOfScrollViews::restIsTheProgramsClock()
{
    swipeLeft(1000);
    QElapsedTimer clock;
    clock.start();
    while (clock.elapsed() <= 40) { }
    touch(1048, { { Released, { 202, 100 } } });
    QCOMPARE(m_release->x(), 0.0);
}

// and the other way round: the lift's own time is not asked, the moves' are
void tst_ReleaseVelocityOfScrollViews::timesAreTheEvents()
{
    UNRESTED(swipeLeft(1000); touch(1348, { { Released, { 202, 100 } } }))
    QVERIFY(near(m_release->x(), -1000.0));
    // half as fast by the times, as quickly sent
    UNRESTED(touch(3000, { { Pressed, { 250, 100 } } });
             for (int i = 1; i <= 6; ++i)
                     touch(3000 + 16 * i, { { Updated, { 250.0 - 8 * i, 100 } } });
             touch(3096, { { Released, { 202, 100 } } }))
    QVERIFY(near(m_release->x(), -500.0));
}

// The program stands still for 60 ms and hears all that came meanwhile in one go. Read from the
// source, by its own stopwatch too: only a hold-up between the last move and the lift takes the
// velocity.
void tst_ReleaseVelocityOfScrollViews::programStandsStill_data()
{
    QTest::addColumn<int>("before");
    QTest::addColumn<double>("expected");
    QTest::newRow("before the last moves") << 4 << -1000.0;
    QTest::newRow("before the last move") << 6 << -1000.0;
    QTest::newRow("in the middle") << 2 << -1000.0;
    QTest::newRow("before the lift") << 7 << 0.0;
}

void tst_ReleaseVelocityOfScrollViews::programStandsStill()
{
    QFETCH(int, before);
    QFETCH(double, expected);
    for (int attempt = 0; attempt < 20; ++attempt) {
        QElapsedTimer sinceMove;
        touch(1000, { { Pressed, { 250, 100 } } });
        for (int i = 1; i <= 7; ++i) {
            if (i == before) {
                QElapsedTimer still;
                still.start();
                while (still.elapsed() <= 60) { }
            }
            if (i == 7)
                break;
            sinceMove.start();
            touch(1000 + 8 * i, { { Updated, { 250.0 - 8 * i, 100 } } });
        }
        touch(1050, { { Released, { 202, 100 } } });
        if (expected != 0.0 && sinceMove.elapsed() > 40)
            continue;
        QVERIFY2(near(m_release->x(), expected),
                 qPrintable(QString::number(m_release->x(), 'g', 12)));
        return;
    }
    QSKIP("The machine is too busy for a lift within 40 ms.");
}

// Each finger has a tracker of its own (gestures/monodrag.dart:413, 875-899). The second one stands
// for 16 ms and then goes on at 500 a second. The running original lets its pages go with 500 on
// iOS and macOS, which look at the last moves, and with more on Android, whose curve through all
// the samples bends up there. It does so once, as the last finger lifts (:752-769); which lift ends
// a drag here is for those who ask.
// The numbers are a run's of the source, a sideways ListView with Flutter 3.47.9: a finger goes
// from 250 to 202 in 6 moves, one each 8 ms; the second one comes down at 48 ms, stands for 16
// ms, then goes 4 px each 8 ms to 104 ms, 6 moves, and lifts with the last one.
void tst_ReleaseVelocityOfScrollViews::firstFingerLifts()
{
    for (const auto &[platform, expected] : { std::pair(ScrollFling::Android, 599.5179063360775),
                                              std::pair(ScrollFling::IOS, 500.0),
                                              std::pair(ScrollFling::MacOS, 500.0) }) {
        m_release->setScrollPlatform(platform);
        double first = 0.0;
        UNRESTED(swipeLeft(1000);
                 touch(1048, { { Stationary, { 202, 100 } }, { Pressed, { 100, 50 }, 1 } });
                 touch(1056, { { Released, { 202, 100 } }, { Stationary, { 100, 50 }, 1 } });
                 first = m_release->x();
                 for (int i = 1; i <= 6; ++i)
                         touch(1056 + 8 * i, { { Updated, { 100.0 + 4 * i, 50 }, 1 } });
                 touch(1104, { { Released, { 124, 50 }, 1 } }))
        QVERIFY2(near(first, -1000.0), qPrintable(QString::number(first, 'g', 12)));
        QVERIFY2(near(m_release->x(), expected),
                 qPrintable(QString::number(m_release->x(), 'g', 12)));
    }
}

void tst_ReleaseVelocityOfScrollViews::secondFingerLifts()
{
    UNRESTED(touch(1000, { { Pressed, { 250, 100 } } });
             touch(1001, { { Stationary, { 250, 100 } }, { Pressed, { 100, 50 }, 1 } });
             for (int i = 1; i <= 6; ++i)
                     touch(1000 + 8 * i, { { Updated, { 250.0 - 8 * i, 100 } },
                                           { Updated, { 100.0 + 4 * i, 50 }, 1 } });
             touch(1048, { { Stationary, { 202, 100 } }, { Released, { 124, 50 }, 1 } });
             touch(1049, { { Released, { 202, 100 } } }))
    QVERIFY(near(m_release->x(), -1000.0));
}

// A Flickable goes by the first of the event's fingers
void tst_ReleaseVelocityOfScrollViews::severalInOneEvent()
{
    UNRESTED(touch(1000, { { Pressed, { 250, 100 } }, { Pressed, { 100, 50 }, 1 } });
             for (int i = 1; i <= 6; ++i)
                     touch(1000 + 8 * i, { { Updated, { 250.0 - 8 * i, 100 } },
                                           { Updated, { 100.0 + 4 * i, 50 }, 1 } });
             touch(1048, { { Released, { 202, 100 } }, { Released, { 124, 50 }, 1 } }))
    QVERIFY(near(m_release->x(), -1000.0));
}

// One that is not followed lifts with it, and is the first one the event names
void tst_ReleaseVelocityOfScrollViews::besideItInOneEvent()
{
    UNRESTED(touch(1000, { { Pressed, { 350, 100 } }, { Pressed, { 250, 100 }, 1 } });
             for (int i = 1; i <= 6; ++i)
                     touch(1000 + 8 * i, { { Stationary, { 350, 100 } },
                                           { Updated, { 250.0 - 8 * i, 100 }, 1 } });
             touch(1048, { { Released, { 350, 100 } }, { Released, { 202, 100 }, 1 } }))
    QVERIFY2(near(m_release->x(), -1000.0), qPrintable(QString::number(m_release->x(), 'g', 12)));
    QCOMPARE(m_release->liftedWay().began(), 3);
    QVERIFY(m_release->wasAlone());
}

// The release of a mouse that this window never hears of: its press is none beside a finger, and is
// over with the next move without a button
void tst_ReleaseVelocityOfScrollViews::releaseIsLost()
{
    const auto mouse = [this](QEvent::Type type, double x, Qt::MouseButtons buttons, ulong time) {
        const QPointF at(x, 100);
        QMouseEvent event(type, at, m_window->mapToGlobal(at),
                          type == QEvent::MouseMove ? Qt::NoButton : Qt::LeftButton, buttons,
                          Qt::NoModifier);
        event.setTimestamp(time);
        QCoreApplication::sendEvent(m_window.get(), &event);
    };
    mouse(QEvent::MouseButtonPress, 250, Qt::LeftButton, 1000);
    swipeLeft(2000);
    touch(2048, { { Released, { 202, 100 } } });
    QVERIFY(m_release->wasAlone());
    UNRESTED(mouse(QEvent::MouseButtonPress, 250, Qt::LeftButton, 3000);
             for (int i = 1; i <= 6; ++i)
                     mouse(QEvent::MouseMove, 250.0 - 8 * i, Qt::NoButton, 3000 + 8 * i);
             mouse(QEvent::MouseButtonRelease, 202, Qt::NoButton, 3048))
    QCOMPARE(m_release->x(), 0.0);
}

// As a lift (gestures/monodrag.dart:724-726), read from the source: a TabBarView whose finger was
// canceled goes on with its velocity
void tst_ReleaseVelocityOfScrollViews::canceled()
{
    UNRESTED(swipeLeft(1000);
             QWindowSystemInterface::handleTouchCancelEvent<
                     QWindowSystemInterface::SynchronousDelivery>(m_window.get(), 1048,
                                                                  timedTouchDevice()))
    QVERIFY(near(m_release->x(), -1000.0));
}

void tst_ReleaseVelocityOfScrollViews::pressedBesideIt()
{
    touch(1000, { { Pressed, { 350, 100 } } });
    for (int i = 1; i <= 6; ++i)
        touch(1000 + 8 * i, { { Updated, { 350.0 - 20 * i, 100 } } });
    touch(1048, { { Released, { 230, 100 } } });
    QCOMPARE(m_release->x(), 0.0);
}

void tst_ReleaseVelocityOfScrollViews::hiddenAndDisabled()
{
    m_item->setVisible(false);
    swipeLeft(1000);
    touch(1048, { { Released, { 202, 100 } } });
    QCOMPARE(m_release->x(), 0.0);
    m_item->setVisible(true);
    m_item->setEnabled(false);
    swipeLeft(2000);
    touch(2048, { { Released, { 202, 100 } } });
    QCOMPARE(m_release->x(), 0.0);
}

// In the item's own measure, as the recognizer hears a local position
// The numbers are a run's of the source, a sideways ListView in Transform.scale with Flutter
// 3.47.9: from 250 to 202 in 6 moves, one each 8 ms.
void tst_ReleaseVelocityOfScrollViews::scaledItem()
{
    m_item->setTransformOrigin(QQuickItem::TopLeft);
    m_item->setScale(0.5);
    m_item->setSize(QSizeF(600, 400));
    UNRESTED(swipeLeft(1000); touch(1048, { { Released, { 202, 100 } } }))
    QVERIFY2(near(m_release->x(), -2000.0), qPrintable(QString::number(m_release->x(), 'g', 12)));
    // the 18 px are the scene's (gestures/monodrag.dart:697-704), the way is the item's
    QCOMPARE(m_release->liftedWay().began(), 3);
    QCOMPARE(m_release->liftedWay().sinceBegan(), QPointF(-48, 0));
    // pressed on its far edge, which is outside, here as there (rendering/box.dart:2952)
    m_item->setSize(QSizeF(600, 200));
    swipeLeft(2000);
    touch(2048, { { Released, { 202, 100 } } });
    QCOMPARE(m_release->x(), 0.0);
}

void tst_ReleaseVelocityOfScrollViews::anotherWindow()
{
    const std::unique_ptr<QQuickWindow> other = open();
    QVERIFY(other);
    m_item->setParentItem(other->contentItem());
    UNRESTED(swipeLeft(1000, other.get());
             touch(1048, { { Released, { 202, 100 } } }, other.get()))
    QVERIFY(near(m_release->x(), -1000.0));
    // nothing of the first one any more
    swipeLeft(2000);
    touch(2048, { { Released, { 202, 100 } } });
    QVERIFY(near(m_release->x(), -1000.0));
    // an item that is in another one already, where this one was never in none
    const std::unique_ptr<QQuickWindow> third = open();
    QVERIFY(third);
    auto *item = new QQuickItem(third->contentItem());
    item->setSize(QSizeF(300, 200));
    m_release->setItem(item);
    QCOMPARE(m_release->x(), 0.0);
    UNRESTED(swipeLeft(3000, third.get());
             touch(3048, { { Released, { 202, 100 } } }, third.get()))
    QVERIFY(near(m_release->x(), -1000.0));
    m_release.reset();
}

// In the middle of a drag
void tst_ReleaseVelocityOfScrollViews::leavesItsWindow()
{
    swipeLeft(1000);
    m_item->setParentItem(nullptr);
    m_item->setParentItem(m_window->contentItem());
    touch(1048, { { Released, { 202, 100 } } });
    QCOMPARE(m_release->x(), 0.0);
}

void tst_ReleaseVelocityOfScrollViews::platformChanges()
{
    // 90 a second at the end of a way of 59 px: a fling on Android only
    const auto slowly = [this](ulong from) {
        // slowed down along a parabola, whose end the fit finds
        touch(from, { { Pressed, { 259, 100 } } });
        for (int i = 1; i <= 10; ++i) {
            const double t = 10.0 * (i - 10);
            touch(from + 10 * i, { { Updated, { 200.0 - 0.09 * t + 0.005 * t * t, 100 } } });
        }
        touch(from + 100, { { Released, { 200, 100 } } });
    };
    UNRESTED(slowly(1000))
    QVERIFY2(near(m_release->x(), -90.0), qPrintable(QString::number(m_release->x(), 'g', 12)));
    m_release->setScrollPlatform(ScrollFling::IOS);
    QCOMPARE(m_release->x(), 0.0);
}

void tst_ReleaseVelocityOfScrollViews::newPressHasNone()
{
    UNRESTED(swipeLeft(1000); touch(1048, { { Released, { 202, 100 } } }))
    QVERIFY(near(m_release->x(), -1000.0));
    touch(1200, { { Pressed, { 350, 100 } } });
    QCOMPARE(m_release->x(), 0.0);
    touch(1210, { { Released, { 350, 100 } } });
    QCOMPARE(m_release->x(), 0.0);
}

// It counts from the move that goes past 18 px on, here the third one
void tst_ReleaseVelocityOfScrollViews::wayOfTheFinger()
{
    swipeLeft(1000);
    QCOMPARE(m_release->liftedWay().began(), 0);
    touch(1048, { { Released, { 202, 100 } } });
    QCOMPARE(m_release->liftedWay().began(), 3);
    QCOMPARE(m_release->liftedWay().sinceBegan(), QPointF(-24, 0));
    QVERIFY(m_release->wasAlone());
    // the next press has none yet
    touch(2000, { { Pressed, { 250, 100 } } });
    QCOMPARE(m_release->liftedWay().began(), 0);
    touch(2008, { { Stationary, { 250, 100 } }, { Pressed, { 100, 50 }, 1 } });
    touch(2016, { { Released, { 250, 100 } }, { Stationary, { 100, 50 }, 1 } });
    QVERIFY(!m_release->wasAlone());
    touch(2024, { { Released, { 100, 50 }, 1 } });
}

// On iOS and macOS a drag moves the content only once it has gone 3.5 px after a standstill, its
// begin among them, and then by a third of that where it does not go more than 24 px at once
// (widgets/scroll_activity.dart:350-394). The places are a run's of the source, a TabBarView with
// Flutter 3.47.9. Where the finger lifts at another place than that of its last move it has gone
// there first, without a velocity.
void tst_ReleaseVelocityOfScrollViews::wayOfAScrollView()
{
    const struct
    {
        int time;
        double x;
        double y;
        double android;
        double others;
    } moves[] = {
        { 8, -19, 0, 0, 0 },           { 16, -38, 0, -19, -3.5 / 3 },
        { 24, -57, 0, -38, -20.167 },  { 100, -57, 1, -38, -20.167 },
        { 108, -60, 1, -41, -20.167 }, { 116, -62, 1, -43, -21.333 },
        { 124, -70, 1, -51, -29.333 }, { 200, -70, 2, -51, -29.333 },
        { 208, -100, 2, -81, -59.333 },
    };
    ulong from = 1000;
    for (const ScrollFling::Platform platform :
         { ScrollFling::Android, ScrollFling::IOS, ScrollFling::MacOS }) {
        m_release->setScrollPlatform(platform);
        // each time one move more, and lifted there
        for (size_t count = 1; count <= std::size(moves); ++count, from += 1000) {
            touch(from, { { Pressed, { 250, 100 } } });
            const auto &last = moves[count - 1];
            for (size_t i = 0; i + 1 < count; ++i)
                touch(from + moves[i].time,
                      { { Updated, { 250 + moves[i].x, 100 + moves[i].y } } });
            touch(from + last.time, { { Released, { 250 + last.x, 100 + last.y } } });
            const double way = m_release->liftedWay().sinceBegan().x();
            const double expected = platform == ScrollFling::Android ? last.android : last.others;
            QVERIFY2(std::abs(way - expected) < 0.001,
                     qPrintable(QStringLiteral("%1 moves: %2, not %3").arg(count).arg(way)
                                        .arg(expected)));
        }
    }
}

void tst_ReleaseVelocityOfScrollViews::pen()
{
    static const QPointingDevice pen(QStringLiteral("pen"), 43, QInputDevice::DeviceType::Stylus,
                                     QPointingDevice::PointerType::Pen,
                                     QInputDevice::Capability::Position
                                             | QInputDevice::Capability::Pressure,
                                     1, 1);
    const auto at = [this](double x, Qt::MouseButtons buttons, ulong time) {
        const QPointF local(x, 100);
        QWindowSystemInterface::handleTabletEvent(
                m_window.get(), time, &pen, local, m_window->mapToGlobal(local), buttons, 0.5, 0, 0,
                0, 0, 0);
        QWindowSystemInterface::flushWindowSystemEvents();
    };
    UNRESTED(at(250, Qt::LeftButton, 1000);
             for (int i = 1; i <= 6; ++i) at(250.0 - 8 * i, Qt::LeftButton, 1000 + 8 * i);
             at(202, Qt::NoButton, 1048))
    QVERIFY(near(m_release->x(), -1000.0));
    // only a finger is asked for its way
    QCOMPARE(m_release->liftedWay().began(), 0);
}

// Two fingers that lift at rest: Qt::ScrollEnd at the lift (touchpadpan.h)
void tst_ReleaseVelocityOfScrollViews::touchpad()
{
    UNRESTED(wheel(0, Qt::ScrollBegin, 1000);
             for (int i = 1; i <= 6; ++i) wheel(-8, Qt::ScrollUpdate, 1000 + 8 * i);
             wheel(0, Qt::ScrollEnd, 1050))
    QVERIFY(near(m_release->x(), -1000.0));
}

// Lifted in the move: the momentum's begin, 40 px, comes as one more update, and is none of theirs.
// The end after the momentum has no velocity
void tst_ReleaseVelocityOfScrollViews::touchpadWithMomentum()
{
    UNRESTED(wheel(0, Qt::ScrollBegin, 1000);
             for (int i = 1; i <= 6; ++i) wheel(-8, Qt::ScrollUpdate, 1000 + 8 * i);
             wheel(-40, Qt::ScrollUpdate, 1050); wheel(-30, Qt::ScrollMomentum, 1060))
    QVERIFY(near(m_release->x(), -1000.0));
    wheel(-20, Qt::ScrollMomentum, 1070);
    QCOMPARE(m_release->x(), 0.0);
    wheel(0, Qt::ScrollEnd, 1080);
    QCOMPARE(m_release->x(), 0.0);
}

// It only listens: what lies in the window hears every event
void tst_ReleaseVelocityOfScrollViews::takesNothing()
{
    class Counter : public QQuickItem
    {
    public:
        explicit Counter(QQuickItem *parent) : QQuickItem(parent)
        {
            setAcceptTouchEvents(true);
            setAcceptedMouseButtons(Qt::AllButtons);
        }
        int begun = 0;
        int ended = 0;

    protected:
        void touchEvent(QTouchEvent *event) override
        {
            begun += event->type() == QEvent::TouchBegin;
            ended += event->type() == QEvent::TouchEnd;
            event->accept();
        }
    };
    Counter counter(m_window->contentItem());
    counter.setSize(QSizeF(400, 200));
    swipeLeft(1000);
    touch(1048, { { Released, { 202, 100 } } });
    QCOMPARE(counter.begun, 1);
    QCOMPARE(counter.ended, 1);
}

QTEST_MAIN(tst_ReleaseVelocityOfScrollViews)

#include "tst_releasevelocityofscrollviews.moc"
