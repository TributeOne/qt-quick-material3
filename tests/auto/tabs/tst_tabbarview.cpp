// SPDX-License-Identifier: BSD-3-Clause
#include "../gesture/timedtouch.h"
#include "../ink/steppedscene.h"

#include "tabs/tabmotion.h"
#include "tabs/tabpages.h"
#include "tabs/tabstrip.h"

#include <QtGui/QPointingDevice>
#include <QtQuick/QQuickWindow>
#include <QtTest/QSignalSpy>
#include <QtCore/QElapsedTimer>

#include <cmath>

using Material3::TabMotion;
using Material3::TabPages;
using Material3::TabStrip;

// TabBarView on the test's own clock (ink/steppedscene.h): who leads, the bar or the pages, which
// pages are seen, and when one is made. The lines named are those of tabs.dart of material_ui
// 1.14.0. What the bar draws for a place between two tabs is in tst_tabmotion.cpp.
class tst_TabBarView : public QObject
{
    Q_OBJECT

private slots:
    void pageToRestOn();

    void halfway();
    void furtherThanOne();
    void rests();
    void scrollableBar();
    void swipedByAFinger();
    void restingFinger_data();
    void restingFinger();
    void flungAsTheSource_data();
    void flungAsTheSource();

    void way();
    void wayToATabNotBeside();
    void fingerOnTheWay();
    void tapOnThePageTheyGoTo();
    void tapOnThePageTheyLeave();
    void mouseOnTheWay();
    void chosenWhileTheyMove();
    void chosenAtTheStart();
    void barGoes_data();
    void barGoes();

    void tabLeaves();
    void mirrored();
    void resized();
    void madeBeforeTheyAreSeen();
    void focusIsLost();
    void pageGoesAsItLosesTheFocus();
};

static bool near(double a, double b, double tolerance = 0.01)
{
    return std::abs(a - b) <= tolerance;
}

// Four pages of 300 by 200, a TextInput in each, on a row that counts its clicks
static QByteArray viewQml(const QByteArray &view = {}, const QByteArray &bar = {},
                          const QByteArray &more = {})
{
    return "Item { width: 300; height: 248; Theme.brightness: Theme.Light\n"
           "function removeTab(index) { tabs.remove(index) }\n" + more
            + "\nListModel { id: tabs; objectName: \"tabs\"\n"
              "ListElement { name: \"Artists\" } ListElement { name: \"Albums\" }\n"
              "ListElement { name: \"Tracks\" } ListElement { name: \"Lists\" } }\n"
              "TabBar { id: bar; objectName: \"bar\"; width: parent.width; "
            + bar
            + "\nRepeater { model: tabs\n"
              "TabButton { required property string name; text: name } } }\n"
              "TabBarView { objectName: \"view\"; y: 48; bar: bar\n"
              "width: parent.width; height: 200; "
            + view
            + "\nRepeater { model: tabs; Item { id: page; required property string name\n"
              "property bool needed: TabPage.needed\n"
              "objectName: name\n"
              "MouseArea { objectName: page.name + \"Row\"; property int clicks: 0\n"
              "anchors.fill: parent; onClicked: clicks++ }\n"
              "TextInput { objectName: page.name + \"Input\"; width: 100; height: 20 } } } } }";
}

// Draws a frame. No animation moves on: that is SteppedScene::step().
static void frame(const SteppedScene &scene)
{
    QQuickWindow *window = scene.root()->window();
    QSignalSpy spy(window, &QQuickWindow::afterAnimating);
    window->update();
    QVERIFY(spy.wait(5000));
    QCoreApplication::processEvents();
}

struct View
{
    explicit View(const SteppedScene &scene)
        : scene(scene), pages(scene.find<TabPages>(QStringLiteral("view"))),
          bar(scene.find(QStringLiteral("bar"))),
          strip(bar->property("strip").value<TabStrip *>()),
          flickable(pages->property("flickable").value<QQuickItem *>())
    {
        frame(scene);
        frame(scene);
    }

