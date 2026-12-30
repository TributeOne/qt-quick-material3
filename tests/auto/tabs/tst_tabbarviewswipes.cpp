// SPDX-License-Identifier: BSD-3-Clause
// Quick swipes, taps that tremble and slanting strokes on a TabBarView (gesture/swipes.h). What a
// test expects is what the TabBarView of the source does with the same stroke (material_ui 1.14.0
// with Flutter 3.47.9, on Android, iOS and macOS), unless it says that it is a known difference.
#include "../gesture/swipes.h"

#include <QtGui/QGuiApplication>
#include <QtGui/QStyleHints>

#include <tuple>

class tst_TabBarViewSwipes : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void restsAsTheSource_data() { addSwipeRows(); }
    void restsAsTheSource();
    void listsOfAnApp_data();
    void listsOfAnApp();
    void slantsAcrossAList_data();
    void slantsAcrossAList();
    void slantThatTheListHasFirst_data();
    void slantThatTheListHasFirst();
    void leavesThemFirst_data();
    void leavesThemFirst();
    void listThatChanges_data();
    void listThatChanges();
    void slowDrag_data();
    void slowDrag();
    void turnedAroundInADrag_data();
    void turnedAroundInADrag();
    void scaledAndTurned_data();
    void scaledAndTurned();
    void whatIsUnderItIsCanceled_data();
    void whatIsUnderItIsCanceled();
    void againstTheEnd_data();
    void againstTheEnd();
    void pagesInPages_data();
    void pagesInPages();
    void ontoPagesOnTheirWay_data();
    void ontoPagesOnTheirWay();
    void slantOntoPagesOnTheirWay();
    void pagesInPagesOnTheirWay();
    void toBothSides();
    void ontoPagesOnTheirWayInAList();
    void slowlyOntoPagesInPages();
    void elsewhereUnderAFinger_data();
    void elsewhereUnderAFinger();
    void noneToDrag_data();
    void noneToDrag();
    void withoutABar_data();
    void withoutABar();
    void leavesThemAndComesBack_data();
    void leavesThemAndComesBack();
    void nothingUnderIt();
    void theNextFinger();
    void twoFingersOnThem();
    void keptByAnItem_data();
    void keptByAnItem();
    void flickableInAPage_data();
    void flickableInAPage();
    void goesOnFromWhereTheyAre_data();
    void goesOnFromWhereTheyAre();
    void goesBackToWhereItCaughtThem();
    void secondFingerComesAndGoes();
    void wheelUnderAFinger();
    void caughtPagesRestAsSeen();
    void secondFingerGoesOn();
    void touchpadUnderAFinger();
    void canceled_data();
    void canceled();
    void fingerBesideThem();
    void lastBitOfAPage();
    void tabsLeaveInADrag();
    void tapsAreHeard();
    void sliderInAPage();
};

void tst_TabBarViewSwipes::initTestCase()
{
    // the first window of the program loses its activation (steppedscene.h)
    SteppedScene scene("Item { width: 100; height: 100 }");
    QVERIFY(scene.isValid());
    QTest::qWait(50);
}

void tst_TabBarViewSwipes::restsAsTheSource()
{
    playSwipes("TabBarView { objectName: \"view\"; bar: bar; width: 300; height: 200", 4,
               [](const SteppedScene &scene) {
                   scene.find(QStringLiteral("bar"))->setProperty("currentIndex", 0);
               });
}

// The bar and the pages of a scene, and where they are
class Pages
{
public:
    explicit Pages(SteppedScene &scene, const QString &name = QStringLiteral("view"))
        : m_scene(scene), m_view(scene.find(name)),
          m_flickable(m_view ? m_view->property("flickable").value<QQuickItem *>() : nullptr)
    {
    }

    bool isValid() const { return m_flickable; }
    double at() const
    {
        return m_flickable->property("contentX").toDouble() / m_view->width();
    }
    void first() const
    {
        m_view->property("bar").value<QQuickItem *>()->setProperty("currentIndex", 0);
    }
    // What was changed is laid out with a frame, which takes no time of the animations
    void settle() const
    {
        m_scene.frame();
        for (int i = 0; i < 90; ++i)
            m_scene.step(16);
    }

private:
    SteppedScene &m_scene;
    QQuickItem *m_view;
    QQuickItem *m_flickable;
};

// Steps of so many pixels to the left, each 8 ms and with a frame, and a rest of 100 ms before the
// lift
static void dragSlowly(const SteppedScene &scene, int way, int each)
{
    QQuickWindow *window = scene.root()->window();
    SwipePlayer player(window);
    const QPointF press(240, 150);
    ulong time = SwipePlayer::later();
    touchAt(window, time, QEventPoint::Pressed, press);
    for (int gone = 0; gone < way;) {
        gone = std::min(gone + each, way);
        time += 8;
        touchAt(window, time, QEventPoint::Updated, press - QPointF(gone, 0));
        player.draw();
    }
    QElapsedTimer rests;
    rests.start();
    while (rests.elapsed() < 100)
        QCoreApplication::processEvents();
    touchAt(window, time + 100, QEventPoint::Released, press - QPointF(way, 0));
}

// Pages of 300 by 200, one after the other, and their bar
static QByteArray pagesQml(const QByteArray &name, int index, const QByteArrayList &pages)
{
    QByteArray tabs;
    for (qsizetype i = 0; i < pages.size(); ++i)
        tabs += "TabButton { text: \"T\" }\n";
    return "TabBar { id: " + name + "Bar; y: 400; width: 300; currentIndex: "
            + QByteArray::number(index) + "\n" + tabs + "}\nTabBarView { id: " + name
            + "; objectName: \"" + name
            + "\"; bar: " + name + "Bar; width: 300; height: 200\n" + pages.join('\n') + " }";
}

static QByteArray sceneQml(const QByteArray &platform, const QByteArray &content)
{
    return "Item { id: scene; property int taps: 0; width: 300; height: 448\n"
           "Theme.brightness: Theme.Light; Theme.platform: Theme."
            + platform + "\n" + content + " }";
}

static const QByteArray tapped = "Item { MouseArea { anchors.fill: parent\n"
                                 "onClicked: ++scene.taps } }";

struct Play
{
    Swipe swipe;
    QPointF press { 240, 150 };
    int frames = 120;
    double phase = 0.25;
    // called right before the lift
    std::function<void(SteppedScene &)> beforeTheLift = {};
};

// Plays a stroke on the pages of a scene, which is made anew for each one, and looks at it when the
// pages have come to rest. It is played again where the machine came too late to the lift.
static void play(const QByteArray &qml, const Play &play,
                 const std::function<void(SteppedScene &, const Pages &)> &look)
{
    for (int attempt = 0; attempt < 20; ++attempt) {
        SteppedScene scene("import QtQuick.Templates as T\n" + qml);
        QVERIFY(scene.isValid());
        const Pages pages(scene);
        QVERIFY(pages.isValid());
        QTest::qWait(20);
        pages.settle();
        SwipePlayer player(scene.root()->window());
        if (play.beforeTheLift)
            player.beforeTheLift([&] { play.beforeTheLift(scene); });
        player.play(play.swipe, play.press, play.frames, play.phase);
        SKIP_IF_ACTIVATION_LOST(scene);
        if (player.heldUp())
            continue;
        QCoreApplication::processEvents();
        pages.settle();
        look(scene, pages);
        return;
    }
    QSKIP("The machine is too busy for a lift within 40 ms.");
}

// Pages in a list that goes down
static QByteArray inAListQml(const QByteArray &pages, const QByteArray &list = {})
{
    return "Flickable { objectName: \"list\"; width: 300; height: 400; contentHeight: 2200\n"
           "flickableDirection: Flickable.VerticalFlick\n" + list + "\n" + pages + " }";
}

// Lists of an app, around the pages or in them, and not this library's: whose a slanting finger is
// goes by which of them scrolls that way. The pages are a run's of the source for each of these
// places: a list or a grid counts also where all of it is seen, a SingleChildScrollView or a table
// only with something to scroll. Those here are told not to flick then, as Qt's would take the
// finger to pull at them.
void tst_TabBarViewSwipes::listsOfAnApp_data()
{
    QTest::addColumn<QByteArray>("before");
    QTest::addColumn<QByteArray>("page");
    QTest::addColumn<QList<int>>("pages");
    QTest::addColumn<int>("frames");

    const QByteArray rows = "delegate: Item { width: 300; height: 180 }\n";
    const QByteArray cells = "cellWidth: 300; cellHeight: 180; " + rows;
    const QByteArray table = "delegate: Item { implicitWidth: 300; implicitHeight: 180 }\n"
                             "flickableDirection: Flickable.AutoFlickIfNeeded\n";
    const QByteArray flickable = "Flickable { flickableDirection: Flickable.AutoFlickIfNeeded\n";
    const QByteArray scrollView = "T.ScrollView { contentWidth: 300\n"
                                  "Component.onCompleted: contentItem.flickableDirection\n"
                                  "= Flickable.AutoFlickIfNeeded\n";
    const QByteArray area = "MouseArea { width: 300; height: 180 } }";
    // for 40,-100, for 100,-60, first down then sideways, the other way round, and a swipe
    const QList<int> around { 0, 1, 0, 0, 1 };
    const QList<int> inside { 0, 0, 0, 0, 1 };
    const QList<int> none { 1, 1, 1, 0, 1 };
    const struct
    {
        const char *name;
        QByteArray before;
        QByteArray page;
        QList<int> pages;
        // also with half of the moves
        bool slower;
    } places[] = {
        { "in a ListView", "ListView { model: 40; " + rows, tapped, around, true },
        { "in a ListView, nothing in them", "ListView { model: 40; " + rows, "Item { }", around,
          true },
        { "in a ListView of one row", "ListView { model: 1; " + rows, tapped, around, true },
        { "in a GridView of one cell", "GridView { model: 1; " + cells, tapped, around, false },
        { "in a TableView", "TableView { model: 40; " + table, tapped, around, false },
        { "in a TableView of one row", "TableView { model: 1; " + table, tapped, none, false },
        { "in a Flickable", flickable + "contentHeight: 2200\n", tapped, around, true },
        { "in a Flickable without room", flickable + "contentHeight: 200\n", tapped, none, false },
        { "in a ScrollView", scrollView + "contentHeight: 2200\n", tapped, around, true },
        { "in a ScrollView without room", scrollView + "contentHeight: 200\n", tapped, none,
          false },
        { "ListViews in them", {}, "ListView { model: 20; " + rows + "}", inside, true },
        { "ListViews of one row in them", {}, "ListView { model: 1; " + rows + "}", inside, true },
        { "GridViews of one cell in them", {}, "GridView { model: 1; " + cells + "}", inside,
          false },
        { "TableViews in them", {}, "TableView { model: 20; " + table + "}", inside, false },
        { "TableViews of one row in them", {}, "TableView { model: 1; " + table + "}", none,
          false },
        { "Flickables in them", {}, flickable + "contentHeight: 1200\n" + area, inside, true },
        { "Flickables without room in them", {}, flickable + "contentHeight: 180\n" + area, none,
          false },
        { "ScrollViews in them", {}, scrollView + "contentHeight: 1200\n" + area, inside, true },
        { "ScrollViews without room in them", {}, scrollView + "contentHeight: 180\n" + area, none,
          false },
        { "ScrollViews of a ListView of one row in them", {},
          "T.ScrollView { ListView { model: 1; " + rows + "} }", inside, false },
    };
    for (const auto &place : places) {
        for (const int frames : { 60, 120 }) {
            if (frames == 120 || place.slower) {
                QTest::addRow("%s, %d frames", place.name, frames)
                        << place.before << place.page << place.pages << frames;
            }
        }
    }
}

