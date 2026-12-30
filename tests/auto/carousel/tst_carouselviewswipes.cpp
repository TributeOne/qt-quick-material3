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
    void ontoOneOnItsWay_data();
    void ontoOneOnItsWay();
    void slantOntoOneOnItsWay();
    void laidOutUnderAFinger();
    void laidOutOnItsWay_data();
    void laidOutOnItsWay();
    void ontoOneInPages_data();
    void ontoOneInPages();
    void elsewhereUnderAFinger_data();
    void elsewhereUnderAFinger();
    void noneToDrag_data();
    void noneToDrag();
    void withoutSnapping();
    void goesOnFromWhereItIs_data();
    void goesOnFromWhereItIs();
    void writtenByTheApp_data();
    void writtenByTheApp();
    void goesBackToWhereItWasCaught();
    void secondFingerComesAndGoes();
    void caughtItRestsAsSeen();
    void momentumIsNoFling_data();
    void momentumIsNoFling();
    void touchpadPastItsEnd_data();
    void touchpadPastItsEnd();
    void panIsOver_data();
    void panIsOver();
    void appTakesItInAPan();
    void touchpadUpToItsEnd_data();
    void touchpadUpToItsEnd();
    void momentumPastItsEnd_data();
    void momentumPastItsEnd();
    void pageAroundItsEnd_data();
    void pageAroundItsEnd();
    void pageAlongIt_data();
    void pageAlongIt();
    void touchpadWithoutSnapping();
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
// what is seen and not by the finger's way: over an end a finger moves it less than that. The
// finger goes until the two are on either side of the middle between two items.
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

// As on the pages of a TabBarView (tabs/tst_tabbarviewswipes.cpp, ontoPagesOnTheirWay()): from
// where it is as the finger comes down, and every pixel of the finger counts
void tst_CarouselViewSwipes::ontoOneOnItsWay_data()
{
    QTest::addColumn<QByteArray>("platform");
    for (const char *platform : { "Android", "IOS", "MacOS" })
        QTest::addRow("%s", platform) << QByteArray(platform);
}

void tst_CarouselViewSwipes::ontoOneOnItsWay()
{
    QFETCH(QByteArray, platform);
    const char *names[] = { oneMove(platform), "swipe 50ms 60Hz 100,0" };
    for (const double from : { 2.45, 2.70, 2.82 }) {
        // two strokes, and each to both sides
        for (int stroke = 0; stroke < 4; ++stroke) {
            const bool back = stroke % 2;
            for (int attempt = 0;; ++attempt) {
                SteppedScene scene(carouselQml("itemExtent: 300; initialItem: 2\n"
                                               "Theme.platform: Theme." + platform));
                QVERIFY(scene.isValid());
                QTest::qWait(20);
                settle(scene);
                SwipePlayer player(scene.root()->window());
                player.play(swipeNamed("swipe 80ms 120Hz 100,0"), QPointF(240, 150), 120, 0.5);
                bool heldUp = player.heldUp();
                for (int i = 0; i < 90 && placeOf(scene, "contentX") < from * 300; ++i)
                    scene.step(4);
                const double pressed = placeOf(scene, "contentX") / 300;
                player.letTimePass();
                player.play(swipeNamed(names[stroke / 2], back), QPointF(back ? 60 : 240, 150), 60,
                            afterTwoMoves);
                SKIP_IF_ACTIVATION_LOST(scene);
                heldUp |= player.heldUp();
                if (heldUp && attempt < 20)
                    continue;
                if (heldUp)
                    QSKIP("The machine is too busy for a lift within 40 ms.");
                QVERIFY2(pressed >= from && pressed < from + 0.04,
                         qPrintable(QString::number(pressed)));
                QCoreApplication::processEvents();
                settle(scene);
                QCOMPARE(placeOf(scene, "contentX"), back ? 600.0 : from < 2.8 ? 900.0 : 1200.0);
                break;
            }
        }
    }
}

// A slanting finger is the carousel's there, though a list lies in it. Where the app has written
// the place on the way it lies still, and the finger is the list's.
void tst_CarouselViewSwipes::slantOntoOneOnItsWay()
{
    for (const bool written : { false, true }) {
        for (int attempt = 0;; ++attempt) {
            SteppedScene scene(carouselQml("itemExtent: 300; initialItem: 2",
                                           "ListView { model: 20\n"
                                           "delegate: MouseArea { width: 300; height: 60 } }"));
            QVERIFY(scene.isValid());
            QTest::qWait(20);
            settle(scene);
            QQuickWindow *window = scene.root()->window();
            SwipePlayer player(window);
            player.play(swipeNamed("swipe 80ms 120Hz 100,0"), QPointF(240, 150), 120, 0.5);
            for (int i = 0; i < 90 && placeOf(scene, "contentX") < 735; ++i)
                scene.step(4);
            const double pressed = placeOf(scene, "contentX");
            bool quick = !player.heldUp();
            if (written) {
                // not 900, where it was going: there it comes to rest by itself
                scene.find(QStringLiteral("view"))->property("flickable").value<QQuickItem *>()
                        ->setProperty("contentX", 1200);
                scene.frame();
            }
            quick &= slantToTheLeft(window, player, QPointF(240, 200));
            SKIP_IF_ACTIVATION_LOST(scene);
            if (!quick && attempt < 20)
                continue;
            if (!quick)
                QSKIP("The machine is too busy for a lift within 40 ms.");
            QVERIFY2(pressed >= 735 && pressed < 747, qPrintable(QString::number(pressed)));
            QCoreApplication::processEvents();
            settle(scene);
            QCOMPARE(placeOf(scene, "contentX"), written ? 1200.0 : 900.0);
            break;
        }
    }
}

// The second item goes on leading as the extent changes under a resting finger. A swipe of one move
// goes on from there, by 33 of 150 and half an item.
void tst_CarouselViewSwipes::laidOutUnderAFinger()
{
    // two directions of the layout, and the stroke to both sides in each
    for (int row = 0; row < 4; ++row) {
        const bool reverse = row / 2;
        const bool back = row % 2;
        const double sign = reverse ? -1.0 : 1.0;
        for (int attempt = 0;; ++attempt) {
            SteppedScene scene(carouselQml(QByteArray("itemExtent: 300; initialItem: 2\n"
                                                      "Theme.platform: Theme.IOS; reverse: ")
                                           + (reverse ? "true" : "false")));
            QVERIFY(scene.isValid());
            QTest::qWait(20);
            settle(scene);
            QCOMPARE(placeOf(scene, "contentX"), 600.0 * sign);
            QQuickWindow *window = scene.root()->window();
            SwipePlayer player(window);
            const QPointF press(back ? 60 : 240, 150);
            const ulong time = SwipePlayer::later();
            touchAt(window, time, QEventPoint::Pressed, press);
            scene.find(QStringLiteral("view"))->setProperty("itemExtent", 150);
            settle(scene);
            QCOMPARE(placeOf(scene, "contentX"), 300.0 * sign);
            const bool quick = strokeOfOneMove(window, player, swipeNamed(twoEvents, back), press,
                                               time + 2000);
            SKIP_IF_ACTIVATION_LOST(scene);
            if (!quick && attempt < 20)
                continue;
            if (!quick)
                QSKIP("The machine is too busy for a lift within 40 ms.");
            QCoreApplication::processEvents();
            settle(scene);
            QCOMPARE(placeOf(scene, "contentX"), (back == reverse ? 450.0 : 150.0) * sign);
            break;
        }
    }
}