    qreal contentX() const { return flickable->property("contentX").toReal(); }
    void move(qreal contentX) const { flickable->setProperty("contentX", contentX); }
    int index() const { return bar->property("currentIndex").toInt(); }
    void choose(int index) const
    {
        bar->setProperty("currentIndex", index);
        frame(scene); // the way begins with the polish
        QCoreApplication::processEvents();
    }
    // The names of the pages that are seen, from the left
    QStringList seen() const
    {
        QMap<qreal, QString> names;
        const QList<QQuickItem *> items = pages->row()->childItems();
        for (const QQuickItem *item : items) {
            if (item->isVisible() && item->width() > 0)
                names.insert(item->x() - contentX(), item->objectName());
        }
        return names.values();
    }
    // The clicks the row of a page has heard
    int clicks(const char *name) const
    {
        const QString row = QLatin1String(name) + QLatin1String("Row");
        QQuickItem *item = page(name)->findChild<QQuickItem *>(row);
        return item ? item->property("clicks").toInt() : -1;
    }
    QQuickItem *page(const char *name) const
    {
        const QList<QQuickItem *> items = pages->row()->childItems();
        for (QQuickItem *item : items) {
            if (item->objectName() == QLatin1String(name))
                return item;
        }
        return nullptr;
    }

    const SteppedScene &scene;
    TabPages *pages;
    QQuickItem *bar;
    TabStrip *strip;
    QQuickItem *flickable;
};

static const QByteArray told = "dragging: false; moving: false;";

// PageScrollPhysics (flutter: widgets/page_view.dart:591-622)
void tst_TabBarView::pageToRestOn()
{
    QCOMPARE(TabPages::pageToRestOn(1.4, 0, 4), 1);
    QCOMPARE(TabPages::pageToRestOn(1.6, 0, 4), 2);
    QCOMPARE(TabPages::pageToRestOn(1.1, 200, 4), 2);
    QCOMPARE(TabPages::pageToRestOn(1.9, -200, 4), 1);
    QCOMPARE(TabPages::pageToRestOn(3.0, 200, 4), 3);
    QCOMPARE(TabPages::pageToRestOn(0.0, -200, 4), 0);
}

// The bar under a finger: the place between two tabs, the index as before (:2571-2577)
void tst_TabBarView::halfway()
{
    SteppedScene scene(viewQml(told));
    QVERIFY(scene.isValid());
    const View view(scene);
    QCOMPARE(view.seen(), QStringList { "Artists" });
    view.pages->setDragging(true);
    view.pages->setMoving(true);
    view.move(150);
    QCOMPARE(view.index(), 0);
    QCOMPARE(view.strip->position().value, 0.5);
    QVERIFY(!view.strip->position().indexIsChanging);
    QCOMPARE(view.seen(), QStringList({ "Artists", "Albums" }));
    // nothing draws them back
    frame(scene);
    scene.step(400);
    QCOMPARE(view.contentX(), 150.0);
}

void tst_TabBarView::furtherThanOne()
{
    SteppedScene scene(viewQml(told));
    QVERIFY(scene.isValid());
    const View view(scene);
    view.pages->setDragging(true);
    view.pages->setMoving(true);
    view.move(300);
    QCOMPARE(view.index(), 0);
    view.move(330);
    QCOMPARE(view.index(), 1);
    QVERIFY(near(view.strip->position().value, 1.1));
    frame(scene);
    QVERIFY(!view.strip->isAnimating());
}

// The index of the page they rest on, when the scroller has brought them there (:2578-2584)
void tst_TabBarView::rests()
{
    SteppedScene scene(viewQml(told));
    QVERIFY(scene.isValid());
    const View view(scene);
    view.pages->setDragging(true);
    view.pages->setMoving(true);
    view.move(180);
    view.pages->setDragging(false);
    view.move(240);
    QCOMPARE(view.index(), 0);
    view.move(300);
    view.pages->setMoving(false);
    QCOMPARE(view.index(), 1);
    QCOMPARE(view.strip->position().value, 1.0);
    QCOMPARE(view.seen(), QStringList { "Albums" });
    frame(scene);
    QVERIFY(!view.strip->isAnimating());
    QCOMPARE(view.contentX(), 300.0);
}