void tst_TabBarViewSwipes::listsOfAnApp()
{
    QFETCH(QByteArray, before);
    QFETCH(QByteArray, page);
    QFETCH(QList<int>, pages);
    QFETCH(int, frames);
    const QByteArray view = pagesQml("view", 0, { page, page });
    const QByteArray content = before.isEmpty()
            ? view
            : before + "width: 300; height: 400\nItem { z: 1; width: 300; height: 200\n" + view
                    + " } }";
    const char *strokes[] = { "slant 50ms 120Hz 40,-100", "slant 50ms 120Hz 100,-60",
                              "corner list first 120Hz", "corner pages first 120Hz",
                              "swipe 80ms 120Hz 100,0" };
    QStringList wrong;
    for (qsizetype i = 0; i < pages.size(); ++i) {
        play(sceneQml("Android", content),
             { swipeNamed(strokes[i], false, Swipe::Outer), QPointF(240, 150), frames },
             [&](const SteppedScene &, const Pages &shown) {
                 if (std::abs(shown.at() - pages[i]) > 0.01)
                     wrong << QStringLiteral("%1: page %2, not %3").arg(QLatin1String(strokes[i]))
                                      .arg(shown.at()).arg(pages[i]);
             });
        if (QTest::currentTestFailed())
            return;
    }
    QVERIFY2(wrong.isEmpty(), qPrintable(wrong.join(u'\n')));
}

static QByteArray listsQml(const QByteArray &list = {})
{
    const QByteArray page = "ListView { model: 20; delegate: MouseArea { width: 300; height: 60\n"
                            "onClicked: ++scene.taps }\n" + list + " }";
    return pagesQml("view", 0, { page, page });
}

// Further sideways than down: the pages' with a list around them, however the moves and the frames
// lie, and a list's in them. To the other side and in a mirrored layout it is the same.
void tst_TabBarViewSwipes::slantsAcrossAList_data()
{
    QTest::addColumn<QByteArray>("platform");
    QTest::addColumn<bool>("around");
    QTest::addColumn<int>("rate");
    QTest::addColumn<int>("frames");
    for (const char *platform : { "Android", "IOS", "MacOS" }) {
        for (const bool around : { true, false }) {
            for (const auto &[rate, frames] :
                 { std::pair(60, 60), std::pair(120, 120), std::pair(120, 60) }) {
                QTest::addRow("%s, %s, %d events, %d frames", platform,
                              around ? "in a list" : "lists in them", rate, frames)
                        << QByteArray(platform) << around << rate << frames;
            }
        }
    }
}

void tst_TabBarViewSwipes::slantsAcrossAList()
{
    QFETCH(QByteArray, platform);
    QFETCH(bool, around);
    QFETCH(int, rate);
    QFETCH(int, frames);
    const Swipe::Around where = around ? Swipe::Outer : Swipe::Inner;
    const char *flat = rate == 60 ? "slant 50ms 60Hz 100,-60" : "slant 50ms 120Hz 100,-60";
    const char *steep = rate == 60 ? "slant 50ms 60Hz 40,-100" : "slant 50ms 120Hz 40,-100";
    const QByteArray pages = around ? inAListQml(pagesQml("view", 0, { tapped, tapped }))
                                    : listsQml();
    for (const double phase : { 0.25, 0.75 }) {
        const Swipe swipe = swipeNamed(flat, false, where);
        play(sceneQml(platform, pages), { swipe, { 240, 150 }, frames, phase },
             [&](const SteppedScene &scene, const Pages &shown) {
                 QCOMPARE(shown.at(), around ? 1.0 : 0.0);
                 QCOMPARE(scene.root()->property("taps").toInt(), 0);
             });
        if (QTest::currentTestFailed())
            return;
    }
    if (platform != "Android" || frames != rate)
        return;
    const QByteArray mirrored = "LayoutMirroring.enabled: true\n"
                                "LayoutMirroring.childrenInherit: true\n";
    for (const bool turns : { true, false }) {
        const Swipe back = swipeNamed(turns ? flat : steep, true, where);
        const double way = around && turns ? 1.0 : 0.0;
        // from the second page back to the first one, and in a mirrored layout on to the second one
        QByteArray second = pages;
        second.replace("currentIndex: 0", "currentIndex: 1");
        play(sceneQml(platform, second), { back, { 60, 150 }, frames },
             [&](const SteppedScene &, const Pages &shown) { QCOMPARE(shown.at(), 1.0 - way); });
        if (QTest::currentTestFailed())
            return;
        play(sceneQml(platform, mirrored + pages), { back, { 60, 150 }, frames },
             [&](const SteppedScene &, const Pages &shown) { QCOMPARE(shown.at(), 1.0 - way); });
        if (QTest::currentTestFailed())
            return;
    }
}

// A known difference (docs/known-differences.md): the first move a Flickable hears has gone further
// than Qt's drag distance down, 10 px here, and not so far sideways, so the list has the finger. In
// the source both are 18 px on with the same move, or the pages before the list, and they have it.
void tst_TabBarViewSwipes::slantThatTheListHasFirst_data()
{
    QTest::addColumn<QByteArray>("platform");
    QTest::addColumn<bool>("around");
    QTest::addColumn<bool>("sidewaysLater");
    for (const char *platform : { "Android", "IOS", "MacOS" }) {
        QTest::addRow("%s, 60,-100 in a list", platform) << QByteArray(platform) << true << false;
        QTest::addRow("%s, sideways later, in a list", platform)
                << QByteArray(platform) << true << true;
        QTest::addRow("%s, sideways later, lists in them", platform)
                << QByteArray(platform) << false << true;
    }
}

void tst_TabBarViewSwipes::slantThatTheListHasFirst()
{
    QFETCH(QByteArray, platform);
    QFETCH(bool, around);
    QFETCH(bool, sidewaysLater);
    const Swipe later { "sideways later", Swipe::Outer, 120,
                        { { 8, -9, -11 }, { 17, -40, -14 }, { 25, -70, -17 }, { 33, -100, -20 },
                          { 37, -100, -20 } },
                        { 1, 1, 1 } };
    const Swipe swipe = sidewaysLater ? later
                                      : swipeNamed("slant 50ms 120Hz 60,-100", false, Swipe::Outer);
    // the source turns
    QCOMPARE(swipe.pages[0], 1);
    const QByteArray pages = around ? inAListQml(pagesQml("view", 0, { tapped, tapped }))
                                    : listsQml("objectName: \"list\"");
    play(sceneQml(platform, pages), { swipe },
         [&](const SteppedScene &scene, const Pages &shown) {
             QCOMPARE(shown.at(), 0.0);
             QVERIFY(scene.find(QStringLiteral("list"))->property("contentY").toDouble() > 0.0);
             QCOMPARE(scene.root()->property("taps").toInt(), 0);
         });
}

// A finger pressed 30 pixels below the top of the pages, which leaves them before it has gone Qt's
// distance along them, and one that stays on them. The source turns the page with both. The
// Flickable drags only with the second one, and the first one is the pages' as it is lifted.
void tst_TabBarViewSwipes::leavesThemFirst_data()
{
    QTest::addColumn<QByteArray>("platform");
    QTest::addColumn<bool>("leaves");
    for (const char *platform : { "Android", "IOS", "MacOS" }) {
        for (const bool leaves : { true, false }) {
            QTest::addRow("%s, %s", platform, leaves ? "leaves them" : "stays on them")
                    << QByteArray(platform) << leaves;
        }
    }
}

void tst_TabBarViewSwipes::leavesThemFirst()
{
    QFETCH(QByteArray, platform);
    QFETCH(bool, leaves);
    const Swipe slant = swipeNamed("slant 50ms 120Hz 40,-100");
    const QPointF press(240, leaves ? 30 : 150);
    const QByteArray drags = "property int drags: 0; onDraggingChanged: ++drags\n";
    QByteArray pages = pagesQml("view", 0, { tapped, tapped });
    pages.replace("TabBarView {", "TabBarView { " + drags);
    play(sceneQml(platform, pages), { slant, press }, [&](SteppedScene &scene, const Pages &shown) {
        const int dragged = scene.find(QStringLiteral("view"))->property("drags").toInt();
        qInfo("LEAVES pages: %s, page %.2f", dragged ? "dragged" : "never dragged", shown.at());
        QCOMPARE(shown.at(), 1.0);
        QCOMPARE(scene.root()->property("taps").toInt(), 0);
    });
    if (QTest::currentTestFailed())
        return;

    // the same Flickable with no pages of this library
    SteppedScene scene("Flickable { width: 300; height: 200; contentWidth: 600\n" + drags
                       + "MouseArea { width: 600; height: 200 } }");
    QVERIFY(scene.isValid());
    QTest::qWait(20);
    SwipePlayer player(scene.root()->window());
    player.play(slant, press, 120, 0.25);
    SKIP_IF_ACTIVATION_LOST(scene);
    const int dragged = scene.root()->property("drags").toInt();
    qInfo("LEAVES Flickable alone: %s", dragged ? "dragged" : "never dragged");
    QCOMPARE(dragged > 0, !leaves);
}

// Who hears a finger is settled as it comes down: a list that an app stops while the pages are
// dragged is still one, and so is one whose rows are gone. One that did not scroll at the press is
// none.
void tst_TabBarViewSwipes::listThatChanges_data()
{
    QTest::addColumn<QByteArray>("content");
    QTest::addColumn<bool>("counts");
    const QByteArray pages = pagesQml("view", 0, { tapped, tapped });
    QTest::newRow("in a list that stops")
            << inAListQml(pages, "interactive: !view.dragging") << true;
    QTest::newRow("lists in them that stop") << listsQml("interactive: !view.dragging") << true;
    QTest::newRow("lists in them that lose their rows")
            << listsQml().replace("model: 20", "model: view.dragging ? 0 : 20") << true;
    QTest::newRow("in a list that does not scroll") << inAListQml(pages, "interactive: false")
                                                    << false;
    QTest::newRow("lists in them that do not scroll") << listsQml("interactive: false") << false;
}

