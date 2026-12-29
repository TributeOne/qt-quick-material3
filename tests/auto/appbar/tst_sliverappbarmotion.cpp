// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include "motion/easings.h"
#include "spring/springs.h"
#include "spring/springsimulation.h"

#include <QtCore/QMetaProperty>
#include <QtGui/QPointingDevice>
#include <QtGui/qpa/qwindowsysteminterface.h>
#include <QtQml/QQmlProperty>
#include <QtQuick/QQuickWindow>
#include <QtTest/QSignalSpy>

#include <cmath>

using Material3::Cubic;
using Material3::SpringDescription;
using Material3::Springs;
using Material3::SpringSimulation;

// What moves in time in an AppBar and a SliverAppBar, as numbers on the stepped clock
// (ink/steppedscene.h):
// - the snap of a floating bar: 200 ms, easeOut (app_bar.dart:2079-2087), to the end the
//   scrolling went to (flutter 3.47.9: rendering/sliver_persistent_header.dart:623-641), and
//   with Material 3 Expressive the default effects spring (compose material3: AppBar.kt:
//   1539-1540);
// - the title in the toolbar of a medium and a large bar: 500 ms, Cubic(0.2, 0, 0, 1)
//   (app_bar.dart:1401-1409), at both levels;
// - the fill: at once in Material 3 (app_bar.dart:255), by the default effects spring with
//   Material 3 Expressive (AppBar.kt:2688-2700), and at once for a medium and a large bar.
// The spring is held against its closed form (spring/springsimulation.h).
class tst_SliverAppBarMotion : public QObject
{
    Q_OBJECT

private slots:
    void snap_data();
    void snap();
    void snapStopsWhenTheUserScrolls();
    void noSnapWithoutTheUser();
    void lift_data();
    void lift();
    void nothingElseIsStopped();
    void appsFlickFromBetweenTwoPixels();
    void pressWins();
    void snapAfterTheAppsScroller();
    void edges_data();
    void edges();
    void onlyWithSnap();
    void appsScrollerIsLeftAlone();
    void wheelBringsItBack();
    void settlesOnAPixel_data();
    void settlesOnAPixel();
    void turnsByHalfAPixel();
    void slowFling();
    void wheelTurnsTheWay();
    void movingIsToldOnce_data();
    void movingIsToldOnce();
    void sideways();
    void pressedOnARow_data();
    void pressedOnARow();
    void secondFinger_data();
    void secondFinger();
    void twoFingersOnTheList_data();
    void twoFingersOnTheList();
    void mouseBesideAFinger_data();
    void mouseBesideAFinger();
    void idUsedAgain();
    void anotherWindow();
    void listLeavesAFinger_data();
    void listLeavesAFinger();
    void heightDuringASnap();
    void smallBarStartsWhereItIs();
    void title_data();
    void title();
    void fill_data();
    void fill();
    void fillTurnsOnTheWay();
    void fillOfAMaterial3BarIsAtOnce();
    void startsWhereItIs();
    void destroyedOnTheWay();
};

#define COMPARE_NEAR(actual, expected)                                                        \
    do {                                                                                      \
        const double a = (actual);                                                            \
        const double e = (expected);                                                          \
        QVERIFY2(std::abs(a - e) < 1e-6,                                                      \
                 qPrintable(QStringLiteral("%1, expected %2").arg(a, 0, 'g', 12)              \
                                    .arg(e, 0, 'g', 12)));                                    \
    } while (false)

static const QByteArray expressive = "Theme.styleVariant: Theme.Material3Expressive; ";
static const QByteArray standard = expressive + "Theme.motionScheme: Theme.StandardMotion; ";
static const int steps[] = { 8, 8, 9, 16, 33, 1, 25, 50, 8 };

struct Bar
{
    explicit Bar(const QByteArray &theme, const QByteArray &properties,
                 const QByteArray &type = "SliverAppBar", int offset = 0)
        : scene("Item { width: 360; height: 500; Theme.brightness: Theme.Light; " + theme
                + "\nFlickable { id: list; objectName: \"list\"; anchors.fill: parent; "
                  "contentHeight: 3000; property int flicksAt: 0; "
                  "property real flickSpeed: 0; "
                  "onDraggingVerticallyChanged: if (flicksAt === 1) flick(0, flickSpeed); "
                  "onDraggingChanged: if (flicksAt === 2) flick(0, flickSpeed); "
                  "onDragEnded: if (flicksAt === 3) flick(0, flickSpeed); contentY: "
                + QByteArray::number(offset) + " }\n" + type
                + " { objectName: \"bar\"; width: 360; title: \"Title\"; scrollTarget: list; "
                + properties + " } }")
        , bar(scene.find(QStringLiteral("bar")))
        , list(scene.find(QStringLiteral("list")))
    {
        scene.step(16);
    }
    void scrollTo(double offset)
    {
        list->setProperty("contentY", offset - list->property("topMargin").toReal());
    }
    // The list is one without a bar then. The null is of the property's own type, a Flickable: that
    // of a QQuickItem is refused (Qt 6.11.3: qmetaobject.cpp:4091-4092, qmetatype.cpp:2433-2436)
    void leaveTheList()
    {
        const QMetaObject *type = bar->metaObject();
        const QMetaProperty target = type->property(type->indexOfProperty("scrollTarget"));
        QVERIFY(target.write(bar, QVariant(target.metaType(), nullptr)));
        QVERIFY(!bar->property("scrollTarget").value<QObject *>());
        COMPARE_NEAR(list->property("topMargin").toReal(), 0.0);
    }
    void userScrolls(bool scrolling) { bar->setProperty("scrolling", scrolling); }
    QColor fill() const
    {
        return bar->property("background").value<QQuickItem *>()->property("color").value<QColor>();
    }
    QQuickItem *title() const { return bar->property("titleItem").value<QQuickItem *>(); }
    double red(double offset)
    {
        scrollTo(offset);
        return fill().redF();
    }

    SteppedScene scene;
    QQuickItem *bar;
    QQuickItem *list;
};

void tst_SliverAppBarMotion::snap_data()
{
    QTest::addColumn<QByteArray>("theme");
    QTest::addColumn<int>("spring"); // 0 none, 1 expressive, 2 standard
    QTest::addColumn<bool>("back");
    for (const bool back : { false, true }) {
        const QByteArray way = back ? "back, " : "away, ";
        QTest::newRow(way + "material 3") << QByteArray() << 0 << back;
        QTest::newRow(way + "expressive") << expressive << 1 << back;
        QTest::newRow(way + "expressive, standard scheme") << standard << 2 << back;
    }
}

void tst_SliverAppBarMotion::snap()
{
    QFETCH(QByteArray, theme);
    QFETCH(int, spring);
    QFETCH(bool, back);
    Bar b(theme, "floating: true; snap: true");
    b.userScrolls(true);
    b.scrollTo(300);
    b.scrollTo(240);
    COMPARE_NEAR(b.bar->y(), 0.0);
    double from = 0.0;
    if (back) {
        b.scrollTo(400);
        b.scrollTo(390);
        from = 46.0;
    } else {
        b.scrollTo(250);
        from = 10.0;
    }
    COMPARE_NEAR(b.bar->y(), -from);
    // the direction decides and not which end is nearer
    const double to = back ? 0.0 : 56.0;
    b.userScrolls(false);
    b.scene.step(0);
    const SpringSimulation way(spring == 2 ? Springs::standardDefaultEffects
                                           : Springs::expressiveDefaultEffects,
                               from, to, 0.0);
    static constexpr Cubic easeOut { 0.0, 0.0, 0.58, 1.0 };
    double time = 0.0;
    for (const int ms : steps) {
        b.scene.step(ms);
        time += ms;
        const double expected = spring ? way.x(time / 1000.0)
                                       : from + (to - from) * easeOut.transform(time / 200.0);
        COMPARE_NEAR(b.bar->y(), -expected);
        COMPARE_NEAR(b.list->property("contentY").toReal() + 56.0, back ? 390.0 : 250.0);
    }
    b.scene.step(1000);
    COMPARE_NEAR(b.bar->y(), -to);
}