// The row of a bar that scrolls goes with the finger (:1930-1956)
void tst_TabBarView::scrollableBar()
{
    SteppedScene scene(viewQml(told, "scrollable: true; currentIndex: 1"));
    QVERIFY(scene.isValid());
    const View view(scene);
    auto *row = view.bar->property("contentItem").value<QQuickItem *>();
    const auto at = [row] { return row->property("contentX").toReal(); };
    const qreal first = at();
    view.pages->setDragging(true);
    view.pages->setMoving(true);
    view.move(450);
    const qreal half = at();
    view.move(600);
    const qreal whole = at();
    QVERIFY2(whole > first + 10, qPrintable(QString::number(whole - first)));
    QVERIFY(near(half, (first + whole) / 2, 0.6));
}

static QPointingDevice *touchDevice()
{
    static QPointingDevice *touch = QTest::createTouchDevice();
    return touch;
}

// Qt's own drag, and the way on to the next page
void tst_TabBarView::swipedByAFinger()
{
    SteppedScene scene(viewQml());
    QVERIFY(scene.isValid());
    const View view(scene);
    QQuickWindow *window = scene.root()->window();
    QPoint at(280, 150);
    QTest::touchEvent(window, touchDevice()).press(0, at, window);
    for (int i = 0; i < 10; ++i) {
        at.rx() -= 20;
        QTest::touchEvent(window, touchDevice()).move(0, at, window);
        frame(scene);
        scene.step(16);
    }
    const qreal dragged = view.contentX();
    const double value = view.strip->position().value;
    QTest::touchEvent(window, touchDevice()).release(0, at, window);
    SKIP_IF_ACTIVATION_LOST(scene);
    QVERIFY2(dragged > 150 && dragged < 300, qPrintable(QString::number(dragged)));
    QVERIFY(near(value, dragged / 300));
    for (int i = 0; i < 40 && view.contentX() != 300; ++i)
        scene.step(16);
    QCOMPARE(view.contentX(), 300.0);
    QCOMPARE(view.index(), 1);
}

// A finger that rested for more than 40 ms before its lift has no velocity, and the pages go back to
// the one they are nearest to (flutter: gestures/velocity_tracker.dart:142, 181, 350, 423). Read
// from the source on Android, iOS and macOS, in both directions, for a drag of a quarter of a page
// in steps of 20 every 16 ms: lifted after 0, 30 and 40 ms the next page comes, after 41, 60, 90
// and 300 ms the one that was. The clock is the real one, as the source's: at most 40 ms are
// counted from before the last move, more than that from after it, and a lift that this program
// came to too late says nothing and is tried again.
void tst_TabBarView::restingFinger_data()
{
    QTest::addColumn<bool>("mirrored");
    QTest::addColumn<int>("rested");
    for (const bool mirrored : { false, true }) {
        for (const int rested : { 0, 30, 40, 41, 60, 90, 300 })
            QTest::addRow("%s, %d ms", mirrored ? "mirrored" : "plain", rested)
                    << mirrored << rested;
    }
}

void tst_TabBarView::restingFinger()
{
    QFETCH(bool, mirrored);
    QFETCH(int, rested);
    for (int attempt = 0; attempt < 20; ++attempt) {
        SteppedScene scene(viewQml({}, "currentIndex: 1",
                                   mirrored ? "LayoutMirroring.enabled: true\n"
                                              "LayoutMirroring.childrenInherit: true"
                                            : ""));
        QVERIFY(scene.isValid());
        const View view(scene);
        QQuickWindow *window = scene.root()->window();
        const qreal start = view.contentX();
        QPoint at(280, 150);
        QElapsedTimer beforeMove;
        QElapsedTimer afterMove;
        QTest::touchEvent(window, touchDevice()).press(0, at, window);
        while (view.contentX() - start < 80 && at.x() > 0) {
            QTest::qWait(2);
            at.rx() -= 20;
            beforeMove.start();
            QTest::touchEvent(window, touchDevice()).move(0, at, window);
            frame(scene);
            afterMove.start();
        }
        SKIP_IF_ACTIVATION_LOST(scene);
        QVERIFY(view.pages->isDragging());
        QCOMPARE(view.contentX() - start, 80.0);
        // told as soon as it is asked for
        qint64 asked = 0;
        connect(view.pages, &TabPages::draggingChanged, scene.root(),
                [&] { asked = beforeMove.elapsed(); });
        // the lift takes most of a millisecond itself
        while (rested > 40 ? afterMove.elapsed() < rested : beforeMove.elapsed() < rested - 1) { }
        QTest::touchEvent(window, touchDevice()).release(0, at, window);
        if (rested <= 40 && asked > 40)
            continue;
        QVERIFY(!view.pages->isDragging());
        for (int i = 0; i < 60; ++i)
            scene.step(16);
        QCOMPARE(view.contentX() - start, rested > 40 ? 0.0 : 300.0);
        QCOMPARE(view.index(), rested > 40 ? 1 : mirrored ? 0 : 2);
        return;
    }
    QSKIP("The machine is too busy for a lift within 40 ms.");
}