void tst_TabBarViewSwipes::listThatChanges()
{
    QFETCH(QByteArray, content);
    QFETCH(bool, counts);
    // the pages drag from the first move on, and the finger is a list's from the second one on
    const Swipe down { "", Swipe::Outer, 120,
                       { { 8, -11, -9 }, { 17, -14, -35 }, { 25, -17, -60 }, { 33, -20, -85 },
                         { 37, -20, -85 } },
                       { 0, 0, 0 } };
    bool dragged = false;
    play(sceneQml("IOS", content),
         { down, { 240, 150 }, 120, 0.25,
           [&](const SteppedScene &scene) {
               dragged = scene.find(QStringLiteral("view"))->property("dragging").toBool();
           } },
         [&](const SteppedScene &, const Pages &shown) {
             QVERIFY(dragged);
             QCOMPARE(shown.at(), counts ? 0.0 : 1.0);
         });
}

// From which way of a slow finger on the next page comes, with what is under it hearing it too:
// steps of so many pixels, each 8 ms, and 100 ms of rest before the lift
void tst_TabBarViewSwipes::slowDrag_data()
{
    QTest::addColumn<QByteArray>("platform");
    QTest::addColumn<int>("each");
    QTest::addColumn<int>("turnsFrom");
    for (const char *platform : { "Android", "IOS", "MacOS" }) {
        const bool android = QByteArrayView(platform) == "Android";
        for (const auto &[each, onAndroid, elsewhere] :
             { std::tuple(1, 169, 172), std::tuple(4, 170, 173), std::tuple(20, 170, 189) }) {
            QTest::addRow("%s, steps of %d", platform, each)
                    << QByteArray(platform) << each << (android ? onAndroid : elsewhere);
        }
    }
}

void tst_TabBarViewSwipes::slowDrag()
{
    QFETCH(QByteArray, platform);
    QFETCH(int, each);
    QFETCH(int, turnsFrom);
    for (const int way : { turnsFrom - 1, turnsFrom }) {
        SteppedScene scene(sceneQml(platform, pagesQml("view", 0, { tapped, tapped })));
        QVERIFY(scene.isValid());
        const Pages pages(scene);
        QVERIFY(pages.isValid());
        QTest::qWait(20);
        pages.settle();
        dragSlowly(scene, way, each);
        SKIP_IF_ACTIVATION_LOST(scene);
        QCoreApplication::processEvents();
        pages.settle();
        QCOMPARE(pages.at(), way < turnsFrom ? 0.0 : 1.0);
    }
}

// The layout is mirrored, or no more, while a finger drags the pages: they keep their place between
// two of them (widgets/page_view.dart:468-495), and the same way of the finger takes them back from
// there. The finger goes to the left all the time.
void tst_TabBarViewSwipes::turnedAroundInADrag_data()
{
    QTest::addColumn<bool>("mirrored");
    QTest::addColumn<int>("before");
    QTest::addColumn<int>("after");
    QTest::addColumn<bool>("otherTab");
    QTest::addColumn<int>("page");
    for (const bool mirrored : { false, true }) {
        const char *to = mirrored ? "to the right" : "to the left";
        QTest::addRow("a short way, %s first", to) << mirrored << 40 << 20 << false << 3;
        // a third of a page there and back; by the whole way in the new direction 0.7 back
        QTest::addRow("a long way, %s first", to) << mirrored << 130 << 100 << false << 3;
        // 0.7 there and 0.1 back
        QTest::addRow("onto another page, %s first", to)
                << mirrored << 230 << 30 << false << (mirrored ? 2 : 4);
        // The finger has the pages, and the bar goes by them. A known difference: another tab ends
        // the drag of the source.
        QTest::addRow("another tab before, %s first", to) << mirrored << 130 << 100 << true << 3;
    }
}

void tst_TabBarViewSwipes::turnedAroundInADrag()
{
    QFETCH(bool, mirrored);
    QFETCH(int, before);
    QFETCH(int, after);
    QFETCH(bool, otherTab);
    QFETCH(int, page);
    const QByteArray content = "property bool mirrored: " + QByteArray(mirrored ? "true" : "false")
            + "\nLayoutMirroring.enabled: mirrored; LayoutMirroring.childrenInherit: true\n"
            + pagesQml("view", 3, QByteArrayList(6, "Item { }"));
    SteppedScene scene(sceneQml("Android", content));
    QVERIFY(scene.isValid());
    const Pages pages(scene);
    QVERIFY(pages.isValid());
    const auto at = [&] {
        return scene.root()->property("mirrored").toBool() ? 5 - pages.at() : pages.at();
    };
    QTest::qWait(20);
    pages.settle();
    QCOMPARE(at(), 3.0);
    QQuickWindow *window = scene.root()->window();
    SwipePlayer player(window);
    const QPointF press(280, 150);
    ulong time = SwipePlayer::later();
    touchAt(window, time, QEventPoint::Pressed, press);
    for (int gone = 5; gone <= before + after; gone += 5) {
        time += 8;
        touchAt(window, time, QEventPoint::Updated, press - QPointF(gone, 0));
        player.draw();
        if (otherTab && gone == before - 20) {
            auto *bar = scene.find(QStringLiteral("view"))->property("bar").value<QQuickItem *>();
            bar->setProperty("currentIndex", 0);
            player.draw();
        }
        if (gone == before) {
            const double seen = at();
            QVERIFY(mirrored ? seen < 3 : seen > 3);
            scene.root()->setProperty("mirrored", !mirrored);
            player.draw();
            QVERIFY2(std::abs(at() - seen) < 0.01, qPrintable(QString::number(at())));
        }
    }
    QElapsedTimer rests;
    rests.start();
    while (rests.elapsed() < 100)
        QCoreApplication::processEvents();
    touchAt(window, time + 100, QEventPoint::Released, press - QPointF(before + after, 0));
    SKIP_IF_ACTIVATION_LOST(scene);
    QCoreApplication::processEvents();
    pages.settle();
    QCOMPARE(at(), double(page));
}

// In a list, at half the size and turned by a quarter. The 18 px are those of the screen, along the
// axes of the pages, and a list that goes the pages' way there is no rival.
void tst_TabBarViewSwipes::scaledAndTurned_data()
{
    QTest::addColumn<QByteArray>("view");
    QTest::addColumn<QPointF>("press");
    QTest::addColumn<QList<QPointF>>("ways");
    QTest::addColumn<int>("page");
    const auto evenly = [](QPointF whole) {
        QList<QPointF> ways;
        for (int i = 1; i <= 5; ++i)
            ways.append(whole * i / 6);
        return ways;
    };
    const QByteArray scaled = "transformOrigin: Item.TopLeft; scale: 0.5";
    const QByteArray turned = "transformOrigin: Item.TopLeft; rotation: 90; x: 200";
    QTest::newRow("half the size, down") << scaled << QPointF(120, 95)
            << QList<QPointF> { { -10, -8 }, { -12, -30 }, { -20, -52 }, { -30, -74 } } << 0;
    QTest::newRow("turned, up") << turned << QPointF(150, 240) << evenly({ 0, -100 }) << 1;
    QTest::newRow("turned, 100,-60") << turned << QPointF(150, 240) << evenly({ -100, -60 }) << 1;
    // past 18 px across the pages before it is along them
    QTest::newRow("turned, 150,-60") << turned << QPointF(150, 240) << evenly({ -150, -60 }) << 1;
    QTest::newRow("turned, sideways") << turned << QPointF(150, 240) << evenly({ -100, 0 }) << 0;
}

void tst_TabBarViewSwipes::scaledAndTurned()
{
    QFETCH(QByteArray, view);
    QFETCH(QPointF, press);
    QFETCH(QList<QPointF>, ways);
    QFETCH(int, page);
    const QByteArray pages = pagesQml("view", 0, { tapped, tapped })
                                     .replace("bar: viewBar;", "bar: viewBar; " + view + "\n");
    Swipe swipe { "", Swipe::Outer, 120, {}, {} };
    for (const QPointF &way : std::as_const(ways))
        swipe.steps.append({ int(swipe.steps.size() + 1) * 8, way.x(), way.y() });
    swipe.steps.append({ int(swipe.steps.size()) * 8 + 4, ways.constLast().x(),
                         ways.constLast().y() });
    play(sceneQml("Android", inAListQml(pages)), { swipe, press },
         [&](const SteppedScene &, const Pages &shown) { QCOMPARE(shown.at(), double(page)); });
}

static void addPlatforms()
{
    QTest::addColumn<QByteArray>("platform");
    for (const char *platform : { "Android", "IOS", "MacOS" })
        QTest::addRow("%s", platform) << QByteArray(platform);
}

// What the finger came down on hears that it is taken from it, and does not stay pressed. The way
// of the finger ends within both: a button that it has left is pressed no more before that, and has
// nothing to cancel.
void tst_TabBarViewSwipes::whatIsUnderItIsCanceled_data()
{
    addPlatforms();
}

void tst_TabBarViewSwipes::whatIsUnderItIsCanceled()
{
    QFETCH(QByteArray, platform);
    const QByteArray counts = "property int canceled: 0; onClicked: ++scene.taps\n"
                              "onCanceled: ++canceled";
    const QByteArray area = "MouseArea { objectName: \"under\"; anchors.fill: parent; " + counts;
    const QByteArray button = "FilledButton { objectName: \"under\"; x: 100; y: 130; width: 190\n"
                              "height: 40; text: \"B\"; " + counts;
    // one that has the finger to itself until it is lifted
    const QByteArray handler = "Item { objectName: \"under\"; anchors.fill: parent\n"
                               "property int canceled: 0; property alias pressed: tap.pressed\n"
                               "TapHandler { id: tap\n"
                               "gesturePolicy: TapHandler.ReleaseWithinBounds\n"
                               "onTapped: ++scene.taps; onCanceled: parent.canceled = 1 }";
    for (const QByteArray &item : { area, button, handler }) {
        // the pages take the finger with the lift: until then it is pressed, and nothing is
        // canceled
        bool pressedBefore = false;
        int canceledBefore = -1;
        const QByteArray content =
                pagesQml("view", 0, { "Item { " + item + " } }", "Item { }" });
        play(sceneQml(platform, content),
             { swipeNamed(oneMove(platform)), { 240, 150 }, 60, afterTwoMoves,
               [&](SteppedScene &scene) {
                   const auto *under = scene.find(QStringLiteral("under"));
                   pressedBefore = under->property("pressed").toBool();
                   canceledBefore = under->property("canceled").toInt();
               } },
             [&](SteppedScene &scene, const Pages &shown) {
                 QVERIFY(pressedBefore);
                 QCOMPARE(canceledBefore, 0);
                 const auto *under = scene.find(QStringLiteral("under"));
                 QVERIFY(!under->property("pressed").toBool());
                 QCOMPARE(under->property("canceled").toInt(), 1);
                 QCOMPARE(shown.at(), 1.0);
                 QCOMPARE(scene.root()->property("taps").toInt(), 0);
             });
        if (QTest::currentTestFailed())
            return;
    }
}

// On the first page back and on the last one on: nothing turns, and in the source nothing is
// tapped either
void tst_TabBarViewSwipes::againstTheEnd_data()
{
    addPlatforms();
}