// Laid out anew under a finger that came down while it was on its way, it goes on from where that
// finger has held it, 2.45 items, in the new measure. All of the finger's way counts, or in a list
// what comes after the 18 px, which is nothing of one move. Measured in the source with this
// stroke. So it is where the app had sent it on that way before the finger came down. The finger is
// on the item 3, which stays in view in the new measure: one that is hidden loses it.
void tst_CarouselViewSwipes::laidOutOnItsWay_data()
{
    QTest::addColumn<bool>("inAList");
    QTest::addColumn<bool>("sent");
    QTest::addColumn<double>("on");
    QTest::addColumn<double>("back");
    QTest::newRow("alone") << false << false << 450.0 << 300.0;
    QTest::newRow("in a list") << true << false << 300.0 << 300.0;
    QTest::newRow("sent by the app") << false << true << 450.0 << 300.0;
}

void tst_CarouselViewSwipes::laidOutOnItsWay()
{
    QFETCH(bool, inAList);
    QFETCH(bool, sent);
    QFETCH(double, on);
    QFETCH(double, back);
    QByteArray qml = carouselQml("itemExtent: 300; initialItem: 2; id: view; property int lost: 0",
                                 "MouseArea { onCanceled: ++view.lost }");
    if (inAList) {
        qml.replace("CarouselView {", "Flickable { width: 300; height: 300; contentHeight: 2200\n"
                                      "flickableDirection: Flickable.VerticalFlick\n"
                                      "CarouselView {");
        qml += " }";
    }
    for (const bool goesBack : { false, true }) {
        for (int attempt = 0;; ++attempt) {
            SteppedScene scene(qml);
            QVERIFY(scene.isValid());
            QTest::qWait(20);
            settle(scene);
            QQuickWindow *window = scene.root()->window();
            SwipePlayer player(window);
            auto *view = scene.find(QStringLiteral("view"));
            bool quick = true;
            if (sent) {
                QVERIFY(QMetaObject::invokeMethod(view, "animateToItem", Q_ARG(int, 3)));
            } else {
                player.play(swipeNamed("swipe 80ms 120Hz 100,0"), QPointF(240, 150), 120, 0.5);
                quick = !player.heldUp();
            }
            for (int i = 0; i < 360 && placeOf(scene, "contentX") < 735; ++i)
                scene.step(sent ? 1 : 4);
            const double pressed = placeOf(scene, "contentX");
            const QPointF press(goesBack ? 180 : 240, 150);
            const ulong time = SwipePlayer::later();
            view->setProperty("lost", 0);
            touchAt(window, time, QEventPoint::Pressed, press);
            view->setProperty("itemExtent", 150);
            settle(scene);
            QCOMPARE(view->property("lost").toInt(), 0);
            QCOMPARE(placeOf(scene, "contentWidth"), 1500.0);
            quick &= strokeOfOneMove(window, player, swipeNamed("swipe 25ms 60Hz 100,0", goesBack),
                                     press, time + 2000);
            SKIP_IF_ACTIVATION_LOST(scene);
            if (!quick && attempt < 20)
                continue;
            if (!quick)
                QSKIP("The machine is too busy for a lift within 40 ms.");
            QVERIFY2(pressed >= 735 && pressed < 747, qPrintable(QString::number(pressed)));
            QCoreApplication::processEvents();
            settle(scene);
            QCOMPARE(placeOf(scene, "contentX"), goesBack ? back : on);
            break;
        }
    }
}

// Pages around one on its way hear the finger too, as for pages in pages
// (tabs/tst_tabbarviewswipes.cpp, ontoPagesOnTheirWayInAList(), slowlyOntoPagesInPages()): what the
// finger goes until it has gone its 18 px does not count, with a swipe of one move and with a slow
// finger. It goes back to its item, and all of the way would take it to the next one.
void tst_CarouselViewSwipes::ontoOneInPages_data()
{
    QTest::addColumn<bool>("slow");
    QTest::newRow("one move") << false;
    QTest::newRow("slowly") << true;
}

void tst_CarouselViewSwipes::ontoOneInPages()
{
    QFETCH(bool, slow);
    QByteArray qml = carouselQml("itemExtent: 300; initialItem: 2", "MouseArea { }");
    qml.replace("CarouselView {", "TabBar { id: bar; y: 400; width: 300; currentIndex: 1\n"
                                  "TabButton { } TabButton { } TabButton { } }\n"
                                  "TabBarView { bar: bar; width: 300; height: 300\n"
                                  "Item { }\nItem { CarouselView {");
    qml += " }\nItem { } }";
    const double from = slow ? 702 : 735;
    for (int attempt = 0; attempt < 20; ++attempt) {
        SteppedScene scene(qml);
        QVERIFY(scene.isValid());
        QTest::qWait(20);
        settle(scene);
        QCOMPARE(placeOf(scene, "contentX"), 600.0);
        QQuickWindow *window = scene.root()->window();
        SwipePlayer player(window);
        player.play(swipeNamed("swipe 80ms 120Hz 100,0"), QPointF(240, 150), 120, 0.5);
        bool quick = !player.heldUp();
        for (int i = 0; i < 90 && placeOf(scene, "contentX") < from; ++i)
            scene.step(4);
        const double pressed = placeOf(scene, "contentX");
        const QPointF press(240, 150);
        ulong time = SwipePlayer::later();
        touchAt(window, time, QEventPoint::Pressed, press);
        if (slow) {
            for (const int gone : { 17, 34, 50 }) {
                time += 8;
                touchAt(window, time, QEventPoint::Updated, press - QPointF(gone, 0));
                player.draw();
            }
            liftAtRest(window, time, press - QPointF(50, 0));
        } else {
            quick &= strokeOfOneMove(window, player, swipeNamed("swipe 25ms 60Hz 100,0"), press,
                                     time + 2000);
        }
        SKIP_IF_ACTIVATION_LOST(scene);
        if (!quick)
            continue;
        QVERIFY2(pressed >= from && pressed < (slow ? 732 : 747),
                 qPrintable(QString::number(pressed)));
        QCoreApplication::processEvents();
        settle(scene);
        QCOMPARE(placeOf(scene, "contentX"), 600.0);
        return;
    }
    QSKIP("The machine is too busy for a lift within 40 ms.");
}