// Which page comes after a drag that is far from half a page. Read from the source's TabBarView of
// this size on each platform (gesture/scrollfling.h has the arithmetic, tst_scrollfling its
// numbers): the ways of the finger from its press, to the left, at even times.
void tst_TabBarView::flungAsTheSource_data()
{
    QTest::addColumn<QByteArray>("platform");
    QTest::addColumn<bool>("mirrored");
    QTest::addColumn<int>("every");
    QTest::addColumn<QList<double>>("ways");
    QTest::addColumn<bool>("turns");

    const auto steady = [](int count, double each) {
        QList<double> ways;
        for (int i = 1; i <= count; ++i)
            ways.append(i * each);
        return ways;
    };
    const auto slowingTo = [](double velocity) {
        QList<double> ways { 20.0, 40.0 };
        for (int i = 1; i <= 5; ++i)
            ways.append(40.0 + velocity * 8 * i / 1000);
        return ways;
    };
    struct Stroke
    {
        const char *name;
        int every;
        QList<double> ways;
        bool android;
        bool iOS;
        bool macOS;
    };
    const Stroke strokes[] = {
        // under the least velocity, or not 18 px within the samples
        { "60 px/s", 8, steady(125, 0.48), false, false, false },
        { "110 px/s every 16 ms", 16, steady(34, 1.76), false, true, true },
        { "130 px/s", 8, steady(57, 1.04), false, true, true },
        { "250 px/s", 8, steady(30, 2.0), true, true, true },
        { "17 px, quick", 8, { 4.8, 9.6, 14.4, 17.0 }, false, false, false },
        { "25 px, quick", 8, { 4.8, 9.6, 14.4, 19.2, 24.0, 25.0 }, true, true, true },
        // Android's fit has it going back by then
        { "slowing to 95 px/s", 8, slowingTo(95), false, false, false },
        { "slowing to 200 px/s", 8, slowingTo(200), false, true, true },
        { "back at the end", 8, { 15, 30, 45, 60, 75, 90, 80, 70, 60 }, false, false, false },
    };
    for (const Stroke &stroke : strokes) {
        for (const bool mirrored : { false, true }) {
            const auto row = [&](const char *platform, bool turns) {
                QTest::addRow("%s, %s%s", platform, stroke.name, mirrored ? ", mirrored" : "")
                        << QByteArray(platform) << mirrored << stroke.every << stroke.ways << turns;
            };
            row("Android", stroke.android);
            row("Windows", stroke.android);
            row("IOS", stroke.iOS);
            row("MacOS", stroke.macOS);
        }
    }
}

void tst_TabBarView::flungAsTheSource()
{
    QFETCH(QByteArray, platform);
    QFETCH(bool, mirrored);
    QFETCH(int, every);
    QFETCH(QList<double>, ways);
    QFETCH(bool, turns);
    for (int attempt = 0; attempt < 20; ++attempt) {
        SteppedScene scene(viewQml({}, "currentIndex: 1",
                                   "Theme.platform: Theme." + platform
                                           + (mirrored ? "\nLayoutMirroring.enabled: true\n"
                                                         "LayoutMirroring.childrenInherit: true"
                                                       : "")));
        QVERIFY(scene.isValid());
        const View view(scene);
        QQuickWindow *window = scene.root()->window();
        const QPointF from(280, 150);
        ulong time = 1000;
        touchAt(window, time, QEventPoint::Pressed, from);
        QElapsedTimer sinceMove;
        for (const double way : ways) {
            // the clock and the events' times go alike
            QTest::qWait(every);
            time += ulong(every);
            sinceMove.start();
            touchAt(window, time, QEventPoint::Updated, from - QPointF(way, 0));
            frame(scene);
        }
        SKIP_IF_ACTIVATION_LOST(scene);
        QVERIFY(view.pages->isDragging());
        touchAt(window, time, QEventPoint::Released, from - QPointF(ways.constLast(), 0));
        if (sinceMove.elapsed() > 40)
            continue;
        QVERIFY(!view.pages->isDragging());
        for (int i = 0; i < 60; ++i)
            scene.step(16);
        QCOMPARE(view.index(), !turns ? 1 : mirrored ? 0 : 2);
        return;
    }
    QSKIP("The machine is too busy for a lift within 40 ms.");
}

