// SPDX-License-Identifier: BSD-3-Clause
// Quick swipes, taps that tremble and slanting strokes on a CarouselView that rests on its items
// (gesture/swipes.h), and two fingers on a touchpad.
#include "../gesture/swipes.h"

#include <utility>

class tst_CarouselViewSwipes : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void restsAsTheSource_data() { addSwipeRows(); }
    void restsAsTheSource();
    void anyWay_data();
    void anyWay();
    void listAtAnEnd_data();
    void listAtAnEnd();
    void laidOutInADrag_data();
    void laidOutInADrag();
    void atItsEnds_data();
    void atItsEnds();
    void caughtOnItsWayBack();
    void laidOutOnItsWayBack();
    void momentumIsNoFling_data();
    void momentumIsNoFling();
};

void tst_CarouselViewSwipes::initTestCase()
{
    // the first window of the program loses its activation (steppedscene.h)
    SteppedScene scene("Item { width: 100; height: 100 }");
    QVERIFY(scene.isValid());
    QTest::qWait(50);
}

void tst_CarouselViewSwipes::restsAsTheSource()
{
    playSwipes("CarouselView { objectName: \"view\"; width: 300; height: 200; padding: 0\n"
               "itemExtent: 300; itemSnapping: true; enableSplash: false",
               10, [](const SteppedScene &scene) {
                   auto *view = scene.find(QStringLiteral("view"));
                   view->property("flickable").value<QQuickItem *>()->setProperty("contentX", 0.0);
               });
}

static QByteArray carouselQml(const QByteArray &properties, const QByteArray &item = "Item { }")
{
    return "Item { width: 300; height: 300; Theme.brightness: Theme.Light\n"
           "Theme.platform: Theme.Android\n"
           "CarouselView { objectName: \"view\"; width: 300; height: 300; padding: 0\n"
           "itemSnapping: true; enableSplash: false\n"
            + properties + "\nRepeater { model: 10; " + item + " } } }";
}

// Where the content lies, along x or y
static double placeOf(const SteppedScene &scene, const char *axis)
{
    const auto *view = scene.find(QStringLiteral("view"));
    return view->property("flickable").value<QQuickItem *>()->property(axis).toDouble();
}

// What was changed is laid out with a frame of the window, and that takes no time of the animations
static void settle(SteppedScene &scene)
{
    scene.frame();
    for (int i = 0; i < 120; ++i)
        scene.step(16);
}

// After a rest it has no velocity
static void liftAtRest(QQuickWindow *window, ulong time, QPointF at)
{
    QElapsedTimer rests;
    rests.start();
    while (rests.elapsed() < 100)
        QCoreApplication::processEvents();
    touchAt(window, time + 100, QEventPoint::Released, at);
}

// Steps of 20 pixels, the last one shorter, each 8 ms and with a frame, and a rest before the lift
static Swipe slowly(int way)
{
    Swipe slow { "slowly", Swipe::Plain, 120, {}, { 1, 1, 1 } };
    for (int gone = 0; gone < way;) {
        gone = std::min(gone + 20, way);
        slow.steps.append({ int(slow.steps.size() + 1) * 8, -double(gone), 0 });
    }
    slow.steps.append({ slow.steps.constLast().time + 100, -double(way), 0 });
    return slow;
}

// Backwards, down, without an end: a swipe goes on by an item, and so does a slow way of 180. That
// one is past the middle by the finger, 160 of 300, and not by what is seen, 140.
void tst_CarouselViewSwipes::anyWay_data()
{
    QTest::addColumn<QByteArray>("properties");
    // the finger's to the next item, and the content's
    QTest::addColumn<QPoint>("way");
    QTest::addColumn<int>("goes");
    const struct
    {
        const char *name;
        QByteArray properties;
        QPoint way;
        int goes;
    } rows[] = {
        { "plain", "", { -1, 0 }, 300 },
        { "reverse", "reverse: true", { 1, 0 }, -300 },
        { "mirrored", "LayoutMirroring.enabled: true", { 1, 0 }, -300 },
        { "vertical", "orientation: Qt.Vertical", { 0, -1 }, 300 },
        { "vertical, reverse", "orientation: Qt.Vertical; reverse: true", { 0, 1 }, -300 },
        { "infinite", "infinite: true", { -1, 0 }, 300 },
    };
    for (const auto &row : rows)
        QTest::addRow("%s", row.name) << row.properties << row.way << row.goes;
}