void tst_SliverAppBarMotion::snapStopsWhenTheUserScrolls()
{
    Bar b(QByteArray(), "floating: true; snap: true");
    b.userScrolls(true);
    b.scrollTo(300);
    b.scrollTo(280);
    b.userScrolls(false);
    b.scene.step(0);
    b.scene.step(50);
    const double y = b.bar->y();
    QVERIFY(y > -36.0 && y < 0.0);
    b.userScrolls(true);
    b.scene.step(100);
    COMPARE_NEAR(b.bar->y(), y);
    // nothing was scrolled since: there is no way to go on
    b.userScrolls(false);
    b.scene.step(100);
    COMPARE_NEAR(b.bar->y(), y);
}

void tst_SliverAppBarMotion::noSnapWithoutTheUser()
{
    Bar b(QByteArray(), "floating: true; snap: true");
    b.scrollTo(20);
    b.scene.step(300);
    COMPARE_NEAR(b.bar->y(), -20.0);
    // and none without the property
    b.bar->setProperty("snap", false);
    b.userScrolls(true);
    b.scrollTo(30);
    b.userScrolls(false);
    b.scene.step(300);
    COMPARE_NEAR(b.bar->y(), -30.0);
}

// A wheel's and a finger's events at times the test gives, through the platform's own path
// (QWindowSystemInterface): QTest gives an event a time of its own
static void sendWheel(QQuickWindow *window, ulong time, int pixels, int angle,
                      Qt::ScrollPhase phase = Qt::NoScrollPhase)
{
    const QPointF at(120, 300);
    QWindowSystemInterface::handleWheelEvent(
            window, time, at, window->mapToGlobal(at), QPoint(0, pixels),
            QPoint(0, angle), Qt::NoModifier, phase,
            pixels != 0 || phase != Qt::NoScrollPhase ? Qt::MouseEventSynthesizedBySystem
                                                     : Qt::MouseEventNotSynthesized);
    QWindowSystemInterface::flushWindowSystemEvents();
}

static ulong newEpoch()
{
    static ulong last = 0;
    return last += 100000;
}

struct Finger
{
    using Points = QList<std::pair<int, double>>; // milliseconds, y

    explicit Finger(QQuickWindow *w) : window(w)
    {
        // Qt takes no time of a touch device that is before its last one (Qt 6.11.3:
        // qeventpoint.cpp:584), and all the fingers are on one
        epoch = newEpoch();
    }
    void send(QEventPoint::State state, double at, int milliseconds)
    {
        y = at;
        time = milliseconds;
        QList<QWindowSystemInterface::TouchPoint> points(1);
        QWindowSystemInterface::TouchPoint &point = points.first();
        point.id = id;
        point.state = state;
        const bool lifted = state == QEventPoint::State::Released;
        point.pressure = lifted ? 0.0 : 1.0;
        point.area = QRectF(0, 0, 1, 1);
        point.area.moveCenter(window->mapToGlobal(QPointF(x, y)));
        if (beside) {
            QWindowSystemInterface::TouchPoint resting = point;
            resting.id = beside->id;
            resting.state = QEventPoint::State::Stationary;
            resting.pressure = 1.0;
            resting.area.moveCenter(window->mapToGlobal(QPointF(beside->x, beside->y)));
            points.append(resting);
        }
        if (mouse) {
            const bool moves = state == QEventPoint::State::Updated;
            QWindowSystemInterface::handleMouseEvent<QWindowSystemInterface::SynchronousDelivery>(
                    window, epoch + milliseconds, QPointF(x, y), point.area.center(),
                    lifted ? Qt::NoButton : Qt::LeftButton, moves ? Qt::NoButton : Qt::LeftButton,
                    moves ? QEvent::MouseMove
                            : lifted ? QEvent::MouseButtonRelease : QEvent::MouseButtonPress);
        } else {
            QWindowSystemInterface::handleTouchEvent<QWindowSystemInterface::SynchronousDelivery>(
                    window, epoch + milliseconds, device(), points);
        }
        // the window keeps a move until its next frame
        if (state == QEventPoint::State::Updated) {
            QSignalSpy spy(window, &QQuickWindow::afterAnimating);
            window->update();
            QVERIFY(spy.wait(5000));
            QCoreApplication::processEvents();
        }
    }
    void follow(const Points &points)
    {
        for (qsizetype i = 0; i < points.size(); ++i)
            send(i == 0 ? QEventPoint::State::Pressed : QEventPoint::State::Updated,
                 points.at(i).second, start + points.at(i).first);
    }
    void cancel()
    {
        QWindowSystemInterface::handleTouchCancelEvent<QWindowSystemInterface::SynchronousDelivery>(
                window, epoch + time, device());
    }
    void lift(int rest = 0) { send(QEventPoint::State::Released, y, time + rest); }

    QQuickWindow *window;
    static QPointingDevice *device()
    {
        static QPointingDevice *const touch = QTest::createTouchDevice();
        return touch;
    }

    ulong epoch = 0;
    bool mouse = false;
    // a finger that stays where it is meanwhile
    const Finger *beside = nullptr;
    int id = 0;
    int start = 0;
    int x = 120;
    double y = 0;
    int time = 0;
};

// The finger takes the whole bar away, whatever the way before a drag is, and then turns: slowly
// back by 14, or back by 80 and slowly away again by 14. The bar is 56 high
static const Finger::Points awayAndBack { { 0, 380 },  { 16, 350 }, { 32, 310 }, { 48, 250 },
                                          { 64, 170 }, { 80, 172 }, { 96, 175 }, { 112, 178 },
                                          { 128, 181 }, { 144, 184 } };
static const Finger::Points backAndAway { { 0, 380 },   { 16, 350 },  { 32, 310 },  { 48, 250 },
                                          { 64, 170 },  { 80, 200 },  { 96, 226 },  { 112, 243 },
                                          { 128, 250 }, { 144, 248 }, { 160, 245 }, { 176, 242 },
                                          { 192, 239 }, { 208, 236 } };

// A finger that is lifted while it moves flings the list, and the bar snaps from where it is when
// the list has come to rest. One that has rested for more than 40 ms has stopped (flutter 3.47.9:
// gestures/velocity_tracker.dart:142, 181, 217): the list stays and the bar snaps at the lift,
// whether the rest was told by an event at the same place or by none. How far the list is flung is
// Flickable's.
void tst_SliverAppBarMotion::lift_data()
{
    QTest::addColumn<bool>("back");
    QTest::addColumn<int>("rest");
    QTest::addColumn<bool>("told");
    for (const bool back : { true, false }) {
        const char *way = back ? "back" : "away";
        for (const int rest : { 0, 40, 41, 60, 99, 100, 160 })
            QTest::addRow("%s, %d ms", way, rest) << back << rest << false;
        QTest::addRow("%s, 160 ms, told", way) << back << 160 << true;
    }
}