// Bar and pages on one clock (_warpToAdjacentTab(), :2500-2512)
void tst_TabBarView::way()
{
    SteppedScene scene(viewQml());
    QVERIFY(scene.isValid());
    const View view(scene);
    view.choose(1);
    scene.step(0);
    scene.step(120);
    QVERIFY(near(view.contentX(), 300 * TabMotion::valueAt(0, 1, 120)));
    QVERIFY(near(view.strip->position().value, view.contentX() / 300));
    QCOMPARE(view.seen(), QStringList({ "Artists", "Albums" }));
    scene.step(180);
    QCOMPARE(view.contentX(), 300.0);
    QCOMPARE(view.seen(), QStringList { "Albums" });
}

// One page passes, not three (_warpToNonAdjacentTab(), :2514-2549)
void tst_TabBarView::wayToATabNotBeside()
{
    SteppedScene scene(viewQml());
    QVERIFY(scene.isValid());
    const View view(scene);
    view.choose(3);
    scene.step(0);
    scene.step(120);
    QVERIFY(near(view.contentX(), 300 * (2 + TabMotion::valueAt(0, 1, 120))));
    QVERIFY(near(view.strip->position().value, TabMotion::valueAt(0, 3, 120)));
    QCOMPARE(view.seen(), QStringList({ "Artists", "Lists" }));
    scene.step(180);
    QCOMPARE(view.contentX(), 900.0);
    QCOMPARE(view.seen(), QStringList { "Lists" });
    // in their order again
    QCOMPARE(view.page("Artists")->x(), 0.0);
    QCOMPARE(view.page("Tracks")->x(), 600.0);
}

// A finger on the page the pages leave holds them, as it holds the source's PageView, and what
// is there hears nothing of it
void tst_TabBarView::fingerOnTheWay()
{
    SteppedScene scene(viewQml());
    QVERIFY(scene.isValid());
    const View view(scene);
    view.choose(1);
    scene.step(0);
    scene.step(100);
    const qreal held = view.contentX();
    // x 10 lies on Artists, the page they leave
    QVERIFY(held > 150 && held < 290);
    // not in the corner of the screen, where a place in the window is one on the screen
    QQuickWindow *window = scene.root()->window();
    window->setPosition(window->position() + QPoint(310, 260));
    QTest::touchEvent(window, touchDevice()).press(0, QPoint(10, 150), window);
    scene.step(100);
    QCOMPARE(view.contentX(), held);
    QVERIFY(!view.strip->isAnimating());
    QVERIFY(near(view.strip->position().value, held / 300));
    // it leaves without a drag: on to the nearest page
    QTest::touchEvent(window, touchDevice()).release(0, QPoint(10, 150), window);
    SKIP_IF_ACTIVATION_LOST(scene);
    for (int i = 0; i < 40 && view.contentX() != 300; ++i)
        scene.step(16);
    QCOMPARE(view.contentX(), 300.0);
    QCOMPARE(view.index(), 1);
}

// On the way to a tab that was chosen, the page they go to hears a finger at once, and the
// pages go on; the source's ignore every pointer until they rest (deliberate deviation,
// TabBarView.qml)
void tst_TabBarView::tapOnThePageTheyGoTo()
{
    SteppedScene scene(viewQml());
    QVERIFY(scene.isValid());
    const View view(scene);
    view.choose(1);
    scene.step(0);
    scene.step(100);
    const qreal before = view.contentX();
    // x 290 lies on Albums, the page they go to
    QVERIFY(before > 150 && before < 290);
    QQuickWindow *window = scene.root()->window();
    window->setPosition(window->position() + QPoint(310, 260));
    QTest::touchEvent(window, touchDevice()).press(0, QPoint(290, 150), window);
    scene.step(16);
    QTest::touchEvent(window, touchDevice()).release(0, QPoint(290, 150), window);
    SKIP_IF_ACTIVATION_LOST(scene);
    QCOMPARE(view.clicks("Albums"), 1);
    QCOMPARE(view.clicks("Artists"), 0);
    QVERIFY(view.strip->isAnimating());
    QVERIFY(view.contentX() > before);
    scene.step(200);
    QCOMPARE(view.contentX(), 300.0);
    QCOMPARE(view.index(), 1);
}