// The app sends it to another item under a finger, which has nothing more to say then with a swipe
// of one move (tabs/tst_tabbarviewswipes.cpp, elsewhereUnderAFinger()). The item it came down
// on is still in view, now 100 further to one side, and a finger that goes there is lifted over it:
// it is not clicked. One that is hidden loses the finger, and nobody hears of its lift: so the app
// writes no place here where the item is out of view.
// Where the app writes the place itself the finger goes on from there, but not one that has caught
// it on its way: its drag has begun with the press, and ends with that (flutter:
// widgets/scroll_position_with_single_context.dart:121, 197-198). So it is in the source with no
// list and no pages around it, as here.
void tst_CarouselViewSwipes::elsewhereUnderAFinger_data()
{
    QTest::addColumn<bool>("onItsWay");
    // when the app writes the place, where it does and not animateToItem()
    QTest::addColumn<QByteArray>("written");
    QTest::addColumn<int>("item");
    QTest::addColumn<bool>("goesOn");
    QTest::newRow("at rest") << false << QByteArray() << 3 << false;
    QTest::newRow("on its way") << true << QByteArray() << 2 << false;
    QTest::newRow("the place written") << false << QByteArray("under the finger") << 3 << true;
    QTest::newRow("caught, and the place written")
            << true << QByteArray("at rest under the finger") << 1 << false;
    QTest::newRow("caught, and the place written on the way")
            << true << QByteArray("under the finger") << 1 << false;
    QTest::newRow("the place written on the way, and then the finger")
            << true << QByteArray("before the finger") << 5 << true;
}

void tst_CarouselViewSwipes::elsewhereUnderAFinger()
{
    QFETCH(bool, onItsWay);
    QFETCH(QByteArray, written);
    QFETCH(int, item);
    QFETCH(bool, goesOn);
    QByteArray qml = carouselQml("itemExtent: 100; initialItem: 2; Theme.platform: Theme.IOS\n"
                                 "id: view; property int taps: 0; property int lost: 0",
                                 "MouseArea { onClicked: ++view.taps; onCanceled: ++view.lost }");
    for (const bool goesBack : { false, true }) {
        for (int attempt = 0;; ++attempt) {
            SteppedScene scene(qml);
            QVERIFY(scene.isValid());
            QTest::qWait(20);
            settle(scene);
            QCOMPARE(placeOf(scene, "contentX"), 200.0);
            QQuickWindow *window = scene.root()->window();
            SwipePlayer player(window);
            bool quick = true;
            if (onItsWay) {
                player.play(swipeNamed("swipe 80ms 120Hz 100,0"), QPointF(240, 150), 120, 0.5);
                quick = !player.heldUp();
                for (int i = 0; i < 90 && placeOf(scene, "contentX") < 285; ++i)
                    scene.step(4);
            }
            // both on the item 3
            const double pressed = placeOf(scene, "contentX");
            const QPointF press(onItsWay ? 90 : 150, 150);
            auto *view = scene.find(QStringLiteral("view"));
            view->setProperty("taps", 0);
            view->setProperty("lost", 0);
            // stands for the source's jumpTo(): contentX is all there is to write here
            const auto write = [&] {
                view->property("flickable").value<QQuickItem *>()->setProperty("contentX",
                                                                               item * 100);
            };
            if (written == "before the finger")
                write();
            const ulong time = SwipePlayer::later();
            touchAt(window, time, QEventPoint::Pressed, press);
            if (written == "at rest under the finger")
                settle(scene);
            if (written.endsWith("under the finger"))
                write();
            if (written.isEmpty())
                QVERIFY(QMetaObject::invokeMethod(view, "animateToItem", Q_ARG(int, item)));
            settle(scene);
            QCOMPARE(placeOf(scene, "contentX"), item * 100.0);
            QCOMPARE(view->property("lost").toInt(), 0);
            quick &= strokeOfOneMove(window, player, swipeNamed(twoEvents, goesBack), press,
                                     time + 2000);
            SKIP_IF_ACTIVATION_LOST(scene);
            if (!quick && attempt < 20)
                continue;
            if (!quick)
                QSKIP("The machine is too busy for a lift within 40 ms.");
            QVERIFY2(onItsWay ? pressed >= 285 && pressed < 300 : pressed == 200,
                     qPrintable(QString::number(pressed)));
            QCoreApplication::processEvents();
            settle(scene);
            const double rests = !goesOn ? item : goesBack ? item - 1 : item + 1;
            QCOMPARE(placeOf(scene, "contentX"), rests * 100);
            QCOMPARE(view->property("taps").toInt(), 0);
            break;
        }
    }
}

// As the pages of a TabBarView (noneToDrag()): one that no finger can drag, and one without an item
// yet, which a finger drags once it has some
void tst_CarouselViewSwipes::noneToDrag_data()
{
    QTest::addColumn<QByteArray>("properties");
    QTest::addColumn<int>("count");
    QTest::newRow("not interactive") << QByteArray("flickable.interactive: false") << 10;
    QTest::newRow("one item") << QByteArray() << 1;
    QTest::newRow("no item yet") << QByteArray() << 0;
    QTest::newRow("the app's") << QByteArray("dragging: false; moving: false") << 10;
}

void tst_CarouselViewSwipes::noneToDrag()
{
    QFETCH(QByteArray, properties);
    QFETCH(int, count);
    const Swipe out { "", Swipe::Plain, 120,
                      { { 8, -5, 160 }, { 17, -100, 200 }, { 21, -100, 200 } }, { 0, 0, 0 } };
    for (int attempt = 0; attempt < 20; ++attempt) {
        QByteArray qml = carouselQml("id: view; itemExtent: 300; property int shown: "
                                     + QByteArray::number(count)
                                     + "\nproperty int drags: 0; onDraggingChanged: ++drags\n"
                                     + properties, "MouseArea { }");
        qml.replace("model: 10", "model: view.shown");
        SteppedScene scene(qml);
        QVERIFY(scene.isValid());
        QTest::qWait(20);
        settle(scene);
        auto *view = scene.find(QStringLiteral("view"));
        SwipePlayer player(scene.root()->window());
        player.play(out, QPointF(240, 150), 120, 0.25);
        SKIP_IF_ACTIVATION_LOST(scene);
        if (player.heldUp())
            continue;
        QCoreApplication::processEvents();
        settle(scene);
        QCOMPARE(placeOf(scene, "contentX"), 0.0);
        QCOMPARE(view->property("drags").toInt(), 0);
        QVERIFY(!view->property("dragging").toBool());
        if (count > 0)
            return;
        view->setProperty("shown", 10);
        settle(scene);
        player.play(swipeNamed("swipe 80ms 120Hz 100,0"), QPointF(240, 150), 120, 0.25);
        if (player.heldUp())
            continue;
        QCoreApplication::processEvents();
        settle(scene);
        QCOMPARE(placeOf(scene, "contentX"), 300.0);
        return;
    }
    QSKIP("The machine is too busy for a lift within 40 ms.");
}

// Without itemSnapping it runs on with the Flickable's momentum, and a swipe of one move does not
// move it. A known difference, as in every list.
void tst_CarouselViewSwipes::withoutSnapping()
{
    QByteArray qml = carouselQml("itemExtent: 300; initialItem: 2");
    qml.replace("itemSnapping: true", "itemSnapping: false");
    SteppedScene scene(qml);
    QVERIFY(scene.isValid());
    QTest::qWait(20);
    settle(scene);
    QCOMPARE(placeOf(scene, "contentX"), 600.0);
    SwipePlayer player(scene.root()->window());
    player.play(swipeNamed(oneMove("Android")), QPointF(240, 150), 60, afterTwoMoves);
    SKIP_IF_ACTIVATION_LOST(scene);
    QCoreApplication::processEvents();
    settle(scene);
    QCOMPARE(placeOf(scene, "contentX"), 600.0);
}