void tst_CarouselViewSwipes::anyWay()
{
    QFETCH(QByteArray, properties);
    QFETCH(QPoint, way);
    QFETCH(int, goes);
    const char *axis = way.x() ? "contentX" : "contentY";
    for (const Swipe &stroke : { swipeNamed("swipe 80ms 120Hz 100,0"), slowly(180) }) {
        Swipe turned = stroke;
        for (Swipe::Step &step : turned.steps)
            step = { step.time, -step.x * way.x(), -step.x * way.y() };
        bool played = false;
        for (int attempt = 0; attempt < 20 && !played; ++attempt) {
            SteppedScene scene(carouselQml("itemExtent: 300; " + properties));
            QVERIFY(scene.isValid());
            QTest::qWait(20);
            settle(scene);
            const double before = placeOf(scene, axis);
            SwipePlayer player(scene.root()->window());
            player.play(turned, QPointF(150, 150) - 90 * QPointF(way), 120, 0.25);
            SKIP_IF_ACTIVATION_LOST(scene);
            if (player.heldUp())
                continue;
            played = true;
            QCoreApplication::processEvents();
            settle(scene);
            QVERIFY2(std::abs(placeOf(scene, axis) - before - goes) < 0.01,
                     qPrintable(QStringLiteral("%1: %2").arg(QLatin1String(stroke.name))
                                        .arg(placeOf(scene, axis) - before)));
        }
        if (!played)
            QSKIP("The machine is too busy for a lift within 40 ms.");
    }
}

// A slanting finger that is a list's in the source pulls the carousel to its end all the same: it
// goes back to the item it was on
void tst_CarouselViewSwipes::listAtAnEnd_data()
{
    QTest::addColumn<int>("from");
    QTest::addColumn<int>("end");
    QTest::newRow("first") << 100 << 0;
    QTest::newRow("last") << 600 << 700;
}

void tst_CarouselViewSwipes::listAtAnEnd()
{
    QFETCH(int, from);
    QFETCH(int, end);
    SteppedScene scene(carouselQml("itemExtent: 100",
                                   "ListView { model: 20; delegate: MouseArea { width: 100\n"
                                   "height: 60 } }"));
    QVERIFY(scene.isValid());
    QTest::qWait(20);
    auto *flickable = scene.find(QStringLiteral("view"))->property("flickable")
                              .value<QQuickItem *>();
    flickable->setProperty("contentX", from);
    settle(scene);
    QCOMPARE(placeOf(scene, "contentX"), double(from));
    const int side = end < from ? 1 : -1;
    QQuickWindow *window = scene.root()->window();
    SwipePlayer player(window);
    const QPointF press(150 - 120 * side, 200);
    ulong time = SwipePlayer::later();
    touchAt(window, time, QEventPoint::Pressed, press);
    QPointF at;
    // The first move is past Qt's drag distance sideways and not down, so the Flickable has it. The
    // second one is the first past the 18 px, both ways, which makes it the list's in the source.
    for (const QPointF way : { QPointF(16, -9), QPointF(40, -30), QPointF(100, -60),
                               QPointF(170, -60), QPointF(230, -60) }) {
        at = press + QPointF(way.x() * side, way.y());
        time += 8;
        touchAt(window, time, QEventPoint::Updated, at);
        player.draw();
    }
    QCOMPARE(placeOf(scene, "contentX"), double(end));
    touchAt(window, time + 8, QEventPoint::Released, at);
    SKIP_IF_ACTIVATION_LOST(scene);
    QCoreApplication::processEvents();
    settle(scene);
    QCOMPARE(placeOf(scene, "contentX"), double(from));
}