// A tap on the page they leave reaches nothing there
void tst_TabBarView::tapOnThePageTheyLeave()
{
    SteppedScene scene(viewQml());
    QVERIFY(scene.isValid());
    const View view(scene);
    view.choose(1);
    scene.step(0);
    scene.step(100);
    QVERIFY(view.contentX() < 290);
    QQuickWindow *window = scene.root()->window();
    window->setPosition(window->position() + QPoint(310, 260));
    QTest::touchEvent(window, touchDevice()).press(0, QPoint(10, 150), window);
    scene.step(16);
    QTest::touchEvent(window, touchDevice()).release(0, QPoint(10, 150), window);
    SKIP_IF_ACTIVATION_LOST(scene);
    for (int i = 0; i < 40 && view.contentX() != 300; ++i)
        scene.step(16);
    QCOMPARE(view.contentX(), 300.0);
    QCOMPARE(view.clicks("Artists"), 0);
    QCOMPARE(view.clicks("Albums"), 0);
}

// A mouse holds nothing: its click on the page they go to reaches it, on the page they leave
// nothing, and the pages go on
void tst_TabBarView::mouseOnTheWay()
{
    SteppedScene scene(viewQml());
    QVERIFY(scene.isValid());
    const View view(scene);
    view.choose(1);
    scene.step(0);
    scene.step(100);
    const qreal before = view.contentX();
    QVERIFY(before > 150 && before < 290);
    QQuickWindow *window = scene.root()->window();
    QTest::mouseClick(window, Qt::LeftButton, {}, QPoint(10, 150));
    QTest::mouseClick(window, Qt::LeftButton, {}, QPoint(290, 150));
    SKIP_IF_ACTIVATION_LOST(scene);
    QCOMPARE(view.clicks("Artists"), 0);
    QCOMPARE(view.clicks("Albums"), 1);
    QVERIFY(view.strip->isAnimating());
    scene.step(200);
    QCOMPARE(view.contentX(), 300.0);
}

// A tab is chosen while the app's scroller still brings the pages to rest. The scroller goes on
// writing until it is told to let go, and then puts them on a whole page at once, as it can. What
// is drawn goes on from where they were.
void tst_TabBarView::chosenWhileTheyMove()
{
    SteppedScene scene(viewQml(told));
    QVERIFY(scene.isValid());
    const View view(scene);
    QQuickWindow *window = scene.root()->window();
    view.pages->setDragging(true);
    view.pages->setMoving(true);
    view.move(180);
    view.pages->setDragging(false);

    bool scrolls = true;
    const auto scroll = [&] {
        if (scrolls)
            view.move(view.contentX() + 10);
    };
    QObject::connect(view.pages, &TabPages::pagesTaken, view.pages, [&] {
        scrolls = false;
        view.move(300);
        view.pages->setMoving(false);
    });
    QList<qreal> drawn;
    QObject::connect(window, &QQuickWindow::beforeSynchronizing, view.pages,
                     [&] { drawn.append(view.contentX()); });
    QSignalSpy taken(view.pages, &TabPages::pagesTaken);
    scroll();
    frame(scene);
    QCOMPARE(view.index(), 0);
    view.bar->setProperty("currentIndex", 1);
    // a step of the scroller before the way begins is no other choice
    scroll();
    QCOMPARE(view.index(), 1);
    for (int time = 0; time <= 320; time += 20) {
        frame(scene);
        scene.step(20);
        scroll();
    }
    QCOMPARE(taken.count(), 1);
    QCOMPARE(view.contentX(), 300.0);
    QCOMPARE(view.index(), 1);
    QCOMPARE(view.seen(), QStringList { "Albums" });
    QCOMPARE(drawn.first(), 190.0);
    for (qsizetype i = 1; i < drawn.size(); ++i) {
        const qreal step = drawn.at(i) - drawn.at(i - 1);
        // the steepest part of Curves.ease over the 100 that are left is below 20
        QVERIFY2(step >= 0 && step < 20, qPrintable(QString::number(drawn.at(i))));
    }
}