void tst_TabBarViewSwipes::againstTheEnd()
{
    QFETCH(QByteArray, platform);
    for (const bool last : { false, true }) {
        QByteArray content = pagesQml("view", last ? 2 : 0, { tapped, tapped, tapped });
        content.replace("TabBarView {", "TabBarView { property real least: 0\n"
                                        "property real most: 0\n"
                                        "property real place: flickable.contentX\n"
                                        "onPlaceChanged: { least = Math.min(least, place)\n"
                                        "most = Math.max(most, place) }\n");
        for (const char *name : { oneMove(platform), "swipe 50ms 60Hz 100,0",
                                  "swipe 80ms 120Hz 100,0" }) {
            play(sceneQml(platform, content),
                 { swipeNamed(name, !last), QPointF(last ? 240 : 60, 150), 60, afterTwoMoves },
                 [&](SteppedScene &scene, const Pages &shown) {
                     QCOMPARE(shown.at(), last ? 2.0 : 0.0);
                     QVERIFY2(scene.root()->property("taps").toInt() == 0, name);
                     if (QByteArrayView(name) == oneMove(platform)) {
                         const auto *view = scene.find(QStringLiteral("view"));
                         QCOMPARE(view->property("least").toDouble(), 0.0);
                         QVERIFY(view->property("most").toDouble() <= 600.0);
                     }
                 });
            if (QTest::currentTestFailed())
                return;
        }
    }
}

// The inner pages have the swipe, also at their end, where the outer ones do not turn. A swipe of
// one move turns on and not back: it rests from the page itself, and half a page back is rounded up
// to it (widgets/page_view.dart, _getTargetPixels()).
void tst_TabBarViewSwipes::pagesInPages_data()
{
    addPlatforms();
}

void tst_TabBarViewSwipes::pagesInPages()
{
    QFETCH(QByteArray, platform);
    for (const int start : { 0, 1, 2 }) {
        const QByteArray inner = "Item { " + pagesQml("view", start, { tapped, tapped, tapped })
                + " }";
        const QByteArray content = pagesQml("outer", 1, { tapped, inner, tapped });
        for (const bool back : { false, true }) {
            for (const char *name : { oneMove(platform), "swipe 50ms 60Hz 100,0",
                                      "swipe 80ms 120Hz 100,0" }) {
                const bool ofOneMove = QByteArrayView(name) == "swipe 25ms 60Hz 100,0";
                const int turned = back && ofOneMove ? 0 : back ? -1 : 1;
                play(sceneQml(platform, content),
                     { swipeNamed(name, back), QPointF(back ? 60 : 240, 150), 60, afterTwoMoves },
                     [&](SteppedScene &scene, const Pages &shown) {
                         QCOMPARE(shown.at(), double(std::clamp(start + turned, 0, 2)));
                         QCOMPARE(Pages(scene, QStringLiteral("outer")).at(), 1.0);
                         QCOMPARE(scene.root()->property("taps").toInt(), 0);
                     });
                if (QTest::currentTestFailed())
                    return;
            }
        }
    }
}

// A swipe goes on from where the pages are as the finger comes down, and every pixel of it counts,
// though they went on for some frames until the Flickable took them. Those here come to rest from
// page 2 on 3: pressed at 2.45 and 2.70 it goes on to 3, at 2.82 to 4, and from each back to 2.
void tst_TabBarViewSwipes::ontoPagesOnTheirWay_data()
{
    addPlatforms();
}

void tst_TabBarViewSwipes::ontoPagesOnTheirWay()
{
    QFETCH(QByteArray, platform);
    const Swipe first = swipeNamed("swipe 80ms 120Hz 100,0");
    // the Flickable only makes up its mind, and it drags
    const char *names[] = { oneMove(platform), "swipe 50ms 60Hz 100,0" };
    for (const double from : { 2.45, 2.70, 2.82 }) {
        // two strokes, and each to both sides
        for (int stroke = 0; stroke < 4; ++stroke) {
            const bool back = stroke % 2;
            for (int attempt = 0;; ++attempt) {
                SteppedScene scene(
                        sceneQml(platform, pagesQml("view", 2, QByteArrayList(6, tapped))));
                QVERIFY(scene.isValid());
                const Pages pages(scene);
                QVERIFY(pages.isValid());
                QTest::qWait(20);
                pages.settle();
                SwipePlayer player(scene.root()->window());
                player.play(first, QPointF(240, 150), 120, 0.5);
                bool heldUp = player.heldUp();
                for (int i = 0; i < 90 && pages.at() < from; ++i)
                    scene.step(4);
                const double pressed = pages.at();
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
                pages.settle();
                QCOMPARE(pages.at(), back ? 2.0 : from < 2.8 ? 3.0 : 4.0);
                QCOMPARE(scene.root()->property("taps").toInt(), 0);
                break;
            }
        }
    }
}

// Steps of 5 to the left, each 8 ms and with a frame, and a rest of 100 ms before the lift
static void dragBy60(SwipePlayer &player, QQuickWindow *window, ulong time, QPointF press,
                     const std::function<void(int gone)> &look)
{
    for (int gone = 5; gone <= 60; gone += 5) {
        time += 8;
        touchAt(window, time, QEventPoint::Updated, press - QPointF(gone, 0));
        player.draw();
        look(gone);
    }
    QElapsedTimer rests;
    rests.start();
    while (rests.elapsed() < 100)
        QCoreApplication::processEvents();
    touchAt(window, time + 100, QEventPoint::Released, press - QPointF(60, 0));
}

// What has the finger is the Flickable: a page that has it could be hidden
static QByteArray changingQml(int index, const QByteArray &change)
{
    return sceneQml("Android",
                    "property bool mirrored: "
                            + QByteArray(change == "mirrored = false" ? "true" : "false")
                            + "\nfunction change() { " + change
                            + " }\nLayoutMirroring.enabled: mirrored\n"
                              "LayoutMirroring.childrenInherit: true\nListModel { id: tabs\n"
                            + QByteArray("ListElement { name: \"T\" }\n").repeated(6)
                            + "}\nTabBar { id: bar; objectName: \"bar\"; y: 400; width: 300\n"
                              "currentIndex: " + QByteArray::number(index)
                            + "; Repeater { model: tabs; TabButton { text: \"T\" } } }\n"
                              "TabBarView { objectName: \"view\"; bar: bar; width: 300\n"
                              "height: 200; Repeater { model: tabs; Item { } } }");
}

// The pages move under a finger that rests on them, and are where it finds them as it begins to
// drag: it drags on from there, as the source's does (gesture/draggedplace.h). It goes 60 to the
// left, less than a page turns by, rests and lifts.
void tst_TabBarViewSwipes::goesOnFromWhereTheyAre_data()
{
    QTest::addColumn<int>("index");
    // the finger comes down on pages that go from 2 to 3
    QTest::addColumn<bool>("caught");
    QTest::addColumn<QByteArray>("change");
    // in the pixels of the content: between which places the finger finds them, how far they go
    // back as it drags, and where they rest
    QTest::addColumn<double>("from");
    QTest::addColumn<double>("to");
    QTest::addColumn<double>("back");
    QTest::addColumn<double>("rests");
    QTest::addColumn<int>("tab");
    const QByteArray more = "tabs.insert(0, { name: \"T\" })";
    QTest::newRow("another tab")
            << 2 << false << QByteArray("bar.currentIndex = 4") << 1200. << 1200. << 0. << 1200.
            << 4;
    QTest::newRow("on the way to another tab")
            << 2 << false << QByteArray("bar.currentIndex = 3") << 700. << 890. << 0. << 900.
            << 3;
    QTest::newRow("a page more before it")
            << 2 << false << more << 900. << 900. << 0. << 900. << 3;
    QTest::newRow("a page less before it")
            << 2 << false << QByteArray("tabs.remove(0)") << 300. << 300. << 0. << 300. << 1;
    QTest::newRow("turned to the other direction")
            << 2 << false << QByteArray("mirrored = true") << 900. << 900. << 0. << 900. << 2;
    QTest::newRow("turned back to the first direction")
            << 2 << false << QByteArray("mirrored = false") << 600. << 600. << 0. << 600. << 2;
    QTest::newRow("caught on their way, and at rest since")
            << 2 << true << QByteArray() << 900. << 900. << 0. << 900. << 3;
    QTest::newRow("caught on their way, and on another one since")
            << 2 << true << QByteArray("bar.currentIndex = 4") << 1000. << 1190. << 0. << 1200.
            << 4;
    // Known difference: they lie beyond the end the Flickable had at the press, and go back there.
    // They rest on the page the source's rest on.
    QTest::newRow("a page more before the last one")
            << 5 << false << more << 1800. << 1800. << 300. << 1800. << 6;
}

void tst_TabBarViewSwipes::goesOnFromWhereTheyAre()
{
    QFETCH(int, index);
    QFETCH(bool, caught);
    QFETCH(QByteArray, change);
    QFETCH(double, from);
    QFETCH(double, to);
    QFETCH(double, back);
    QFETCH(double, rests);
    QFETCH(int, tab);
    for (int attempt = 0;; ++attempt) {
        SteppedScene scene(changingQml(index, change));
        QVERIFY(scene.isValid());
        const Pages pages(scene);
        QVERIFY(pages.isValid());
        const auto at = [&] { return pages.at() * 300; };
        QTest::qWait(20);
        pages.settle();
        QCOMPARE(at(), (change == "mirrored = false" ? 5 - index : index) * 300.0);
        QQuickWindow *window = scene.root()->window();
        SwipePlayer player(window);
        if (caught) {
            player.play(swipeNamed("swipe 80ms 120Hz 100,0"), QPointF(240, 150), 120, 0.5);
            if (player.heldUp() && attempt < 20)
                continue;
            if (player.heldUp())
                QSKIP("The machine is too busy for a lift within 40 ms.");
            for (int i = 0; i < 90 && at() < 735; ++i)
                scene.step(4);
            QVERIFY2(at() < 870, qPrintable(QString::number(at())));
        }
        const QPointF press(240, 150);
        const ulong time = SwipePlayer::later();
        touchAt(window, time, QEventPoint::Pressed, press);
        QVERIFY(QMetaObject::invokeMethod(scene.root(), "change"));
        player.draw();
        if (from == to) {
            pages.settle();
        } else {
            scene.step(0);
            scene.step(100);
        }
        const double seen = at();
        QVERIFY2(seen >= from && seen <= to, qPrintable(QString::number(seen)));
        const auto *view = scene.find(QStringLiteral("view"));
        QStringList jumps;
        bool dragged = false;
        dragBy60(player, window, time + 2000, press, [&](int gone) {
            dragged = view->property("dragging").toBool();
            const double start = dragged ? seen - back : seen;
            if (at() < start - 0.01 || at() > start + gone + 0.01)
                jumps << QStringLiteral("%1 after %2").arg(at()).arg(gone);
        });
        SKIP_IF_ACTIVATION_LOST(scene);
        QVERIFY(dragged);
        QVERIFY2(jumps.isEmpty(), qPrintable(QStringLiteral("seen at %1: ").arg(seen)
                                             + jumps.join(QStringLiteral(", "))));
        QCoreApplication::processEvents();
        pages.settle();
        QCOMPARE(at(), rests);
        QCOMPARE(scene.find(QStringLiteral("bar"))->property("currentIndex").toInt(), tab);
        return;
    }
}