void tst_SliverAppBarMotion::lift()
{
    QFETCH(bool, back);
    QFETCH(int, rest);
    QFETCH(bool, told);
    Bar b(QByteArray(), "floating: true; snap: true");
    Finger finger(b.list->window());
    finger.follow(back ? awayAndBack : backAndAway);
    if (told)
        finger.send(QEventPoint::State::Updated, finger.y, finger.time + rest);
    SKIP_IF_ACTIVATION_LOST(b.scene);
    COMPARE_NEAR(b.bar->y(), back ? -42.0 : -14.0);
    const double before = b.list->property("contentY").toReal();
    finger.lift(told ? 0 : rest);
    // the time it takes the list to come to rest
    int flung = 0;
    while (b.list->property("movingVertically").toBool() && flung < 2000) {
        b.scene.step(1);
        ++flung;
        // it follows the list meanwhile
        COMPARE_NEAR(b.bar->y(), (back ? -42.0 : -14.0) + before
                                         - b.list->property("contentY").toReal());
    }
    const double at = b.list->property("contentY").toReal();
    if (rest > 40) {
        QCOMPARE(flung, 0);
        COMPARE_NEAR(at, before);
    } else {
        QVERIFY(flung > 0 && flung < 1000);
        QVERIFY(back ? at < before : at > before);
    }
    const double from = -b.bar->y();
    const double to = back ? 0.0 : 56.0;
    QVERIFY(from > 0.0 && from < 56.0);
    b.scene.step(0);
    static constexpr Cubic easeOut { 0.0, 0.0, 0.58, 1.0 };
    double time = 0.0;
    for (const int ms : steps) {
        b.scene.step(ms);
        time += ms;
        COMPARE_NEAR(b.bar->y(), -(from + (to - from) * easeOut.transform(time / 200.0)));
        COMPARE_NEAR(b.list->property("contentY").toReal(), at);
    }
    b.scene.step(1000);
    COMPARE_NEAR(b.bar->y(), -to);
}

// Only the fling of the finger that has rested is stopped: not one that the app begins as the drag
// ends or later, no wheel and no touch pad whose content goes on after a pause
void tst_SliverAppBarMotion::nothingElseIsStopped()
{
    Bar b(QByteArray(), "floating: true; snap: true");
    const auto place = [&b] { return b.list->property("contentY").toReal(); };
    const auto settle = [&b] {
        for (int i = 0; i < 200; ++i)
            b.scene.step(16);
        return !b.list->property("movingVertically").toBool();
    };
    const auto flick = [&b] {
        QMetaObject::invokeMethod(b.list, "flick", Q_ARG(double, 0.0), Q_ARG(double, -900.0));
    };
    Finger finger(b.list->window());
    finger.follow(awayAndBack);
    SKIP_IF_ACTIVATION_LOST(b.scene);
    finger.lift(160);
    QVERIFY(settle());
    // from each of the signals that tell the end of the drag, all of them within the lift, on in
    // the way of the finger and against it
    double before = place();
    for (const int rest : { 60, 160 }) {
        for (const int signal : { 1, 2, 3, -1, -2, -3 }) {
            Bar other(QByteArray(), "floating: true; snap: true");
            other.scrollTo(600);
            Finger flicking(other.list->window());
            flicking.follow(awayAndBack);
            SKIP_IF_ACTIVATION_LOST(other.scene);
            const double from = other.list->property("contentY").toReal();
            other.list->setProperty("flicksAt", std::abs(signal));
            other.list->setProperty("flickSpeed", signal > 0 ? -900.0 : 900.0);
            flicking.lift(rest);
            for (int i = 0; i < 200; ++i)
                other.scene.step(16);
            const double way = other.list->property("contentY").toReal() - from;
            QVERIFY2(signal > 0 ? way > 200.0 : way < -200.0,
                     qPrintable(QStringLiteral("rest %1, signal %2: %3")
                                        .arg(rest).arg(signal).arg(way)));
        }
    }

    before = place();
    flick();
    QVERIFY(settle());
    QVERIFY2(place() - before > 200.0, qPrintable(QString::number(place() - before)));

    before = place();
    QQuickWindow *window = b.list->window();
    // Flickable takes no wheel that is before its last event
    ulong time = newEpoch();
    sendWheel(window, time, 0, -120);
    QVERIFY(settle());
    QVERIFY(place() > before);

    before = place();
    time += 1000;
    const auto pad = [&](int way, Qt::ScrollPhase phase) {
        sendWheel(window, time += 16, way, 8 * way, phase);
    };
    pad(0, Qt::ScrollBegin);
    for (int i = 0; i < 6; ++i)
        pad(-20, Qt::ScrollUpdate);
    const double updated = place();
    QVERIFY(updated > before);
    time += 200;
    for (int i = 0; i < 6; ++i)
        pad(-15, Qt::ScrollMomentum);
    QVERIFY(place() > updated);
    pad(0, Qt::ScrollEnd);
}

// What the app flicks as the drag ends Qt drops itself when the content stands between two pixels
// and the finger has rested for 100 ms or more: it puts the content on a pixel and ends the flick
// by that (Qt 6.11.3: qquickflickable.cpp:1499, 1557, 517-529). A list without a bar does the same
void tst_SliverAppBarMotion::appsFlickFromBetweenTwoPixels()
{
    double plain = 0.0;
    for (const bool withBar : { false, true }) {
        Bar b(QByteArray(), "floating: true; snap: true");
        if (!withBar) {
            b.leaveTheList();
            b.list->setProperty("topMargin", 56.0);
        }
        b.scrollTo(600.4);
        Finger finger(b.list->window());
        finger.follow(awayAndBack);
        SKIP_IF_ACTIVATION_LOST(b.scene);
        const double from = b.list->property("contentY").toReal();
        QVERIFY(std::abs(from - std::round(from)) > 0.3);
        b.list->setProperty("flicksAt", 3);
        b.list->setProperty("flickSpeed", -900.0);
        finger.lift(160);
        for (int i = 0; i < 200; ++i)
            b.scene.step(16);
        const double to = b.list->property("contentY").toReal();
        COMPARE_NEAR(to, std::round(to));
        QVERIFY2(std::abs(to - from) < 1.0, qPrintable(QString::number(to - from)));
        if (withBar)
            COMPARE_NEAR(to, plain);
        plain = to;
    }
}

// A finger that comes down again has the bar: on a list that is still flung it does not snap below
// the finger, and a snap ends as the finger drags
void tst_SliverAppBarMotion::pressWins()
{
    Bar b(QByteArray(), "floating: true; snap: true");
    Finger finger(b.list->window());
    finger.follow(awayAndBack);
    finger.lift();
    SKIP_IF_ACTIVATION_LOST(b.scene);
    b.scene.step(8);
    QVERIFY(b.list->property("movingVertically").toBool());
    finger.send(QEventPoint::State::Pressed, 300, 1000);
    const double held = b.bar->y();
    QVERIFY(held > -56.0 && held < 0.0);
    b.scene.step(300);
    COMPARE_NEAR(b.bar->y(), held);
    finger.lift(500);
    b.scene.step(0);
    b.scene.step(300);
    COMPARE_NEAR(b.bar->y(), 0.0);

    Bar other(QByteArray(), "floating: true; snap: true");
    Finger second(other.list->window());
    second.follow(awayAndBack);
    second.lift(160);
    SKIP_IF_ACTIVATION_LOST(other.scene);
    other.scene.step(0);
    other.scene.step(50);
    QVERIFY(other.bar->y() > -42.0 && other.bar->y() < 0.0);
    second.follow({ { 1000, 300 }, { 1016, 270 }, { 1032, 230 } });
    QVERIFY(other.list->property("draggingVertically").toBool());
    const double dragged = other.bar->y();
    const double place = other.list->property("contentY").toReal();
    other.scene.step(300);
    COMPARE_NEAR(other.bar->y(), dragged);
    second.send(QEventPoint::State::Updated, 228, 1048);
    COMPARE_NEAR(other.bar->y(), std::max(-56.0, dragged - 2.0));
    COMPARE_NEAR(other.list->property("contentY").toReal(), place + 2.0);
}