// It is moved under a finger that rests on it, and drags on from where the finger finds it, as the
// source's does (gesture/draggedplace.h): 60 on, less than it takes to the next item, then the
// finger rests and lifts. On a TabBarView: tabs/tst_tabbarviewswipes.cpp.
struct Moved
{
    const char *name;
    QByteArray properties;
    // of the finger
    QPoint way;
    // the finger comes down as it goes from the third item to the fourth one
    bool caught;
    QByteArray change;
    // for so long, or until it rests
    int milliseconds;
    // in pixels of the content from the third item: between which places the finger finds it, how
    // far it goes back as it is dragged, and where it rests
    double from;
    double to;
    double back;
    double rests;
};
Q_DECLARE_METATYPE(Moved)

void tst_CarouselViewSwipes::goesOnFromWhereItIs_data()
{
    QTest::addColumn<Moved>("moved");
    const QByteArray on = "animateToItem(4)";
    // Three of them are seen, and the one under the finger stays in sight: a finger on an item that
    // is hidden meanwhile has nothing any more to drag
    const QByteArray narrow = "itemExtent: 100\n";
    const QByteArray wide = "itemExtent: 300\n";
    const QByteArray vertical = "itemExtent: 100\nComponent.onCompleted: orientation = Qt.Vertical";
    const QByteArray horizontal = "itemExtent: 100; orientation: Qt.Vertical\n"
                                  "Component.onCompleted: orientation = Qt.Horizontal";
    const Moved rows[] = {
        { "another item", narrow, { -1, 0 }, false, on, 0, 200, 200, 0, 200 },
        { "another item, reverse", narrow + "reverse: true", { 1, 0 }, false, on, 0, -200, -200, 0,
          -200 },
        { "another item, vertical", vertical, { 0, -1 }, false, on, 0, 200, 200, 0, 200 },
        { "another item, horizontal again", horizontal, { -1, 0 }, false, on, 0, 200, 200, 0,
          200 },
        { "another item, infinite", narrow + "infinite: true", { -1, 0 }, false, on, 0, 200, 200, 0,
          200 },
        { "on the way to another item", wide, { -1, 0 }, false, "animateToItem(3)", 150, 200, 295,
          0, 300 },
        { "another extent", wide, { -1, 0 }, false, "itemExtent = 150", 0, -300, -300, 0, -300 },
        { "turned to reverse", wide, { -1, 0 }, false, "reverse = true", 0, -1200, -1200, 0,
          -1200 },
        { "caught on its way, and at rest since", wide, { -1, 0 }, true, "", 0, 300, 300, 0, 300 },
        { "caught on its way, and on another one since", wide, { -1, 0 }, true, on, 150, 450, 590,
          0, 600 },
        { "caught on its way, and another extent since", wide, { -1, 0 }, true, "itemExtent = 150",
          16, -260, -215, 0, -150 },
        // Known difference: it lies beyond the end the Flickable had at the press, and goes back
        // to that end or to the place of the press. It rests on the item the source's rests on:
        // another direction makes no new position there (flutter 3.47.9: widgets/scrollable.dart:
        // 678-699), and the lift takes it to the item it is on (carousel.dart:1529-1555). With
        // another extent the leading item stays (:1702-1712).
        { "turned back from reverse", wide + "reverse: true", { -1, 0 }, false, "reverse = false",
          0, 1200, 1200, 600, 1200 },
        { "another extent, from the end", "itemExtent: 37.5\n", { 1, 0 }, false,
          "itemExtent = 150", 0, 225, 225, 225, 225 },
    };
    for (const Moved &row : rows)
        QTest::newRow(row.name) << row;
}

// Steps of 5 of 60 in all, each 8 ms and with a frame, and a rest before the lift
static void dragBy60(SwipePlayer &player, QQuickWindow *window, ulong time, QPointF press,
                     QPointF way, const std::function<void(int gone)> &look)
{
    for (int gone = 5; gone <= 60; gone += 5) {
        time += 8;
        touchAt(window, time, QEventPoint::Updated, press + gone * way);
        player.draw();
        look(gone);
    }
    liftAtRest(window, time, press + 60 * way);
}

// From the third item on to the fourth one, and there until it is past that place. False where the
// machine came too late to the lift.
static bool goOnTo(SteppedScene &scene, SwipePlayer &player, double place)
{
    player.play(swipeNamed("swipe 80ms 120Hz 100,0"), QPointF(240, 150), 120, 0.5);
    for (int i = 0; i < 120 && placeOf(scene, "contentX") < place; ++i)
        scene.step(4);
    return !player.heldUp();
}

void tst_CarouselViewSwipes::goesOnFromWhereItIs()
{
    QFETCH(Moved, moved);
    const char *axis = moved.way.x() ? "contentX" : "contentY";
    for (int attempt = 0;; ++attempt) {
        SteppedScene scene(carouselQml("initialItem: 2\nfunction change() { "
                                       + moved.change + " }\n" + moved.properties));
        QVERIFY(scene.isValid());
        QTest::qWait(20);
        settle(scene);
        auto *view = scene.find(QStringLiteral("view"));
        QCOMPARE(view->property("leadingItem").toInt(), 2);
        const double start = placeOf(scene, axis);
        const auto at = [&] { return placeOf(scene, axis) - start; };
        QQuickWindow *window = scene.root()->window();
        SwipePlayer player(window);
        if (moved.caught) {
            const bool quick = goOnTo(scene, player, 735);
            if (!quick && attempt < 20)
                continue;
            if (!quick)
                QSKIP("The machine is too busy for a lift within 40 ms.");
            QVERIFY2(at() >= 135 && at() < 150, qPrintable(QString::number(at())));
        }
        const QPointF press = QPointF(150, 150) - 90 * QPointF(moved.way);
        const ulong time = SwipePlayer::later();
        touchAt(window, time, QEventPoint::Pressed, press);
        QVERIFY(QMetaObject::invokeMethod(view, "change"));
        scene.frame();
        if (moved.milliseconds > 0) {
            scene.step(0);
            scene.step(moved.milliseconds);
        } else {
            settle(scene);
        }
        const double seen = at();
        QVERIFY2(seen >= moved.from - 0.01 && seen <= moved.to + 0.01,
                 qPrintable(QString::number(seen)));
        const auto *flickable = view->property("flickable").value<QQuickItem *>();
        QStringList jumps;
        bool dragged = false;
        // the content goes against the finger
        const int sign = moved.way.x() + moved.way.y() < 0 ? 1 : -1;
        dragBy60(player, window, time + 2000, press, moved.way, [&](int gone) {
            dragged = flickable->property("dragging").toBool();
            const double on = sign * (at() - (dragged ? seen - moved.back : seen));
            if (on < -0.01 || on > gone + 0.01)
                jumps << QStringLiteral("%1 after %2").arg(at()).arg(gone);
        });
        SKIP_IF_ACTIVATION_LOST(scene);
        QVERIFY(dragged);
        QVERIFY2(jumps.isEmpty(), qPrintable(QStringLiteral("seen at %1: ").arg(seen)
                                             + jumps.join(QStringLiteral(", "))));
        QCoreApplication::processEvents();
        settle(scene);
        QVERIFY2(std::abs(at() - moved.rests) < 0.01, qPrintable(QString::number(at())));
        return;
    }
}