// Pages that come to rest are held in the source from the press on. Here they go on until the
// Flickable drags, and then go back to where the finger came down on them.
void tst_TabBarViewSwipes::goesBackToWhereItCaughtThem()
{
    for (int attempt = 0; attempt < 20; ++attempt) {
        SteppedScene scene(changingQml(2, {}));
        QVERIFY(scene.isValid());
        const Pages pages(scene);
        QVERIFY(pages.isValid());
        const auto at = [&] { return pages.at() * 300; };
        QTest::qWait(20);
        pages.settle();
        QQuickWindow *window = scene.root()->window();
        SwipePlayer player(window);
        player.play(swipeNamed("swipe 80ms 120Hz 100,0"), QPointF(240, 150), 120, 0.5);
        if (player.heldUp())
            continue;
        for (int i = 0; i < 90 && at() < 735; ++i)
            scene.step(4);
        const double pressed = at();
        const QPointF press(240, 150);
        const ulong time = SwipePlayer::later();
        touchAt(window, time, QEventPoint::Pressed, press);
        scene.step(16);
        scene.step(16);
        const double seen = at();
        double dragged = 0;
        dragBy60(player, window, time, press, [&](int) { dragged = at(); });
        SKIP_IF_ACTIVATION_LOST(scene);
        QVERIFY2(pressed >= 735 && pressed < 750, qPrintable(QString::number(pressed)));
        QVERIFY2(seen > pressed + 20, qPrintable(QString::number(seen)));
        // the Flickable is behind the finger by the moves it takes to begin
        QVERIFY2(dragged > pressed + 30 && dragged <= pressed + 60.01,
                 qPrintable(QStringLiteral("%1 from %2").arg(dragged).arg(pressed)));
        QCoreApplication::processEvents();
        pages.settle();
        QCOMPARE(at(), 900.0);
        return;
    }
    QSKIP("The machine is too busy for a lift within 40 ms.");
}