// A scroller of the app's that writes contentY and tells `scrolling`: the finger is up, the content
// goes on and stops, and only then the bar snaps
void tst_SliverAppBarMotion::snapAfterTheAppsScroller()
{
    Bar b(QByteArray(), "floating: true; snap: true");
    b.userScrolls(true);
    b.scrollTo(300);
    b.scrollTo(290);
    for (int i = 1; i <= 10; ++i) {
        b.scrollTo(290 - i);
        b.scene.step(50);
        COMPARE_NEAR(b.bar->y(), -46.0 + i);
    }
    b.userScrolls(false);
    b.scene.step(0);
    b.scene.step(100);
    QVERIFY(b.bar->y() > -36.0 && b.bar->y() < 0.0);
    b.scene.step(100);
    COMPARE_NEAR(b.bar->y(), 0.0);
}

// A finger that has pulled the list over an edge and rests there: the list goes back to the edge
void tst_SliverAppBarMotion::edges_data()
{
    QTest::addColumn<bool>("top");
    QTest::newRow("top") << true;
    QTest::newRow("bottom") << false;
}

void tst_SliverAppBarMotion::edges()
{
    QFETCH(bool, top);
    Bar b(QByteArray(), "floating: true; snap: true");
    // the content is 3000 high and the list 500
    const double edge = top ? -56.0 : 2500.0;
    b.list->setProperty("contentY", edge);
    b.scene.step(0);
    Finger finger(b.list->window());
    if (top)
        finger.follow({ { 0, 100 }, { 16, 130 }, { 32, 170 }, { 48, 210 }, { 64, 240 },
                        { 80, 250 } });
    else
        finger.follow({ { 0, 400 }, { 16, 370 }, { 32, 330 }, { 48, 290 }, { 64, 260 },
                        { 80, 250 } });
    SKIP_IF_ACTIVATION_LOST(b.scene);
    const double over = b.list->property("contentY").toReal();
    QVERIFY(top ? over < edge - 20 : over > edge + 20);
    finger.lift(60);
    for (int i = 0; i < 100; ++i) {
        b.scene.step(16);
        const double at = b.list->property("contentY").toReal();
        // back, and not on first
        QVERIFY2(top ? at >= over : at <= over, qPrintable(QString::number(at)));
    }
    COMPARE_NEAR(b.list->property("contentY").toReal(), edge);
    QVERIFY(!b.list->property("movingVertically").toBool());
    COMPARE_NEAR(b.bar->y(), top ? 0.0 : -56.0);
}

// A list whose bar does not snap moves as it does without a bar
void tst_SliverAppBarMotion::onlyWithSnap()
{
    Bar b(QByteArray(), "floating: true");
    Finger finger(b.list->window());
    finger.follow(awayAndBack);
    SKIP_IF_ACTIVATION_LOST(b.scene);
    const double before = b.list->property("contentY").toReal();
    finger.lift(60);
    for (int i = 0; i < 40; ++i)
        b.scene.step(16);
    QVERIFY(b.list->property("contentY").toReal() < before);
}

// Nor is a list touched whose app tells `scrolling`
void tst_SliverAppBarMotion::appsScrollerIsLeftAlone()
{
    Bar b(QByteArray(), "floating: true; snap: true");
    b.userScrolls(true);
    Finger finger(b.list->window());
    finger.follow(awayAndBack);
    SKIP_IF_ACTIVATION_LOST(b.scene);
    const double before = b.list->property("contentY").toReal();
    finger.lift(60);
    for (int i = 0; i < 40; ++i)
        b.scene.step(16);
    QVERIFY(b.list->property("contentY").toReal() < before);
}

// What the snap hangs on: that the content moves is told once and that it stands once, whether the
// finger rested or not
void tst_SliverAppBarMotion::movingIsToldOnce_data()
{
    QTest::addColumn<int>("rest");
    QTest::addColumn<bool>("over");
    for (const int rest : { 0, 60, 160 }) {
        QTest::addRow("%d ms", rest) << rest << false;
        QTest::addRow("%d ms, over the edge", rest) << rest << true;
    }
}

void tst_SliverAppBarMotion::movingIsToldOnce()
{
    QFETCH(int, rest);
    QFETCH(bool, over);
    Bar b(QByteArray(), "floating: true; snap: true");
    QSignalSpy vertically(b.list, SIGNAL(movingVerticallyChanged()));
    QSignalSpy horizontally(b.list, SIGNAL(movingHorizontallyChanged()));
    QSignalSpy started(b.list, SIGNAL(movementStarted()));
    QSignalSpy ended(b.list, SIGNAL(movementEnded()));
    Finger finger(b.list->window());
    if (over)
        finger.follow({ { 0, 100 }, { 16, 130 }, { 32, 170 }, { 48, 210 }, { 64, 240 },
                        { 80, 250 } });
    else
        finger.follow(awayAndBack);
    SKIP_IF_ACTIVATION_LOST(b.scene);
    QCOMPARE(vertically.size(), 1);
    QCOMPARE(started.size(), 1);
    finger.lift(rest);
    // it stands at the lift itself, unless it has a way to go
    QCOMPARE(b.list->property("movingVertically").toBool(), over || rest == 0);
    for (int i = 0; i < 200; ++i)
        b.scene.step(16);
    QVERIFY(!b.list->property("movingVertically").toBool());
    QCOMPARE(vertically.size(), 2);
    QCOMPARE(started.size(), 1);
    QCOMPARE(ended.size(), 1);
    QCOMPARE(horizontally.size(), 0);
}

// A list that scrolls both ways: a finger that goes on sideways has not rested, and flings the
// content sideways. One that rested has stopped in both
void tst_SliverAppBarMotion::sideways()
{
    for (const int rest : { 0, 60 }) {
        Bar b(QByteArray(), "floating: true; snap: true");
        b.list->setProperty("contentWidth", 3000.0);
        Finger finger(b.list->window());
        finger.x = 300;
        finger.follow(awayAndBack);
        for (int i = 0; i < 6; ++i) {
            finger.x -= 30;
            finger.send(QEventPoint::State::Updated, finger.y, finger.time + 16);
        }
        SKIP_IF_ACTIVATION_LOST(b.scene);
        const double x = b.list->property("contentX").toReal();
        const double y = b.list->property("contentY").toReal();
        QVERIFY(x > 60.0);
        finger.lift(rest);
        for (int i = 0; i < 200; ++i)
            b.scene.step(16);
        const double way = b.list->property("contentX").toReal() - x;
        if (rest == 0)
            QVERIFY2(way > 10.0, qPrintable(QString::number(way)));
        else
            COMPARE_NEAR(way, 0.0);
        COMPARE_NEAR(b.list->property("contentY").toReal(), y);
        COMPARE_NEAR(b.bar->y(), 0.0);
    }
}