// Whether something is so as the items are laid out for the first time from now on
class FirstPolish : public QQuickItem
{
public:
    FirstPolish(QQuickItem *parent, const std::function<bool()> &asks)
        : QQuickItem(parent), m_asks(asks)
    {
        polish();
    }
    QList<bool> found;

protected:
    void updatePolish() override { found.append(m_asks()); }

private:
    std::function<bool()> m_asks;
};

// An app may write the place itself. The drag counts from where the carousel is then, and not from
// where it was before that.
void tst_CarouselViewSwipes::writtenByTheApp_data()
{
    QTest::addColumn<QList<int>>("before");
    QTest::addColumn<QList<int>>("under");
    // with the step before the one that begins the drag, and no frame until that one
    QTest::addColumn<bool>("late");
    QTest::addColumn<int>("rests");
    const QList<int> none;
    QTest::newRow("before the press") << QList<int> { 400 } << none << false << 400;
    QTest::newRow("there and back under the finger")
            << none << QList<int> { 400, 200 } << false << 200;
    QTest::newRow("under the finger") << none << QList<int> { 400 } << false << 400;
    QTest::newRow("right before the drag") << none << QList<int> { 400 } << true << 400;
}

void tst_CarouselViewSwipes::writtenByTheApp()
{
    QFETCH(QList<int>, before);
    QFETCH(QList<int>, under);
    QFETCH(bool, late);
    QFETCH(int, rests);
    SteppedScene scene(carouselQml("initialItem: 2; itemExtent: 100"));
    QVERIFY(scene.isValid());
    QTest::qWait(20);
    settle(scene);
    auto *view = scene.find(QStringLiteral("view"));
    auto *flickable = view->property("flickable").value<QQuickItem *>();
    QCOMPARE(placeOf(scene, "contentX"), 200.0);
    for (const int place : before)
        flickable->setProperty("contentX", place);
    settle(scene);
    QQuickWindow *window = scene.root()->window();
    SwipePlayer player(window);
    const QPointF press(240, 150);
    const ulong time = SwipePlayer::later();
    touchAt(window, time, QEventPoint::Pressed, press);
    const auto isDragged = [flickable] { return flickable->property("dragging").toBool(); };
    if (late) {
        // This step goes far enough for a drag, and the next one begins it, before anything is
        // laid out
        touchAt(window, time + 1992, QEventPoint::Updated, press - QPointF(30, 0));
        player.draw();
        SKIP_IF_ACTIVATION_LOST(scene);
        QVERIFY(!isDragged());
        FirstPolish polish(scene.root(), isDragged);
        for (const int place : under)
            flickable->setProperty("contentX", place);
        QVERIFY(!isDragged());
        QVERIFY(polish.found.isEmpty());
        touchAt(window, time + 2000, QEventPoint::Updated, press - QPointF(35, 0));
        player.draw();
        SKIP_IF_ACTIVATION_LOST(scene);
        QCOMPARE(polish.found, QList<bool> { true });
        for (int gone = 40; gone <= 60; gone += 5) {
            touchAt(window, time + 2000 + (gone - 35) / 5 * 8, QEventPoint::Updated,
                    press - QPointF(gone, 0));
            player.draw();
        }
        QVERIFY(isDragged());
        liftAtRest(window, time + 2040, press - QPointF(60, 0));
    } else {
        for (const int place : under)
            flickable->setProperty("contentX", place);
        settle(scene);
        bool dragged = false;
        dragBy60(player, window, time + 2000, press, { -1, 0 },
                 [&](int) { dragged = isDragged(); });
        SKIP_IF_ACTIVATION_LOST(scene);
        QVERIFY(dragged);
    }
    QCoreApplication::processEvents();
    settle(scene);
    QCOMPARE(placeOf(scene, "contentX"), double(rests));
}

// One that comes to rest is held in the source from the press on. Here it goes on until the
// Flickable drags, and then goes back to where the finger came down on it.
void tst_CarouselViewSwipes::goesBackToWhereItWasCaught()
{
    for (int attempt = 0; attempt < 20; ++attempt) {
        SteppedScene scene(carouselQml("initialItem: 2; itemExtent: 300"));
        QVERIFY(scene.isValid());
        QTest::qWait(20);
        settle(scene);
        QQuickWindow *window = scene.root()->window();
        SwipePlayer player(window);
        if (!goOnTo(scene, player, 735))
            continue;
        const double pressed = placeOf(scene, "contentX");
        const QPointF press(240, 150);
        const ulong time = SwipePlayer::later();
        touchAt(window, time, QEventPoint::Pressed, press);
        for (int i = 0; i < 3; ++i)
            scene.step(16);
        const double seen = placeOf(scene, "contentX");
        double dragged = 0;
        dragBy60(player, window, time, press, QPointF(-1, 0),
                 [&](int) { dragged = placeOf(scene, "contentX"); });
        SKIP_IF_ACTIVATION_LOST(scene);
        QVERIFY2(pressed >= 735 && pressed < 750, qPrintable(QString::number(pressed)));
        QVERIFY2(seen > pressed + 20.01, qPrintable(QString::number(seen)));
        // the Flickable is behind the finger by the moves it takes to begin
        QVERIFY2(dragged > pressed + 30 && dragged <= pressed + 60.01,
                 qPrintable(QStringLiteral("%1 from %2").arg(dragged).arg(pressed)));
        QCoreApplication::processEvents();
        settle(scene);
        QCOMPARE(placeOf(scene, "contentX"), 900.0);
        return;
    }
    QSKIP("The machine is too busy for a lift within 40 ms.");
}

// A second finger that comes down and lifts before the first one drags changes nothing in that
void tst_CarouselViewSwipes::secondFingerComesAndGoes()
{
    for (int attempt = 0; attempt < 20; ++attempt) {
        SteppedScene scene(carouselQml("initialItem: 2; itemExtent: 300"));
        QVERIFY(scene.isValid());
        QTest::qWait(20);
        settle(scene);
        QQuickWindow *window = scene.root()->window();
        SwipePlayer player(window);
        if (!goOnTo(scene, player, 735))
            continue;
        const double pressed = placeOf(scene, "contentX");
        const QPointF press(240, 150);
        const QPointF second(200, 50);
        const ulong time = SwipePlayer::later();
        touchAt(window, time, QEventPoint::Pressed, press);
        for (int i = 0; i < 3; ++i)
            scene.step(16);
        const double seen = placeOf(scene, "contentX");
        touchAt(window, time + 48, { { QEventPoint::Stationary, press },
                                     { QEventPoint::Pressed, second, 1 } });
        touchAt(window, time + 56, { { QEventPoint::Stationary, press },
                                     { QEventPoint::Released, second, 1 } });
        double dragged = 0;
        dragBy60(player, window, time + 56, press, QPointF(-1, 0),
                 [&](int) { dragged = placeOf(scene, "contentX"); });
        SKIP_IF_ACTIVATION_LOST(scene);
        QVERIFY2(pressed >= 735 && pressed < 750, qPrintable(QString::number(pressed)));
        // more than the Flickable is behind the finger
        QVERIFY2(seen > pressed + 20.01, qPrintable(QString::number(seen)));
        QVERIFY2(dragged > pressed + 30 && dragged <= pressed + 60.01,
                 qPrintable(QStringLiteral("%1 from %2").arg(dragged).arg(pressed)));
        return;
    }
    QSKIP("The machine is too busy for a lift within 40 ms.");
}