// It keeps its place among the items when it is laid out anew in a drag (carousel.dart:1702-1712),
// and only the finger's way after that counts in the new measure
void tst_CarouselViewSwipes::laidOutInADrag_data()
{
    QTest::addColumn<QByteArray>("properties");
    QTest::addColumn<int>("before");
    QTest::addColumn<int>("after");
    QTest::addColumn<int>("item");
    // 1 + 110 / 300 and 10 / 150 more; by the whole way 300 + 120 of 150, the third one
    QTest::newRow("extent") << QByteArray("itemExtent: carousel.turned ? 150 : 300")
                            << 130 << 10 << 1;
    // The finger goes on the same way, and that is back. 110 / 300 and 100 / 300 the other way; by
    // the whole way 210 / 300 the other way. Then 210 / 300 and 30 / 300 the other way, on another
    // item.
    for (const auto &[name, property] :
         { std::pair("reverse", "reverse: carousel.turned"),
           std::pair("mirrored", "LayoutMirroring.enabled: carousel.turned") }) {
        const QByteArray properties = "itemExtent: 300; " + QByteArray(property);
        QTest::addRow("%s", name) << properties << 130 << 100 << 1;
        QTest::addRow("%s, on another item", name) << properties << 230 << 30 << 2;
    }
}

void tst_CarouselViewSwipes::laidOutInADrag()
{
    QFETCH(QByteArray, properties);
    QFETCH(int, before);
    QFETCH(int, after);
    QFETCH(int, item);
    SteppedScene scene(carouselQml("id: carousel; property bool turned: false; initialItem: 1\n"
                                   + properties));
    QVERIFY(scene.isValid());
    QTest::qWait(20);
    settle(scene);
    auto *view = scene.find(QStringLiteral("view"));
    QCOMPARE(view->property("leadingItem").toInt(), 1);
    QQuickWindow *window = scene.root()->window();
    SwipePlayer player(window);
    const QPointF press(280, 150);
    ulong time = SwipePlayer::later();
    touchAt(window, time, QEventPoint::Pressed, press);
    for (int gone = 5; gone <= before + after; gone += 5) {
        time += 8;
        touchAt(window, time, QEventPoint::Updated, press - QPointF(gone, 0));
        player.draw();
        if (gone == before) {
            view->setProperty("turned", true);
            player.draw();
            player.draw();
        }
    }
    liftAtRest(window, time, press - QPointF(before + after, 0));
    SKIP_IF_ACTIVATION_LOST(scene);
    QCoreApplication::processEvents();
    settle(scene);
    QCOMPARE(view->property("leadingItem").toInt(), item);
    const double extent = view->property("itemExtent").toDouble();
    QVERIFY(std::abs(std::remainder(placeOf(scene, "contentX"), extent)) < 0.01);
}

// The last place is no item's here, and the finger has brought it there by 110 while the Flickable
// is at 90: it stays at the end and does not go back to an item (carousel.dart:1564-1567). The
// first place is one.
void tst_CarouselViewSwipes::atItsEnds_data()
{
    QTest::addColumn<bool>("reverse");
    QTest::addColumn<int>("from");
    QTest::addColumn<int>("way");
    QTest::addColumn<int>("end");
    for (const bool reverse : { false, true }) {
        const char *how = reverse ? ", reverse" : "";
        QTest::addRow("last%s", how) << reverse << 1500 << 130 << 1600;
        QTest::addRow("first%s", how) << reverse << 300 << -330 << 0;
    }
}