// An item that takes the presses on it
struct Row : QQuickItem
{
    explicit Row(QQuickItem *parent, qreal height, qreal y = 0.0) : QQuickItem(parent)
    {
        setY(y);
        setSize(QSizeF(360, height));
        setAcceptTouchEvents(true);
        setAcceptedMouseButtons(Qt::LeftButton);
    }
    void mousePressEvent(QMouseEvent *event) override
    {
        pressed = true;
        event->accept();
    }
    void touchEvent(QTouchEvent *event) override
    {
        pressed |= event->type() == QEvent::TouchBegin;
        event->accept();
    }
    bool pressed = false;
};

// A finger that comes down on a row that takes it, until the Flickable does. The finger before was
// taken away in the middle of its drag, which nothing may be left of
void tst_SliverAppBarMotion::pressedOnARow_data()
{
    QTest::addColumn<bool>("mouse");
    QTest::addColumn<int>("moves"); // 0 for the whole way there and back
    QTest::addColumn<int>("rest");
    for (const bool mouse : { false, true }) {
        const char *by = mouse ? "mouse" : "touch";
        QTest::addRow("%s, moving", by) << mouse << 0 << 0;
        QTest::addRow("%s, rested", by) << mouse << 0 << 60;
        // the Flickable has the finger with the second move and has its speed from both
        QTest::addRow("%s, two moves", by) << mouse << 2 << 0;
        QTest::addRow("%s, two moves, rested", by) << mouse << 2 << 60;
        // and with one it does not have it: nothing moves
        QTest::addRow("%s, one move", by) << mouse << 1 << 0;
        QTest::addRow("%s, one move, rested", by) << mouse << 1 << 60;
    }
}

void tst_SliverAppBarMotion::pressedOnARow()
{
    QFETCH(bool, mouse);
    QFETCH(int, moves);
    QFETCH(int, rest);
    Bar b(QByteArray(), "floating: true; snap: true");
    Finger before(b.list->window());
    before.follow(awayAndBack);
    before.cancel();
    for (int i = 0; i < 40; ++i)
        b.scene.step(16);
    b.scrollTo(300);
    Row row(b.list->property("contentItem").value<QQuickItem *>(), 3000);
    Finger finger(b.list->window());
    finger.start = 5000;
    finger.mouse = mouse;
    const Finger::Points few { { 0, 380 }, { 16, 330 }, { 32, 260 } };
    finger.follow(moves > 0 ? few.first(moves + 1) : awayAndBack);
    SKIP_IF_ACTIVATION_LOST(b.scene);
    QVERIFY(row.pressed);
    const double at = b.list->property("contentY").toReal();
    finger.lift(rest);
    for (int i = 0; i < 40; ++i)
        b.scene.step(16);
    const double way = b.list->property("contentY").toReal() - at;
    // more than Flickable's step onto a whole pixel, which is 0.75 at most
    if (rest > 0 || moves == 1)
        COMPARE_NEAR(way, 0.0);
    else
        QVERIFY2(moves == 2 ? way > 1.0 : way < -1.0, qPrintable(QString::number(way)));
    COMPARE_NEAR(b.bar->y(), moves > 0 ? -56.0 : 0.0);
}

// Another finger that was there before: only the one that drags the list counts. Beside the list
// the other goes on moving, and both may come down in the same millisecond. On the list it stays
// where it is: a Flickable goes by every finger on it that moves
void tst_SliverAppBarMotion::secondFinger_data()
{
    QTest::addColumn<bool>("onTheList");
    QTest::addColumn<int>("before");
    QTest::addColumn<int>("rest");
    QTest::addColumn<bool>("movesFirst");
    for (const int rest : { 0, 60 })
        QTest::addRow("beside it, moved before, rest %d", rest) << false << 1000 << rest << true;
    for (const bool onTheList : { false, true }) {
        const char *place = onTheList ? "on the list" : "beside it";
        for (const int before : { 1000, 0 }) {
            if (onTheList && before == 0)
                continue;
            for (const int rest : { 0, 60 })
                QTest::addRow("%s, %d ms before, rest %d", place, before, rest)
                        << onTheList << before << rest << false;
        }
    }
}

void tst_SliverAppBarMotion::secondFinger()
{
    QFETCH(bool, onTheList);
    QFETCH(int, before);
    QFETCH(int, rest);
    QFETCH(bool, movesFirst);
    Bar b(QByteArray(), "floating: true; snap: true");
    if (!onTheList)
        QVERIFY(QQmlProperty(b.list, QStringLiteral("anchors.bottomMargin")).write(80.0));
    // it takes its finger, and is no part of the content, so that it stays under it
    Row beside(onTheList ? b.list : b.list->parentItem(), 80, 420);
    Finger other(b.list->window());
    other.send(QEventPoint::State::Pressed, 460, 1000 - before);
    // it is known first then, and has rested long at the lift of the one that drags
    if (movesFirst)
        other.send(QEventPoint::State::Updated, 455, 500);
    Finger finger(b.list->window());
    finger.epoch = other.epoch;
    finger.start = 1000;
    finger.id = 1;
    finger.beside = &other;
    finger.follow(awayAndBack);
    SKIP_IF_ACTIVATION_LOST(b.scene);
    QVERIFY(beside.pressed);
    const double at = b.list->property("contentY").toReal();
    COMPARE_NEAR(b.bar->y(), -42.0);
    if (rest > 0 && !onTheList) {
        other.beside = &finger;
        other.send(QEventPoint::State::Updated, 450, finger.time + rest / 2);
    }
    finger.lift(rest);
    for (int i = 0; i < 40; ++i)
        b.scene.step(16);
    const double way = b.list->property("contentY").toReal() - at;
    if (rest > 0)
        COMPARE_NEAR(way, 0.0);
    else
        QVERIFY2(way < -5.0, qPrintable(QString::number(way)));
    COMPARE_NEAR(b.bar->y(), 0.0);
    finger.beside = nullptr;
    other.beside = nullptr;
    other.cancel();
}

// Both fingers on the list. What Qt makes of them is its own: it takes the other finger too as the
// drag begins (Qt 6.11.3: qquickflickable.cpp:3084-3086), and with two it knows no threshold, so
// that it scrolls only from 200 ms after the first press on (1459-1466, 1252): in the rows with
// both pressed at once not at all. When the one that did not drag moves, the content jumps to where
// that one would have dragged it (1443-1445, 1255), which is beyond the top, and goes back to it.
// A list without a bar does the same with the same events up to the lift, and after it too without
// a rest. After one the list stays, which without a bar goes on: the lifted finger is the first
// point of its event, and its last speed still counts after 60 ms (1646, 1480, 1499). The bar goes
// the way that the content went. That is back in the end wherever it moves, so that is where the
// bar snaps
void tst_SliverAppBarMotion::twoFingersOnTheList_data()
{
    QTest::addColumn<int>("before");
    QTest::addColumn<int>("rest");
    QTest::addColumn<bool>("both");
    // contentY at the lift and where the list comes to rest, for the rows with a rest
    QTest::addColumn<double>("at");
    QTest::addColumn<double>("end");
    for (const int before : { 1000, 0 }) {
        const double at = before > 0 ? 70.0 : -56.0;
        QTest::addRow("%d ms before, rest 0", before) << before << 0 << false << at << at;
        QTest::addRow("%d ms before, rest 60", before) << before << 60 << false << at << at;
        QTest::addRow("%d ms before, rest 60, the other moves", before)
                << before << 60 << true << (before > 0 ? -86.0 : -56.0) << -56.0;
    }
}