// Caught at 840 of 900 it goes back by all of the finger's way, as the pages of a TabBarView do
// with the same stroke (tabs/tst_tabbarviewswipes.cpp)
void tst_CarouselViewSwipes::caughtItRestsAsSeen()
{
    for (int attempt = 0; attempt < 20; ++attempt) {
        SteppedScene scene(carouselQml("initialItem: 2; itemExtent: 300"));
        QVERIFY(scene.isValid());
        QTest::qWait(20);
        settle(scene);
        QQuickWindow *window = scene.root()->window();
        SwipePlayer player(window);
        if (!goOnTo(scene, player, 838))
            continue;
        const double pressed = placeOf(scene, "contentX");
        const QPointF press(60, 150);
        ulong time = SwipePlayer::later();
        touchAt(window, time, QEventPoint::Pressed, press);
        for (const int gone : { 11, 17, 34, 55, 76, 97, 118 }) {
            time += 8;
            touchAt(window, time, QEventPoint::Updated, press + QPointF(gone, 0));
            player.draw();
        }
        const double seen = placeOf(scene, "contentX");
        liftAtRest(window, time, press + QPointF(118, 0));
        SKIP_IF_ACTIVATION_LOST(scene);
        QVERIFY2(pressed >= 838 && pressed < 850, qPrintable(QString::number(pressed)));
        QVERIFY2(std::abs(seen - pressed + 101) < 0.01, qPrintable(QString::number(seen)));
        QCoreApplication::processEvents();
        settle(scene);
        QCOMPARE(placeOf(scene, "contentX"), 600.0);
        return;
    }
    QSKIP("The machine is too busy for a lift within 40 ms.");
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

// Two fingers on a touchpad that go on past its end leave it there, by three small steps as by any,
// and the next ones have it, slowly inwards. The source's goes past it, a part of the way
// (widgets/scroll_physics.dart:704-737): a known difference. A finger on the screen pulls it past.
void tst_CarouselViewSwipes::touchpadPastItsEnd_data()
{
    QTest::addColumn<QByteArray>("properties");
    // the fingers' past the first item, which is also the content's to the last one
    QTest::addColumn<QPoint>("way");
    QTest::addColumn<bool>("last");
    // a finger has pulled it past in between
    QTest::addColumn<bool>("pulls");
    // who goes back
    QTest::addColumn<bool>("byTouch");
    const struct
    {
        const char *name;
        QByteArray properties;
        QPoint way;
    } rows[] = {
        { "plain", "", { 1, 0 } },
        { "reverse", "reverse: true", { -1, 0 } },
        { "mirrored", "LayoutMirroring.enabled: true", { -1, 0 } },
        { "vertical", "orientation: Qt.Vertical", { 0, 1 } },
    };
    for (const auto &row : rows) {
        for (const bool last : { false, true }) {
            for (const bool byTouch : { true, false }) {
                QTest::addRow("%s, %s, %s", row.name, last ? "last" : "first",
                              byTouch ? "a finger" : "a touchpad")
                        << "Theme.platform: Theme.MacOS; " + row.properties << row.way << last
                        << false << byTouch;
            }
        }
    }
    for (const bool last : { false, true }) {
        QTest::addRow("iOS, %s, pulled past in between", last ? "last" : "first")
                << QByteArray("Theme.platform: Theme.IOS") << QPoint(1, 0) << last << true << true;
    }
}

void tst_CarouselViewSwipes::touchpadPastItsEnd()
{
    QFETCH(QByteArray, properties);
    QFETCH(QPoint, way);
    QFETCH(bool, last);
    QFETCH(bool, pulls);
    QFETCH(bool, byTouch);
    const char *axis = way.x() ? "contentX" : "contentY";
    const double end = last ? 700.0 * (way.x() + way.y()) : 0.0;
    const QPoint out = last ? -way : way;
    SteppedScene scene(carouselQml("itemExtent: 100; " + properties));
    QVERIFY(scene.isValid());
    QTest::qWait(20);
    settle(scene);
    scene.find(QStringLiteral("view"))->property("flickable").value<QQuickItem *>()
            ->setProperty(axis, end);
    settle(scene);
    QCOMPARE(placeOf(scene, axis), end);
    // how far it is from there, along the finger's way back
    const auto inwards = [&] { return (placeOf(scene, axis) - end) * (out.x() + out.y()); };

    QQuickWindow *window = scene.root()->window();
    SwipePlayer player(window);
    const QPointF press(150, 150);
    const auto drag = [&](QPointF step) {
        ulong time = SwipePlayer::later();
        touchAt(window, time, QEventPoint::Pressed, press);
        for (int i = 1; i <= 12; ++i) {
            time += 8;
            touchAt(window, time, QEventPoint::Updated, press + i * step);
            player.draw();
        }
        const double seen = inwards();
        liftAtRest(window, time, press + 12 * step);
        return seen;
    };
    const auto pan = [&](QPoint step, int steps) {
        quint64 time = SwipePlayer::later();
        panAt(window, time, Qt::ScrollBegin, QPoint(), press);
        for (int i = 0; i < steps; ++i)
            panAt(window, time += 8, Qt::ScrollUpdate, step, press);
        const double seen = inwards();
        panAt(window, time + 8, Qt::ScrollEnd, QPoint(), press);
        return seen;
    };
    QCOMPARE(pan(out, 3), 0.0);
    settle(scene);
    QCOMPARE(placeOf(scene, axis), end);
    if (pulls) {
        const double pulled = drag(5 * out);
        SKIP_IF_ACTIVATION_LOST(scene);
        QVERIFY2(pulled < -5.0, qPrintable(QString::number(pulled)));
        settle(scene);
        QCOMPARE(placeOf(scene, axis), end);
    }
    const double followed = byTouch ? drag(-5 * out) : pan(-5 * out, 12);
    SKIP_IF_ACTIVATION_LOST(scene);
    // 60, but for the steps with which the drag begins
    QVERIFY2(followed > 30.0 && followed < 60.0, qPrintable(QString::number(followed)));
}

// What the pan of a touchpad was does not count for what comes after it: a scroll without phases,
// of a mouse's wheel or of any touchpad on iOS (Qt 6.11.3: quiview.mm:815), goes on past the end
// and comes back, as it does without a pan before it
void tst_CarouselViewSwipes::panIsOver_data()
{
    QTest::addColumn<QByteArray>("platform");
    QTest::addColumn<int>("from");
    QTest::addColumn<int>("end");
    QTest::newRow("macOS, first") << QByteArray("MacOS") << 60 << 0;
    QTest::newRow("macOS, last") << QByteArray("MacOS") << 240 << 300;
    QTest::newRow("iOS, first") << QByteArray("IOS") << 60 << 0;
    QTest::newRow("iOS, last") << QByteArray("IOS") << 240 << 300;
}

void tst_CarouselViewSwipes::panIsOver()
{
    QFETCH(QByteArray, platform);
    QFETCH(int, from);
    QFETCH(int, end);
    SteppedScene scene(carouselQml("itemExtent: 60; Theme.platform: Theme." + platform));
    QVERIFY(scene.isValid());
    QTest::qWait(20);
    scene.find(QStringLiteral("view"))->property("flickable").value<QQuickItem *>()
            ->setProperty("contentX", from);
    settle(scene);
    QQuickWindow *window = scene.root()->window();
    const QPointF at(150, 150);
    panAt(window, 1000, Qt::ScrollBegin, QPoint(), at);
    panAt(window, 1008, Qt::ScrollEnd, QPoint(), at);
    settle(scene);
    QCOMPARE(placeOf(scene, "contentX"), double(from));
    panAt(window, 5000, Qt::NoScrollPhase, QPoint(end < from ? 60 : -60, 0), at);
    double past = 0.0;
    for (int i = 0; i < 120; ++i) {
        scene.step(16);
        const double place = placeOf(scene, "contentX");
        past = std::max(past, end < from ? end - place : place - end);
    }
    QCOMPARE(placeOf(scene, "contentX"), double(end));
    QVERIFY2(past > 5.0, qPrintable(QString::number(past)));
}

// It hears of no finger any more then, and does not keep that of the touchpad
void tst_CarouselViewSwipes::appTakesItInAPan()
{
    SteppedScene scene(carouselQml("itemExtent: 100; Theme.platform: Theme.MacOS"));
    QVERIFY(scene.isValid());
    QTest::qWait(20);
    settle(scene);
    auto *view = scene.find(QStringLiteral("view"));
    panAt(scene.root()->window(), 1000, Qt::ScrollBegin, QPoint(), QPointF(150, 150));
    QVERIFY(view->property("panned").toBool());
    view->setProperty("dragging", false);
    QVERIFY(!view->property("panned").toBool());
}

// The step that goes past the end brings it there
void tst_CarouselViewSwipes::touchpadUpToItsEnd_data()
{
    QTest::addColumn<int>("from");
    QTest::addColumn<int>("end");
    QTest::addColumn<bool>("begins");
    QTest::newRow("first") << 100 << 0 << true;
    QTest::newRow("last") << 600 << 700 << true;
    QTest::newRow("first, begun outside of it") << 100 << 0 << false;
}

void tst_CarouselViewSwipes::touchpadUpToItsEnd()
{
    QFETCH(int, from);
    QFETCH(int, end);
    QFETCH(bool, begins);
    SteppedScene scene(carouselQml("itemExtent: 100; Theme.platform: Theme.MacOS"));
    QVERIFY(scene.isValid());
    QTest::qWait(20);
    scene.find(QStringLiteral("view"))->property("flickable").value<QQuickItem *>()
            ->setProperty("contentX", from);
    settle(scene);
    QCOMPARE(placeOf(scene, "contentX"), double(from));
    QQuickWindow *window = scene.root()->window();
    quint64 time = 1000;
    panAt(window, time, Qt::ScrollBegin, QPoint(), QPointF(150, 150));
    if (!begins) {
        // a scroll that is over, for the Flickable goes on from the place of its last one, and then
        // a mouse on its way in, whose move ends that scroll for the carousel too
        panAt(window, time += 8, Qt::ScrollEnd, QPoint(), QPointF(150, 150));
        const QPointF at(150, 150);
        QMouseEvent moves(QEvent::MouseMove, at, window->mapToGlobal(at), Qt::NoButton,
                          Qt::NoButton, Qt::NoModifier);
        moves.setTimestamp(time += 8);
        QCoreApplication::sendEvent(window, &moves);
        QVERIFY(!scene.find(QStringLiteral("view"))->property("panned").toBool());
        settle(scene);
        QCOMPARE(placeOf(scene, "contentX"), double(from));
    }
    for (int i = 0; i < 8; ++i) {
        panAt(window, time += 8, Qt::ScrollUpdate, QPoint(end < from ? 30 : -30, 0),
              QPointF(150, 150));
    }
    QCOMPARE(placeOf(scene, "contentX"), double(end));
    panAt(window, time + 8, Qt::ScrollEnd, QPoint(), QPointF(150, 150));
    settle(scene);
    QCOMPARE(placeOf(scene, "contentX"), double(end));
}

// A swipe on a touchpad most often comes to the end with its momentum
void tst_CarouselViewSwipes::momentumPastItsEnd_data()
{
    QTest::addColumn<int>("from");
    QTest::addColumn<int>("end");
    QTest::newRow("first") << 100 << 0;
    QTest::newRow("last") << 600 << 700;
}

void tst_CarouselViewSwipes::momentumPastItsEnd()
{
    QFETCH(int, from);
    QFETCH(int, end);
    SteppedScene scene(carouselQml("itemExtent: 100; Theme.platform: Theme.MacOS"));
    QVERIFY(scene.isValid());
    QTest::qWait(20);
    scene.find(QStringLiteral("view"))->property("flickable").value<QQuickItem *>()
            ->setProperty("contentX", from);
    settle(scene);
    QCOMPARE(placeOf(scene, "contentX"), double(from));
    const int side = end < from ? 1 : -1;
    QQuickWindow *window = scene.root()->window();
    SwipePlayer player(window);
    const QPointF at(150, 150);
    quint64 pans = SwipePlayer::later();
    panAt(window, pans, Qt::ScrollBegin, QPoint(), at);
    for (int i = 1; i <= 8; ++i) {
        panAt(window, pans += 8, i <= 2 ? Qt::ScrollUpdate : Qt::ScrollMomentum,
              QPoint(30 * side, 0), at);
    }
    // the original rests there (material_ui 1.14.0: carousel.dart:1558-1577)
    QCOMPARE(placeOf(scene, "contentX"), double(end));
    panAt(window, pans + 8, Qt::ScrollEnd, QPoint(), at);
    settle(scene);
    QCOMPARE(placeOf(scene, "contentX"), double(end));
    ulong time = SwipePlayer::later();
    touchAt(window, time, QEventPoint::Pressed, at);
    for (int i = 1; i <= 12; ++i) {
        touchAt(window, time += 8, QEventPoint::Updated, at - QPointF(5 * i * side, 0));
        player.draw();
    }
    const double followed = (placeOf(scene, "contentX") - end) * side;
    liftAtRest(window, time, at - QPointF(60 * side, 0));
    SKIP_IF_ACTIVATION_LOST(scene);
    QVERIFY2(followed > 30.0 && followed < 60.0, qPrintable(QString::number(followed)));
}

// A page around it that goes up and down has fingers that go down after some small steps along it,
// past its end. In the source they are the page's too: those steps are fewer than the 18 px from
// which on a drag is the carousel's (gestures/monodrag.dart:1029-1034 with
// gestures/events.dart:2552-2563 and gestures/constants.dart:65).
void tst_CarouselViewSwipes::pageAroundItsEnd_data()
{
    QTest::addColumn<bool>("last");
    QTest::addColumn<int>("steps");
    for (const bool last : { false, true }) {
        for (const int steps : { 2, 3 })
            QTest::addRow("%s, %d steps", last ? "last" : "first", steps) << last << steps;
    }
}

void tst_CarouselViewSwipes::pageAroundItsEnd()
{
    QFETCH(bool, last);
    QFETCH(int, steps);
    SteppedScene scene("Item { width: 300; height: 300; Theme.brightness: Theme.Light\n"
                       "Theme.platform: Theme.MacOS\n"
                       "Flickable { objectName: \"page\"; anchors.fill: parent\n"
                       "contentWidth: 300; contentHeight: 1000\n"
                       "flickableDirection: Flickable.VerticalFlick\n"
                       "CarouselView { objectName: \"view\"; width: 300; height: 300; padding: 0\n"
                       "itemExtent: 100; itemSnapping: true; enableSplash: false\n"
                       "Repeater { model: 10; Item { } } } } }");
    QVERIFY(scene.isValid());
    QTest::qWait(20);
    scene.find(QStringLiteral("view"))->property("flickable").value<QQuickItem *>()
            ->setProperty("contentX", last ? 700.0 : 0.0);
    settle(scene);
    QQuickWindow *window = scene.root()->window();
    quint64 time = 1000;
    panAt(window, time, Qt::ScrollBegin, QPoint(), QPointF(150, 150));
    for (int i = 0; i < steps; ++i) {
        panAt(window, time += 8, Qt::ScrollUpdate, QPoint(last ? -1 : 1, 0), QPointF(150, 150));
    }
    for (int i = 0; i < 10; ++i)
        panAt(window, time += 8, Qt::ScrollUpdate, QPoint(0, -10), QPointF(150, 150));
    const double gone = scene.find(QStringLiteral("page"))->property("contentY").toDouble();
    panAt(window, time + 8, Qt::ScrollEnd, QPoint(), QPointF(150, 150));
    QVERIFY2(gone > 50.0, qPrintable(QString::number(gone)));
}

// How far a page that goes the same way comes towards that end, with this view in it, in a swipe of a
// touchpad: updates and then the system's momentum, 30 px each. Not a number where it does not start
// as it has to.
static double pageAlong(const QByteArray &view_, bool last, int from, int updates, int momentum)
{
    SteppedScene scene("Item { width: 600; height: 200; Theme.brightness: Theme.Light\n"
                       "Theme.platform: Theme.MacOS\n"
                       "Flickable { objectName: \"page\"; anchors.fill: parent\n"
                       "contentWidth: 2000; contentHeight: 200; contentX: 300\n" + view_ + " } }");
    if (!scene.isValid())
        return qQNaN();
    QTest::qWait(20);
    auto *view = scene.find(QStringLiteral("view"));
    if (auto *flickable = view->property("flickable").value<QQuickItem *>())
        view = flickable;
    view->setProperty("contentX", from);
    settle(scene);
    const QQuickItem *page = scene.find(QStringLiteral("page"));
    if (view->property("contentX").toDouble() != from || page->property("contentX") != 300.0)
        return qQNaN();
    const int side = last ? 1 : -1;
    QQuickWindow *window = scene.root()->window();
    const QPointF at(250, 100);
    quint64 time = 5000;
    panAt(window, time, Qt::ScrollBegin, QPoint(), at);
    for (int i = 0; i < updates + momentum; ++i) {
        scene.step(8);
        panAt(window, time += 8, i < updates ? Qt::ScrollUpdate : Qt::ScrollMomentum,
              QPoint(-30 * side, 0), at);
    }
    panAt(window, time + 8, Qt::ScrollEnd, QPoint(), at);
    settle(scene);
    return (page->property("contentX").toDouble() - 300.0) * side;
}

// At its end a page around it goes on, exactly as far as around a ListView that stops at its ends.
// The original's stays where it is (docs/known-differences.md).
void tst_CarouselViewSwipes::pageAlongIt_data()
{
    QTest::addColumn<bool>("last");
    QTest::addColumn<int>("from");
    QTest::addColumn<int>("updates");
    QTest::addColumn<int>("momentum");
    QTest::newRow("first, with a momentum") << false << 0 << 4 << 6;
    QTest::newRow("last, with a momentum") << true << 700 << 4 << 6;
    QTest::newRow("first") << false << 0 << 8 << 0;
    QTest::newRow("last") << true << 700 << 8 << 0;
    QTest::newRow("first, from 100 before it") << false << 100 << 8 << 0;
}

void tst_CarouselViewSwipes::pageAlongIt()
{
    QFETCH(bool, last);
    QFETCH(int, from);
    QFETCH(int, updates);
    QFETCH(int, momentum);
    const QByteArray place = "objectName: \"view\"; x: 400; width: 300; height: 200\n";
    const double list = pageAlong("ListView { " + place + "orientation: Qt.Horizontal; model: 10\n"
                                  "delegate: Item { width: 100; height: 200 }\n"
                                  "boundsBehavior: Flickable.StopAtBounds }",
                                  last, from, updates, momentum);
    QVERIFY2(list > 0.0, qPrintable(QString::number(list)));
    const double carousel = pageAlong("CarouselView { " + place + "padding: 0; itemExtent: 100\n"
                                      "itemSnapping: true; enableSplash: false\n"
                                      "Repeater { model: 10; Item { } } }",
                                      last, from, updates, momentum);
    // no tolerance
    QVERIFY2(carousel == list, qPrintable(QStringLiteral("%1, %2").arg(carousel).arg(list)));
}

// Without itemSnapping it has the ends of any Flickable, which such fingers pull it past by some
// pixels
void tst_CarouselViewSwipes::touchpadWithoutSnapping()
{
    QByteArray qml = carouselQml("itemExtent: 100; Theme.platform: Theme.MacOS");
    qml.replace("itemSnapping: true", "itemSnapping: false");
    SteppedScene scene(qml);
    QVERIFY(scene.isValid());
    QTest::qWait(20);
    settle(scene);
    QQuickWindow *window = scene.root()->window();
    quint64 time = 1000;
    panAt(window, time, Qt::ScrollBegin, QPoint(), QPointF(150, 150));
    for (int i = 0; i < 8; ++i)
        panAt(window, time += 8, Qt::ScrollUpdate, QPoint(30, 0), QPointF(150, 150));
    const double pulled = placeOf(scene, "contentX");
    panAt(window, time + 8, Qt::ScrollEnd, QPoint(), QPointF(150, 150));
    QVERIFY2(pulled < -0.5, qPrintable(QString::number(pulled)));
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_CarouselViewSwipes>(argc, argv);
}

#include "tst_carouselviewswipes.moc"