void tst_CarouselViewSwipes::atItsEnds()
{
    QFETCH(bool, reverse);
    QFETCH(int, from);
    QFETCH(int, way);
    QFETCH(int, end);
    SteppedScene scene("Item { width: 800; height: 300; Theme.brightness: Theme.Light\n"
                       "Theme.platform: Theme.Android\n"
                       "CarouselView { objectName: \"view\"; width: 800; height: 300; padding: 0\n"
                       "itemSnapping: true; enableSplash: false; itemExtent: 300; reverse: "
                       + QByteArray(reverse ? "true" : "false")
                       + "\nRepeater { model: 8; Item { } } } }");
    QVERIFY(scene.isValid());
    QTest::qWait(20);
    const int sign = reverse ? -1 : 1;
    scene.find(QStringLiteral("view"))->property("flickable").value<QQuickItem *>()
            ->setProperty("contentX", from * sign);
    settle(scene);
    QCOMPARE(placeOf(scene, "contentX"), double(from * sign));
    QQuickWindow *window = scene.root()->window();
    SwipePlayer player(window);
    const QPointF press(400, 150);
    const auto at = [&](int gone) {
        return press - QPointF((way > 0 ? gone : -gone) * sign, 0);
    };
    ulong time = SwipePlayer::later();
    touchAt(window, time, QEventPoint::Pressed, press);
    for (int gone = 0; gone < std::abs(way);) {
        gone = std::min(gone + 20, std::abs(way));
        time += 8;
        touchAt(window, time, QEventPoint::Updated, at(gone));
        player.draw();
    }
    // the Flickable is not there yet
    QVERIFY(std::abs(placeOf(scene, "contentX") - end * sign) > 1);
    liftAtRest(window, time, at(std::abs(way)));
    SKIP_IF_ACTIVATION_LOST(scene);
    QCoreApplication::processEvents();
    settle(scene);
    QCOMPARE(placeOf(scene, "contentX"), double(end * sign));
}

// Pulled over its start it is on its way back when the finger comes down again. Then it rests by
// what is seen and not by the finger's way, as the pages of a TabBarView do. The finger goes until
// the two are on either side of the middle between two items.
void tst_CarouselViewSwipes::caughtOnItsWayBack()
{
    SteppedScene scene(carouselQml("itemExtent: 300; Theme.platform: Theme.IOS"));
    QVERIFY(scene.isValid());
    QTest::qWait(20);
    settle(scene);
    const auto *flickable = scene.find(QStringLiteral("view"))->property("flickable")
                                    .value<QQuickItem *>();
    QQuickWindow *window = scene.root()->window();
    SwipePlayer player(window);
    ulong time = SwipePlayer::later();
    touchAt(window, time, QEventPoint::Pressed, QPointF(60, 150));
    for (int gone = 20; gone <= 200; gone += 20) {
        time += 8;
        touchAt(window, time, QEventPoint::Updated, QPointF(60 + gone, 150));
        player.draw();
    }
    liftAtRest(window, time, QPointF(260, 150));
    scene.step(16);
    scene.step(16);

    const QPointF press(290, 150);
    time = SwipePlayer::later();
    touchAt(window, time, QEventPoint::Pressed, press);
    const double held = placeOf(scene, "contentX");
    QVERIFY(flickable->property("moving").toBool());
    QVERIFY2(held < -5, qPrintable(QString::number(held)));
    double gone = 0;
    const auto moveTo = [&](double way) {
        gone = way;
        time += 8;
        touchAt(window, time, QEventPoint::Updated, press - QPointF(gone, 0));
        player.draw();
    };
    // the first step passes the 18 px and does not count
    const auto byTheFinger = [&] { return held + gone - 20; };
    while (byTheFinger() < 100)
        moveTo(gone + 20);
    const double apart = placeOf(scene, "contentX") - byTheFinger();
    QVERIFY2(std::abs(apart) > 5, qPrintable(QString::number(apart)));
    moveTo(gone + 150 - apart / 2 - byTheFinger());
    const double seen = placeOf(scene, "contentX");
    QVERIFY2((seen < 150) != (byTheFinger() < 150), qPrintable(QString::number(seen)));
    liftAtRest(window, time, press - QPointF(gone, 0));
    SKIP_IF_ACTIVATION_LOST(scene);
    QCoreApplication::processEvents();
    settle(scene);
    QCOMPARE(placeOf(scene, "contentX"), seen < 150 ? 0.0 : 300.0);
}