void tst_SliverAppBarMotion::twoFingersOnTheList()
{
    QFETCH(int, before);
    QFETCH(int, rest);
    QFETCH(bool, both);
    QFETCH(double, at);
    QFETCH(double, end);
    QList<double> plain;
    for (const bool withBar : { false, true }) {
        Bar b(QByteArray(), "floating: true; snap: true");
        if (!withBar) {
            b.leaveTheList();
            b.list->setProperty("topMargin", 56.0);
            b.list->setProperty("contentY", -56.0);
        }
        Row beside(b.list, 80, 420);
        QList<double> places;
        double offset = 0.0;
        double away = 0.0; // how much of the bar
        const auto follow = [&] {
            places.append(b.list->property("contentY").toReal());
            const double now = std::max(0.0, places.last() + 56.0);
            away = std::clamp(away + now - offset, 0.0, 56.0);
            offset = now;
            if (withBar)
                COMPARE_NEAR(b.bar->y(), -away);
        };
        Finger other(b.list->window());
        other.send(QEventPoint::State::Pressed, 460, 1000 - before);
        Finger finger(b.list->window());
        finger.epoch = other.epoch;
        finger.id = 1;
        finger.beside = &other;
        for (const auto &[time, y] : awayAndBack) {
            finger.send(time == 0 ? QEventPoint::State::Pressed : QEventPoint::State::Updated, y,
                        1000 + time);
            follow();
        }
        QVERIFY(beside.pressed);
        if (both) {
            other.beside = &finger;
            other.send(QEventPoint::State::Updated, 450, finger.time + rest / 2);
            follow();
        }
        const qsizetype beforeTheLift = places.size();
        COMPARE_NEAR(places.last(), at);
        finger.lift(rest);
        follow();
        for (int i = 0; i < 200 && b.list->property("movingVertically").toBool(); ++i) {
            b.scene.step(16);
            follow();
        }
        QVERIFY(!b.list->property("movingVertically").toBool());
        SKIP_IF_ACTIVATION_LOST(b.scene);
        finger.beside = nullptr;
        other.beside = nullptr;
        other.cancel();
        if (!withBar) {
            plain = places;
            continue;
        }
        if (rest == 0)
            QCOMPARE(places.size(), plain.size());
        for (qsizetype i = 0; i < (rest == 0 ? places.size() : beforeTheLift); ++i)
            COMPARE_NEAR(places.at(i), plain.at(i));
        if (rest > 0) {
            COMPARE_NEAR(places.last(), end);
            if (at == 70.0) {
                for (qsizetype i = beforeTheLift; i < places.size(); ++i)
                    COMPARE_NEAR(places.at(i), at);
                QVERIFY2(plain.last() < at - 5.0, qPrintable(QString::number(plain.last())));
            }
        }
        b.scene.step(0);
        b.scene.step(300);
        COMPARE_NEAR(b.bar->y(), 0.0);
    }
}

// A mouse beside a finger that rests: it has the finger's id, and is another device. Neither its
// movements nor its press are the finger's
void tst_SliverAppBarMotion::mouseBesideAFinger_data()
{
    QTest::addColumn<bool>("presses");
    QTest::newRow("hovers") << false;
    QTest::newRow("presses") << true;
}

void tst_SliverAppBarMotion::mouseBesideAFinger()
{
    QFETCH(bool, presses);
    Bar b(QByteArray(), "floating: true; snap: true");
    QVERIFY(QQmlProperty(b.list, QStringLiteral("anchors.bottomMargin")).write(80.0));
    Row beside(b.list->parentItem(), 80, 420);
    QQuickWindow *window = b.list->window();
    Finger finger(window);
    const auto mouse = [&](QEvent::Type type, int x, int milliseconds) {
        const QPointF at(x, 460);
        QWindowSystemInterface::handleMouseEvent<QWindowSystemInterface::SynchronousDelivery>(
                window, finger.epoch + milliseconds, at, window->mapToGlobal(at),
                type == QEvent::MouseButtonPress ? Qt::LeftButton : Qt::NoButton,
                type == QEvent::MouseMove ? Qt::NoButton : Qt::LeftButton, type);
    };
    mouse(QEvent::MouseMove, 300, 0);
    finger.start = 100;
    finger.follow(awayAndBack);
    SKIP_IF_ACTIVATION_LOST(b.scene);
    COMPARE_NEAR(b.bar->y(), -42.0);
    const double at = b.list->property("contentY").toReal();
    if (presses)
        mouse(QEvent::MouseButtonPress, 300, finger.time + 30);
    else
        mouse(QEvent::MouseMove, 310, finger.time + 30);
    QCOMPARE(beside.pressed, presses);
    finger.lift(60);
    if (presses)
        mouse(QEvent::MouseButtonRelease, 300, finger.time + 10);
    for (int i = 0; i < 40; ++i)
        b.scene.step(16);
    COMPARE_NEAR(b.list->property("contentY").toReal(), at);
    COMPARE_NEAR(b.bar->y(), 0.0);
}

// A finger that comes down with the id of the one before, while another stays down, on a list that
// is still flung. Its one movement ends where the one before was lifted, and it has not rested
void tst_SliverAppBarMotion::idUsedAgain()
{
    Bar b(QByteArray(), "floating: true; snap: true");
    QVERIFY(QQmlProperty(b.list, QStringLiteral("anchors.bottomMargin")).write(80.0));
    Row beside(b.list->parentItem(), 80, 420);
    Finger other(b.list->window());
    other.send(QEventPoint::State::Pressed, 460, 0);
    QVERIFY(beside.pressed);
    Finger finger(b.list->window());
    finger.epoch = other.epoch;
    finger.id = 1;
    finger.beside = &other;
    finger.start = 1000;
    finger.follow({ { 0, 380 }, { 16, 350 }, { 32, 310 }, { 48, 250 }, { 64, 184 } });
    finger.lift();
    SKIP_IF_ACTIVATION_LOST(b.scene);
    QVERIFY(b.list->property("movingVertically").toBool());
    finger.start = 1400;
    finger.follow({ { 0, 240 }, { 16, 184 } });
    // it has the list at once, as it was flung
    QVERIFY(b.list->property("draggingVertically").toBool());
    const double at = b.list->property("contentY").toReal();
    finger.lift(16);
    for (int i = 0; i < 40; ++i)
        b.scene.step(16);
    const double way = b.list->property("contentY").toReal() - at;
    QVERIFY2(way > 10.0, qPrintable(QString::number(way)));
    finger.beside = nullptr;
    other.cancel();
}

// A list that has gone to another window: the finger is heard there
void tst_SliverAppBarMotion::anotherWindow()
{
    Bar there({}, {});
    Bar b(QByteArray(), "floating: true; snap: true");
    QQuickItem *page = b.list->parentItem();
    QQuickItem *home = page->parentItem();
    QQuickWindow *window = there.list->window();
    page->setParentItem(window->contentItem());
    QCOMPARE(b.list->window(), window);
    Finger finger(window);
    finger.follow(awayAndBack);
    SKIP_IF_ACTIVATION_LOST(there.scene);
    COMPARE_NEAR(b.bar->y(), -42.0);
    const double at = b.list->property("contentY").toReal();
    finger.lift(60);
    for (int i = 0; i < 40; ++i)
        b.scene.step(16);
    COMPARE_NEAR(b.list->property("contentY").toReal(), at);
    COMPARE_NEAR(b.bar->y(), 0.0);
    page->setParentItem(home);
}