// A second finger that comes down and lifts before the first one drags changes nothing in that
void tst_TabBarViewSwipes::secondFingerComesAndGoes()
{
    for (int attempt = 0; attempt < 20; ++attempt) {
        SteppedScene scene(changingQml(2, {}));
        QVERIFY(scene.isValid());
        const Pages pages(scene);
        QVERIFY(pages.isValid());
        const auto at = [&] { return pages.at() * 300; };
        QTest::qWait(20);
        pages.settle();
        QQuickWindow *window = scene.root()->window();
        SwipePlayer player(window);
        player.play(swipeNamed("swipe 80ms 120Hz 100,0"), QPointF(240, 150), 120, 0.5);
        if (player.heldUp())
            continue;
        for (int i = 0; i < 90 && at() < 735; ++i)
            scene.step(4);
        const double pressed = at();
        const QPointF press(240, 150);
        const QPointF second(200, 50);
        const ulong time = SwipePlayer::later();
        touchAt(window, time, QEventPoint::Pressed, press);
        scene.step(16);
        scene.step(16);
        const double seen = at();
        touchAt(window, time + 32, { { QEventPoint::Stationary, press },
                                     { QEventPoint::Pressed, second, 1 } });
        touchAt(window, time + 40, { { QEventPoint::Stationary, press },
                                     { QEventPoint::Released, second, 1 } });
        double dragged = 0;
        dragBy60(player, window, time + 40, press, [&](int) { dragged = at(); });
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

// Known difference: the wheel of a mouse moves them under a finger that rests on them, by three
// lines of 24 (Qt 6.11.3: qquickflickable.cpp, wheelEvent()), and the finger that drags then takes
// them back to where it came down. The Flickable moves already, so it counts the way of the finger
// from the press on and its first step is none that is known (gesture/draggedplace.h). They rest
// on the page they were on.
void tst_TabBarViewSwipes::wheelUnderAFinger()
{
    SteppedScene scene(changingQml(2, {}));
    QVERIFY(scene.isValid());
    const Pages pages(scene);
    QVERIFY(pages.isValid());
    const auto at = [&] { return pages.at() * 300; };
    QTest::qWait(20);
    pages.settle();
    QQuickWindow *window = scene.root()->window();
    SwipePlayer player(window);
    const QPointF press(240, 150);
    const ulong time = SwipePlayer::later();
    touchAt(window, time, QEventPoint::Pressed, press);
    QWheelEvent turn(press, window->mapToGlobal(press), QPoint(), QPoint(-120, 0), Qt::NoButton,
                     Qt::NoModifier, Qt::NoScrollPhase, false);
    turn.setTimestamp(time + 100);
    QCoreApplication::sendEvent(window, &turn);
    pages.settle();
    QCOMPARE(at(), 600.0 + QGuiApplication::styleHints()->wheelScrollLines() * 24);
    dragBy60(player, window, time + 2000, press, [&](int gone) {
        if (gone == 60)
            QCOMPARE(at(), 660.0);
    });
    SKIP_IF_ACTIVATION_LOST(scene);
    if (QTest::currentTestFailed())
        return;
    QCoreApplication::processEvents();
    pages.settle();
    QCOMPARE(at(), 600.0);
    QCOMPARE(scene.find(QStringLiteral("bar"))->property("currentIndex").toInt(), 2);
}

// They are caught at 840 of 900 and the finger goes 118 back. All of that counts, as in the source,
// and they rest on page 2. Counted from 34 on, where the finger is no tap any more, it would be
// page 3. The Flickable drags from the second move on, at 17: what is seen is page 2 as well.
void tst_TabBarViewSwipes::caughtPagesRestAsSeen()
{
    for (int attempt = 0; attempt < 20; ++attempt) {
        SteppedScene scene(changingQml(2, {}));
        QVERIFY(scene.isValid());
        const Pages pages(scene);
        QVERIFY(pages.isValid());
        const auto at = [&] { return pages.at() * 300; };
        QTest::qWait(20);
        pages.settle();
        QQuickWindow *window = scene.root()->window();
        SwipePlayer player(window);
        player.play(swipeNamed("swipe 80ms 120Hz 100,0"), QPointF(240, 150), 120, 0.5);
        if (player.heldUp())
            continue;
        for (int i = 0; i < 90 && at() < 838; ++i)
            scene.step(4);
        const double pressed = at();
        const QPointF press(60, 150);
        ulong time = SwipePlayer::later();
        touchAt(window, time, QEventPoint::Pressed, press);
        for (const int gone : { 11, 17, 34, 55, 76, 97, 118 }) {
            time += 8;
            touchAt(window, time, QEventPoint::Updated, press + QPointF(gone, 0));
            player.draw();
        }
        const double seen = at();
        QElapsedTimer rests;
        rests.start();
        while (rests.elapsed() < 100)
            QCoreApplication::processEvents();
        touchAt(window, time + 100, QEventPoint::Released, press + QPointF(118, 0));
        SKIP_IF_ACTIVATION_LOST(scene);
        QVERIFY2(pressed >= 838 && pressed < 849, qPrintable(QString::number(pressed)));
        QCOMPARE(seen, pressed - 101);
        QCoreApplication::processEvents();
        pages.settle();
        QCOMPARE(at(), 600.0);
        return;
    }
    QSKIP("The machine is too busy for a lift within 40 ms.");
}

// Known difference: as the first of two fingers lifts and the second one moves, the pages go back
// to where they lay as the first one came down, and not to where they lay as the second one did
void tst_TabBarViewSwipes::secondFingerGoesOn()
{
    SteppedScene scene(changingQml(2, {}));
    QVERIFY(scene.isValid());
    const Pages pages(scene);
    QVERIFY(pages.isValid());
    const auto at = [&] { return pages.at() * 300; };
    QTest::qWait(20);
    pages.settle();
    QQuickWindow *window = scene.root()->window();
    SwipePlayer player(window);
    const QPointF first(240, 150);
    const QPointF second(200, 50);
    ulong time = SwipePlayer::later();
    touchAt(window, time, QEventPoint::Pressed, first);
    for (int gone = 5; gone <= 60; gone += 5) {
        time += 8;
        touchAt(window, time, QEventPoint::Updated, first - QPointF(gone, 0));
        player.draw();
    }
    const double before = at();
    const QPointF last = first - QPointF(60, 0);
    touchAt(window, time += 8, { { QEventPoint::Stationary, last },
                                 { QEventPoint::Pressed, second, 1 } });
    touchAt(window, time += 200, { { QEventPoint::Released, last },
                                   { QEventPoint::Stationary, second, 1 } });
    for (int gone = 5; gone <= 60; gone += 5) {
        time += 8;
        touchAt(window, time, { { QEventPoint::Updated, second - QPointF(gone, 0), 1 } });
        player.draw();
    }
    const double after = at();
    touchAt(window, time + 200, { { QEventPoint::Released, second - QPointF(60, 0), 1 } });
    SKIP_IF_ACTIVATION_LOST(scene);
    QVERIFY2(before > 630 && before <= 660.01, qPrintable(QString::number(before)));
    QVERIFY2(after > 630 && after <= 660.01, qPrintable(QString::number(after)));
}

// Two fingers on a touchpad take them to the next page while a finger rests on them. The Flickable
// does not hear that finger any more, so nothing jumps.
void tst_TabBarViewSwipes::touchpadUnderAFinger()
{
    SteppedScene scene(changingQml(2, {}));
    QVERIFY(scene.isValid());
    const Pages pages(scene);
    QVERIFY(pages.isValid());
    const auto at = [&] { return pages.at() * 300; };
    QTest::qWait(20);
    pages.settle();
    QQuickWindow *window = scene.root()->window();
    SwipePlayer player(window);
    const QPointF press(240, 150);
    ulong time = SwipePlayer::later();
    touchAt(window, time, QEventPoint::Pressed, press);
    panAt(window, time += 100, Qt::ScrollBegin, QPoint(), press);
    for (int i = 0; i < 30; ++i)
        panAt(window, time += 8, Qt::ScrollUpdate, QPoint(-8, 0), press);
    QVERIFY(scene.find(QStringLiteral("view"))->property("dragging").toBool());
    panAt(window, time += 200, Qt::ScrollEnd, QPoint(), press);
    player.draw();
    pages.settle();
    QCOMPARE(at(), 900.0);
    QStringList moved;
    dragBy60(player, window, time + 500, press, [&](int gone) {
        if (at() != 900.0)
            moved << QStringLiteral("%1 after %2").arg(at()).arg(gone);
    });
    SKIP_IF_ACTIVATION_LOST(scene);
    QVERIFY2(moved.isEmpty(), qPrintable(moved.join(QStringLiteral(", "))));
    QCoreApplication::processEvents();
    pages.settle();
    QCOMPARE(at(), 900.0);
    QCOMPARE(scene.find(QStringLiteral("bar"))->property("currentIndex").toInt(), 3);
}

// What is in pages on their way hears no finger in the source (widgets/scrollable.dart:846-855,
// 1038), so a slanting one is the pages' there: from 2.45 a third of a page and half a one on. On
// resting pages it is the lists', and they go back.
void tst_TabBarViewSwipes::slantOntoPagesOnTheirWay()
{
    const QByteArray list = "ListView { model: 20\n"
                            "delegate: MouseArea { width: 300; height: 60 } }";
    for (const bool onTheirWay : { true, false }) {
        for (int attempt = 0;; ++attempt) {
            SteppedScene scene(sceneQml("Android", pagesQml("view", 2, QByteArrayList(6, list))));
            QVERIFY(scene.isValid());
            const Pages pages(scene);
            QVERIFY(pages.isValid());
            QTest::qWait(20);
            pages.settle();
            QQuickWindow *window = scene.root()->window();
            SwipePlayer player(window);
            bool quick = true;
            if (onTheirWay) {
                player.play(swipeNamed("swipe 80ms 120Hz 100,0"), QPointF(240, 150), 120, 0.5);
                quick = !player.heldUp();
                for (int i = 0; i < 90 && pages.at() < 2.45; ++i)
                    scene.step(4);
            }
            const double pressed = pages.at();
            quick &= slantToTheLeft(window, player, QPointF(240, 180));
            SKIP_IF_ACTIVATION_LOST(scene);
            if (!quick && attempt < 20)
                continue;
            if (!quick)
                QSKIP("The machine is too busy for a lift within 40 ms.");
            QVERIFY2(onTheirWay ? pressed >= 2.45 && pressed < 2.49 : pressed == 2.0,
                     qPrintable(QString::number(pressed)));
            QCoreApplication::processEvents();
            pages.settle();
            QCOMPARE(pages.at(), onTheirWay ? 3.0 : 2.0);
            break;
        }
    }
}

// The outer pages still come to rest as a finger comes down on the inner ones: one of the two
// turns, the inner one. A known difference: in the source the outer ones have that finger, and turn
// on to the next page.
void tst_TabBarViewSwipes::pagesInPagesOnTheirWay()
{
    // Qt asks the outer ones only of an item that hears touches itself, not of a MouseArea, once
    // the inner ones have it (6.11.3: qquickdeliveryagent.cpp, onGrabChanged(), hasFiltered)
    const QByteArray button = "Item { FilledButton { x: 100; y: 130; width: 190; height: 40\n"
                              "text: \"B\"; onClicked: ++scene.taps } }";
    const QByteArrayList pagesOf[] = { { tapped, tapped, tapped }, { button, button, button } };
    int played = 0;
    for (int attempt = 0; played < 2; ++attempt) {
        const QByteArray inner = "Item { " + pagesQml("view", 1, pagesOf[played]) + " }";
        const QByteArray content = pagesQml("outer", 0, { tapped, inner, tapped });
        SteppedScene scene(sceneQml("Android", content));
        QVERIFY(scene.isValid());
        const Pages pages(scene);
        const Pages outer(scene, QStringLiteral("outer"));
        QVERIFY(pages.isValid() && outer.isValid());
        QTest::qWait(20);
        pages.settle();
        SwipePlayer player(scene.root()->window());
        player.play(swipeNamed("swipe 80ms 120Hz 100,0"), { 240, 150 }, 120, 0.5);
        bool heldUp = player.heldUp();
        for (int i = 0; i < 90 && outer.at() < 0.85; ++i)
            scene.step(4);
        const double pressed = outer.at();
        player.letTimePass();
        player.play(swipeNamed(oneMove("Android")), { 240, 150 }, 60, afterTwoMoves);
        SKIP_IF_ACTIVATION_LOST(scene);
        heldUp |= player.heldUp();
        if (heldUp && attempt < 20)
            continue;
        if (heldUp)
            QSKIP("The machine is too busy for a lift within 40 ms.");
        QVERIFY2(pressed >= 0.85 && pressed < 0.9, qPrintable(QString::number(pressed)));
        QCoreApplication::processEvents();
        pages.settle();
        QCOMPARE(outer.at(), 1.0);
        QCOMPARE(pages.at(), 2.0);
        QCOMPARE(scene.root()->property("taps").toInt(), 0);
        ++played;
        attempt = -1;
    }
}

// To both sides from a page in the middle, in both directions of the layout. The way is too short
// without the velocity.
void tst_TabBarViewSwipes::toBothSides()
{
    for (int row = 0; row < 4; ++row) {
        const bool mirrored = row / 2;
        const bool back = row % 2;
        const QByteArray content = (mirrored ? "LayoutMirroring.enabled: true\n"
                                               "LayoutMirroring.childrenInherit: true\n"
                                             : "")
                + pagesQml("view", 2, QByteArrayList(6, tapped));
        play(sceneQml("Android", content),
             { swipeNamed(oneMove("Android"), back), QPointF(back ? 60 : 240, 150), 60,
               afterTwoMoves },
             [&](const SteppedScene &, const Pages &shown) {
                 const double at = mirrored ? 5 - shown.at() : shown.at();
                 QCOMPARE(at, back == mirrored ? 3.0 : 1.0);
             });
        if (QTest::currentTestFailed())
            return;
    }
}

// A list around pages on their way hears the finger too, and so do other pages: the drag of the
// source waits for its 18 px. The one move of this swipe is what begins it, and of its way nothing
// counts. Without them the pages go on to 3 (ontoPagesOnTheirWay() has more of that).
void tst_TabBarViewSwipes::ontoPagesOnTheirWayInAList()
{
    const QByteArray alone = pagesQml("view", 2, QByteArrayList(6, tapped));
    const QByteArray contents[] = {
        alone, inAListQml(alone), pagesQml("outer", 1, { tapped, "Item { " + alone + " }", tapped })
    };
    for (const QByteArray &content : contents) {
        for (int attempt = 0;; ++attempt) {
            SteppedScene scene(sceneQml("Android", content));
            QVERIFY(scene.isValid());
            const Pages pages(scene);
            QVERIFY(pages.isValid());
            QTest::qWait(20);
            pages.settle();
            SwipePlayer player(scene.root()->window());
            player.play(swipeNamed("swipe 80ms 120Hz 100,0"), { 240, 150 }, 120, 0.5);
            bool heldUp = player.heldUp();
            for (int i = 0; i < 90 && pages.at() < 2.45; ++i)
                scene.step(4);
            const double pressed = pages.at();
            player.letTimePass();
            player.play(swipeNamed("swipe 25ms 60Hz 100,0"), { 240, 150 }, 60, afterTwoMoves);
            SKIP_IF_ACTIVATION_LOST(scene);
            heldUp |= player.heldUp();
            if (heldUp && attempt < 20)
                continue;
            if (heldUp)
                QSKIP("The machine is too busy for a lift within 40 ms.");
            QVERIFY2(pressed >= 2.45 && pressed < 2.49, qPrintable(QString::number(pressed)));
            QCoreApplication::processEvents();
            pages.settle();
            QCOMPARE(pages.at(), content == alone ? 3.0 : 2.0);
            break;
        }
    }
}

// The same with a slow finger. It goes 50 and passes its 18 px with 34 of that: 16 count, and the
// inner pages, caught before 732 of 900, go back to 2. All of its way would take them to 3.
void tst_TabBarViewSwipes::slowlyOntoPagesInPages()
{
    const QByteArray inner = "Item { " + pagesQml("view", 2, QByteArrayList(6, tapped)) + " }";
    for (int attempt = 0; attempt < 20; ++attempt) {
        SteppedScene scene(sceneQml("Android", pagesQml("outer", 1, { tapped, inner, tapped })));
        QVERIFY(scene.isValid());
        const Pages pages(scene);
        QVERIFY(pages.isValid());
        const auto at = [&] { return pages.at() * 300; };
        QTest::qWait(20);
        pages.settle();
        QQuickWindow *window = scene.root()->window();
        SwipePlayer player(window);
        player.play(swipeNamed("swipe 80ms 120Hz 100,0"), QPointF(240, 150), 120, 0.5);
        if (player.heldUp())
            continue;
        for (int i = 0; i < 90 && at() < 702; ++i)
            scene.step(4);
        const double pressed = at();
        const QPointF press(240, 150);
        ulong time = SwipePlayer::later();
        touchAt(window, time, QEventPoint::Pressed, press);
        for (const int gone : { 17, 34, 50 }) {
            time += 8;
            touchAt(window, time, QEventPoint::Updated, press - QPointF(gone, 0));
            player.draw();
        }
        QElapsedTimer rests;
        rests.start();
        while (rests.elapsed() < 100)
            QCoreApplication::processEvents();
        touchAt(window, time + 100, QEventPoint::Released, press - QPointF(50, 0));
        SKIP_IF_ACTIVATION_LOST(scene);
        QVERIFY2(pressed >= 702 && pressed < 732, qPrintable(QString::number(pressed)));
        QCoreApplication::processEvents();
        pages.settle();
        QCOMPARE(at(), 600.0);
        return;
    }
    QSKIP("The machine is too busy for a lift within 40 ms.");
}

// The app goes to another tab under a finger, which has nothing more to say then with a swipe of
// one move. So it is in the source with nothing in the pages that hears a tap and no list around
// them, on resting pages and on those on their way (measured with this stroke on iOS and macOS). A
// known difference elsewhere: there it goes on from that tab, but for a tap in pages on their way.
// Where a tab joins before the shown one nothing goes to another tab, and the finger turns the
// pages from where they lie then.
void tst_TabBarViewSwipes::elsewhereUnderAFinger_data()
{
    QTest::addColumn<bool>("onTheirWay");
    QTest::addColumn<bool>("joins");
    QTest::addColumn<int>("tab");
    QTest::newRow("at rest") << false << false << 3;
    QTest::newRow("on their way") << true << false << 5;
    QTest::newRow("a tab joins") << false << true << 3;
}

void tst_TabBarViewSwipes::elsewhereUnderAFinger()
{
    QFETCH(bool, onTheirWay);
    QFETCH(bool, joins);
    QFETCH(int, tab);
    // the Flickable itself has the finger: a page that has it would be hidden
    const QByteArray content =
            "function join() { tabs.insert(0, { name: \"T\" }) }\n"
            "ListModel { id: tabs\n" + QByteArray("ListElement { name: \"T\" }\n").repeated(8)
            + "}\nTabBar { id: bar; y: 400; width: 300; currentIndex: 2\n"
              "Repeater { model: tabs; TabButton { text: \"T\" } } }\n"
              "TabBarView { objectName: \"view\"; bar: bar; width: 300; height: 200\n"
              "Repeater { model: tabs; Item { } } }";
    for (const bool back : { false, true }) {
        for (int attempt = 0;; ++attempt) {
            SteppedScene scene(sceneQml("IOS", content));
            QVERIFY(scene.isValid());
            const Pages pages(scene);
            QVERIFY(pages.isValid());
            QTest::qWait(20);
            pages.settle();
            QQuickWindow *window = scene.root()->window();
            SwipePlayer player(window);
            bool quick = true;
            if (onTheirWay) {
                player.play(swipeNamed("swipe 80ms 120Hz 100,0"), { 240, 150 }, 120, 0.5);
                quick = !player.heldUp();
                for (int i = 0; i < 90 && pages.at() < 2.45; ++i)
                    scene.step(4);
            }
            const double pressed = pages.at();
            const QPointF press(back ? 60 : 240, 150);
            const ulong time = SwipePlayer::later();
            touchAt(window, time, QEventPoint::Pressed, press);
            auto *bar = scene.find(QStringLiteral("view"))->property("bar").value<QQuickItem *>();
            if (joins)
                QVERIFY(QMetaObject::invokeMethod(scene.root(), "join"));
            else
                bar->setProperty("currentIndex", tab);
            pages.settle();
            QCOMPARE(pages.at(), double(tab));
            quick &= strokeOfOneMove(window, player, swipeNamed(twoEvents, back), press,
                                     time + 2000);
            SKIP_IF_ACTIVATION_LOST(scene);
            if (!quick && attempt < 20)
                continue;
            if (!quick)
                QSKIP("The machine is too busy for a lift within 40 ms.");
            QVERIFY2(onTheirWay ? pressed >= 2.45 && pressed < 2.49 : pressed == 2.0,
                     qPrintable(QString::number(pressed)));
            QCoreApplication::processEvents();
            pages.settle();
            const double rests = !joins ? tab : back ? tab - 1 : tab + 1;
            QCOMPARE(pages.at(), rests);
            break;
        }
    }
}

// A finger that goes out of the pages and is lifted there turns none that no finger can drag: they
// are not interactive, there is one page only, or the app says who moves them. Nothing says that
// it was dragged either.
void tst_TabBarViewSwipes::noneToDrag_data()
{
    QTest::addColumn<QByteArray>("properties");
    QTest::addColumn<int>("count");
    QTest::newRow("not interactive") << QByteArray("flickable.interactive: false") << 2;
    QTest::newRow("one page") << QByteArray() << 1;
    QTest::newRow("the app's") << QByteArray("dragging: false; moving: false") << 2;
}

void tst_TabBarViewSwipes::noneToDrag()
{
    QFETCH(QByteArray, properties);
    QFETCH(int, count);
    const Swipe out { "", Swipe::Plain, 120,
                      { { 8, -5, 60 }, { 17, -100, 100 }, { 21, -100, 100 } }, { 0, 0, 0 } };
    QByteArray pages = pagesQml("view", 0, QByteArrayList(count, tapped));
    pages.replace("TabBarView {", "TabBarView { property int drags: 0; onDraggingChanged: ++drags\n"
                                          + properties + "\n");
    play(sceneQml("Android", pages), { out, { 240, 150 } },
         [](SteppedScene &scene, const Pages &shown) {
             QCOMPARE(shown.at(), 0.0);
             QCOMPARE(scene.find(QStringLiteral("view"))->property("drags").toInt(), 0);
         });
}

// Without a bar no page can turn. A swipe of one move is no drag then, or one that ends where a
// handler takes the bar away; and with a bar again they go to its tabs.
void tst_TabBarViewSwipes::withoutABar_data()
{
    QTest::addColumn<int>("drags");
    QTest::addColumn<QByteArray>("until");
    QTest::newRow("none yet") << 0 << QByteArray();
    QTest::newRow("taken away as the drag begins") << 2 << QByteArray("view.dragging");
    // each page is visible until the first one is laid out
    QTest::newRow("taken away as the next page is seen")
            << 2 << QByteArray("view.dragging && second.visible");
}

void tst_TabBarViewSwipes::withoutABar()
{
    QFETCH(int, drags);
    QFETCH(QByteArray, until);
    QByteArray second = tapped;
    second.replace("Item {", "Item { id: second\n");
    QByteArray pages = pagesQml("view", 0, { tapped, second, tapped });
    pages.replace("TabBar { id: viewBar; y: 400;",
                  "Loader { id: loader; active: scene.withBar; y: 400; sourceComponent: TabBar {");
    pages.replace("}\nTabBarView {", "} }\nTabBarView {");
    pages.replace("bar: viewBar;", "property int drags: 0; bar: loader.item\n"
                                   "onDraggingChanged: ++drags\n");
    const QByteArray content = "property bool withBar: " + QByteArray(drags ? "true" : "false")
            + "\nproperty bool until: " + (drags ? until : "false")
            + "\nonUntilChanged: if (until) scene.withBar = false\n" + pages;
    play(sceneQml("Android", content),
         { swipeNamed(oneMove("Android")), { 240, 150 }, 60, afterTwoMoves },
         [&](SteppedScene &scene, const Pages &shown) {
             auto *view = scene.find(QStringLiteral("view"));
             QCOMPARE(view->property("drags").toInt(), drags);
             QVERIFY(!view->property("dragging").toBool());
             QVERIFY(!scene.root()->property("withBar").toBool());
             // without a bar it is the first page
             QCOMPARE(shown.at(), 0.0);
             scene.root()->setProperty("withBar", true);
             shown.settle();
             view->property("bar").value<QQuickItem *>()->setProperty("currentIndex", 2);
             shown.settle();
             QCOMPARE(shown.at(), 2.0);
         });
}

// A Flickable hears no more of a finger that has left it, also when it comes back. The source's
// pages turn (measured with this stroke on all three platforms), and nothing is tapped.
void tst_TabBarViewSwipes::leavesThemAndComesBack_data()
{
    addPlatforms();
}

void tst_TabBarViewSwipes::leavesThemAndComesBack()
{
    QFETCH(QByteArray, platform);
    const Swipe back { "", Swipe::Plain, 120,
                       { { 8, -5, 30 }, { 17, -30, 60 }, { 25, -60, 20 }, { 29, -60, 20 } },
                       { 1, 1, 1 } };
    play(sceneQml(platform, pagesQml("view", 0, { tapped, tapped })), { back, { 240, 170 } },
         [](SteppedScene &scene, const Pages &shown) {
             QCOMPARE(scene.root()->property("taps").toInt(), 0);
             QCOMPARE(shown.at(), 1.0);
         });
}

// Where nothing in the pages takes the finger the Flickable has it itself
void tst_TabBarViewSwipes::nothingUnderIt()
{
    play(sceneQml("Android", pagesQml("view", 0, { "Item { }", "Item { }" })),
         { swipeNamed(oneMove("Android")), { 240, 150 }, 60, afterTwoMoves },
         [](const SteppedScene &, const Pages &shown) { QCOMPARE(shown.at(), 1.0); });
}

// What the Flickable made of a finger is of no use for the next one: that goes down on the page and
// is a click of a MouseArea, as everywhere in Qt
void tst_TabBarViewSwipes::theNextFinger()
{
    const Swipe down { "", Swipe::Plain, 120, { { 8, 0, 9 }, { 17, 0, 30 }, { 21, 0, 30 } },
                       { 0, 0, 0 } };
    play(sceneQml("Android", pagesQml("view", 0, { tapped, tapped })),
         { swipeNamed(oneMove("Android")), { 240, 150 }, 60, afterTwoMoves },
         [&](SteppedScene &scene, const Pages &shown) {
             QCOMPARE(shown.at(), 1.0);
             SwipePlayer player(scene.root()->window());
             player.play(down, { 240, 100 }, 120, 0.25);
             QCoreApplication::processEvents();
             QCOMPARE(scene.root()->property("taps").toInt(), 1);
             QCOMPARE(shown.at(), 1.0);
         });
}

// One finger rests on a button in the page while another one does a swipe of one move beside it. A
// known difference: with two fingers the pages go by the Flickable, and that has not begun.
void tst_TabBarViewSwipes::twoFingersOnThem()
{
    const QByteArray button = "FilledButton { y: 130; width: 130; height: 40; text: \"B\"; x: ";
    const QByteArray page = "Item { " + button + "10 }\n" + button + "160 } }";
    const Swipe swipe = swipeNamed(twoEvents);
    for (int attempt = 0; attempt < 20; ++attempt) {
        SteppedScene scene(sceneQml("IOS", pagesQml("view", 0, { page, page })));
        QVERIFY(scene.isValid());
        const Pages pages(scene);
        QVERIFY(pages.isValid());
        QTest::qWait(20);
        pages.settle();
        QQuickWindow *window = scene.root()->window();
        SwipePlayer player(window);
        const ulong from = SwipePlayer::later();
        const QPointF resting(60, 150);
        const QPointF press(240, 150);
        touchAt(window, from, { { QEventPoint::Pressed, resting } });
        touchAt(window, from, { { QEventPoint::Stationary, resting },
                                { QEventPoint::Pressed, press, 1 } });
        QElapsedTimer sinceMove;
        QPointF at;
        for (const Swipe::Step &step : swipe.steps) {
            at = press + QPointF(step.x, step.y);
            const bool lifts = &step == &swipe.steps.constLast();
            if (lifts)
                player.draw();
            else
                sinceMove.start();
            touchAt(window, from + ulong(step.time),
                    { { QEventPoint::Stationary, resting },
                      { lifts ? QEventPoint::Released : QEventPoint::Updated, at, 1 } });
        }
        const bool quick = sinceMove.elapsed() < 40;
        QCoreApplication::processEvents();
        pages.settle();
        const double shown = pages.at();
        touchAt(window, from + 2000, { { QEventPoint::Released, resting } });
        SKIP_IF_ACTIVATION_LOST(scene);
        if (!quick)
            continue;
        QCOMPARE(shown, 0.0);
        return;
    }
    QSKIP("The machine is too busy for a lift within 40 ms.");
}

// What has taken the finger for itself keeps it: the inner one of two that go the same way. The
// next finger beside it is the pages' again.
void tst_TabBarViewSwipes::keptByAnItem_data()
{
    const QByteArray slider = "Item { property int kept: 0; Slider { y: 126; width: 300\n"
                              "height: 48; value: 0.8; onMoved: ++parent.kept } }";
    const QByteArray handler = "Item { id: page; property int kept: 0; DragHandler { target: null\n"
                               "onActiveChanged: ++page.kept } }";
    QTest::addColumn<QByteArray>("platform");
    QTest::addColumn<QByteArray>("page");
    QTest::addColumn<bool>("another");
    for (const char *platform : { "Android", "IOS", "MacOS" }) {
        const QByteArray name(platform);
        QTest::addRow("%s, a slider", platform) << name << slider << true;
        QTest::addRow("%s, a handler", platform) << name << handler << false;
    }
}

void tst_TabBarViewSwipes::keptByAnItem()
{
    QFETCH(QByteArray, platform);
    QFETCH(QByteArray, page);
    QFETCH(bool, another);
    page.replace("property int kept", "objectName: \"keeper\"; property int kept");
    play(sceneQml(platform, pagesQml("view", 0, { page, "Item { }" })),
         { swipeNamed(oneMove(platform)), { 240, 150 }, 60, afterTwoMoves },
         [&](SteppedScene &scene, const Pages &shown) {
             const auto *keeper = scene.find(QStringLiteral("keeper"));
             QVERIFY(keeper->property("kept").toInt() > 0);
             QCOMPARE(shown.at(), 0.0);
             if (!another)
                 return;
             // over half a page, so that the velocity does not matter
             const Swipe far { "", Swipe::Plain, 120,
                               { { 8, -5, 0 }, { 17, -200, 0 }, { 21, -200, 0 } }, { 0, 0, 0 } };
             SwipePlayer player(scene.root()->window());
             player.play(far, { 240, 60 }, 60, afterTwoMoves);
             QCoreApplication::processEvents();
             shown.settle();
             QCOMPARE(shown.at(), 1.0);
         });
}

// A Flickable in a page that scrolls the same way has the finger, also where it is at its end: so
// it is in the source, whose pages in pages do not turn the outer ones there (measured). One that
// scrolls down leaves the pages the swipe. What a Flickable makes of one move itself is another
// matter: it does not scroll.
void tst_TabBarViewSwipes::flickableInAPage_data()
{
    QTest::addColumn<QByteArray>("platform");
    QTest::addColumn<QByteArray>("scrolls");
    QTest::addColumn<double>("page");
    for (const char *platform : { "Android", "IOS", "MacOS" }) {
        const QByteArray name(platform);
        QTest::addRow("%s, sideways, in the middle", platform)
                << name << QByteArray("contentWidth: 900; contentX: 300") << 0.0;
        QTest::addRow("%s, sideways, at its end", platform)
                << name << QByteArray("contentWidth: 900; contentX: 600") << 0.0;
        QTest::addRow("%s, down", platform)
                << name << QByteArray("contentHeight: 900; contentY: 300") << 1.0;
    }
}

void tst_TabBarViewSwipes::flickableInAPage()
{
    QFETCH(QByteArray, platform);
    QFETCH(QByteArray, scrolls);
    QFETCH(double, page);
    const QByteArray content = "Item { Flickable { objectName: \"in it\"; anchors.fill: parent\n"
            + scrolls + "\nMouseArea { width: 900; height: 900 } } }";
    play(sceneQml(platform, pagesQml("view", 0, { content, "Item { }" })),
         { swipeNamed(oneMove(platform)), { 240, 150 }, 60, afterTwoMoves },
         [&](SteppedScene &scene, const Pages &shown) {
             QVERIFY(scene.find(QStringLiteral("in it")));
             QCOMPARE(shown.at(), page);
         });
}

// By the system, in the middle of a swipe: the pages go on as if it had been lifted there
void tst_TabBarViewSwipes::canceled_data()
{
    addPlatforms();
}

void tst_TabBarViewSwipes::canceled()
{
    QFETCH(QByteArray, platform);
    play(sceneQml(platform, pagesQml("view", 0, { tapped, tapped })),
         { swipeNamed("swipe 80ms 120Hz 100,0"), { 240, 150 }, 120, 0.25,
           [](const SteppedScene &scene) {
               QWindowSystemInterface::handleTouchCancelEvent<
                       QWindowSystemInterface::SynchronousDelivery>(scene.root()->window(),
                                                                    timedTouchDevice());
           } },
         [](const SteppedScene &scene, const Pages &shown) {
             QCOMPARE(shown.at(), 1.0);
             QCOMPARE(scene.root()->property("taps").toInt(), 0);
         });
}

// One rests on the bar while another one swipes the pages, and both lift at once
void tst_TabBarViewSwipes::fingerBesideThem()
{
    const Swipe swipe = swipeNamed("swipe 80ms 120Hz 100,0");
    for (int attempt = 0; attempt < 20; ++attempt) {
        SteppedScene scene(sceneQml("Android", pagesQml("view", 0, { tapped, tapped })));
        QVERIFY(scene.isValid());
        const Pages pages(scene);
        QVERIFY(pages.isValid());
        QTest::qWait(20);
        pages.settle();
        QQuickWindow *window = scene.root()->window();
        SwipePlayer player(window);
        const ulong from = SwipePlayer::later();
        const QPointF beside(20, 300);
        const QPointF press(240, 150);
        touchAt(window, from, { { QEventPoint::Pressed, beside } });
        touchAt(window, from, { { QEventPoint::Stationary, beside },
                                { QEventPoint::Pressed, press, 1 } });
        QElapsedTimer sinceMove;
        for (const Swipe::Step &step : swipe.steps) {
            const QPointF at = press + QPointF(step.x, step.y);
            if (&step == &swipe.steps.constLast()) {
                touchAt(window, from + step.time, { { QEventPoint::Released, beside },
                                                    { QEventPoint::Released, at, 1 } });
                break;
            }
            sinceMove.start();
            touchAt(window, from + step.time, { { QEventPoint::Stationary, beside },
                                                { QEventPoint::Updated, at, 1 } });
            player.draw();
        }
        SKIP_IF_ACTIVATION_LOST(scene);
        if (sinceMove.elapsed() >= 40)
            continue;
        QCoreApplication::processEvents();
        pages.settle();
        QCOMPARE(pages.at(), 1.0);
        return;
    }
    QSKIP("The machine is too busy for a lift within 40 ms.");
}

// 7 pages of 320.3 px, divided by their width again, are a last bit less than 7. A swipe that
// counts from its last move on goes on to the next page all the same.
void tst_TabBarViewSwipes::lastBitOfAPage()
{
    const volatile double width = 320.3;
    QVERIFY(7 * width / width < 7.0);
    const QByteArray wide = pagesQml("view", 7, QByteArrayList(10, tapped))
                                    .replace("width: 300; height: 200",
                                             "width: 320.3; height: 200");
    // the source's too: Flutter 3.47.9, page 8 from page 7
    play(sceneQml("Android", wide), { swipeNamed("jitter 50ms 120Hz 24,0") },
         [&](const SteppedScene &, const Pages &shown) {
             QVERIFY2(std::abs(shown.at() - 8) < 0.001, qPrintable(QString::number(shown.at())));
         });
}

// While a finger drags the pages the last tab goes and another one is chosen. What the finger did
// does not come up again with the next scroll.
void tst_TabBarViewSwipes::tabsLeaveInADrag()
{
    const QByteArray content =
            "property int count: 4\nTabBar { id: viewBar; objectName: \"bar\"; y: 400\n"
            "width: 300; Repeater { model: scene.count; TabButton { text: \"T\" } } }\n"
            "TabBarView { objectName: \"view\"; bar: viewBar; width: 300; height: 200\n"
            "Repeater { model: scene.count; " + tapped + " } }";
    play(sceneQml("Android", content),
         { swipeNamed("swipe 80ms 120Hz 100,0"), { 240, 150 }, 120, 0.25,
           [](const SteppedScene &scene) {
               scene.root()->setProperty("count", 3);
               scene.find(QStringLiteral("bar"))->setProperty("currentIndex", 2);
           } },
         [](const SteppedScene &scene, const Pages &shown) {
             const double rested = shown.at();
             QVERIFY(rested == 1.0 || rested == 2.0);
             // a notch of a wheel back, 72 px
             auto *flickable = scene.find(QStringLiteral("view"))
                                       ->property("flickable").value<QQuickItem *>();
             QSignalSpy moved(flickable, SIGNAL(contentXChanged()));
             panAt(scene.root()->window(), 200000000, Qt::NoScrollPhase, QPoint(60, 0),
                   QPointF(150, 100));
             shown.settle();
             QVERIFY(!moved.isEmpty());
             QCOMPARE(shown.at(), rested);
         });
}

// The pages look at what a finger comes down on, and take nothing from it
void tst_TabBarViewSwipes::tapsAreHeard()
{
    const QByteArray page =
            "Item { MouseArea { objectName: \"area\"; width: 300; height: 100\n"
            "property string heard; onPressed: heard += \"pressed \"\n"
            "onReleased: heard += \"released \"; onClicked: heard += \"clicked \"\n"
            "onCanceled: heard += \"canceled \" }\n"
            "Item { objectName: \"tapped\"; y: 100; width: 300; height: 100\n"
            "property string heard; TapHandler { gesturePolicy: TapHandler.ReleaseWithinBounds\n"
            "onTapped: parent.heard += \"tapped \"; onCanceled: parent.heard += \"canceled \" }"
            " } }";
    SteppedScene scene(sceneQml("Android", pagesQml("view", 0, { page, "Item { }" })));
    QVERIFY(scene.isValid());
    const Pages pages(scene);
    QVERIFY(pages.isValid());
    QTest::qWait(20);
    pages.settle();
    QQuickWindow *window = scene.root()->window();
    auto *area = scene.find(QStringLiteral("area"));
    auto *handled = scene.find(QStringLiteral("tapped"));
    QVERIFY(area && handled);
    const ulong time = SwipePlayer::later();
    touchAt(window, time, QEventPoint::Pressed, QPointF(150, 50));
    // the grab is the area's
    QVERIFY(area->property("pressed").toBool());
    QVERIFY(!area->keepMouseGrab() && !area->keepTouchGrab());
    touchAt(window, time + 50, QEventPoint::Released, QPointF(150, 50));
    QCOMPARE(area->property("heard").toString(), QStringLiteral("pressed released clicked "));
    touchAt(window, time + 1000, QEventPoint::Pressed, QPointF(150, 150));
    touchAt(window, time + 1050, QEventPoint::Released, QPointF(150, 150));
    SKIP_IF_ACTIVATION_LOST(scene);
    QCOMPARE(handled->property("heard").toString(), QStringLiteral("tapped "));
    QCOMPARE(area->property("heard").toString(), QStringLiteral("pressed released clicked "));
}

// The slider has the finger that comes down on it, and the pages one beside it. In the source
// (Flutter 3.47.9, a Slider at 0.8 in the first page) the first one leaves it at 0.49 and the page
// where it is, the second one turns the page and leaves the slider.
void tst_TabBarViewSwipes::sliderInAPage()
{
    const QByteArray content = pagesQml(
            "view", 0, { "Item { Slider { objectName: \"slider\"; y: 126; width: 300\n"
                         "value: 0.8 } }", "Item { }" });
    const Swipe swipe = swipeNamed("swipe 80ms 120Hz 100,0");
    const auto value = [](const SteppedScene &scene) {
        return scene.find(QStringLiteral("slider"))->property("value").toDouble();
    };
    play(sceneQml("Android", content), { swipe, QPointF(240, 60), 60 },
         [&](const SteppedScene &scene, const Pages &shown) {
             QCOMPARE(shown.at(), 1.0);
             QCOMPARE(value(scene), 0.8);
         });
    if (QTest::currentTestFailed())
        return;
    play(sceneQml("Android", content), { swipe, QPointF(240, 150), 60 },
         [&](const SteppedScene &scene, const Pages &shown) {
             QCOMPARE(shown.at(), 0.0);
             QVERIFY(value(scene) < 0.7);
         });
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_TabBarViewSwipes>(argc, argv);
}

#include "tst_tabbarviewswipes.moc"