void tst_TabBarView::chosenAtTheStart()
{
    SteppedScene scene(viewQml({}, "currentIndex: 2"));
    QVERIFY(scene.isValid());
    const View view(scene);
    QCOMPARE(view.contentX(), 600.0);
    QCOMPARE(view.seen(), QStringList { "Tracks" });
    QVERIFY(!view.page("Artists")->property("needed").toBool());
}

// An app takes the bar away and leaves the pages, by a Loader that is turned off: the first page is
// there then, and a new bar has them as the old one did
void tst_TabBarView::barGoes_data()
{
    QTest::addColumn<QByteArray>("moment");
    // both as the bar begins a way
    QTest::newRow("in pagesTaken()") << QByteArray("taken");
    QTest::newRow("as a page goes back to its place") << QByteArray("place");
    QTest::newRow("on the way to a tab not beside") << QByteArray("way");
}

void tst_TabBarView::barGoes()
{
    QFETCH(QByteArray, moment);
    QByteArray qml = viewQml(moment == "taken" ? told : QByteArray(), {},
                             "id: scene; property bool withBar: true\n");
    qml.replace("TabBar { id: bar;", "Loader { id: loader; width: parent.width\n"
                                     "active: scene.withBar; sourceComponent: TabBar {");
    qml.replace("text: name } } }\n", "text: name } } } }\n");
    qml.replace("bar: bar\n", "bar: loader.item\n");
    SteppedScene scene(qml);
    QVERIFY(scene.isValid());
    const View view(scene);
    int left = 0;
    const auto leave = [&] {
        if (left++ == 0)
            scene.root()->setProperty("withBar", false);
    };
    if (moment == "taken") {
        view.pages->setMoving(true);
        view.move(180);
        connect(view.pages, &TabPages::pagesTaken, scene.root(), [&] {
            view.pages->setMoving(false);
            leave();
        });
        view.choose(1);
    } else {
        // Artists is beside the goal for that time
        view.choose(3);
        scene.step(0);
        scene.step(100);
        QVERIFY(view.contentX() > 600 && view.contentX() < 900);
        if (moment == "place") {
            connect(view.page("Artists"), &QQuickItem::xChanged, scene.root(), leave);
            view.choose(1);
        } else {
            leave();
        }
    }
    QVERIFY(left > 0);
    frame(scene);
    scene.step(400);
    frame(scene);
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QVERIFY(!scene.find(QStringLiteral("bar")));
    QCOMPARE(view.contentX(), 0.0);
    QCOMPARE(view.seen(), QStringList { "Artists" });
    QQuickWindow *window = scene.root()->window();
    const auto tap = [window](QPoint at) {
        QTest::touchEvent(window, touchDevice()).press(0, at, window);
        QTest::touchEvent(window, touchDevice()).release(0, at, window);
    };
    tap(QPoint(150, 150));
    SKIP_IF_ACTIVATION_LOST(scene);
    QCOMPARE(view.clicks("Artists"), 1);

    scene.root()->setProperty("withBar", true);
    QVERIFY(scene.find(QStringLiteral("bar")));
    const View again(scene);
    QCOMPARE(again.index(), 0);
    QCOMPARE(again.seen(), QStringList { "Artists" });
    // the third tab, and what is on its page
    tap(QPoint(187, 24));
    frame(scene);
    scene.step(0);
    scene.step(400);
    frame(scene);
    tap(QPoint(150, 150));
    SKIP_IF_ACTIVATION_LOST(scene);
    QCOMPARE(again.index(), 2);
    QCOMPARE(again.contentX(), 600.0);
    QCOMPARE(again.seen(), QStringList { "Tracks" });
    QCOMPARE(again.clicks("Tracks"), 1);
}