// The list goes while a finger drags it, or the bar goes to another one: the bar is whole then, and
// what becomes of the finger is nothing to it
void tst_SliverAppBarMotion::listLeavesAFinger_data()
{
    QTest::addColumn<bool>("destroyed");
    QTest::newRow("destroyed") << true;
    QTest::newRow("another list") << false;
}

void tst_SliverAppBarMotion::listLeavesAFinger()
{
    QFETCH(bool, destroyed);
    Bar there({}, {});
    delete there.bar;
    Bar b(QByteArray(), "floating: true; snap: true");
    QQuickItem *page = b.list->parentItem();
    Finger finger(b.list->window());
    finger.follow(awayAndBack);
    SKIP_IF_ACTIVATION_LOST(b.scene);
    COMPARE_NEAR(b.bar->y(), -42.0);
    if (destroyed) {
        delete b.list;
        QTRY_COMPARE(b.bar->parentItem(), page);
    } else {
        b.bar->setProperty("scrollTarget", QVariant::fromValue(there.list));
        COMPARE_NEAR(b.list->property("topMargin").toReal(), 0.0);
        COMPARE_NEAR(there.list->property("topMargin").toReal(), 56.0);
    }
    COMPARE_NEAR(b.bar->y(), 0.0);
    finger.lift(60);
    for (int i = 0; i < 40; ++i)
        b.scene.step(16);
    COMPARE_NEAR(b.bar->y(), 0.0);
    if (!destroyed) {
        COMPARE_NEAR(there.list->property("contentY").toReal(), -56.0);
        b.leaveTheList();
        QCOMPARE(b.bar->parentItem(), page);
    }
}

// The Flickable's own word that the user scrolls
void tst_SliverAppBarMotion::wheelBringsItBack()
{
    Bar b(QByteArray(), "floating: true");
    b.scrollTo(1000);
    b.scene.step(0);
    COMPARE_NEAR(b.bar->y(), -56.0);
    QQuickWindow *window = b.list->window();
    const ulong epoch = newEpoch();
    const auto place = [&b] { return b.list->property("contentY").toReal(); };
    double furthest = place();
    for (int i = 0; i < 4; ++i) {
        sendWheel(window, epoch + 50 * i, 0, 120);
        b.scene.step(50);
        furthest = std::min(furthest, place());
    }
    for (int i = 0; i < 1600; ++i) {
        b.scene.step(1);
        furthest = std::min(furthest, place());
    }
    QVERIFY(!b.list->property("movingVertically").toBool());
    QVERIFY(furthest < 1000.0 - 56.0 - 56.0);
    // at its end Flickable puts the content on a whole pixel, by up to 0.75 against its way, and
    // the bar goes with it
    QVERIFY(place() - furthest <= 0.75);
    COMPARE_NEAR(b.bar->y(), furthest - place());
}

// A finger that rests with the content between two pixels: Flickable puts it on the closer one
// below a quarter of a pixel, and otherwise on the one against the way of the finger, which its
// speed has it take (Qt 6.11.3: qquickflickable.cpp:517-529). The bar goes the finger's way all the
// same
void tst_SliverAppBarMotion::settlesOnAPixel_data()
{
    QTest::addColumn<bool>("back");
    QTest::addColumn<double>("from");
    QTest::addColumn<double>("step");
    QTest::newRow("back, the closer one") << true << 300.8 << 0.2;
    QTest::newRow("away, the closer one") << false << 300.2 << -0.2;
    QTest::newRow("back, against the finger") << true << 300.4 << 0.6;
    QTest::newRow("away, against the finger") << false << 300.6 << -0.6;
}

void tst_SliverAppBarMotion::settlesOnAPixel()
{
    QFETCH(bool, back);
    QFETCH(double, from);
    QFETCH(double, step);
    Bar b(QByteArray(), "floating: true; snap: true");
    b.scrollTo(from);
    Finger finger(b.list->window());
    finger.follow(back ? awayAndBack : backAndAway);
    SKIP_IF_ACTIVATION_LOST(b.scene);
    // the Flickable's speed is that of the finger, also while it rests
    b.scene.step(0);
    b.scene.step(16);
    const double speed = b.list->property("verticalVelocity").toReal();
    QVERIFY2(back ? speed < 0.0 : speed > 0.0, qPrintable(QString::number(speed)));
    const double before = b.list->property("contentY").toReal();
    finger.lift(60);
    COMPARE_NEAR(b.list->property("contentY").toReal() - before, step);
    b.scene.step(0);
    b.scene.step(200);
    COMPARE_NEAR(b.bar->y(), back ? 0.0 : -56.0);
}

// What is such a step at the end is a way while the finger drags: it turns by half a pixel, and the
// content comes to a whole one
void tst_SliverAppBarMotion::turnsByHalfAPixel()
{
    Bar b(QByteArray(), "floating: true; snap: true");
    b.scrollTo(300);
    Finger finger(b.list->window());
    finger.follow({ { 0, 380 }, { 16, 350 }, { 32, 310 }, { 48, 250 }, { 64, 170.5 },
                    { 80, 171 } });
    SKIP_IF_ACTIVATION_LOST(b.scene);
    const double at = b.list->property("contentY").toReal();
    COMPARE_NEAR(at, std::round(at));
    COMPARE_NEAR(b.bar->y(), -55.5);
    finger.lift(60);
    COMPARE_NEAR(b.list->property("contentY").toReal(), at);
    b.scene.step(0);
    b.scene.step(200);
    COMPARE_NEAR(b.bar->y(), 0.0);
}

// Steps of less than a pixel are a way as well, unless they end on a whole one
void tst_SliverAppBarMotion::slowFling()
{
    Bar b(QByteArray(), "floating: true; snap: true");
    b.scrollTo(1000);
    b.scene.step(0);
    COMPARE_NEAR(b.bar->y(), -56.0);
    const double from = b.list->property("contentY").toReal();
    QMetaObject::invokeMethod(b.list, "flick", Q_ARG(double, 0.0), Q_ARG(double, 300.0));
    double before = from;
    for (int i = 0; i < 2000 && b.list->property("movingVertically").toBool(); ++i) {
        b.scene.step(1);
        const double at = b.list->property("contentY").toReal();
        QVERIFY2(std::abs(at - before) < 1.0, qPrintable(QString::number(at - before)));
        before = at;
    }
    QVERIFY(!b.list->property("movingVertically").toBool());
    QVERIFY2(from - before > 5.0, qPrintable(QString::number(from - before)));
    b.scene.step(0);
    b.scene.step(200);
    COMPARE_NEAR(b.bar->y(), 0.0);
}

// A step of whole pixels that is no such one: a wheel turns the way after a fling, also when all of
// its way comes in a single frame
void tst_SliverAppBarMotion::wheelTurnsTheWay()
{
    Bar b(QByteArray(), "floating: true; snap: true");
    // above Flickable's limit a wheel goes by pixels (Qt 6.11.3: qquickflickable.cpp, wheelEvent())
    b.list->setProperty("wheelDeceleration", 20000.0);
    b.scrollTo(600);
    Finger finger(b.list->window());
    finger.follow(awayAndBack);
    SKIP_IF_ACTIVATION_LOST(b.scene);
    finger.lift();
    for (int i = 0; i < 100; ++i)
        b.scene.step(16);
    COMPARE_NEAR(b.bar->y(), 0.0);
    const double before = b.list->property("contentY").toReal();
    QCOMPARE(before, std::round(before));
    sendWheel(b.list->window(), newEpoch(), 0, -60);
    b.scene.step(0);
    b.scene.step(1000);
    const double way = b.list->property("contentY").toReal() - before;
    QVERIFY2(way >= 1.0 && way < 56.0 && way == std::round(way), qPrintable(QString::number(way)));
    b.scene.step(0);
    b.scene.step(300);
    COMPARE_NEAR(b.bar->y(), -56.0);
}