// Pulled over its far end and let go, and it has another extent before it is back: the eighth item
// goes on leading, and it comes to rest on it (carousel.dart:1702-1712)
void tst_CarouselViewSwipes::laidOutOnItsWayBack()
{
    SteppedScene scene(carouselQml("itemExtent: 150; initialItem: 8; Theme.platform: Theme.IOS"));
    QVERIFY(scene.isValid());
    QTest::qWait(20);
    settle(scene);
    QCOMPARE(placeOf(scene, "contentX"), 1200.0);
    auto *view = scene.find(QStringLiteral("view"));
    const auto *flickable = view->property("flickable").value<QQuickItem *>();
    QQuickWindow *window = scene.root()->window();
    SwipePlayer player(window);
    const QPointF press(200, 150);
    ulong time = SwipePlayer::later();
    touchAt(window, time, QEventPoint::Pressed, press);
    for (int gone = 20; gone <= 100; gone += 20) {
        time += 8;
        touchAt(window, time, QEventPoint::Updated, press - QPointF(gone, 0));
        player.draw();
    }
    liftAtRest(window, time, press - QPointF(100, 0));
    SKIP_IF_ACTIVATION_LOST(scene);
    scene.step(16);
    QVERIFY(flickable->property("moving").toBool());
    QVERIFY(placeOf(scene, "contentX") > 1205);
    QCOMPARE(placeOf(scene, "contentWidth"), 1500.0);
    view->setProperty("itemExtent", 300);
    scene.frame();
    QCOMPARE(placeOf(scene, "contentWidth"), 3000.0);
    settle(scene);
    QCOMPARE(view->property("leadingItem").toInt(), 8);
    QCOMPARE(placeOf(scene, "contentX"), 2400.0);
}

// As on the pages of a TabBarView (tabs/tst_tabbarviewtouchpad.cpp): it takes the item it is
// nearest to when the momentum has died out, and not the one after it. A known difference: the
// source drops the momentum.
void tst_CarouselViewSwipes::momentumIsNoFling_data()
{
    QTest::addColumn<bool>("inTheScroll");
    QTest::newRow("momentum in the fingers' scroll") << true;
    QTest::newRow("momentum as a scroll of its own") << false;
}

void tst_CarouselViewSwipes::momentumIsNoFling()
{
    QFETCH(bool, inTheScroll);
    SteppedScene scene("Item { width: 300; height: 200; Theme.brightness: Theme.Light\n"
                       "Theme.platform: Theme.MacOS\n"
                       "CarouselView { objectName: \"view\"; width: 300; height: 200; padding: 0\n"
                       "itemExtent: 300; itemSnapping: true; enableSplash: false\n"
                       "Item { } Item { } Item { } Item { } Item { } } }");
    QVERIFY(scene.isValid());
    const auto *view = scene.find(QStringLiteral("view"));
    QVERIFY(view);
    const auto *flickable = view->property("flickable").value<QQuickItem *>();
    QVERIFY(flickable);
    scene.step(16);

    quint64 time = 1000;
    const auto wheel = [&](Qt::ScrollPhase phase, int dx) {
        panAt(scene.root()->window(), time, phase, QPoint(dx, 0), QPointF(150, 100));
        time += 8;
    };
    wheel(Qt::ScrollBegin, 0);
    for (int i = 0; i < 8; ++i)
        wheel(Qt::ScrollUpdate, -8);
    QVERIFY(flickable->property("dragging").toBool());
    if (!inTheScroll)
        wheel(Qt::ScrollEnd, 0);
    wheel(inTheScroll ? Qt::ScrollUpdate : Qt::ScrollBegin, -16);
    // 64 px of the fingers and about 300 of the momentum: 1.2 items
    for (int i = 0; i < 19; ++i)
        wheel(Qt::ScrollMomentum, -15);
    wheel(Qt::ScrollEnd, 0);
    QVERIFY(!flickable->property("dragging").toBool());
    // until it rests; it may not have begun with the first step
    for (int i = 0; i < 250; ++i) {
        const double before = flickable->property("contentX").toDouble();
        scene.step(16);
        if (i > 30 && before == flickable->property("contentX").toDouble())
            break;
    }
    QCOMPARE(flickable->property("contentX").toDouble(), 300.0);
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_CarouselViewSwipes>(argc, argv);
}

#include "tst_carouselviewswipes.moc"