void tst_TabBarView::tabLeaves()
{
    SteppedScene scene(viewQml({}, "currentIndex: 2"));
    QVERIFY(scene.isValid());
    const View view(scene);
    // one before the chosen one, which stays
    QMetaObject::invokeMethod(scene.root(), "removeTab", Q_ARG(QVariant, 0));
    frame(scene);
    QCOMPARE(view.pages->count(), 3);
    QCOMPARE(view.index(), 1);
    QCOMPARE(view.contentX(), 300.0);
    QCOMPARE(view.seen(), QStringList { "Tracks" });
    // the chosen one
    QMetaObject::invokeMethod(scene.root(), "removeTab", Q_ARG(QVariant, 1));
    frame(scene);
    QVERIFY(!view.strip->isAnimating());
    QCOMPARE(view.contentX(), view.index() * 300.0);
    QCOMPARE(view.seen().size(), 1);
}

void tst_TabBarView::mirrored()
{
    SteppedScene scene(viewQml(
            told, "currentIndex: 1",
            "LayoutMirroring.enabled: true; LayoutMirroring.childrenInherit: true"));
    QVERIFY(scene.isValid());
    const View view(scene);
    QCOMPARE(view.contentX(), 600.0);
    QCOMPARE(view.seen(), QStringList { "Albums" });
    view.pages->setDragging(true);
    view.pages->setMoving(true);
    view.move(450);
    QCOMPARE(view.strip->position().value, 1.5);
    QCOMPARE(view.seen(), QStringList({ "Tracks", "Albums" }));
}

void tst_TabBarView::resized()
{
    SteppedScene scene(viewQml({}, "currentIndex: 3"));
    QVERIFY(scene.isValid());
    const View view(scene);
    scene.root()->setWidth(200);
    frame(scene);
    QCOMPARE(view.contentX(), 600.0);
    QCOMPARE(view.page("Lists")->size(), QSizeF(200, 200));
    scene.root()->setWidth(500);
    frame(scene);
    QCOMPARE(view.contentX(), 1500.0);
    QCOMPARE(view.index(), 3);
}

// The pages beside, at rest, and only those
void tst_TabBarView::madeBeforeTheyAreSeen()
{
    SteppedScene scene(viewQml({}, "currentIndex: 1"));
    QVERIFY(scene.isValid());
    const View view(scene);
    const auto needed = [&view](const char *page) {
        return view.page(page)->property("needed").toBool();
    };
    QVERIFY(needed("Albums"));
    QVERIFY(!needed("Artists") && !needed("Tracks"));
    QTRY_VERIFY(needed("Artists") && needed("Tracks"));
    QVERIFY(!needed("Lists"));
    QCOMPARE(view.seen(), QStringList { "Albums" });
    // one that comes into view is needed at once, and stays so
    view.choose(3);
    QVERIFY(needed("Lists"));
    QVERIFY(needed("Artists"));
}

void tst_TabBarView::focusIsLost()
{
    SteppedScene scene(viewQml());
    QVERIFY(scene.isValid());
    const View view(scene);
    auto *input = view.page("Artists")->childItems().first();
    input->forceActiveFocus();
    if (!input->hasActiveFocus())
        QSKIP("The window is not active.");
    view.choose(1);
    scene.step(0);
    scene.step(150);
    QVERIFY(input->hasActiveFocus());
    scene.step(150);
    QVERIFY(!input->hasActiveFocus());
}

// Whoever hears that the focus is gone may take the page away, and its tab with it
void tst_TabBarView::pageGoesAsItLosesTheFocus()
{
    SteppedScene scene(viewQml());
    QVERIFY(scene.isValid());
    const View view(scene);
    const QPointer<QQuickItem> page = view.page("Artists");
    auto *input = page->childItems().last();
    input->forceActiveFocus();
    if (!input->hasActiveFocus())
        QSKIP("The window is not active.");
    connect(input, &QQuickItem::activeFocusChanged, scene.root(), [&](bool focused) {
        if (!focused)
            QMetaObject::invokeMethod(scene.root(), "removeTab", Q_ARG(QVariant, 0));
    });
    view.choose(1);
    scene.step(0);
    scene.step(300);
    frame(scene);
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QVERIFY(!page);
    frame(scene);
    QCOMPARE(view.pages->count(), 3);
    QCOMPARE(view.seen(), QStringList { "Albums" });
    QCOMPARE(view.index(), 0);
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_TabBarView>(argc, argv);
}

#include "tst_tabbarview.moc"