// The bar gets another height on its way back, and the list keeps its place
void tst_SliverAppBarMotion::heightDuringASnap()
{
    Bar b(QByteArray(), "floating: true; snap: true");
    b.userScrolls(true);
    b.scrollTo(300);
    b.scrollTo(290);
    b.userScrolls(false);
    b.scene.step(0);
    b.scene.step(50);
    QVERIFY(b.bar->y() > -46.0 && b.bar->y() < 0.0);
    b.bar->setProperty("toolbarHeight", 80.0);
    COMPARE_NEAR(b.list->property("topMargin").toReal(), 80.0);
    COMPARE_NEAR(b.list->property("contentY").toReal() + 80.0, 290.0);
    b.scene.step(200);
    COMPARE_NEAR(b.bar->y(), 0.0);
    COMPARE_NEAR(b.bar->height(), 80.0);
}

void tst_SliverAppBarMotion::title_data()
{
    QTest::addColumn<QByteArray>("theme");
    QTest::newRow("material 3") << QByteArray();
    QTest::newRow("expressive") << expressive;
}

void tst_SliverAppBarMotion::title()
{
    QFETCH(QByteArray, theme);
    Bar b(theme, "variant: SliverAppBar.Large");
    COMPARE_NEAR(b.title()->opacity(), 0.0);
    b.scrollTo(88);
    b.scene.step(100);
    COMPARE_NEAR(b.title()->opacity(), 0.0);
    b.scrollTo(100);
    b.scene.step(0);
    static constexpr Cubic curve { 0.2, 0.0, 0.0, 1.0 };
    double time = 0.0;
    for (const int ms : steps) {
        b.scene.step(ms);
        time += ms;
        // Qt evaluates the curve with its own error bound
        QVERIFY2(std::abs(b.title()->opacity() - curve.transform(time / 500.0)) < 0.005,
                 qPrintable(QString::number(time)));
    }
    b.scene.step(500);
    COMPARE_NEAR(b.title()->opacity(), 1.0);
}

void tst_SliverAppBarMotion::fill_data()
{
    QTest::addColumn<QByteArray>("theme");
    QTest::addColumn<QByteArray>("type");
    QTest::addColumn<bool>("standardScheme");
    QTest::newRow("AppBar") << expressive << QByteArray("AppBar") << false;
    QTest::newRow("AppBar, standard scheme") << standard << QByteArray("AppBar") << true;
    QTest::newRow("SliverAppBar") << expressive << QByteArray("SliverAppBar") << false;
}

void tst_SliverAppBarMotion::fill()
{
    QFETCH(QByteArray, theme);
    QFETCH(QByteArray, type);
    QFETCH(bool, standardScheme);
    Bar b(theme, type == "AppBar" ? QByteArray() : QByteArray("pinned: true"), type);
    const double rest = b.fill().redF();
    b.scrollTo(200);
    // still the color of rest: the way has begun and no time has passed
    COMPARE_NEAR(b.fill().redF(), rest);
    b.scene.step(0);
    double previous = rest;
    double time = 0.0;
    QList<double> seen;
    for (const int ms : steps) {
        b.scene.step(ms);
        time += ms;
        QVERIFY(b.fill().redF() <= previous);
        previous = b.fill().redF();
        seen.append(previous);
    }
    b.scene.step(1000);
    const double under = b.fill().redF();
    QVERIFY(under < rest);
    const SpringSimulation way(standardScheme ? Springs::standardDefaultEffects
                                              : Springs::expressiveDefaultEffects,
                               0.0, 1.0, 0.0);
    time = 0.0;
    for (qsizetype i = 0; i < seen.size(); ++i) {
        time += steps[i];
        const double share = way.x(time / 1000.0);
        // a color keeps 16 bits of a channel
        QVERIFY2(std::abs(seen.at(i) - (rest + (under - rest) * share)) < 5e-5,
                 qPrintable(QStringLiteral("%1 ms: %2").arg(time).arg(seen.at(i))));
    }
    b.scrollTo(0);
    b.scene.step(0);
    b.scene.step(1000);
    COMPARE_NEAR(b.fill().redF(), rest);
}

void tst_SliverAppBarMotion::fillTurnsOnTheWay()
{
    Bar b(expressive, QByteArray(), "AppBar");
    const double rest = b.fill().redF();
    b.scrollTo(200);
    b.scene.step(0);
    b.scene.step(40);
    const double turned = b.fill().redF();
    QVERIFY(turned < rest);
    b.scrollTo(0);
    COMPARE_NEAR(b.fill().redF(), turned);
    b.scene.step(1000);
    COMPARE_NEAR(b.fill().redF(), rest);
}

void tst_SliverAppBarMotion::fillOfAMaterial3BarIsAtOnce()
{
    Bar small(QByteArray(), QByteArray(), "AppBar");
    const double rest = small.fill().redF();
    const double under = small.red(200);
    QVERIFY(under < rest);
    small.scene.step(500);
    COMPARE_NEAR(small.fill().redF(), under);

    Bar large(expressive, "variant: SliverAppBar.Large");
    const double before = large.fill().redF();
    const double after = large.red(200);
    QVERIFY(after < before);
    large.scene.step(500);
    COMPARE_NEAR(large.fill().redF(), after);
}

// Made over a list that is scrolled, a bar has its look from the start
void tst_SliverAppBarMotion::startsWhereItIs()
{
    Bar b(expressive, "variant: SliverAppBar.Large", "SliverAppBar", 300);
    COMPARE_NEAR(b.bar->height(), 64.0);
    COMPARE_NEAR(b.title()->opacity(), 1.0);
    COMPARE_NEAR(b.list->property("contentY").toReal() + 152.0, 300.0);
}

// The fill of a small bar, which has a way otherwise
void tst_SliverAppBarMotion::smallBarStartsWhereItIs()
{
    Bar b(expressive, "pinned: true", "SliverAppBar", 300);
    const double under = b.fill().redF();
    b.scene.step(1000);
    COMPARE_NEAR(b.fill().redF(), under);
    QVERIFY(b.red(0) == under);
    b.scene.step(0);
    b.scene.step(1000);
    QVERIFY(b.fill().redF() > under);
}

void tst_SliverAppBarMotion::destroyedOnTheWay()
{
    Bar b(expressive, "floating: true; snap: true; pinned: true");
    b.userScrolls(true);
    b.scrollTo(300);
    b.scrollTo(280);
    b.userScrolls(false);
    b.scene.step(30);
    delete b.bar;
    b.scene.step(100);
    COMPARE_NEAR(b.list->property("topMargin").toReal(), 0.0);
    // the list is scrolled as far as it was
    COMPARE_NEAR(b.list->property("contentY").toReal(), 280.0);
}

int main(int argc, char **argv)
{
    return steppedSceneMain<tst_SliverAppBarMotion>(argc, argv);
}

#include "tst_sliverappbarmotion.moc"
