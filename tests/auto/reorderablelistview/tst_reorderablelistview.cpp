// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include "reorderablelistview/reorderarea.h"

#include <QtCore/QAbstractAnimation>
#include <QtCore/QAbstractListModel>
#include <QtCore/QRegularExpression>
#include <QtCore/QStringListModel>
#include <QtGui/QCursor>
#include <QtGui/QPointingDevice>
#include <QtGui/QStyleHints>
#include <QtGui/QWheelEvent>
#include <QtQml/QQmlListReference>
#include <QtQuick/QQuickRenderControl>
#include <QtQuick/QQuickWindow>

#include <cmath>
#include <memory>
#include <optional>

using Material3::ReorderArea;

// ReorderableListView (reorderable_list.dart, R) with the two listeners: the presses that begin a
// drag, the places of the rows on the way, the drop, what ends a drag, the scrolling at the edges,
// the handles and the looks. RL is flutter 3.47.9: widgets/reorderable_list.dart. On the test's own
// clock (ink/steppedscene.h).
class tst_ReorderableListView : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void init();
    void defaults();
    void longPress();
    void shortPressIsATap();
    void pressThatMovesIsNone();
    void pressThatScrollsIsNone();
    void pressOnWhatLiesOverTheRow_data();
    void pressOnWhatLiesOverTheRow();
    void disabledWhilePressed();
    void pressDelay();
    void longPressIsNoTap();
    void cancelOfQtItself();
    void handlerIsCancelledOnce_data();
    void handlerIsCancelledOnce();
    void dragHandlerWaitsInVain();
    void handlerInTheListLooksOn();
    void tapHandlerOutsideTheRows_data();
    void tapHandlerOutsideTheRows();
    void dragIsNoTapInTheListener();
    void rowIsClicked_data();
    void rowIsClicked();
    void dragIsNoClick_data();
    void dragIsNoClick();
    void keptGrabStays();
    void outerFlickableTakesThePress_data();
    void outerFlickableTakesThePress();
    void outerFlickableLeavesTheDrag();
    void handlerTakesThePress_data();
    void handlerTakesThePress();
    void twoFingersRest_data();
    void twoFingersRest();
    void listGoesElsewhere_data();
    void listGoesElsewhere();
    void scaledList();
    void rowsMakeRoom();
    void roomTurnsOnTheWay();
    void gapRests();
    void drop();
    void dropWithoutAMove();
    void dropInItsPlace();
    void drops_data();
    void drops();
    void handles();
    void handlesMirrored();
    void handlesHorizontal();
    void handleWithTheMouse();
    void mouseBesideTheHandle_data();
    void mouseBesideTheHandle();
    void mouseScrolls();
    void mouseLongPress();
    void handleWithAFinger();
    void handleIsBackAtOnce();
    void handleCoversTheRow();
    void handleIsNoTap_data();
    void handleIsNoTap();
    void otherPressStays();
    void listenerFitsWhatIsInIt();
    void noDefaultHandles();
    void platformChanges();
    void ownListener();
    void ownListenerWithAButton();
    void ownDelayedListener();
    void nestedList();
    void scrollsAtTheEdge();
    void scrollsBack();
    void scrollerVelocity();
    void scrollsInOtherLayouts_data();
    void scrollsInOtherLayouts();
    void rowScrolledAway();
    void rowIsDrawnWhereverItIs();
    void dropKeepsTheRowsInSight_data();
    void dropKeepsTheRowsInSight();
    void dropWithoutAMoveDoesNotScroll();
    void dropDoesNotScroll_data();
    void dropDoesNotScroll();
    void rowsMadeAnew_data();
    void rowsMadeAnew();
    void moveKeepsThePlace();
    void appScrolls_data();
    void appScrolls();
    void appScrollsWithASortedModel();
    void letGoWhileItScrolls_data();
    void letGoWhileItScrolls();
    void movedLater();
    void longList_data();
    void longList();
    void handleGoesWithItsRow_data();
    void handleGoesWithItsRow();
    void newRowsHaveTheGap();
    void rowsAreUsedAgain_data();
    void rowsAreUsedAgain();
    void rowsComeBackWithTheGap();
    void gapAfterAJump_data();
    void gapAfterAJump();
    void releaseOutsideTheWindow();
    void takenAway_data();
    void takenAway();
    void pressEnds_data();
    void pressEnds();
    void watchesNoLonger();
    void goesWhilePressed();
    void toAnotherWindow();
    void twoLists();
    void twoWindows();
    void otherButton();
    void listIsLetGo();
    void mouseTakenAway();
    void takenAwayFromTheRow_data();
    void takenAwayFromTheRow();
    void windowNotActive_data();
    void windowNotActive();
    void leavesNothing_data();
    void leavesNothing();
    void secondPress();
    void secondFingerScrolls();
    void modelChanges_data();
    void modelChanges();
    void rowGoesBeforeTheRelease_data();
    void rowGoesBeforeTheRelease();
    void rowGoesOnItsWay_data();
    void rowGoesOnItsWay();
    void changedInReorderStart();
    void listGoes();
    void listGoesInItsHandler_data();
    void listGoesInItsHandler();
    void inAWidget_data();
    void inAWidget();
    void dragEndsFarOverTheHeader();
    void listGoesWithAnotherModel_data();
    void listGoesWithAnotherModel();
    void moveBeforeTheEnd();
    void changeHeldBack();
    void dragInTheHandler();
    void cancelledWhenItIsTold_data();
    void cancelledWhenItIsTold();
    void proxyItemInTheHandler();
    void toldOfChangesOnly_data();
    void toldOfChangesOnly();
    void proxyItemIsTold();
    void listGoesWhenItIsOver_data();
    void listGoesWhenItIsOver();
    void letGoFarFromTheGap_data();
    void letGoFarFromTheGap();
    void letGoInTheFooter_data();
    void letGoInTheFooter();
    void noRowInSight_data();
    void noRowInSight();
    void moveKeepsTheFooter();
    void scrolledWhileItLeaves();
    void sectionsMakeTheirHeadingsAnew_data();
    void sectionsMakeTheirHeadingsAnew();
    void sections();
    void oneRow();
    void emptyList();
    void rowsGetTheirSizeLater_data();
    void rowsGetTheirSizeLater();
    void rowsWithoutASize_data();
    void rowsWithoutASize();
    void rowsFarAwayAreNotHeard_data();
    void rowsFarAwayAreNotHeard();
    void headerAndFooter();
    void boundary();
    void ownDecorator();
    void looks_data();
    void looks();
    void elevation();
    void expressive();
    void inTheOverlay();
    void focusStays_data();
    void focusStays();
    void notSeen();
    void moveFunctions();
    void arrayModel();
    void appModelIsNotTouched();
    void decoratorEndsTheDrag_data();
    void decoratorEndsTheDrag();
    void rowEndsTheDragWithoutTheKeyboard();
    void rowEndsTheDragWithItsPicture_data();
    void rowEndsTheDragWithItsPicture();
    void nothingIsLeftOnTheRow();
    void atRest();

private:
    QPointingDevice *m_touch = nullptr;
};

// 300 x 300, with rows of the given heights in turn. What the list tells is in log.
struct Page
{
    QByteArray platform = "IOS";
    int count = 10;
    QByteArray heights = "[50]";
    QByteArray list;
    QByteArray delegate;
    QByteArray outer;
    bool moves = true;
    bool taps = true;

    QByteArray qml() const
    {
        return "Item { id: page; width: 300; height: 300; Theme.platform: Theme." + platform + "\n"
               + outer + "\n"
               "Rectangle { anchors.fill: parent; color: Theme.colorScheme.surface; z: -1 }\n"
               "ReorderableListView { id: list; objectName: \"list\"\n"
               "width: 300; height: 300\n"
               "property var log: []\n"
               "readonly property var heights: " + heights + "\n"
               "function tell(what) { const log = list.log.slice(); log.push(what); list.log = log "
               "}\n"
               "model: ListModel { id: songs; objectName: \"songs\"; dynamicRoles: false\n"
               "Component.onCompleted: { for (let i = 0; i < " + QByteArray::number(count) + "; "
               "++i)\n"
               "songs.append({ name: \"r\" + i, extent: list.heights[i % list.heights.length] }) } "
               "}\n"
               "delegate: Item { id: row; required property string name; required property int "
               "index\n"
               "required property real extent; objectName: row.name\n"
               "width: list.orientation === ListView.Vertical ? list.width : row.extent\n"
               "height: list.orientation === ListView.Vertical ? row.extent : list.height\n"
               + (taps ? "MouseArea { objectName: \"tap_\" + row.name; anchors.fill: parent; "
                         "onClicked: list.tell(\"tap \" + row.name) }\n" : "")
               + delegate + "}\n"
               "onReorderStart: index => list.tell(\"start \" + index)\n"
               "onReorderEnd: index => list.tell(\"end \" + index)\n"
               "onReorderItem: (from, to) => { list.tell(\"move \" + from + \" \" + to); "
               + (moves ? "songs.move(from, to, 1)" : "") + " }\n"
               + list + "} }";
    }
};

// For what a finder gives where it is used at once. One that finds nothing fails the test and not
// the program, after which no other test would run: something empty stands for it then.
template <typename Found>
static Found *there(Found *found, int line)
{
    if (found)
        return found;
    QTest::qFail("nothing was found that is used here", __FILE__, line);
    return new Found;
}
#define THERE(finder) there(finder, __LINE__)

static QQuickItem *listOf(const SteppedScene &scene)
{
    return THERE(scene.find(QStringLiteral("list")));
}

static ReorderArea *areaOf(const SteppedScene &scene)
{
    return THERE(listOf(scene)->property("reorderArea").value<ReorderArea *>());
}

static QStringList logOf(const SteppedScene &scene)
{
    return listOf(scene)->property("log").toStringList();
}

static bool isReordering(const SteppedScene &scene)
{
    return listOf(scene)->property("reordering").toBool();
}

static QQuickItem *rowAt(const SteppedScene &scene, int index)
{
    QQuickItem *row = nullptr;
    QMetaObject::invokeMethod(listOf(scene), "itemAtIndex", Q_RETURN_ARG(QQuickItem *, row),
                              Q_ARG(int, index));
    return row;
}

// Something in a row: a list does not own its rows, so nothing of them is found from the scene
static QQuickItem *inRow(const SteppedScene &scene, int index, const char *name)
{
    const QQuickItem *row = rowAt(scene, index);
    return row ? row->findChild<QQuickItem *>(QString::fromLatin1(name)) : nullptr;
}

static QStringList names(const SteppedScene &scene)
{
    auto *model = listOf(scene)->findChild<QAbstractItemModel *>(QStringLiteral("songs"));
    QStringList found;
    if (!model) {
        QTest::qFail("the scene has no model of the name songs", __FILE__, __LINE__);
        return found;
    }
    const int role = model->roleNames().key("name");
    for (int i = 0; i < model->rowCount(); ++i)
        found.append(model->data(model->index(i, 0), role).toString());
    return found;
}

// Where the row is seen, in the window
static QRectF seenAt(const QQuickItem *item)
{
    const auto *row = THERE(item);
    return row->mapRectToScene(QRectF(QPointF(), row->size()));
}

static bool near(double a, double b, double tolerance = 0.01)
{
    if (std::abs(a - b) <= tolerance)
        return true;
    qWarning() << a << "and not" << b;
    return false;
}

// As the source solves it, to 0.001 of the time (flutter: animation/curves.dart:396-426)
static double curve(double t, double a, double b, double c, double d)
{
    if (t <= 0.0 || t >= 1.0)
        return t <= 0.0 ? 0.0 : 1.0;
    const auto cubic = [](double p, double q, double m) {
        return 3.0 * p * (1.0 - m) * (1.0 - m) * m + 3.0 * q * (1.0 - m) * m * m + m * m * m;
    };
    double start = 0.0;
    double end = 1.0;
    while (true) {
        const double middle = (start + end) / 2.0;
        const double estimate = cubic(a, c, middle);
        if (std::abs(t - estimate) < 0.001)
            return cubic(b, d, middle);
        (estimate < t ? start : end) = middle;
    }
}
static double easeInOut(double t) { return curve(t, 0.42, 0.0, 0.58, 1.0); }
static double easeOut(double t) { return curve(t, 0.0, 0.0, 0.58, 1.0); }
static double fastOutSlowIn(double t) { return curve(t, 0.4, 0.0, 0.2, 1.0); }

// What a dropped row has left of its way after 249 of the 250 ms
static double leftAtTheEnd(double way) { return std::abs(way) * easeOut(1.0 / 250.0) + 0.01; }

// Lets time pass in frames, and draws, so that the list makes the rows it needs. A clock at rest
// that starts again is known to Qt's driver after two rounds of events (qtbase:
// qabstractanimation.cpp:421-433, 624-638, qcoreapplication.cpp:1855-1858), and a step has only one
// before its time passes: so step(0) comes first, here and after a drag begins or ends.
static void run(SteppedScene &scene, int milliseconds, int frame = 10)
{
    scene.step(0);
    for (int left = milliseconds; left > 0; left -= frame) {
        scene.step(std::min(left, frame));
        scene.grab();
    }
}

// Drags a row as a pointer does, in small steps: the row before which it lies depends on the rows
// it came by, and one that jumps can stop in front of a row it would have passed
static bool dragTo(ReorderArea *area, int index, double from, double to, bool horizontal = false)
{
    bool drags = true;
    for (double way = from; drags && way != to;) {
        way = to > way ? std::min(to, way + 2.0) : std::max(to, way - 2.0);
        drags = area->dragBy(index, horizontal ? QPointF(way, 0) : QPointF(0, way));
    }
    return drags;
}

struct Finger
{
    Finger(SteppedScene &scene, QPointingDevice *device) : m_scene(scene), m_device(device) { }

    void down(const QPoint &place, int id = 0)
    {
        QTest::touchEvent(window(), m_device).press(id, place, window());
        m_place = place;
        m_scene.step(0);
    }
    void to(const QPoint &place)
    {
        QTest::touchEvent(window(), m_device).move(0, place, window());
        m_place = place;
        m_scene.grab();
        m_scene.step(0);
    }
    void by(int x, int y) { to(m_place + QPoint(x, y)); }
    void up(int id = 0)
    {
        QTest::touchEvent(window(), m_device).release(id, m_place, window());
        m_scene.step(0);
    }

private:
    QQuickWindow *window() const { return m_scene.root()->window(); }

    SteppedScene &m_scene;
    QPointingDevice *m_device;
    QPoint m_place;
};

static Page withListener(const QByteArray &type, const QByteArray &content)
{
    Page page;
    page.list = "buildDefaultDragHandles: false";
    page.delegate = type + " { objectName: \"grip_\" + row.name; x: 10\n" + content + " }";
    return page;
}

void tst_ReorderableListView::initTestCase()
{
    // Qt Quick holds a finger's moves back until the next frame, and lets the last one stand for
    // all. Here each one arrives at once and by itself, so that no frame is drawn for it that the
    // test does not ask for. The variable is read once, before the first window.
    qputenv("QML_NO_TOUCH_COMPRESSION", "1");
    m_touch = QTest::createTouchDevice();
}

void tst_ReorderableListView::init()
{
    QTest::failOnWarning(QRegularExpression(
            "TypeError|ReferenceError|Binding loop|Unable to|ReorderableList"));
}

void tst_ReorderableListView::defaults()
{
    SteppedScene scene(Page {}.qml());
    QVERIFY(scene.isValid());
    const QQuickItem *list = listOf(scene);
    QVERIFY(list->inherits("QQuickListView"));
    QCOMPARE(list->property("buildDefaultDragHandles").toBool(), true); // R:111
    QCOMPARE(list->property("autoScrollerVelocityScalar").toDouble(), 50.0); // RL:611
    QCOMPARE(list->clip(), true); // R:131
    QCOMPARE(list->property("proxyItem").value<QQuickItem *>(), nullptr);
    QVERIFY(!isReordering(scene));
    // a finger's list has no handles (R:474-477)
    QCOMPARE(areaOf(scene)->handleAt(0), nullptr);
}

void tst_ReorderableListView::longPress()
{
    SteppedScene scene(Page {}.qml());
    Finger finger(scene, m_touch);
    finger.down({ 100, 75 });
    scene.step(499);
    SKIP_IF_ACTIVATION_LOST(scene);
    QVERIFY(!isReordering(scene));
    QQuickItem *row = THERE(rowAt(scene, 1));
    scene.step(1);
    QVERIFY(isReordering(scene));
    QCOMPARE(logOf(scene), QStringList { "start 1" });
    // it is the row itself, in its place, over everything else in the window
    QCOMPARE(rowAt(scene, 1), row);
    QCOMPARE(seenAt(row), QRectF(0, 50, 300, 50));
    QVERIFY(!listOf(scene)->isAncestorOf(row));
    QVERIFY(listOf(scene)->property("proxyItem").value<QQuickItem *>()->isAncestorOf(row));
    // it follows the finger along the list only (RL:1571, 1724-1729)
    finger.by(40, 30);
    QCOMPARE(seenAt(row), QRectF(0, 80, 300, 50));
    finger.by(0, -200);
    QCOMPARE(seenAt(row), QRectF(0, -120, 300, 50));
    finger.up();
}

void tst_ReorderableListView::shortPressIsATap()
{
    SteppedScene scene(Page {}.qml());
    Finger finger(scene, m_touch);
    finger.down({ 100, 75 });
    run(scene, 490);
    SKIP_IF_ACTIVATION_LOST(scene);
    finger.up();
    run(scene, 600);
    QCOMPARE(logOf(scene), QStringList { "tap r1" });
}

// More than 18 pixels before the 500 ms is no long press (flutter: gestures/multidrag.dart:532-548)
void tst_ReorderableListView::pressThatMovesIsNone()
{
    // sideways, where the list does not scroll
    for (const int way : { 18, 19 }) {
        SteppedScene scene(Page {}.qml());
        Finger finger(scene, m_touch);
        finger.down({ 100, 75 });
        run(scene, 100);
        finger.by(way, 0);
        run(scene, 500);
        SKIP_IF_ACTIVATION_LOST(scene);
        QCOMPARE(isReordering(scene), way == 18);
        finger.up();
    }
}

void tst_ReorderableListView::pressThatScrollsIsNone()
{
    SteppedScene scene(Page {}.qml());
    Finger finger(scene, m_touch);
    finger.down({ 100, 175 });
    run(scene, 100);
    for (int i = 0; i < 6; ++i)
        finger.by(0, -10);
    SKIP_IF_ACTIVATION_LOST(scene);
    QVERIFY(listOf(scene)->property("contentY").toDouble() > 10.0);
    run(scene, 700);
    QVERIFY(!isReordering(scene));
    finger.up();
    run(scene, 700);
    QCOMPARE(logOf(scene), QStringList());
}

void tst_ReorderableListView::longPressIsNoTap()
{
    Page page;
    // it would have the press before a handler of the row
    page.taps = false;
    // the handler has a time limit for a tap, by the clock of the wall, unless that is 0
    page.delegate = "property bool isPressed: handler.pressed\n"
                    "TapHandler { id: handler; longPressThreshold: 0\n"
                    "onTapped: list.tell(\"handler \" + row.name) }";
    SteppedScene scene(page.qml());
    QVERIFY(scene.isValid());
    Finger finger(scene, m_touch);
    finger.down({ 100, 75 });
    const auto *row = THERE(rowAt(scene, 1));
    QCOMPARE(row->property("isPressed").toBool(), true);
    run(scene, 510);
    SKIP_IF_ACTIVATION_LOST(scene);
    QVERIFY(isReordering(scene));
    const bool isPressed = row->property("isPressed").toBool();
    finger.up();
    run(scene, 400);
    QCOMPARE(logOf(scene), (QStringList { "start 1", "end 1" }));
    // nor was it pressed while the row was held
    QCOMPARE(isPressed, false);
}

// The gesture of handlerIsCancelledOnce() on a plain Item, without any list. Here the second finger
// lies in the item, and Qt itself cancels the grab with that (6.11.3: qquicksinglepointhandler.cpp,
// wantsPointerEvent()). The grab is cancelled once and canceled() comes twice, from
// qquickpointerhandler.cpp:299 and from qquicktaphandler.cpp:450. Is that once with a later Qt, the
// sentence in docs/known-differences.md is out of date.
void tst_ReorderableListView::cancelOfQtItself()
{
    // the moves are longer than a tap may go by itself
    SteppedScene scene("Item { id: page; width: 300; height: 300; property var log: []\n"
                       "function tell(what) { page.log = page.log.concat([what]) }\n"
                       "TapHandler { longPressThreshold: 0; dragThreshold: 100\n"
                       "onCanceled: page.tell(\"canceled\")\n"
                       "onTapped: page.tell(\"tapped\")\n"
                       "onPressedChanged: page.tell(pressed ? \"pressed\" : \"not pressed\")\n"
                       "onGrabChanged: (transition) => {\n"
                       "if (transition === PointerDevice.CancelGrabPassive)\n"
                       "page.tell(\"cancelled\") } } }");
    QVERIFY(scene.isValid());
    scene.grab();
    const auto logged = [&scene] { return scene.root()->property("log").toStringList(); };
    QQuickWindow *window = scene.root()->window();
    Finger finger(scene, m_touch);
    finger.down({ 100, 175 });
    run(scene, 510);
    SKIP_IF_ACTIVATION_LOST(scene);
    for (int i = 0; i < 3; ++i)
        finger.by(0, 5);
    QCOMPARE(logged(), QStringList { "pressed" });
    const QPoint there(100, 190);
    QTest::touchEvent(window, m_touch).move(0, there).press(1, QPoint(200, 80), window);
    QTest::touchEvent(window, m_touch).move(0, there).release(1, QPoint(200, 80), window);
    scene.step(0);
    for (int i = 0; i < 3; ++i)
        finger.by(0, 5);
    finger.up();
    QStringList log = logged();
    QCOMPARE(log.removeAll(QStringLiteral("cancelled")), 1);
    QCOMPARE(log.removeAll(QStringLiteral("canceled")), 2);
    QCOMPARE(log, (QStringList { "pressed", "not pressed" }));
}

// The row's handlers are taken off the pointer with every move, and a handler hears of that once,
// also with a second finger that comes and goes: a recognizer is rejected once (flutter:
// gestures/arena.dart:278-289). The grab and the press are what is counted: canceled() comes twice
// from Qt for each such cancel of a pressed TapHandler (6.11.3: qquickpointerhandler.cpp:299,
// qquicktaphandler.cpp:450; cancelOfQtItself()).
void tst_ReorderableListView::handlerIsCancelledOnce_data()
{
    QTest::addColumn<double>("seconds");
    QTest::newRow("no long press of its own") << 0.0;
    // by the clock of the wall, and over while the row is held
    QTest::newRow("its long press ends during the drag") << 2.0;
}

void tst_ReorderableListView::handlerIsCancelledOnce()
{
    QFETCH(double, seconds);
    Page page;
    page.taps = false;
    page.list = "header: Item { width: 300; height: 100 }";
    page.delegate = "TapHandler { longPressThreshold: " + QByteArray::number(seconds) + "\n"
                    "onTapped: list.tell(\"tapped\")\n"
                    "onPressedChanged: list.tell(pressed ? \"pressed\" : \"not pressed\")\n"
                    "onLongPressed: list.tell(\"long press\")\n"
                    "onGrabChanged: (transition) => {\n"
                    "if (transition === PointerDevice.CancelGrabPassive)\n"
                    "list.tell(\"cancelled\") } }";
    SteppedScene scene(page.qml());
    QVERIFY(scene.isValid());
    scene.grab();
    QQuickWindow *window = scene.root()->window();
    const QPoint at(100, 175);
    Finger finger(scene, m_touch);
    finger.down(at);
    run(scene, 510);
    SKIP_IF_ACTIVATION_LOST(scene);
    QVERIFY(isReordering(scene));
    for (int i = 0; i < 3; ++i)
        finger.by(0, 5);
    const QPoint there(100, 190);
    QTest::touchEvent(window, m_touch).move(0, there).press(1, QPoint(200, 80), window);
    QTest::touchEvent(window, m_touch).move(0, there).release(1, QPoint(200, 80), window);
    scene.step(0);
    for (int i = 0; i < 3; ++i)
        finger.by(0, 5);
    if (seconds > 0)
        QTest::qWait(int(seconds * 1000) + 200);
    finger.up();
    run(scene, 260);
    QStringList log = logOf(scene);
    QCOMPARE(log.removeAll(QStringLiteral("cancelled")), 1);
    QCOMPARE(log.removeAll(QStringLiteral("pressed")), 1);
    QCOMPARE(log.removeAll(QStringLiteral("not pressed")), 1);
    // no tap and no long press either
    QCOMPARE(log, (QStringList { "start 1", "end 3", "move 1 2" }));
}

// A handler that waits for a longer way does not take the row's pointer, also not from the item
// that has it while a second finger is beside the rows. The pointer is won once and for all
// (flutter: gestures/arena.dart:278-289).
void tst_ReorderableListView::dragHandlerWaitsInVain()
{
    Page page;
    page.taps = false;
    page.list = "header: Item { width: 300; height: 100 }";
    page.delegate = "DragHandler { target: null; onActiveChanged: list.tell(\"dragged\") }";
    SteppedScene scene(page.qml());
    QVERIFY(scene.isValid());
    scene.grab();
    QQuickWindow *window = scene.root()->window();
    const QPoint at(100, 175);
    Finger finger(scene, m_touch);
    finger.down(at);
    run(scene, 510);
    SKIP_IF_ACTIVATION_LOST(scene);
    QVERIFY(isReordering(scene));
    QTest::touchEvent(window, m_touch).move(0, at).press(1, QPoint(200, 80), window);
    QTest::touchEvent(window, m_touch).move(0, at).release(1, QPoint(200, 80), window);
    scene.step(0);
    for (int i = 0; i < 3; ++i)
        finger.by(0, 10);
    QVERIFY(areaOf(scene)->isHeld());
    QCOMPARE(seenAt(rowAt(scene, 1)).y(), 180.0);
    finger.up();
    run(scene, 260);
    QCOMPARE(logOf(scene), (QStringList { "start 1", "end 3", "move 1 2" }));
}

// What only looks on, as a PointHandler of the list, does so during the drag too. A Listener is in
// no arena either.
void tst_ReorderableListView::handlerInTheListLooksOn()
{
    Page page;
    page.taps = false;
    page.list = "property bool isWatched: watcher.active\nPointHandler { id: watcher }";
    SteppedScene scene(page.qml());
    QVERIFY(scene.isValid());
    Finger finger(scene, m_touch);
    finger.down({ 100, 75 });
    QVERIFY(listOf(scene)->property("isWatched").toBool());
    run(scene, 510);
    SKIP_IF_ACTIVATION_LOST(scene);
    QVERIFY(isReordering(scene));
    finger.by(0, 10);
    QVERIFY(listOf(scene)->property("isWatched").toBool());
    finger.up();
    QVERIFY(!listOf(scene)->property("isWatched").toBool());
    run(scene, 260);
}

// A TapHandler that is not in a row. One around the list hears of no press on it, since the list
// has the pointer before, and Qt gives a handler no point that an item has. One of the list itself
// waits beside it, and is out only when its own time for a long press is over, or on a handle. Let
// go between the 500 ms of the drag and that time, it taps, a known deviation: in the source it
// has lost with the drag (flutter: gestures/arena.dart:278-289).
void tst_ReorderableListView::tapHandlerOutsideTheRows_data()
{
    QTest::addColumn<bool>("isOfTheList");
    QTest::addColumn<QByteArray>("press");
    QTest::addColumn<bool>("taps");
    QTest::newRow("around the list, short") << false << QByteArray("short") << false;
    QTest::newRow("around the list, long press, nothing moved")
            << false << QByteArray("long") << false;
    QTest::newRow("around the list, handle, let go early")
            << false << QByteArray("handle") << false;
    QTest::newRow("of the list, short") << true << QByteArray("short") << true;
    QTest::newRow("of the list, long press, nothing moved") << true << QByteArray("long") << false;
    QTest::newRow("of the list, long press, let go before the handler's time")
            << true << QByteArray("early") << true;
    QTest::newRow("of the list, handle, let go early") << true << QByteArray("handle") << false;
}

void tst_ReorderableListView::tapHandlerOutsideTheRows()
{
    QFETCH(bool, isOfTheList);
    QFETCH(QByteArray, press);
    QFETCH(bool, taps);
    const bool onHandle = press == "handle";
    Page page;
    page.platform = onHandle ? "MacOS" : "IOS";
    page.taps = false;
    const QByteArray handler = "TapHandler { onTapped: list.tell(\"tapped\") }";
    (isOfTheList ? page.list : page.outer) = handler;
    SteppedScene scene(page.qml());
    QVERIFY(scene.isValid());
    scene.grab();
    QQuickWindow *window = scene.root()->window();
    // the handler's time is by the clock of the wall, the drag's by that of the test
    const int time = QGuiApplication::styleHints()->mousePressAndHoldInterval();
    QVERIFY(time > 500);
    Finger finger(scene, m_touch);
    if (onHandle) {
        QTest::mousePress(window, Qt::LeftButton, Qt::NoModifier, QPoint(280, 75));
        scene.step(0);
        QTest::mouseMove(window, QPoint(280, 80));
        scene.step(0);
    } else {
        finger.down({ 100, 75 });
        run(scene, press == "short" ? 100 : 510);
        if (press == "long")
            QTest::qWait(time + 200);
    }
    SKIP_IF_ACTIVATION_LOST(scene);
    QCOMPARE(isReordering(scene), press != "short");
    if (onHandle)
        QTest::mouseRelease(window, Qt::LeftButton, Qt::NoModifier, QPoint(280, 80));
    else
        finger.up();
    run(scene, 300);
    QStringList log = logOf(scene);
    QCOMPARE(log.removeAll(QStringLiteral("tapped")), taps ? 1 : 0);
    QCOMPARE(log, press == "short" ? QStringList() : (QStringList { "start 1", "end 1" }));
}

// The app's own handle with a TapHandler in it, which has the press first, so both wait. A mouse
// that goes 5 pixels drags the row, whose recognizer takes it after more than 1 pixel (flutter:
// gestures/multidrag.dart:342-347, constants.dart:103), and hands over the way until then with the
// start (multidrag.dart:141-155). The tap is out then (arena.dart:278-289).
void tst_ReorderableListView::dragIsNoTapInTheListener()
{
    SteppedScene scene(withListener("ReorderableDragStartListener",
                                    "Icon { name: \"drag_handle\"\n"
                                    "TapHandler { longPressThreshold: 0\n"
                                    "onPressedChanged: list.tell(pressed ? \"on\" : \"off\")\n"
                                    "onTapped: list.tell(\"grip\") } }").qml());
    QVERIFY(scene.isValid());
    QQuickWindow *window = scene.root()->window();
    QTest::mousePress(window, Qt::LeftButton, {}, { 20, 60 });
    SKIP_IF_ACTIVATION_LOST(scene);
    QVERIFY(!isReordering(scene));
    QTest::mouseMove(window, { 20, 65 });
    scene.step(0);
    QVERIFY(isReordering(scene));
    QCOMPARE(seenAt(rowAt(scene, 1)).y(), 55.0);
    // nor does the handler stay pressed while the row is held
    QCOMPARE(logOf(scene).count(QStringLiteral("off")), 1);
    QTest::mouseRelease(window, Qt::LeftButton, {}, { 20, 65 });
    run(scene, 260);
    QStringList log = logOf(scene);
    QCOMPARE(log.removeAll(QStringLiteral("on")), 1);
    QCOMPARE(log.removeAll(QStringLiteral("off")), 1);
    QCOMPARE(log, (QStringList { "start 1", "end 1" }));
}

// A list whose rows are what is clicked themselves, or have it in them
static QByteArray clickedRows(const QByteArray &row, const QByteArray &platform)
{
    const QByteArray place = "required property int index\n"
                             "width: list.width; height: 50\n";
    const QByteArray click = "onClicked: list.tell(\"click \" + index)\n";
    QByteArray delegate;
    if (row == "Button")
        delegate = "FilledButton { " + place + "text: \"Row\"\n" + click + "}";
    else if (row == "ListTile")
        delegate = "ListTile { " + place + "title: \"Row\"\n" + click + "}";
    else
        delegate = "Item { id: row\n" + place + "MouseArea { anchors.fill: parent\n"
                   "onClicked: list.tell(\"click \" + row.index) } }";
    return "Item { width: 300; height: 300; Theme.platform: Theme." + platform + "\n"
           "ReorderableListView { id: list; objectName: \"list\"; anchors.fill: parent\n"
           "property var log: []\n"
           "function tell(what) { const log = list.log.slice(); log.push(what); list.log = log }\n"
           "model: ListModel { id: songs; Component.onCompleted: {\n"
           "for (let i = 0; i < 30; ++i) songs.append({ number: i }) } }\n"
           "onReorderItem: (from, to) => songs.move(from, to, 1)\n"
           "delegate: " + delegate + " } }";
}

void tst_ReorderableListView::rowIsClicked_data()
{
    QTest::addColumn<QByteArray>("row");
    for (const char *row : { "MouseArea", "Button", "ListTile" })
        QTest::newRow(row) << QByteArray(row);
}

// What dragIsNoClick() asks for would be there
void tst_ReorderableListView::rowIsClicked()
{
    QFETCH(QByteArray, row);
    for (const bool mouse : { false, true }) {
        SteppedScene scene(clickedRows(row, "Android"));
        QVERIFY(scene.isValid());
        scene.grab();
        QQuickWindow *window = scene.root()->window();
        Finger finger(scene, m_touch);
        if (mouse)
            QTest::mousePress(window, Qt::LeftButton, Qt::NoModifier, { 100, 75 });
        else
            finger.down({ 100, 75 });
        SKIP_IF_ACTIVATION_LOST(scene);
        run(scene, 100);
        if (mouse)
            QTest::mouseRelease(window, Qt::LeftButton, Qt::NoModifier, { 100, 75 });
        else
            finger.up();
        QCOMPARE(logOf(scene), QStringList { "click 1" });
    }
}

void tst_ReorderableListView::dragIsNoClick_data()
{
    QTest::addColumn<QByteArray>("row");
    QTest::addColumn<QByteArray>("by");
    QTest::addColumn<QByteArray>("way");
    for (const char *row : { "MouseArea", "Button", "ListTile" }) {
        for (const char *way : { "away", "and back" })
            QTest::addRow("%s, scrolled %s", row, way)
                    << QByteArray(row) << QByteArray("scroll") << QByteArray(way);
        for (const char *by : { "finger", "mouse", "handle" }) {
            for (const char *way : { "nowhere", "away", "and back", "cancelled", "edge" })
                QTest::addRow("%s, %s, %s", row, by, way)
                        << QByteArray(row) << QByteArray(by) << QByteArray(way);
        }
    }
}

// What moved the list or a row, or held a row, clicks none: the drag has won the arena by then, a
// long press at its 500 ms also without a move (flutter: gestures/multidrag.dart:502-514,
// resolve()), and the tap in the row has lost it (gestures/tap.dart:358-368). Where the finger
// scrolled, the list has won it by its way (gestures/monodrag.dart:704-709). A handle lies over the
// row in a Stack (reorderable_list.dart:439-471), and of the children of one that lie over each
// other only the last is hit (rendering/box.dart:3359-3377), so a press there is none on the row.
void tst_ReorderableListView::dragIsNoClick()
{
    QFETCH(QByteArray, row);
    QFETCH(QByteArray, by);
    QFETCH(QByteArray, way);
    const bool onHandle = by == "handle";
    const bool isMouse = onHandle || by == "mouse";
    const bool scrolls = by == "scroll";
    SteppedScene scene(clickedRows(row, onHandle ? "MacOS" : "Android"));
    QVERIFY(scene.isValid());
    scene.grab();
    QQuickItem *list = listOf(scene);
    QQuickWindow *window = scene.root()->window();
    Finger finger(scene, m_touch);
    QPoint at(onHandle ? 280 : 100, 175);
    const auto move = [&](int y) {
        at.ry() += y;
        if (isMouse)
            QTest::mouseMove(window, at);
        else
            finger.to(at);
        scene.step(0);
    };
    if (isMouse)
        QTest::mousePress(window, Qt::LeftButton, Qt::NoModifier, at);
    else
        finger.down(at);
    if (!onHandle && !scrolls)
        run(scene, 510);
    SKIP_IF_ACTIVATION_LOST(scene);
    QCOMPARE(isReordering(scene), !scrolls);
    if (way == "edge") {
        move(120);
        run(scene, 200);
        QVERIFY(list->property("contentY").toDouble() > 0.0);
    } else if (way != "nowhere") {
        for (int i = 0; i < 4; ++i)
            move(-15);
        if (scrolls)
            QVERIFY(list->property("contentY").toDouble() > 0.0);
        else
            QCOMPARE(seenAt(rowAt(scene, 3)).y(), 90.0);
        if (way == "and back") {
            for (int i = 0; i < 4; ++i)
                move(15);
        } else if (way == "cancelled") {
            QMetaObject::invokeMethod(list, "cancelReorder");
            QVERIFY(!isReordering(scene));
        }
    }
    if (isMouse)
        QTest::mouseRelease(window, Qt::LeftButton, Qt::NoModifier, at);
    else
        finger.up();
    run(scene, 600);
    QVERIFY(!isReordering(scene));
    QCOMPARE(logOf(scene), QStringList {});
}

// A slider in the row, or what else keeps its grab, keeps it here too
void tst_ReorderableListView::keptGrabStays()
{
    Page page;
    page.delegate = "MouseArea { x: 200; width: 100; height: parent.height; preventStealing: true "
                    "}";
    SteppedScene scene(page.qml());
    Finger finger(scene, m_touch);
    finger.down({ 250, 75 });
    run(scene, 700);
    SKIP_IF_ACTIVATION_LOST(scene);
    QVERIFY(!isReordering(scene));
    finger.up();
}

// A Flickable around the list that takes the finger before the 500 ms has it, also when the finger
// then rests within the 18 pixels
void tst_ReorderableListView::outerFlickableTakesThePress_data()
{
    QTest::addColumn<bool>("scrolls");
    // the list has the finger, and loses it
    QTest::newRow("from the list") << true;
    // The Flickable around has it from the press on, and scrolls later. The source asks only that
    // no drag begins; that the area still watches is its own state, and no rule of the source.
    QTest::newRow("has it already") << false;
}

void tst_ReorderableListView::outerFlickableTakesThePress()
{
    QFETCH(bool, scrolls);
    SteppedScene scene(
            "Flickable { width: 300; height: 300; contentWidth: 600; contentHeight: 300\n"
            "objectName: \"outer\"; Theme.platform: Theme.IOS\n"
            "ReorderableListView { id: list; objectName: \"list\"; width: 300; height: 300\n"
            "model: 4; interactive: " + QByteArray(scrolls ? "true" : "false") + "\n"
            "delegate: Rectangle { width: 300; height: 50 } } }");
    QVERIFY(scene.isValid());
    Finger finger(scene, m_touch);
    finger.down({ 200, 75 });
    run(scene, 50);
    finger.by(-12, 0);
    finger.by(-2, 0);
    finger.by(-2, 0);
    SKIP_IF_ACTIVATION_LOST(scene);
    QVERIFY(scene.root()->property("dragging").toBool());
    // at once where the finger is taken, and not only when the time is over
    QCOMPARE(areaOf(scene)->isWatching(), !scrolls);
    run(scene, 700);
    QVERIFY(!isReordering(scene));
    finger.up();
}

// Once the row is dragged the Flickable around the list does not get the finger any more
void tst_ReorderableListView::outerFlickableLeavesTheDrag()
{
    SteppedScene scene("Flickable { objectName: \"outer\"; width: 300; height: 300\n"
                       "contentHeight: 900; Theme.platform: Theme.IOS\n"
                       "ReorderableListView { objectName: \"list\"; width: 300; height: 600\n"
                       "interactive: false; model: 12\n"
                       "delegate: Item { width: 300; height: 50 } } }");
    QVERIFY(scene.isValid());
    Finger finger(scene, m_touch);
    finger.down({ 100, 75 });
    run(scene, 510);
    SKIP_IF_ACTIVATION_LOST(scene);
    for (int i = 0; i < 12; ++i)
        finger.by(0, 10);
    QVERIFY(isReordering(scene));
    QCOMPARE(scene.root()->property("contentY").toDouble(), 0.0);
    QCOMPARE(seenAt(rowAt(scene, 1)).y(), 170.0);
    finger.up();
}

void tst_ReorderableListView::handlerTakesThePress_data()
{
    QTest::addColumn<QByteArray>("inTheRow");
    QTest::addColumn<QByteArray>("around");
    QTest::addColumn<int>("fingers");
    QTest::addColumn<int>("before");
    const QByteArray drag = "DragHandler { target: null; yAxis.enabled: false\n"
                            "onActiveChanged: page.taken = active }\n";
    const QByteArray pinch = "PinchHandler { target: null; onActiveChanged: page.taken = active "
                             "}\n";
    QTest::newRow("none") << QByteArray() << QByteArray() << 1 << 0;
    QTest::newRow("none, two fingers") << QByteArray() << QByteArray() << 2 << 0;
    QTest::newRow("none, the second finger later") << QByteArray() << QByteArray() << 2 << 12;
    QTest::newRow("DragHandler in the row") << drag << QByteArray() << 1 << 0;
    QTest::newRow("DragHandler around the list") << QByteArray() << drag << 1 << 0;
    QTest::newRow("PinchHandler around the list") << QByteArray() << pinch << 2 << 0;
    // This one has the pointer with the press, but it waits for the release, and what comes first
    // wins, as in the source's arena
    QTest::newRow("TapHandler in the row, exclusive")
            << QByteArray("TapHandler { gesturePolicy: TapHandler.ReleaseWithinBounds }\n")
            << QByteArray() << 1 << 0;
    // which begins with the press of the second finger then, by the way of the first one
    QTest::newRow("PinchHandler, the second finger later")
            << QByteArray() << pinch << 2 << 12;
}

// A pointer handler that has the finger before the 500 ms keeps it, also when it then rests within
// the 18 pixels: a recognizer that won the arena rejects the delayed one (flutter:
// gestures/multidrag.dart:128-137). The rows without one show that the way alone does not matter.
void tst_ReorderableListView::handlerTakesThePress()
{
    QFETCH(QByteArray, inTheRow);
    QFETCH(QByteArray, around);
    QFETCH(int, fingers);
    QFETCH(int, before);
    const bool isTaken = (inTheRow + around).contains("page.taken = active");
    SteppedScene scene("Item { id: page; width: 300; height: 300; Theme.platform: Theme.IOS\n"
                       "property bool taken: false\n" + around
                       + "ReorderableListView { id: list; objectName: \"list\"\n"
                       "width: 300; height: 300; model: 4\n"
                       "delegate: Item { width: 300; height: 50\n" + inTheRow + "} } }");
    QVERIFY(scene.isValid());
    scene.grab();
    QQuickWindow *window = scene.root()->window();
    const auto move = [&](int by) {
        QTest::QTouchEventSequence touch = QTest::touchEvent(window, m_touch);
        touch.move(0, QPoint(120 - by, 75), window);
        if (fingers == 2)
            touch.move(1, QPoint(180 + by, 125), window);
        touch.commit();
        scene.step(0);
    };
    QTest::touchEvent(window, m_touch).press(0, QPoint(120, 75), window);
    scene.step(0);
    if (before > 0) {
        QTest::touchEvent(window, m_touch).move(0, QPoint(120 - before, 75), window);
        scene.step(0);
    }
    if (fingers == 2) {
        // not with stationary(), which puts the first finger into the corner of the screen
        QTest::touchEvent(window, m_touch)
                .move(0, QPoint(120 - before, 75), window)
                .press(1, QPoint(180, 125), window);
        scene.step(0);
    }
    SKIP_IF_ACTIVATION_LOST(scene);
    QCOMPARE(scene.root()->property("taken").toBool(), isTaken && before > 0);
    run(scene, 50);
    for (int by = before + 4; by <= 16; by += 4)
        move(by);
    SKIP_IF_ACTIVATION_LOST(scene);
    QCOMPARE(scene.root()->property("taken").toBool(), isTaken);
    run(scene, 700);
    QCOMPARE(isReordering(scene), !isTaken);
    QCOMPARE(scene.root()->property("taken").toBool(), isTaken);
    QTest::QTouchEventSequence touch = QTest::touchEvent(window, m_touch);
    touch.release(0, QPoint(104, 75), window);
    if (fingers == 2)
        touch.release(1, QPoint(196, 125), window);
    touch.commit();
    scene.step(0);
}

void tst_ReorderableListView::twoFingersRest_data()
{
    QTest::addColumn<bool>("isPinch");
    QTest::addColumn<int>("second");
    QTest::addColumn<int>("lifted");
    for (const bool isPinch : { false, true }) {
        const char *name = isPinch ? "PinchHandler" : "none";
        // the press on another row ends the wait of the first one (RL:838-845)
        QTest::addRow("%s, on two rows", name) << isPinch << 125 << 2;
        QTest::addRow("%s, the second below the rows", name) << isPinch << 225 << 1;
    }
}

// Two fingers that rest are no pinch: the source's recognizer accepts when the distance of the
// fingers or their middle changes (gestures/scale.dart:743-750), and the long press does after
// 500 ms (gestures/multidrag.dart:499-510)
void tst_ReorderableListView::twoFingersRest()
{
    QFETCH(bool, isPinch);
    QFETCH(int, second);
    QFETCH(int, lifted);
    SteppedScene scene(QByteArray("Item { id: page; width: 300; height: 300\n"
                                  "Theme.platform: Theme.IOS\n"
                                  "property bool taken: false\n")
                       + (isPinch ? "PinchHandler { target: null\n"
                                    "onActiveChanged: page.taken = page.taken || active }\n"
                                  : "")
                       + "ReorderableListView { id: list; objectName: \"list\"\n"
                         "width: 300; height: 300; model: 4; property var log: []\n"
                         "onReorderStart: index => {\n"
                         "list.log = list.log.concat([\"start \" + index]) }\n"
                         "delegate: Item { width: 300; height: 50 } } }");
    QVERIFY(scene.isValid());
    scene.grab();
    QQuickWindow *window = scene.root()->window();
    const QPoint first(120, 75);
    const QPoint other(180, second);
    QTest::touchEvent(window, m_touch).press(0, first, window);
    scene.step(0);
    run(scene, 100);
    QTest::touchEvent(window, m_touch).move(0, first, window).press(1, other, window);
    scene.step(0);
    run(scene, 510);
    SKIP_IF_ACTIVATION_LOST(scene);
    QVERIFY(isReordering(scene));
    QCOMPARE(logOf(scene), QStringList { QStringLiteral("start %1").arg(lifted) });
    QVERIFY(!scene.root()->property("taken").toBool());
    QTest::touchEvent(window, m_touch).release(0, first, window).release(1, other, window);
    scene.step(0);
}

void tst_ReorderableListView::listGoesElsewhere_data()
{
    QTest::addColumn<bool>("isMouse");
    QTest::addColumn<bool>("isWheel");
    QTest::newRow("wheel over the page") << true << true;
    QTest::newRow("layout, handle") << true << false;
    QTest::newRow("layout, finger") << false << false;
}

// The place of a drag is that of the pointer in the overlay (RL:1519, 1572, 1615), and the rows are
// measured where they are (RL:1383): the row stays under a pointer that rests when the list goes
// elsewhere, and the gap is the one of the new place
void tst_ReorderableListView::listGoesElsewhere()
{
    QFETCH(bool, isMouse);
    QFETCH(bool, isWheel);
    SteppedScene scene(
            "Flickable { id: page; width: 300; height: 300; contentHeight: 1100\n"
            "Theme.platform: Theme." + QByteArray(isMouse ? "MacOS" : "IOS") + "\n"
            "property real above: 100\n"
            "Column { Item { width: 300; height: page.above }\n"
            "ReorderableListView { id: list; objectName: \"list\"; width: 300; height: 1000\n"
            "property var log: []\n"
            "function tell(what) { list.log = list.log.concat([what]) }\n"
            "onReorderStart: index => list.tell(\"start \" + index)\n"
            "onReorderEnd: index => list.tell(\"end \" + index)\n"
            "onReorderItem: (from, to) => list.tell(\"move \" + from + \" \" + to)\n"
            "interactive: false; model: 20; delegate: Item { width: 300; height: 50 } } } }");
    QVERIFY(scene.isValid());
    scene.grab();
    QQuickWindow *window = scene.root()->window();
    Finger finger(scene, m_touch);
    // the second row, which is at 150
    if (isMouse) {
        QTest::mousePress(window, Qt::LeftButton, Qt::NoModifier, { 280, 175 });
        QTest::mouseMove(window, { 280, 185 });
        scene.step(0);
    } else {
        finger.down({ 100, 175 });
        run(scene, 510);
        finger.by(0, 10);
    }
    SKIP_IF_ACTIVATION_LOST(scene);
    QVERIFY(isReordering(scene));
    run(scene, 300);
    QQuickItem *row = THERE(rowAt(scene, 1));
    QCOMPARE(seenAt(row).y(), 160.0);
    if (isWheel) {
        const auto scrolled = [&scene] { return scene.root()->property("contentY").toDouble(); };
        const QPointF at(280, 185);
        for (int i = 1; i <= 10 && scrolled() < 100.0; ++i) {
            QWheelEvent wheel(at, window->mapToGlobal(at), QPoint(), QPoint(0, -120),
                              Qt::LeftButton, Qt::NoModifier, Qt::NoScrollPhase, false);
            wheel.setTimestamp(QTest::lastMouseTimestamp + 1000 * i);
            QCoreApplication::sendEvent(window, &wheel);
            run(scene, 600);
        }
        QVERIFY(scrolled() >= 100.0);
    } else {
        scene.root()->setProperty("above", 0.0);
    }
    // with the next picture, which comes by the clock of the wall, and without a move of the
    // pointer
    QTRY_COMPARE(seenAt(row).y(), 160.0);
    run(scene, 300);
    QVERIFY(isReordering(scene));
    QCOMPARE(seenAt(row).y(), 160.0);
    if (isMouse)
        QTest::mouseRelease(window, Qt::LeftButton, Qt::NoModifier, { 280, 185 });
    else
        finger.up();
    if (isWheel) {
        run(scene, 249, 83);
        // to the gap, which is not farther than a row
        QVERIFY(near(seenAt(row).y(), 160.0, 50.0));
    } else {
        // as in a list that did not go anywhere, where the pointer went that way
        Page page;
        page.count = 20;
        SteppedScene other(page.qml());
        other.grab();
        QVERIFY(areaOf(other)->dragBy(1, { 0, 10 }));
        QVERIFY(areaOf(other)->dragBy(1, { 0, 110 }));
        areaOf(other)->letGo();
        run(scene, 260);
        run(other, 260);
        QCOMPARE(logOf(other).size(), 3);
        QCOMPARE(logOf(scene), logOf(other));
    }
}

// In a scaled item the pointer goes farther in the list than in the window. The held row has the
// size it has in the list, as the source's in the overlay (RL:914-917, 1526).
void tst_ReorderableListView::scaledList()
{
    SteppedScene scene("Item { width: 300; height: 300; Theme.platform: Theme.IOS\n"
                       "Item { width: 300; height: 300; scale: 0.5; transformOrigin: Item.TopLeft\n"
                       "ReorderableListView { id: list; objectName: \"list\"\n"
                       "width: 300; height: 300; property var log: []\n"
                       "function tell(what) { list.log = list.log.concat([what]) }\n"
                       "model: ListModel { id: songs; Component.onCompleted: {\n"
                       "for (let i = 0; i < 10; ++i) songs.append({ number: i }) } }\n"
                       "delegate: Item { required property int number; width: 300; height: 50 }\n"
                       "onReorderEnd: index => list.tell(\"end \" + index)\n"
                       "onReorderItem: (from, to) => { list.tell(\"move \" + from + \" \" + to)\n"
                       "songs.move(from, to, 1) } } } }");
    QVERIFY(scene.isValid());
    scene.grab();
    Finger finger(scene, m_touch);
    finger.down({ 50, 37 });
    run(scene, 510);
    SKIP_IF_ACTIVATION_LOST(scene);
    QVERIFY(isReordering(scene));
    for (int i = 0; i < 51; ++i)
        finger.by(0, 1);
    run(scene, 300);
    QQuickItem *row = THERE(rowAt(scene, 1));
    QCOMPARE(seenAt(row), QRectF(0, 25 + 51, 300, 50));
    QCOMPARE(seenAt(rowAt(scene, 2)), QRectF(0, 25, 150, 25));
    finger.up();
    run(scene, 260);
    // On its way, 2 for each step, its end comes from the first half of the fourth row into the
    // second one: below that row (RL:1094-1105)
    QCOMPARE(logOf(scene), (QStringList { "end 4", "move 1 3" }));
    QCOMPARE(rowAt(scene, 3), row);
    QCOMPARE(seenAt(row), QRectF(0, 75, 150, 25));
}

void tst_ReorderableListView::pressOnWhatLiesOverTheRow_data()
{
    QTest::addColumn<QByteArray>("list");
    QTest::newRow("header") << QByteArray("headerPositioning: ListView.OverlayHeader\n"
                                          "header: Rectangle { z: 2; width: 300; height: 40 }");
    QTest::newRow("section") << QByteArray(
            "section.property: \"extent\"\nsection.labelPositioning: ViewSection.InlineLabels "
            "| ViewSection.CurrentLabelAtStart\n"
            "section.delegate: Rectangle { width: 300; height: 40 }");
}

// In the source the row itself listens, so what lies over it has the press (R:477)
void tst_ReorderableListView::pressOnWhatLiesOverTheRow()
{
    QFETCH(QByteArray, list);
    Page page;
    page.count = 30;
    page.list = list;
    SteppedScene scene(page.qml());
    scene.grab();
    listOf(scene)->setProperty("contentY", 200.0);
    scene.grab();
    Finger finger(scene, m_touch);
    finger.down({ 100, 20 });
    run(scene, 700);
    SKIP_IF_ACTIVATION_LOST(scene);
    QVERIFY(!isReordering(scene));
    finger.up();
    // and beside it the row has it
    finger.down({ 100, 120 });
    run(scene, 510);
    QVERIFY(isReordering(scene));
    finger.up();
}

void tst_ReorderableListView::disabledWhilePressed()
{
    SteppedScene scene(Page {}.qml());
    Finger finger(scene, m_touch);
    finger.down({ 100, 75 });
    run(scene, 200);
    SKIP_IF_ACTIVATION_LOST(scene);
    listOf(scene)->setEnabled(false);
    run(scene, 500);
    QVERIFY(!isReordering(scene));
    QCOMPARE(logOf(scene), QStringList());
    listOf(scene)->setEnabled(true);
    run(scene, 700);
    QVERIFY(!isReordering(scene));
    finger.up();
    // the press has ended, also where the list is enabled again before its time is over
    finger.down({ 100, 75 });
    run(scene, 200);
    listOf(scene)->setEnabled(false);
    listOf(scene)->setEnabled(true);
    run(scene, 700);
    QVERIFY(!isReordering(scene));
    finger.up();
}

// The list holds the press back for a moment and gives it then: the time counts from the press
void tst_ReorderableListView::pressDelay()
{
    Page page;
    page.list = "pressDelay: 100";
    SteppedScene scene(page.qml());
    Finger finger(scene, m_touch);
    finger.down({ 100, 75 });
    run(scene, 490);
    SKIP_IF_ACTIVATION_LOST(scene);
    QVERIFY(!isReordering(scene));
    // what was held back comes by the clock of the wall
    QTest::qWait(150);
    run(scene, 510);
    QVERIFY(isReordering(scene));
    finger.by(0, 30);
    finger.up();
    run(scene, 260);
    QCOMPARE(logOf(scene), (QStringList { "start 1", "end 3", "move 1 2" }));
}

// RL:1315-1369
void tst_ReorderableListView::rowsMakeRoom()
{
    SteppedScene scene(Page {}.qml());
    ReorderArea *area = areaOf(scene);
    QVERIFY(area->dragBy(1, { 0, 24 }));
    scene.step(0);
    QCOMPARE(seenAt(rowAt(scene, 2)).y(), 100.0);
    // its end is in the lower half of the next row
    QVERIFY(area->dragBy(1, { 0, 25 }));
    scene.step(0);
    QCOMPARE(seenAt(rowAt(scene, 2)).y(), 100.0);
    for (const int time : { 50, 125, 200 }) {
        scene.step(time == 50 ? 50 : 75);
        QVERIFY(near(seenAt(rowAt(scene, 2)).y(), 100.0 - 50.0 * easeInOut(time / 250.0), 0.05));
        // the list knows nothing of it
        QCOMPARE(THERE(rowAt(scene, 2))->y(), 100.0);
    }
    scene.step(50);
    QCOMPARE(seenAt(rowAt(scene, 2)).y(), 50.0);
    QCOMPARE(seenAt(rowAt(scene, 3)).y(), 150.0);
    QCOMPARE(seenAt(rowAt(scene, 0)).y(), 0.0);
}

void tst_ReorderableListView::roomTurnsOnTheWay()
{
    SteppedScene scene(Page {}.qml());
    ReorderArea *area = areaOf(scene);
    QVERIFY(area->dragBy(1, { 0, 30 }));
    scene.step(0);
    scene.step(100);
    const double turned = seenAt(rowAt(scene, 2)).y();
    QVERIFY(near(turned, 100.0 - 50.0 * easeInOut(0.4), 0.05));
    QVERIFY(area->dragBy(1, { 0, 0 }));
    scene.step(0);
    QVERIFY(near(seenAt(rowAt(scene, 2)).y(), turned));
    // from there, with the whole time again
    scene.step(125);
    QVERIFY(near(seenAt(rowAt(scene, 2)).y(), turned + (100.0 - turned) * 0.5, 0.05));
    scene.step(125);
    QCOMPARE(seenAt(rowAt(scene, 2)).y(), 100.0);
}

// Half a row down the end of the dragged one is on the middle of the next, which goes up
// (RL:1100-1105). There the start of the dragged one is on its middle, and the rule would have it
// down again (RL:1094-1099): it is asked when the pointer moves and not while it rests, nor by the
// release
void tst_ReorderableListView::gapRests()
{
    SteppedScene scene(Page {}.qml());
    ReorderArea *area = areaOf(scene);
    QVERIFY(area->dragBy(1, { 0, 25 }));
    for (int i = 0; i < 5; ++i) {
        area->polish();
        run(scene, 60, 20);
    }
    QCOMPARE(seenAt(rowAt(scene, 2)).y(), 50.0);
    area->cancel();

    Finger finger(scene, m_touch);
    finger.down({ 100, 75 });
    run(scene, 510);
    SKIP_IF_ACTIVATION_LOST(scene);
    finger.by(0, 25);
    finger.up();
    QCOMPARE(logOf(scene).last(), QStringLiteral("end 3"));

    // a finger on a handle begins the drag with this move
    Page page;
    page.platform = "MacOS";
    SteppedScene handles(page.qml());
    handles.grab();
    Finger other(handles, m_touch);
    other.down({ 280, 75 });
    other.by(0, 25);
    SKIP_IF_ACTIVATION_LOST(handles);
    QVERIFY(isReordering(handles));
    run(handles, 260);
    QCOMPARE(seenAt(rowAt(handles, 2)).y(), 50.0);
    other.up();
    QCOMPARE(logOf(handles).last(), QStringLiteral("end 3"));
}

void tst_ReorderableListView::drop()
{
    SteppedScene scene(Page {}.qml());
    Finger finger(scene, m_touch);
    finger.down({ 100, 75 });
    run(scene, 510);
    SKIP_IF_ACTIVATION_LOST(scene);
    finger.by(0, 30);
    run(scene, 300);
    QQuickItem *row = THERE(rowAt(scene, 1));
    finger.up();
    // the callback of the release has the index before which it lands (RL:975)
    QCOMPARE(logOf(scene), (QStringList { "start 1", "end 3" }));
    QVERIFY(isReordering(scene));
    QCOMPARE(names(scene).mid(0, 4), (QStringList { "r0", "r1", "r2", "r3" }));
    // it goes from 80 to 100 along easeOut of what is left (RL:1662-1670)
    scene.step(100);
    QVERIFY(near(seenAt(row).y(), 100.0 - 20.0 * easeOut(0.6), 0.05));
    scene.step(149);
    QVERIFY(near(seenAt(row).y(), 100.0 - 20.0 * easeOut(0.004), 0.05));
    QCOMPARE(logOf(scene).size(), 2);
    // over with the first frame after the 250 ms (flutter: animation/animation_controller.dart:993)
    scene.step(2);
    // the index afterwards (RL:1022-1029)
    QCOMPARE(logOf(scene), (QStringList { "start 1", "end 3", "move 1 2" }));
    QVERIFY(!isReordering(scene));
    scene.grab();
    QCOMPARE(names(scene).mid(0, 4), (QStringList { "r0", "r2", "r1", "r3" }));
    QCOMPARE(rowAt(scene, 2), row);
    QCOMPARE(row->parentItem(), listOf(scene)->property("contentItem").value<QQuickItem *>());
    for (int i = 0; i < 6; ++i)
        QCOMPARE(seenAt(rowAt(scene, i)), QRectF(0, 50 * i, 300, 50));
    QCOMPARE(listOf(scene)->property("proxyItem").value<QQuickItem *>(), nullptr);
}

// An app that does nothing has the row in its old place, with the next picture
void tst_ReorderableListView::dropWithoutAMove()
{
    Page page;
    page.moves = false;
    SteppedScene scene(page.qml());
    ReorderArea *area = areaOf(scene);
    QVERIFY(area->dragBy(1, { 0, 30 }));
    run(scene, 300);
    area->letGo();
    run(scene, 240);
    QVERIFY(near(seenAt(rowAt(scene, 1)).y(), 100.0 - 20.0 * easeOut(0.04), 0.05));
    scene.step(11);
    QCOMPARE(logOf(scene), (QStringList { "start 1", "end 3", "move 1 2" }));
    scene.grab();
    for (int i = 0; i < 6; ++i)
        QCOMPARE(seenAt(rowAt(scene, i)), QRectF(0, 50 * i, 300, 50));
}

void tst_ReorderableListView::dropInItsPlace()
{
    // from both sides of its place (RL:944-951)
    for (const double way : { -10.0, 10.0 }) {
        SteppedScene scene(Page {}.qml());
        ReorderArea *area = areaOf(scene);
        QVERIFY(area->dragBy(1, { 0, way }));
        run(scene, 300);
        area->letGo();
        scene.step(0);
        scene.step(100);
        QVERIFY(near(seenAt(rowAt(scene, 1)).y(), 50.0 + way * easeOut(0.6), 0.05));
        scene.step(150);
        QCOMPARE(logOf(scene).size(), 2);
        QVERIFY(!isReordering(scene));
        scene.grab();
        QCOMPARE(seenAt(rowAt(scene, 1)), QRectF(0, 50, 300, 50));
    }
}

void tst_ReorderableListView::drops_data()
{
    QTest::addColumn<QByteArray>("list");
    QTest::addColumn<QByteArray>("outer");
    QTest::newRow("down") << QByteArray() << QByteArray();
    QTest::newRow("spacing") << QByteArray("spacing: 6") << QByteArray();
    QTest::newRow("bottom to top") << QByteArray("verticalLayoutDirection: ListView.BottomToTop")
                                   << QByteArray();
    QTest::newRow("bottom to top, spacing")
            << QByteArray("spacing: 6; verticalLayoutDirection: ListView.BottomToTop")
            << QByteArray();
    QTest::newRow("horizontal") << QByteArray("orientation: ListView.Horizontal") << QByteArray();
    QTest::newRow("horizontal, mirrored")
            << QByteArray("orientation: ListView.Horizontal")
            << QByteArray("LayoutMirroring.enabled: true; LayoutMirroring.childrenInherit: true");
    QTest::newRow("horizontal, right to left")
            << QByteArray("orientation: ListView.Horizontal; layoutDirection: Qt.RightToLeft")
            << QByteArray();
    QTest::newRow("header") << QByteArray("header: Item { width: 30; height: 30 }") << QByteArray();
    QTest::newRow("reuse") << QByteArray("reuseItems: true") << QByteArray();
}

// From every row to every place: where each row is seen just before the drop ends is where it is
// seen after it, with rows of different heights.
void tst_ReorderableListView::drops()
{
    QFETCH(QByteArray, list);
    QFETCH(QByteArray, outer);
    Page page;
    page.count = 5;
    page.heights = "[30, 70, 40, 60, 50]";
    page.list = list;
    page.outer = outer;
    const bool horizontal = list.contains("Horizontal");
    SteppedScene scene(page.qml());
    QVERIFY(scene.isValid());
    scene.grab();
    ReorderArea *area = areaOf(scene);
    const auto start = [horizontal](const QQuickItem *row) {
        return horizontal ? seenAt(row).x() : seenAt(row).y();
    };
    const auto extent = [horizontal](const QQuickItem *row) {
        return horizontal ? row->width() : row->height();
    };
    const bool turned = start(rowAt(scene, 1)) < start(rowAt(scene, 0));
    const double beside = listOf(scene)->property("spacing").toDouble() + 1.0;
    for (int from = 0; from < 5; ++from) {
        for (int to = 0; to < 5; ++to) {
            QQuickItem *row = THERE(rowAt(scene, from));
            const QQuickItem *other = THERE(rowAt(scene, to));
            // To a lower index with its leading edge in the first half of the row there, which
            // makes room (RL:1094-1099). To a higher one just beyond the row there, in the first
            // half of the next one: within a larger row a small one comes before it, wherever it
            // lies (the same lines are asked before RL:1100-1105). From the other side in a list
            // that is turned round (RL:1064-1083).
            const double first = start(other) - start(row);
            const double last = first + extent(other) - extent(row);
            const double way = from == to ? 4.0
                    : to < from           ? (turned ? last - 3.0 : first + 3.0)
                    : turned              ? first - beside - extent(row)
                                          : last + extent(row) + beside;
            QStringList wanted = names(scene);
            wanted.move(from, to);
            QVERIFY(area->dragBy(from, horizontal ? QPointF(way, 0) : QPointF(0, way)));
            run(scene, 300, 25);
            const QPointF held = seenAt(row).topLeft();
            area->letGo();
            run(scene, 249, 83);
            QVERIFY(isReordering(scene));
            QHash<QString, QRectF> before;
            for (int i = 0; i < 5; ++i)
                before.insert(THERE(rowAt(scene, i))->objectName(), seenAt(rowAt(scene, i)));
            scene.step(2);
            QVERIFY(!isReordering(scene));
            scene.grab();
            QCOMPARE(names(scene), wanted);
            for (int i = 0; i < 5; ++i) {
                const QQuickItem *after = THERE(rowAt(scene, i));
                QCOMPARE(after->objectName(), wanted.at(i));
                const QRectF was = before.value(after->objectName());
                const QPointF left = after == row ? held - seenAt(after).topLeft() : QPointF();
                QVERIFY2(near(was.x(), seenAt(after).x(), leftAtTheEnd(left.x()))
                                 && near(was.y(), seenAt(after).y(), leftAtTheEnd(left.y())),
                         qPrintable(QStringLiteral("%1 to %2: %3")
                                            .arg(from).arg(to).arg(after->objectName())));
                QCOMPARE(was.size(), seenAt(after).size());
            }
        }
    }
}

// R:460-469
void tst_ReorderableListView::handles()
{
    Page page;
    page.platform = "MacOS";
    page.heights = "[72, 50]";
    SteppedScene scene(page.qml());
    scene.grab();
    ReorderArea *area = areaOf(scene);
    for (int i = 0; i < 4; ++i) {
        const QQuickItem *handle = area->handleAt(i);
        QVERIFY(handle);
        const QRectF row = seenAt(rowAt(scene, i));
        QCOMPARE(seenAt(handle), QRectF(268, row.center().y() - 12, 24, 24));
        const auto *icon = THERE(handle->property("iconItem").value<QQuickItem *>());
        QCOMPARE(icon->property("name").toString(), QStringLiteral("drag_handle"));
        QCOMPARE(icon->property("color").value<QColor>(), QColor(0, 0, 0, 0xdd));
    }
    // of the rows the list keeps out of sight none is drawn
    for (int i = 5; rowAt(scene, i); ++i)
        QCOMPARE(THERE(area->handleAt(i))->isVisible(), seenAt(rowAt(scene, i)).y() < 300.0);
    // they go with the rows, and with the height of one
    listOf(scene)->setProperty("contentY", 200.0);
    scene.grab();
    QCOMPARE(seenAt(area->handleAt(3)).center().y(), seenAt(rowAt(scene, 3)).center().y());
    QVERIFY(THERE(area->handleAt(3))->isVisible());
    THERE(rowAt(scene, 3))->setHeight(90);
    scene.grab();
    QCOMPARE(seenAt(area->handleAt(3)).center().y(), seenAt(rowAt(scene, 3)).center().y());
}

void tst_ReorderableListView::handlesMirrored()
{
    Page page;
    page.platform = "Windows";
    page.outer = "LayoutMirroring.enabled: true; LayoutMirroring.childrenInherit: true";
    SteppedScene scene(page.qml());
    scene.grab();
    QCOMPARE(seenAt(areaOf(scene)->handleAt(1)), QRectF(8, 63, 24, 24));
}

// R:443-452
void tst_ReorderableListView::handlesHorizontal()
{
    Page page;
    page.platform = "Linux";
    page.heights = "[80]";
    page.list = "orientation: ListView.Horizontal";
    SteppedScene scene(page.qml());
    scene.grab();
    QCOMPARE(seenAt(areaOf(scene)->handleAt(1)), QRectF(80 + 28, 300 - 8 - 24, 24, 24));
}

void tst_ReorderableListView::handleWithTheMouse()
{
    Page page;
    page.platform = "MacOS";
    SteppedScene scene(page.qml());
    scene.grab();
    QQuickWindow *window = scene.root()->window();
    QTest::mouseMove(window, { 280, 75 });
    scene.step(0);
    QCOMPARE(window->cursor().shape(), Qt::OpenHandCursor); // R:426-430
    // at the press, without a move
    QTest::mousePress(window, Qt::LeftButton, {}, { 280, 75 });
    SKIP_IF_ACTIVATION_LOST(scene);
    QVERIFY(isReordering(scene));
    QCOMPARE(THERE(areaOf(scene)->handleAt(1))->property("cursorShape").toInt(),
             int(Qt::ClosedHandCursor));
    QTest::mouseMove(window, { 280, 76 });
    scene.step(0);
    QCOMPARE(window->cursor().shape(), Qt::ClosedHandCursor);
    QCOMPARE(seenAt(rowAt(scene, 1)).y(), 51.0);
    // the handle goes with the row
    QCOMPARE(seenAt(areaOf(scene)->handleAt(1)), QRectF(268, 64, 24, 24));
    QTest::mouseMove(window, { 280, 105 });
    scene.step(0);
    run(scene, 300);
    QCOMPARE(seenAt(areaOf(scene)->handleAt(1)), QRectF(268, 93, 24, 24));
    // those of the rows that make room too
    QCOMPARE(seenAt(areaOf(scene)->handleAt(2)), QRectF(268, 63, 24, 24));
    QTest::mouseRelease(window, Qt::LeftButton, {}, { 280, 105 });
    // open from the release on, as the source's onReorderEnd has it (R:572-573)
    QCOMPARE(THERE(areaOf(scene)->handleAt(1))->property("cursorShape").toInt(),
             int(Qt::OpenHandCursor));
    run(scene, 260);
    QCOMPARE(logOf(scene), (QStringList { "start 1", "end 3", "move 1 2" }));
    // elsewhere on the row a mouse only clicks
    QTest::mousePress(window, Qt::LeftButton, {}, { 100, 75 });
    run(scene, 700);
    QVERIFY(!isReordering(scene));
    QTest::mouseRelease(window, Qt::LeftButton, {}, { 100, 75 });
    QCOMPARE(logOf(scene).last(), QStringLiteral("tap r2"));
}

void tst_ReorderableListView::mouseBesideTheHandle_data()
{
    QTest::addColumn<QByteArray>("platform");
    QTest::addColumn<bool>("asked");
    QTest::newRow("macos") << QByteArray("MacOS") << false;
    QTest::newRow("android") << QByteArray("Android") << false;
    QTest::newRow("an app asks for it") << QByteArray("MacOS") << true;
}

// A mouse drags no scrollable (flutter: widgets/scroll_configuration.dart:29-38, 120), and what is
// on the row has its click; an app that sets acceptedButtons has what it sets
void tst_ReorderableListView::mouseBesideTheHandle()
{
    QFETCH(QByteArray, platform);
    QFETCH(bool, asked);
    Page page;
    page.platform = platform;
    page.count = 30;
    if (asked)
        page.list = "acceptedButtons: Qt.LeftButton";
    SteppedScene scene(page.qml());
    QQuickItem *list = listOf(scene);
    list->setProperty("contentY", 100.0);
    scene.grab();
    QQuickWindow *window = scene.root()->window();
    // in the row, farther than the 10 pixels at which a Flickable begins and less than the 18 of a
    // tap
    QTest::mousePress(window, Qt::LeftButton, Qt::NoModifier, { 100, 90 });
    SKIP_IF_ACTIVATION_LOST(scene);
    for (int y = 86; y >= 74; y -= 4) {
        QTest::mouseMove(window, { 100, y });
        scene.step(10);
    }
    QVERIFY(!isReordering(scene));
    if (asked) {
        for (int y = 64; y >= 24; y -= 10) {
            QTest::mouseMove(window, { 100, y });
            scene.step(10);
        }
    }
    QCOMPARE(list->property("contentY").toDouble() > 100.0, asked);
    QTest::mouseRelease(window, Qt::LeftButton, Qt::NoModifier, { 100, 74 });
    if (asked)
        return;
    QCOMPARE(logOf(scene), QStringList { "tap r3" });
    // and far away
    QTest::mousePress(window, Qt::LeftButton, Qt::NoModifier, { 100, 275 });
    for (int y = 265; y >= 25; y -= 20) {
        QTest::mouseMove(window, { 100, y });
        scene.step(10);
    }
    QVERIFY(!isReordering(scene));
    QTest::mouseRelease(window, Qt::LeftButton, Qt::NoModifier, { 100, 25 });
    run(scene, 600);
    QCOMPARE(list->property("contentY").toDouble(), 100.0);
    QCOMPARE(seenAt(rowAt(scene, 3)).y(), 50.0);
}

// By a handle at the edge, and by its wheel; a finger scrolls as everywhere
void tst_ReorderableListView::mouseScrolls()
{
    Page page;
    page.platform = "MacOS";
    page.count = 40;
    SteppedScene scene(page.qml());
    scene.grab();
    QQuickItem *list = listOf(scene);
    QQuickWindow *window = scene.root()->window();
    const auto contentY = [list] { return list->property("contentY").toDouble(); };
    QTest::mousePress(window, Qt::LeftButton, Qt::NoModifier, { 280, 75 });
    SKIP_IF_ACTIVATION_LOST(scene);
    QVERIFY(isReordering(scene));
    QTest::mouseMove(window, { 280, 295 });
    run(scene, 200);
    QVERIFY(contentY() > 0.0);
    QTest::mouseRelease(window, Qt::LeftButton, Qt::NoModifier, { 280, 295 });
    run(scene, 300);
    QVERIFY(!isReordering(scene));
    QCOMPARE(logOf(scene).size(), 3);

    double before = contentY();
    const QPointF at(100, 150);
    QWheelEvent wheel(at, window->mapToGlobal(at), QPoint(), QPoint(0, -120), Qt::NoButton,
                      Qt::NoModifier, Qt::NoScrollPhase, false);
    // after the events before it, or a Flickable takes no notice
    wheel.setTimestamp(QTest::lastMouseTimestamp + 1000);
    QCoreApplication::sendEvent(window, &wheel);
    run(scene, 600);
    QVERIFY(contentY() > before);

    before = contentY();
    Finger finger(scene, m_touch);
    finger.down({ 100, 250 });
    for (int i = 0; i < 5; ++i)
        finger.by(0, -20);
    QVERIFY(contentY() > before);
    finger.up();
    QCOMPARE(logOf(scene).size(), 3);
}

// Where there is no handle a long press drags the row, whatever pointer it is of (RL:1491-1493,
// without supportedDevices)
void tst_ReorderableListView::mouseLongPress()
{
    for (const bool taps : { true, false }) {
        Page page;
        page.platform = "Android";
        SteppedScene scene(page.qml());
        scene.grab();
        // a row that takes no press itself
        QQuickItem *tap = inRow(scene, 1, "tap_r1");
        QVERIFY(tap);
        tap->setEnabled(taps);
        QQuickWindow *window = scene.root()->window();
        QTest::mousePress(window, Qt::LeftButton, Qt::NoModifier, { 100, 75 });
        SKIP_IF_ACTIVATION_LOST(scene);
        run(scene, 490);
        QVERIFY(!isReordering(scene));
        run(scene, 20);
        QVERIFY(isReordering(scene));
        QTest::mouseMove(window, { 100, 105 });
        scene.step(0);
        QCOMPARE(seenAt(rowAt(scene, 1)).y(), 80.0);
        run(scene, 300);
        QTest::mouseRelease(window, Qt::LeftButton, Qt::NoModifier, { 100, 105 });
        run(scene, 260);
        QCOMPARE(logOf(scene), (QStringList { "start 1", "end 3", "move 1 2" }));
        QCOMPARE(listOf(scene)->property("contentY").toDouble(), 0.0);
    }
}

// More than 18 pixels, and the list does not scroll by it (flutter:
// gestures/multidrag.dart:341-347)
void tst_ReorderableListView::handleWithAFinger()
{
    Page page;
    page.platform = "MacOS";
    SteppedScene scene(page.qml());
    scene.grab();
    Finger finger(scene, m_touch);
    finger.down({ 280, 225 });
    finger.by(0, -9);
    finger.by(0, -9);
    // the list knows by now that the finger went far enough to scroll it, and leaves it to the
    // handle all the same
    finger.by(0, 1);
    finger.by(0, -1);
    SKIP_IF_ACTIVATION_LOST(scene);
    QVERIFY(!isReordering(scene));
    QCOMPARE(listOf(scene)->property("contentY").toDouble(), 0.0);
    finger.by(0, -1);
    QVERIFY(isReordering(scene));
    QCOMPARE(listOf(scene)->property("contentY").toDouble(), 0.0);
    // it is where the pointer brought it since the press
    QCOMPARE(seenAt(rowAt(scene, 4)).y(), 181.0);
    // in steps: 40 at once would bring it past the first half of r3, and it would stay in its place
    // (RL:1094-1105)
    for (int i = 0; i < 4; ++i)
        finger.by(0, -10);
    QCOMPARE(seenAt(rowAt(scene, 4)).y(), 141.0);
    finger.up();
    run(scene, 260);
    QCOMPARE(logOf(scene), (QStringList { "start 4", "end 3", "move 4 3" }));
}

// The next press may come before the next picture
void tst_ReorderableListView::handleIsBackAtOnce()
{
    for (const bool dropped : { true, false }) {
        Page page;
        page.platform = "MacOS";
        SteppedScene scene(page.qml());
        scene.grab();
        QQuickWindow *window = scene.root()->window();
        QTest::mousePress(window, Qt::LeftButton, Qt::NoModifier, { 280, 75 });
        QTest::mouseMove(window, { 280, 105 });
        run(scene, 300);
        if (!dropped)
            areaOf(scene)->cancel();
        QTest::mouseRelease(window, Qt::LeftButton, Qt::NoModifier, { 280, 105 });
        for (int i = 0; i < 30 && isReordering(scene); ++i)
            scene.step(10);
        QVERIFY(!isReordering(scene));
        QCOMPARE(logOf(scene).size(), dropped ? 3 : 1);
        // on the row that lies there now
        QTest::mousePress(window, Qt::LeftButton, Qt::NoModifier, { 280, 75 });
        QVERIFY(areaOf(scene)->isHeld());
        QCOMPARE(logOf(scene).last(), QStringLiteral("start 1"));
        QCOMPARE(seenAt(rowAt(scene, 1)).y(), 50.0);
        QTest::mouseRelease(window, Qt::LeftButton, Qt::NoModifier, { 280, 75 });
    }
}

// flutter: widgets/basic.dart:7437-7447
void tst_ReorderableListView::handleCoversTheRow()
{
    Page page;
    page.platform = "MacOS";
    page.delegate = "HoverHandler { id: hover } property bool hovered: hover.hovered";
    SteppedScene scene(page.qml());
    scene.grab();
    QQuickWindow *window = scene.root()->window();
    QTest::mouseMove(window, { 200, 75 });
    scene.step(0);
    QVERIFY(THERE(rowAt(scene, 1))->property("hovered").toBool());
    QTest::mouseMove(window, { 280, 75 });
    scene.step(0);
    QVERIFY(!THERE(rowAt(scene, 1))->property("hovered").toBool());
    QTest::mouseClick(window, Qt::LeftButton, {}, { 280, 75 });
    run(scene, 300);
    QVERIFY(!logOf(scene).contains(QStringLiteral("tap r1")));
}

void tst_ReorderableListView::handleIsNoTap_data()
{
    QTest::addColumn<QByteArray>("handler");
    QTest::addColumn<QByteArray>("way");
    QTest::addColumn<bool>("isMouse");
    const struct { const char *name; QByteArray policy; } policies[] = {
        { "TapHandler", {} },
        { "WithinBounds", "gesturePolicy: TapHandler.WithinBounds;" },
        { "ReleaseWithinBounds", "gesturePolicy: TapHandler.ReleaseWithinBounds;" },
    };
    for (const auto &policy : policies) {
        for (const char *way : { "nowhere", "5 px", "rests" }) {
            for (const bool isMouse : { true, false })
                QTest::addRow("%s, %s, %s", policy.name, way, isMouse ? "mouse" : "finger")
                        << policy.policy << QByteArray(way) << isMouse;
        }
    }
}

// The handle lies over the row in a Stack (reorderable_list.dart:439-471): the row below is not
// hit, so nothing in it hears of a press there
void tst_ReorderableListView::handleIsNoTap()
{
    QFETCH(QByteArray, handler);
    QFETCH(QByteArray, way);
    QFETCH(bool, isMouse);
    const bool rests = way == "rests";
    Page page;
    page.platform = "MacOS";
    // which would have the press before a handler of the row
    page.taps = false;
    // which is in seconds, and by the clock of the wall
    page.delegate = "TapHandler { " + handler + (rests ? "longPressThreshold: 0.05\n" : "\n")
            + "onTapped: list.tell(\"tapped\"); onLongPressed: list.tell(\"held\") }";
    SteppedScene scene(page.qml());
    QVERIFY(scene.isValid());
    scene.grab();
    QQuickWindow *window = scene.root()->window();
    QPoint at(280, 75);
    Finger finger(scene, m_touch);
    if (isMouse)
        QTest::mousePress(window, Qt::LeftButton, Qt::NoModifier, at);
    else
        finger.down(at);
    scene.step(0);
    if (rests)
        QTest::qWait(200);
    if (way == "5 px") {
        at.ry() += 5;
        if (isMouse)
            QTest::mouseMove(window, at);
        else
            finger.to(at);
    }
    if (isMouse)
        QTest::mouseRelease(window, Qt::LeftButton, Qt::NoModifier, at);
    else
        finger.up();
    SKIP_IF_ACTIVATION_LOST(scene);
    run(scene, 300);
    QCOMPARE(logOf(scene), isMouse ? (QStringList { "start 1", "end 1" }) : QStringList());
    // which it does beside the handle
    at = { 100, 175 };
    if (isMouse)
        QTest::mousePress(window, Qt::LeftButton, Qt::NoModifier, at);
    else
        finger.down(at);
    if (rests)
        QTRY_VERIFY(logOf(scene).contains(QStringLiteral("held")));
    if (isMouse)
        QTest::mouseRelease(window, Qt::LeftButton, Qt::NoModifier, at);
    else
        finger.up();
    if (!rests && handler.isEmpty())
        QVERIFY(logOf(scene).contains(QStringLiteral("tapped")));
}

// Only the handlers in the row lose their press, and not one elsewhere that another finger holds
void tst_ReorderableListView::otherPressStays()
{
    SteppedScene scene("Item { id: page; width: 300; height: 300; Theme.platform: Theme.MacOS\n"
                       "property var log: []\n"
                       "function tell(what) { page.log = page.log.concat([what]) }\n"
                       "property bool otherPressed: other.pressed\n"
                       "Item { y: 200; width: 300; height: 100; TapHandler { id: other\n"
                       "onTapped: page.tell(\"other\"); onCanceled: page.tell(\"cancelled\") } }\n"
                       "ReorderableListView { objectName: \"list\"; width: 300; height: 200\n"
                       "model: 4; delegate: Item { width: 300; height: 50\n"
                       "TapHandler { onTapped: page.tell(\"row\") } } } }");
    QVERIFY(scene.isValid());
    scene.grab();
    QQuickWindow *window = scene.root()->window();
    const auto isPressed = [&scene] { return scene.root()->property("otherPressed").toBool(); };
    const auto log = [&scene] { return scene.root()->property("log").toStringList(); };
    QTest::touchEvent(window, m_touch).press(0, QPoint(100, 250), window);
    scene.step(0);
    SKIP_IF_ACTIVATION_LOST(scene);
    QVERIFY(isPressed());
    QTest::touchEvent(window, m_touch).stationary(0).press(1, QPoint(280, 75), window);
    scene.step(0);
    for (int y = 85; y <= 105; y += 10) {
        QTest::touchEvent(window, m_touch).stationary(0).move(1, QPoint(280, y), window);
        scene.step(0);
    }
    QVERIFY(isReordering(scene));
    QVERIFY(isPressed());
    QTest::touchEvent(window, m_touch).stationary(0).release(1, QPoint(280, 105), window);
    scene.step(0);
    QVERIFY(isPressed());
    QCOMPARE(log(), QStringList());
    QTest::touchEvent(window, m_touch).release(0, QPoint(100, 250), window);
    scene.step(0);
    QCOMPARE(log(), QStringList { "other" });
}

// What is taken out of a listener is no longer followed
void tst_ReorderableListView::listenerFitsWhatIsInIt()
{
    SteppedScene scene("Item { width: 300; height: 300\n"
                       "ReorderableDragStartListener { objectName: \"listener\"\n"
                       "Item { objectName: \"inner\"; implicitWidth: 20; implicitHeight: 30 } } }");
    QVERIFY(scene.isValid());
    QQuickItem *listener = THERE(scene.find(QStringLiteral("listener")));
    QQuickItem *inner = THERE(scene.find(QStringLiteral("inner")));
    QCOMPARE(listener->size(), QSizeF(20, 30));
    inner->setImplicitHeight(40);
    QCOMPARE(listener->size(), QSizeF(20, 40));
    inner->setParentItem(scene.root());
    QCOMPARE(listener->size(), QSizeF(0, 0));
    // says whether there was a connection
    QVERIFY(!QObject::disconnect(inner, nullptr, listener, nullptr));
}

void tst_ReorderableListView::noDefaultHandles()
{
    for (const QByteArray platform : { "MacOS", "IOS" }) {
        Page page;
        page.platform = platform;
        page.list = "buildDefaultDragHandles: false";
        SteppedScene scene(page.qml());
        scene.grab();
        QCOMPARE(areaOf(scene)->handleAt(1), nullptr);
        Finger finger(scene, m_touch);
        finger.down({ 280, 75 });
        run(scene, 700);
        SKIP_IF_ACTIVATION_LOST(scene);
        QVERIFY(!isReordering(scene));
        finger.up();
    }
}

void tst_ReorderableListView::platformChanges()
{
    Page page;
    page.outer = "property bool mouse: false; Theme.platform: page.mouse ? Theme.MacOS : Theme.IOS";
    QByteArray qml = page.qml();
    qml.replace("Theme.platform: Theme.IOS\n", "\n");
    SteppedScene scene(qml);
    QVERIFY(scene.isValid());
    scene.grab();
    QCOMPARE(areaOf(scene)->handleAt(1), nullptr);
    scene.root()->setProperty("mouse", true);
    scene.grab();
    QVERIFY(areaOf(scene)->handleAt(1));
    scene.root()->setProperty("mouse", false);
    scene.grab();
    QCOMPARE(areaOf(scene)->handleAt(1), nullptr);
}

void tst_ReorderableListView::ownListener()
{
    SteppedScene scene(withListener("ReorderableDragStartListener",
                                    "Icon { name: \"drag_handle\" }").qml());
    QVERIFY(scene.isValid());
    const QQuickItem *grip = THERE(inRow(scene, 1, "grip_r1"));
    // as large as what is in it
    QCOMPARE(grip->size(), QSizeF(24, 24));
    QQuickWindow *window = scene.root()->window();
    QTest::mousePress(window, Qt::LeftButton, {}, { 20, 60 });
    SKIP_IF_ACTIVATION_LOST(scene);
    QVERIFY(isReordering(scene));
    QTest::mouseMove(window, { 20, 90 });
    scene.step(0);
    QCOMPARE(seenAt(rowAt(scene, 1)).y(), 80.0);
    QTest::mouseRelease(window, Qt::LeftButton, {}, { 20, 90 });
    run(scene, 260);
    QCOMPARE(logOf(scene), (QStringList { "start 1", "end 3", "move 1 2" }));

    // a disabled one takes no press (RL:1437)
    SteppedScene other(withListener("ReorderableDragStartListener",
                                    "enabled: false; Icon { name: \"drag_handle\" }").qml());
    QTest::mousePress(other.root()->window(), Qt::LeftButton, {}, { 20, 60 });
    QVERIFY(!isReordering(other));
    QTest::mouseRelease(other.root()->window(), Qt::LeftButton, {}, { 20, 60 });
    QCOMPARE(logOf(other), QStringList { "tap r1" });
}

void tst_ReorderableListView::ownListenerWithAButton()
{
    SteppedScene scene(withListener("ReorderableDragStartListener",
                                    "MouseArea { implicitWidth: 40; implicitHeight: 40\n"
                                    "onClicked: list.tell(\"button\") }").qml());
    QQuickWindow *window = scene.root()->window();
    QTest::mouseClick(window, Qt::LeftButton, {}, { 20, 60 });
    QCOMPARE(logOf(scene), QStringList { "button" });
    QTest::mousePress(window, Qt::LeftButton, {}, { 20, 60 });
    SKIP_IF_ACTIVATION_LOST(scene);
    QTest::mouseMove(window, { 20, 61 });
    scene.step(0);
    QVERIFY(!isReordering(scene));
    QTest::mouseMove(window, { 20, 62 });
    scene.step(0);
    QVERIFY(isReordering(scene));
    QCOMPARE(seenAt(rowAt(scene, 1)).y(), 52.0);
    QTest::mouseRelease(window, Qt::LeftButton, {}, { 20, 62 });
    run(scene, 260);
    QCOMPARE(logOf(scene), (QStringList { "button", "start 1", "end 1" }));

    // a finger too, before the list scrolls by it
    Finger finger(scene, m_touch);
    finger.down({ 20, 225 });
    for (int i = 0; i < 5; ++i)
        finger.by(0, -5);
    QVERIFY(isReordering(scene));
    QCOMPARE(listOf(scene)->property("contentY").toDouble(), 0.0);
    finger.up();
}

void tst_ReorderableListView::ownDelayedListener()
{
    Page page = withListener("ReorderableDelayedDragStartListener", "width: 100; height: 50");
    page.platform = "MacOS";
    SteppedScene scene(page.qml());
    Finger finger(scene, m_touch);
    finger.down({ 50, 75 });
    run(scene, 510);
    SKIP_IF_ACTIVATION_LOST(scene);
    QVERIFY(isReordering(scene));
    finger.by(0, 30);
    finger.up();
    run(scene, 260);
    QCOMPARE(logOf(scene), (QStringList { "start 1", "end 3", "move 1 2" }));
    // beside it nothing begins
    finger.down({ 200, 75 });
    run(scene, 700);
    QVERIFY(!isReordering(scene));
    finger.up();
    // and it does not keep the list from scrolling
    finger.down({ 50, 225 });
    for (int i = 0; i < 6; ++i)
        finger.by(0, -10);
    QVERIFY(listOf(scene)->property("contentY").toDouble() > 10.0);
    finger.up();
}

// Both lists wait for the same long press: the inner one has it, as in the source's arena
void tst_ReorderableListView::nestedList()
{
    SteppedScene scene("Item { width: 300; height: 300; Theme.platform: Theme.IOS\n"
                       "ReorderableListView { objectName: \"list\"; width: 300; height: 300\n"
                       "model: 2; delegate: Item { id: outerRow; required property int index\n"
                       "width: 300; height: 150\n"
                       "ReorderableListView { objectName: \"inner\" + outerRow.index; y: 50\n"
                       "width: 300; height: 100; model: 2\n"
                       "delegate: Item { width: 300; height: 50 } } } } }");
    QVERIFY(scene.isValid());
    Finger finger(scene, m_touch);
    finger.down({ 100, 75 });
    run(scene, 510);
    SKIP_IF_ACTIVATION_LOST(scene);
    QVERIFY(THERE(inRow(scene, 0, "inner0"))->property("reordering").toBool());
    QVERIFY(!isReordering(scene));
    finger.up();
    run(scene, 300);
    finger.down({ 100, 20 });
    run(scene, 510);
    QVERIFY(isReordering(scene));
    finger.up();
}

// flutter: widgets/scrollable_helpers.dart:236-320
void tst_ReorderableListView::scrollsAtTheEdge()
{
    Page page;
    page.count = 30;
    SteppedScene scene(page.qml());
    scene.grab();
    ReorderArea *area = areaOf(scene);
    const auto contentY = [&scene] { return listOf(scene)->property("contentY").toDouble(); };
    // to the edge and not beyond it
    QVERIFY(area->dragBy(1, { 0, 200 }));
    run(scene, 100);
    QCOMPARE(contentY(), 0.0);
    // 5 beyond it: 5 in 20 ms, again and again
    QVERIFY(area->dragBy(1, { 0, 205 }));
    scene.step(0);
    scene.step(10);
    QCOMPARE(contentY(), 2.5);
    scene.step(10);
    QCOMPARE(contentY(), 5.0);
    // A frame right on the 20 ms is not past them (flutter:
    // animation/animation_controller.dart:993, widgets/scroll_activity.dart:707-718): the next
    // step begins one frame later
    scene.step(10);
    QCOMPARE(contentY(), 5.0);
    scene.step(10);
    QCOMPARE(contentY(), 7.5);
    scene.step(15);
    QCOMPARE(contentY(), 10.0);
    // the row stays where it is held
    QCOMPARE(seenAt(rowAt(scene, 1)).y(), 255.0);
    // far beyond it: 20
    QVERIFY(area->dragBy(1, { 0, 400 }));
    scene.step(0);
    scene.step(25);
    QCOMPARE(contentY(), 15.0);
    scene.step(25);
    QCOMPARE(contentY(), 35.0);
    // back inside it ends with the step it is in
    QVERIFY(area->dragBy(1, { 0, 100 }));
    run(scene, 100);
    QCOMPARE(contentY(), 55.0);
    // to the end of the list, and to no place beyond it
    QVERIFY(area->dragBy(1, { 0, 400 }));
    run(scene, 2000, 25);
    QCOMPARE(contentY(), 1200.0);
    area->letGo();
    run(scene, 260);
    QCOMPARE(logOf(scene), (QStringList { "start 1", "end 30", "move 1 29" }));
    QCOMPARE(names(scene).last(), QStringLiteral("r1"));
    QCOMPARE(contentY() - listOf(scene)->property("originY").toDouble(), 1200.0);
    QCOMPARE(seenAt(rowAt(scene, 29)), QRectF(0, 250, 300, 50));
}

void tst_ReorderableListView::scrollsBack()
{
    Page page;
    page.count = 30;
    page.list = "topMargin: 10";
    SteppedScene scene(page.qml());
    listOf(scene)->setProperty("contentY", 500.0);
    scene.grab();
    ReorderArea *area = areaOf(scene);
    QVERIFY(area->dragBy(12, { 0, -400 }));
    run(scene, 1000, 25);
    QCOMPARE(listOf(scene)->property("contentY").toDouble(), -10.0);
    area->letGo();
    run(scene, 260);
    QCOMPARE(logOf(scene), (QStringList { "start 12", "end 0", "move 12 0" }));

    // reversed: the first row is at the bottom
    page.list = "verticalLayoutDirection: ListView.BottomToTop";
    SteppedScene reversed(page.qml());
    reversed.grab();
    const double start = listOf(reversed)->property("contentY").toDouble();
    QVERIFY(areaOf(reversed)->dragBy(1, { 0, -400 }));
    reversed.step(0);
    run(reversed, 75, 25);
    QCOMPARE(listOf(reversed)->property("contentY").toDouble(), start - 60.0);
    run(reversed, 2000, 25);
    QCOMPARE(listOf(reversed)->property("contentY").toDouble(), start - 1200.0);
    areaOf(reversed)->letGo();
    run(reversed, 260);
    QCOMPARE(names(reversed).last(), QStringLiteral("r1"));
}

void tst_ReorderableListView::scrollerVelocity()
{
    for (const int scalar : { 25, 0 }) {
        Page page;
        page.count = 30;
        page.list = "autoScrollerVelocityScalar: " + QByteArray::number(scalar);
        SteppedScene scene(page.qml());
        scene.grab();
        QVERIFY(areaOf(scene)->dragBy(1, { 0, 400 }));
        scene.step(0);
        scene.step(20);
        QCOMPARE(listOf(scene)->property("contentY").toDouble(), scalar ? 10.0 : 0.0);
        run(scene, 20);
        QCOMPARE(listOf(scene)->property("contentY").toDouble(), scalar ? 20.0 : 0.0);
    }
}

// A row is scrolled far out of the part of the list in which there are delegates, also out of the
// way the list reuses them: it is the same one, and lands
void tst_ReorderableListView::rowScrolledAway()
{
    for (const QByteArray more : { "cacheBuffer: 0", "cacheBuffer: 0; reuseItems: true" }) {
        Page page;
        page.count = 60;
        page.list = more;
        page.delegate = "property int born: 0; Component.onCompleted: row.born = row.index + 1\n"
                        "Component.onDestruction: if (row.name === \"r1\") list.tell(\"gone\")";
        SteppedScene scene(page.qml());
        scene.grab();
        const QPointer<QQuickItem> row = THERE(rowAt(scene, 1));
        Finger finger(scene, m_touch);
        finger.down({ 100, 75 });
        run(scene, 510);
        SKIP_IF_ACTIVATION_LOST(scene);
        // 20 beyond the edge, which is the most a step scrolls by (flutter:
        // widgets/scrollable_helpers.dart:256, 298-304)
        finger.by(0, 220);
        run(scene, 1500, 25);
        QVERIFY(listOf(scene)->property("contentY").toDouble() > 1000.0);
        QCOMPARE(rowAt(scene, 1), row);
        QCOMPARE(seenAt(row).y(), 270.0);
        finger.by(0, -110);
        run(scene, 300);
        finger.up();
        run(scene, 260);
        QCOMPARE(logOf(scene).size(), 3);
        QVERIFY(!logOf(scene).contains(QStringLiteral("gone")));
        QCOMPARE(names(scene).count(QStringLiteral("r1")), 1);
        const qsizetype to = names(scene).indexOf(QStringLiteral("r1"));
        QCOMPARE(rowAt(scene, int(to)), row);
        QCOMPARE(seenAt(row).size(), QSizeF(300, 50));
        QVERIFY(QRectF(0, 0, 300, 300).contains(seenAt(row)));
    }
}

void tst_ReorderableListView::scrollsInOtherLayouts_data()
{
    QTest::addColumn<QByteArray>("list");
    QTest::addColumn<bool>("horizontal");
    // the way that leads to rows with higher indexes
    QTest::addColumn<int>("way");
    QTest::newRow("header") << QByteArray("header: Item { width: 40; height: 40 }") << false << 1;
    QTest::newRow("horizontal") << QByteArray("orientation: ListView.Horizontal") << true << 1;
    QTest::newRow("right to left")
            << QByteArray("orientation: ListView.Horizontal; layoutDirection: Qt.RightToLeft")
            << true << -1;
    QTest::newRow("bottom to top")
            << QByteArray("verticalLayoutDirection: ListView.BottomToTop") << false << -1;
}

void tst_ReorderableListView::scrollsInOtherLayouts()
{
    QFETCH(QByteArray, list);
    QFETCH(bool, horizontal);
    QFETCH(int, way);
    Page page;
    page.count = 30;
    page.list = list;
    SteppedScene scene(page.qml());
    scene.grab();
    ReorderArea *area = areaOf(scene);
    const auto position = [&scene, horizontal] {
        return listOf(scene)->property(horizontal ? "contentX" : "contentY").toDouble();
    };
    const auto drag = [area, horizontal](double by) {
        return area->dragBy(1, horizontal ? QPointF(by, 0) : QPointF(0, by));
    };
    const double start = position();
    // the far edge of the row is 5 beyond the edge of the view
    const QRectF row = seenAt(rowAt(scene, 1));
    const double low = horizontal ? row.x() : row.y();
    QVERIFY(drag(way > 0 ? 255.0 - low : -5.0 - low));
    scene.step(0);
    scene.step(20);
    QCOMPARE(position(), start + 5.0 * way);
    QVERIFY(drag(400.0 * way));
    run(scene, 4000, 25);
    // from one end of the list to the other
    const double all = 30 * 50.0 - 300.0 + (list.contains("header") ? 40.0 : 0.0);
    QCOMPARE(position(), start + all * way);
    area->letGo();
    run(scene, 260);
    QCOMPARE(logOf(scene).last(), QStringLiteral("move 1 29"));
}

// How a row is drawn is another matter than where it is: a ListView hides what is out of its view
// by the place it has in the content. During the scrolling, during the way back and after it.
void tst_ReorderableListView::rowIsDrawnWhereverItIs()
{
    Page page;
    page.count = 60;
    page.delegate = "Rectangle { anchors.fill: parent; color: row.name === \"r1\" ? \"#ff0000\" "
                    ": \"#0000ff\" }";
    SteppedScene scene(page.qml());
    scene.grab();
    ReorderArea *area = areaOf(scene);
    QQuickItem *row = THERE(rowAt(scene, 1));
    const auto isDrawn = [&scene, row] {
        const QPointF at = seenAt(row).intersected(QRectF(0, 0, 300, 300)).center();
        return SteppedScene::colorAt(scene.grab(), at.x(), at.y()) == QColor(255, 0, 0);
    };
    QVERIFY(area->dragBy(1, { 0, 210 }));
    scene.step(0);
    for (int i = 0; i < 40; ++i) {
        scene.step(25);
        QVERIFY2(isDrawn(), qPrintable(QStringLiteral("frame %1 of the scrolling").arg(i)));
    }
    QVERIFY(listOf(scene)->property("contentY").toDouble() > 300.0);
    QVERIFY(area->dragBy(1, { 0, 80 }));
    scene.step(0);
    for (int i = 0; i < 20; ++i) {
        scene.step(25);
        QVERIFY(isDrawn());
    }
    area->letGo();
    scene.step(0);
    for (int i = 0; i < 24; ++i) {
        scene.step(10);
        QVERIFY(isReordering(scene));
        QVERIFY2(isDrawn(), qPrintable(QStringLiteral("frame %1 of the landing").arg(i)));
    }
    scene.step(20);
    QVERIFY(!isReordering(scene));
    QVERIFY(isDrawn());
}

void tst_ReorderableListView::dropKeepsTheRowsInSight_data()
{
    QTest::addColumn<QByteArray>("list");
    QTest::addColumn<bool>("fromBefore");
    const struct { const char *name; QByteArray list; } layouts[] = {
        { "down", {} },
        { "spacing and header", "spacing: 6; header: Item { width: 40; height: 40 }" },
        { "bottom to top", "verticalLayoutDirection: ListView.BottomToTop" },
        { "horizontal", "orientation: ListView.Horizontal" },
        { "right to left", "orientation: ListView.Horizontal; layoutDirection: Qt.RightToLeft" },
        { "no buffer", "cacheBuffer: 0" },
        { "handles", "Theme.platform: Theme.MacOS" },
    };
    for (const auto &layout : layouts) {
        QTest::addRow("%s, from before the view", layout.name) << layout.list << true;
        QTest::addRow("%s, from behind the view", layout.name) << layout.list << false;
    }
}

// A row from beyond the view is dropped in sight: every row in sight is where it was in the
// picture before
void tst_ReorderableListView::dropKeepsTheRowsInSight()
{
    QFETCH(QByteArray, list);
    QFETCH(bool, fromBefore);
    Page page;
    page.count = 60;
    page.list = list;
    const bool horizontal = list.contains("Horizontal");
    const bool turned = list.contains("BottomToTop") || list.contains("RightToLeft");
    SteppedScene scene(page.qml());
    scene.grab();
    const char *position = horizontal ? "contentX" : "contentY";
    QQuickItem *view = listOf(scene);
    const double start = view->property(position).toDouble();
    const int towards = turned ? -1 : 1;
    view->setProperty(position, start + 1000.0 * towards);
    scene.grab();
    ReorderArea *area = areaOf(scene);
    QMetaObject::invokeMethod(view, "forceLayout");
    // one in the middle of the view
    int from = -1;
    for (int i = 0; i < 60 && from < 0; ++i) {
        if (const QQuickItem *row = rowAt(scene, i); row && seenAt(row).contains(150, 150))
            from = i;
    }
    QVERIFY(from > 0);
    const QQuickItem *row = THERE(rowAt(scene, from));
    const double way = (fromBefore ? 1.0 : -1.0) * towards;
    const auto drag = [area, from, horizontal](double by) {
        return area->dragBy(from, horizontal ? QPointF(by, 0) : QPointF(0, by));
    };
    QVERIFY(drag(way * 300.0));
    run(scene, 600, 25);
    QVERIFY(std::abs(view->property(position).toDouble() - start - 1000.0 * towards) > 400.0);
    QVERIFY(drag(way * 17.0));
    run(scene, 300);
    const double held = horizontal ? seenAt(row).x() : seenAt(row).y();
    area->letGo();
    run(scene, 249, 83);
    QVERIFY(isReordering(scene));
    const QRectF window(0, 0, 300, 300);
    QHash<QString, QRectF> before;
    for (int i = 0; i < 60; ++i) {
        const QQuickItem *other = rowAt(scene, i);
        if (other && window.intersects(seenAt(other)))
            before.insert(other->objectName(), seenAt(other));
    }
    QVERIFY(before.contains(row->objectName()));
    QVERIFY(before.size() >= 5);
    scene.step(2);
    QVERIFY(!isReordering(scene));
    scene.grab();
    QVERIFY(rowAt(scene, from) != row);
    int found = 0;
    for (int i = 0; i < 60; ++i) {
        const QQuickItem *other = rowAt(scene, i);
        if (!other || !before.contains(other->objectName()))
            continue;
        ++found;
        const QRectF was = before.value(other->objectName());
        const double way = held - (horizontal ? seenAt(other).x() : seenAt(other).y());
        const double most = other == row ? leftAtTheEnd(way) : 0.01;
        QVERIFY(near(seenAt(other).x(), was.x(), most));
        QVERIFY(near(seenAt(other).y(), was.y(), most));
    }
    QCOMPARE(found, before.size());
    // and at rest
    const double rest = view->property(position).toDouble();
    run(scene, 200);
    QCOMPARE(view->property(position).toDouble(), rest);
}

void tst_ReorderableListView::dropWithoutAMoveDoesNotScroll()
{
    Page page;
    page.count = 60;
    page.moves = false;
    SteppedScene scene(page.qml());
    scene.grab();
    ReorderArea *area = areaOf(scene);
    QVERIFY(area->dragBy(1, { 0, 230 }));
    run(scene, 600, 25);
    QVERIFY(area->dragBy(1, { 0, 80 }));
    run(scene, 300);
    const double position = listOf(scene)->property("contentY").toDouble();
    QVERIFY(position > 300.0);
    area->letGo();
    run(scene, 300);
    QCOMPARE(logOf(scene).size(), 3);
    QCOMPARE(listOf(scene)->property("contentY").toDouble(), position);
    QCOMPARE(names(scene).at(1), QStringLiteral("r1"));
}

void tst_ReorderableListView::dropDoesNotScroll_data()
{
    QTest::addColumn<QByteArray>("list");
    QTest::addColumn<bool>("wheel");
    QTest::addColumn<bool>("scrolls");
    // the row was moved over the edge of the view: where the drop left it, by just its height
    QTest::newRow("else it does") << QByteArray() << false << true;
    QTest::newRow("being scrolled") << QByteArray() << true << false;
    QTest::newRow("transition")
            << QByteArray("move: Transition { NumberAnimation { property: \"y\"; duration: 100 } }")
            << false << false;
    QTest::newRow("transition, switched off")
            << QByteArray("move: Transition { enabled: false\n"
                          "NumberAnimation { property: \"y\"; duration: 100 } }")
            << false << true;
    QTest::newRow("out and in again")
            << QByteArray("Connections { target: list; function onReorderItem(from, to) {\n"
                          "const song = songs.get(from)\n"
                          "const next = { name: song.name, extent: song.extent }\n"
                          "songs.remove(from); songs.insert(to, next) } }")
            << false << false;
}

// The cases in which the list is left as it is after a drop (ReorderableListView.qml)
void tst_ReorderableListView::dropDoesNotScroll()
{
    QFETCH(QByteArray, list);
    QFETCH(bool, wheel);
    QFETCH(bool, scrolls);
    Page page;
    page.count = 60;
    page.list = list;
    page.moves = !list.contains("Connections");
    SteppedScene scene(page.qml());
    QVERIFY(scene.isValid());
    scene.grab();
    QQuickItem *view = listOf(scene);
    view->setProperty("contentY", 1000.0);
    scene.grab();
    const auto contentY = [view] { return view->property("contentY").toDouble(); };
    ReorderArea *area = areaOf(scene);
    QVERIFY(area->dragBy(22, { 0, 300 }));
    run(scene, 600, 25);
    QVERIFY(contentY() > 1400.0);
    QVERIFY(area->dragBy(22, { 0, 17 }));
    run(scene, 300);
    area->letGo();
    run(scene, 200, 50);
    if (wheel) {
        QQuickWindow *window = scene.root()->window();
        const QPointF at(100, 150);
        QWheelEvent event(at, window->mapToGlobal(at), QPoint(), QPoint(0, -120), Qt::NoButton,
                          Qt::NoModifier, Qt::NoScrollPhase, false);
        event.setTimestamp(QTest::lastMouseTimestamp + 1000);
        QCoreApplication::sendEvent(window, &event);
    }
    scene.step(0);
    scene.step(49);
    QVERIFY(isReordering(scene));
    QCOMPARE(view->property("moving").toBool(), wheel);
    const double before = contentY();
    scene.step(2);
    QVERIFY(!isReordering(scene));
    QCOMPARE(logOf(scene).size(), 3);
    // what the wheel does in 2 ms is less than 10
    if (scrolls)
        QCOMPARE(std::abs(contentY() - before), 50.0);
    else
        QVERIFY(near(contentY(), before, wheel ? 10.0 : 0.01));
}

// A model of an app in C++, which moves a row or makes everything anew
class Songs : public QAbstractListModel
{
public:
    // Moves a row by another order of its rows, told with that hint
    std::optional<LayoutChangeHint> hint;

    Songs(int count, bool resets) : m_resets(resets)
    {
        for (int i = 0; i < count; ++i)
            m_names.append(QStringLiteral("r%1").arg(i));
    }
    int rowCount(const QModelIndex &parent = {}) const override
    {
        return parent.isValid() ? 0 : int(m_names.size());
    }
    QVariant data(const QModelIndex &index, int) const override
    {
        return m_names.value(index.row());
    }
    QHash<int, QByteArray> roleNames() const override { return { { Qt::DisplayRole, "name" } }; }
    void moveSong(int from, int to)
    {
        if (hint) {
            emit layoutAboutToBeChanged({}, *hint);
            m_names.move(from, to);
            emit layoutChanged({}, *hint);
        } else if (m_resets) {
            beginResetModel();
            m_names.move(from, to);
            endResetModel();
        } else {
            // the index before which it lands, as beginMoveRows() has it
            QVERIFY(beginMoveRows({}, from, from, {}, to > from ? to + 1 : to));
            m_names.move(from, to);
            endMoveRows();
        }
    }
    void remove(int from, int number)
    {
        beginRemoveRows({}, from, from + number - 1);
        m_names.remove(from, number);
        endRemoveRows();
    }
    void add()
    {
        beginInsertRows({}, rowCount(), rowCount());
        m_names.append(QStringLiteral("r%1").arg(m_names.size()));
        endInsertRows();
    }
    void reset()
    {
        beginResetModel();
        endResetModel();
    }

private:
    QStringList m_names;
    bool m_resets;
};

// 60 rows of an array, or of a model that is put into songs
static QByteArray songList(const QByteArray &heights, const QByteArray &list, bool isArray,
                           const QByteArray &afterwards = {})
{
    return "Item { id: page; width: 300; height: 300; Theme.platform: Theme.IOS\n"
           "property var songs: null\n"
           "readonly property var heights: " + heights + "\n"
           "ReorderableListView { id: list; objectName: \"list\"; anchors.fill: parent\n"
           "property var items: Array.from({ length: 60 }, (_, i) => \"r\" + i)\n"
           "model: " + QByteArray(isArray ? "list.items" : "page.songs") + "\n"
           "delegate: Item { id: row; required property string "
           + QByteArray(isArray ? "modelData" : "name") + "\n"
           "objectName: row." + QByteArray(isArray ? "modelData" : "name") + "\n"
           "width: 300; height: page.heights[Number(row.objectName.slice(1)) % "
           "page.heights.length] }\n"
           + (isArray ? "onReorderItem: (from, to) => { const next = list.items.slice()\n"
                        "next.splice(to, 0, next.splice(from, 1)[0]); list.items = next\n"
                        + afterwards + " }\n"
                      : QByteArray())
           + list + "} }";
}

// Where the rows in sight are, by their names
static QHash<QString, QRectF> rowsInSight(const SteppedScene &scene)
{
    QHash<QString, QRectF> found;
    for (int i = 0; i < 60; ++i) {
        const QQuickItem *row = rowAt(scene, i);
        if (row && QRectF(0, 0, 300, 300).intersects(seenAt(row)))
            found.insert(row->objectName(), seenAt(row));
    }
    return found;
}

void tst_ReorderableListView::rowsMadeAnew_data()
{
    QTest::addColumn<QByteArray>("model");
    QTest::addColumn<QByteArray>("heights");
    QTest::addColumn<QByteArray>("list");
    QTest::addColumn<int>("place");
    const struct { const char *name; QByteArray heights; QByteArray list; int place; } cases[] = {
        { "scrolled", "[50]", {}, 1000 },
        { "at the beginning", "[50]", {}, 0 },
        { "at the end", "[50]", {}, 2700 },
        { "heights", "[30, 70, 45, 60]", {}, 1000 },
        { "header", "[50]", "spacing: 6; topMargin: 8; header: Item { width: 40; height: 40 "
          "}", 1000 },
        { "bottom to top", "[50]", "verticalLayoutDirection: ListView.BottomToTop", -1300 },
        { "populate off", "[50]", "populate: Transition { enabled: false; NumberAnimation { "
          "property: \"y\"; duration: 100 } }", 1000 },
    };
    for (const char *model : { "array", "resets", "moves", "another order" }) {
        for (const auto &one : cases)
            QTest::addRow("%s, %s", model, one.name)
                    << QByteArray(model) << one.heights << one.list << one.place;
    }
}

// Every row in sight is where it was in the picture before, whatever the model does to move one:
// the source's list stays where it was scrolled to
void tst_ReorderableListView::rowsMadeAnew()
{
    QFETCH(QByteArray, model);
    QFETCH(QByteArray, heights);
    QFETCH(QByteArray, list);
    QFETCH(int, place);
    Songs songs(60, model == "resets");
    if (model == "another order")
        songs.hint = QAbstractItemModel::NoLayoutChangeHint;
    SteppedScene scene(songList(heights, list, model == "array"));
    QVERIFY(scene.isValid());
    ReorderArea *area = areaOf(scene);
    if (model != "array") {
        scene.root()->setProperty("songs", QVariant::fromValue<QObject *>(&songs));
        connect(area, &ReorderArea::moved, &songs, &Songs::moveSong);
    }
    scene.grab();
    QQuickItem *view = listOf(scene);
    if (place != 0)
        view->setProperty("contentY", double(place));
    scene.grab();
    int from = -1;
    for (int i = 0; i < 60 && from < 0; ++i) {
        if (const QQuickItem *row = rowAt(scene, i); row && seenAt(row).contains(150, 100))
            from = i;
    }
    QVERIFY(from >= 0);
    const QString name = THERE(rowAt(scene, from))->objectName();
    QVERIFY(dragTo(area, from, 0.0, 105.0));
    run(scene, 300);
    const double held = seenAt(rowAt(scene, from)).y();
    area->letGo();
    run(scene, 249, 83);
    QVERIFY(isReordering(scene));
    const QHash<QString, QRectF> before = rowsInSight(scene);
    QVERIFY(before.contains(name));
    QVERIFY(before.size() >= 5);
    // at once, before there is a picture, and in the ones after it
    for (int pictures = 0; pictures < 3; ++pictures) {
        if (pictures == 0)
            scene.step(2);
        else
            run(scene, 100);
        QVERIFY(!isReordering(scene));
        QVERIFY(THERE(rowAt(scene, from))->objectName() != name);
        const QHash<QString, QRectF> after = rowsInSight(scene);
        for (auto row = before.cbegin(); row != before.cend(); ++row) {
            QVERIFY2(after.contains(row.key()), qPrintable(row.key()));
            const double y = after.value(row.key()).y();
            QVERIFY(near(y, row.value().y(), row.key() == name ? leftAtTheEnd(held - y) : 0.01));
        }
    }
}

// The same for a move without a drag, over the edge of the view
void tst_ReorderableListView::moveKeepsThePlace()
{
    SteppedScene scene(songList("[50]", {}, true));
    QVERIFY(scene.isValid());
    scene.grab();
    QQuickItem *view = listOf(scene);
    view->setProperty("contentY", 1010.0);
    scene.grab();
    QMetaObject::invokeMethod(view, "moveToEnd", Q_ARG(int, 22));
    QCOMPARE(view->property("contentY").toDouble() - view->property("originY").toDouble(), 1010.0);
    // the row behind it has come up
    QCOMPARE(THERE(rowAt(scene, 22))->objectName(), QStringLiteral("r23"));
    QCOMPARE(seenAt(rowAt(scene, 22)).y(), 90.0);
}

// A model that says it was sorted keeps its rows, so that an app can scroll to the beginning too
void tst_ReorderableListView::appScrollsWithASortedModel()
{
    Songs songs(60, false);
    songs.hint = QAbstractItemModel::VerticalSortHint;
    SteppedScene scene(songList("[50]", {}, false));
    QVERIFY(scene.isValid());
    scene.root()->setProperty("songs", QVariant::fromValue<QObject *>(&songs));
    scene.grab();
    QQuickItem *view = listOf(scene);
    ReorderArea *area = areaOf(scene);
    connect(area, &ReorderArea::moved, &songs, [&songs, view](int from, int to) {
        songs.moveSong(from, to);
        QMetaObject::invokeMethod(view, "positionViewAtBeginning");
    });
    view->setProperty("contentY", 1000.0);
    scene.grab();
    QVERIFY(dragTo(area, 22, 0.0, 105.0));
    run(scene, 300);
    area->letGo();
    run(scene, 260);
    QVERIFY(!isReordering(scene));
    QCOMPARE(view->property("contentY").toDouble() - view->property("originY").toDouble(), 0.0);
}

void tst_ReorderableListView::appScrolls_data()
{
    QTest::addColumn<bool>("isArray");
    QTest::addColumn<QByteArray>("scroll");
    QTest::addColumn<double>("place");
    QTest::newRow("array") << true << QByteArray("list.positionViewAtIndex(40, 0)") << 2000.0;
    QTest::newRow("array, to the beginning later")
            << true << QByteArray("Qt.callLater(list.positionViewAtBeginning)") << 0.0;
    QTest::newRow("moves") << false << QByteArray("list.positionViewAtIndex(40, 0)") << 2000.0;
    QTest::newRow("moves, to the beginning")
            << false << QByteArray("list.positionViewAtBeginning()") << 0.0;
}

// An app that scrolls when it is told of the move has the list where it scrolled it to
void tst_ReorderableListView::appScrolls()
{
    QFETCH(bool, isArray);
    QFETCH(QByteArray, scroll);
    QFETCH(double, place);
    Page page;
    page.count = 60;
    page.moves = false;
    page.list = "Connections { target: list; function onReorderItem(from, to) {\n"
                "songs.move(from, to, 1); " + scroll + " } }";
    SteppedScene scene(isArray ? songList("[50]", {}, true, scroll) : page.qml());
    QVERIFY(scene.isValid());
    scene.grab();
    QQuickItem *view = listOf(scene);
    view->setProperty("contentY", 1000.0);
    scene.grab();
    ReorderArea *area = areaOf(scene);
    // from beyond the view, so that a list that moves its rows would be scrolled too
    QVERIFY(area->dragBy(22, { 0, 300 }));
    run(scene, 600, 25);
    QVERIFY(area->dragBy(22, { 0, 17 }));
    run(scene, 300);
    area->letGo();
    run(scene, 260);
    QVERIFY(!isReordering(scene));
    run(scene, 100);
    QCOMPARE(view->property("contentY").toDouble() - view->property("originY").toDouble(), place);
}

void tst_ReorderableListView::letGoWhileItScrolls_data()
{
    QTest::addColumn<QByteArray>("list");
    QTest::addColumn<double>("way");
    const QByteArray turned = "cacheBuffer: 0; verticalLayoutDirection: ListView.BottomToTop";
    QTest::newRow("up") << QByteArray("cacheBuffer: 0") << -400.0;
    QTest::newRow("bottom to top") << turned << 400.0;
    QTest::newRow("bottom to top, up") << turned << -400.0;
}

// Held wholly beyond the edge towards which the list scrolls to its first rows, where it makes no
// rows before they are in sight: the row goes to the edge, and not back to its old place
void tst_ReorderableListView::letGoWhileItScrolls()
{
    QFETCH(QByteArray, list);
    QFETCH(double, way);
    const bool isTurned = list.contains("BottomToTop");
    const bool goesDown = way > 0.0;
    Page page;
    page.count = 60;
    page.list = list;
    SteppedScene scene(page.qml());
    scene.grab();
    QQuickItem *view = listOf(scene);
    view->setProperty("contentY",
                      view->property("contentY").toDouble() + (isTurned ? -1500.0 : 1500.0));
    scene.grab();
    ReorderArea *area = areaOf(scene);
    const QQuickItem *row = THERE(rowAt(scene, 33));
    QVERIFY(area->dragBy(33, { 0, way }));
    run(scene, 500, 25);
    const double held = seenAt(row).y();
    QVERIFY(goesDown ? held >= 300.0 : held <= -50.0);
    area->letGo();
    scene.step(0);
    double last = held;
    for (int i = 0; i < 12; ++i) {
        scene.step(20);
        scene.grab();
        const double now = seenAt(row).y();
        // on, and no further than into the view
        QVERIFY(goesDown ? now <= last + 0.01 : now >= last - 0.01);
        QVERIFY(goesDown ? now >= 200.0 : now <= 50.0);
        last = now;
    }
    scene.step(9);
    scene.grab();
    QVERIFY(isReordering(scene));
    last = seenAt(row).y();
    scene.step(2);
    scene.grab();
    QVERIFY(!isReordering(scene));
    // right above the view a list from the bottom to the top has no row any more
    const double place = isTurned && !goesDown ? -50.0 : seenAt(row).y();
    QVERIFY(near(place, last, leftAtTheEnd(held - place)));
}

// An app that moves its row later than in the handler has it back for that time
void tst_ReorderableListView::movedLater()
{
    Page page;
    page.moves = false;
    page.list = "function later() { songs.move(1, 2, 1) }";
    SteppedScene scene(page.qml());
    ReorderArea *area = areaOf(scene);
    QVERIFY(area->dragBy(1, { 0, 30 }));
    run(scene, 300);
    area->letGo();
    run(scene, 260);
    QCOMPARE(logOf(scene).last(), QStringLiteral("move 1 2"));
    QCOMPARE(seenAt(rowAt(scene, 1)).y(), 50.0);
    QMetaObject::invokeMethod(listOf(scene), "later");
    scene.grab();
    QCOMPARE(names(scene).at(2), QStringLiteral("r1"));
    for (int i = 0; i < 6; ++i)
        QCOMPARE(seenAt(rowAt(scene, i)), QRectF(0, 50 * i, 300, 50));
}

void tst_ReorderableListView::longList_data()
{
    QTest::addColumn<bool>("buffer");
    QTest::newRow("no buffer") << false;
    QTest::newRow("buffer") << true;
}

// The source looks at the rows it has registered, those the viewport has made: the view and 250
// pixels at both of its ends (flutter: rendering/viewport.dart:289, 2170), once for a step of the
// scrolling and once more when the gap moves (RL:1032-1039, 1052, 1112). That is a number that
// grows neither with the way that was scrolled nor with the rows there are. The part looks at more
// rows and more often in a frame, but its number is as constant.
//
// A ListView makes the rows of its cacheBuffer when it has the time, by the real clock. So the
// number is asked for without a buffer; with the default one the table is printed, each frame begun
// when no more rows are made.
void tst_ReorderableListView::longList()
{
    QFETCH(bool, buffer);
    struct Found
    {
        int place;
        int most = 0;
        double mean = 0.0;
        int made = 0;
        bool filled = true;
    };
    const auto asked = [buffer](int count, const QList<int> &places) {
        Page page;
        page.platform = "MacOS";
        page.count = count;
        page.delegate = "Component.onCompleted: ++list.made\n";
        // it finds a new row fast, so that the test itself does not take the longer the further it
        // is
        page.list = "property int asked: 0; property int made: 0; property Item dragged: null\n"
                    "function itemAtIndex(index: int): Item { ++list.asked\n"
                    "if (list.dragged && index === 22) return list.dragged\n"
                    "const rows = list.contentItem.children\n"
                    "for (let i = rows.length - 1; i >= 0; --i) {\n"
                    "const child = rows[i]\n"
                    "if (child.name !== undefined && child.index === index)\n"
                    "return list.reordering || child.y + 50 > list.contentY - 400 ? child : null "
                    "}\n"
                    "return null }\n";
        if (!buffer)
            page.list += "cacheBuffer: 0\n";
        SteppedScene scene(page.qml());
        scene.grab();
        QQuickItem *list = listOf(scene);
        const auto made = [list] { return list->property("made").toInt(); };
        // until no more rows are made, whether that came to an end
        const auto fill = [&scene, &made, buffer] {
            int same = buffer ? 0 : 3;
            for (int i = 0; i < 200 && same < 3; ++i) {
                const int before = made();
                QTest::qWait(1);
                scene.grab();
                same = made() == before ? same + 1 : 0;
            }
            return same >= 3;
        };
        const auto frames = [&scene, &fill, list](int number, Found *found) {
            int sum = 0;
            for (int i = 0; i < number && !QTest::currentTestFailed(); ++i) {
                found->filled = fill() && found->filled;
                list->setProperty("asked", 0);
                scene.step(25);
                scene.grab();
                const int now = list->property("asked").toInt();
                // of a list that asks for all its rows the rest would take minutes
                if (now > 1000)
                    QTest::qFail("more than 1000 questions in a frame", __FILE__, __LINE__);
                found->most = std::max(found->most, now);
                sum += now;
            }
            found->mean = double(sum) / number;
        };
        const auto scrollTo = [&scene, list](int place) {
            while (list->property("contentY").toDouble() < place) {
                list->setProperty("contentY", list->property("contentY").toDouble() + 250.0);
                scene.grab();
            }
        };
        QList<Found> all;
        scrollTo(1000);
        QQuickItem *dragged = nullptr;
        QMetaObject::invokeMethod(list, "itemAtIndex", Q_RETURN_ARG(QQuickItem *, dragged),
                                  Q_ARG(int, 22));
        if (!dragged)
            return all;
        list->setProperty("dragged", QVariant::fromValue(dragged));
        ReorderArea *area = areaOf(scene);
        for (const int place : places) {
            Found onTheWay { 0 };
            // held in the view, where the list does not scroll by itself, on the way there
            if (!area->dragBy(22, { 0, 0 }))
                return all;
            frames(5, &onTheWay);
            if (QTest::currentTestFailed())
                return all;
            scrollTo(place);
            // In a frame in which the gap moves and rows are made it asks more than in others: 100
            // frames, 40 rows, have some of each
            if (!area->dragBy(22, { 0, 400 }))
                return all;
            frames(5, &onTheWay);
            if (QTest::currentTestFailed())
                return all;
            Found found { place };
            const int before = made();
            frames(100, &found);
            found.made = made() - before;
            if (list->property("contentY").toDouble() < place + 1900.0)
                return all;
            qInfo("%d rows, from %d: at most %d questions in a frame, %.2f on average, "
                  "%d rows made, buffer %s",
                  count, place, found.most, found.mean, found.made,
                  !buffer ? "none" : found.filled ? "filled" : "not filled");
            all.append(found);
        }
        return all;
    };
    const QList<Found> many = asked(3000, { 1000, 5000, 20000, 100000 });
    const QList<Found> few = asked(300, { 1000, 5000 });
    QCOMPARE(many.size(), 4);
    QCOMPARE(few.size(), 2);
    QVERIFY(many.first().most > 0);
    if (buffer)
        QSKIP("With the default buffer the number is measured and not asked for: see the table.");
    for (const Found &found : many + few)
        QCOMPARE(found.most, many.first().most);
}

// The list hides a row by its own place: no handle stands alone where the gap shifts one in
void tst_ReorderableListView::handleGoesWithItsRow_data()
{
    QTest::addColumn<double>("way");
    QTest::newRow("at the edge") << 230.0;
    // the gap is behind the edge then, and shifts rows into the view whose own place is beyond it
    QTest::newRow("beyond the edge") << 450.0;
}

void tst_ReorderableListView::handleGoesWithItsRow()
{
    QFETCH(double, way);
    Page page;
    page.platform = "MacOS";
    page.count = 60;
    SteppedScene scene(page.qml());
    scene.grab();
    ReorderArea *area = areaOf(scene);
    QVERIFY(area->dragBy(1, { 0, way }));
    int shiftedIn = 0;
    for (int i = 0; i < 25; ++i) {
        run(scene, 25, 25);
        const double from = listOf(scene)->property("contentY").toDouble();
        for (int index = 2; index < 60; ++index) {
            const QQuickItem *row = rowAt(scene, index);
            if (row && row->y() > from + 300.0 && seenAt(row).y() < 300.0)
                ++shiftedIn;
        }
        int shown = 0;
        for (int index = 0; index < 60; ++index) {
            const QQuickItem *handle = area->handleAt(index);
            if (index == 1 || !handle || !handle->isVisible())
                continue;
            ++shown;
            const QQuickItem *row = THERE(rowAt(scene, index));
            QVERIFY(row->y() + row->height() >= from && row->y() <= from + 300.0);
        }
        QVERIFY(shown >= 4);
    }
    QVERIFY(THERE(area->handleAt(1))->isVisible());
    // the way has what it is there for
    if (way > 300.0)
        QVERIFY(shiftedIn > 0);
}

// Each row in sight lies where it will lie after the drop, also those the scrolling has brought
// (not as in the source, RL:875-884)
// With reuseItems a row that left the view comes back with another index, and with what the area
// made for it. Twice scrolled in one frame, it does so before the area looks. It stands where its
// new index has it at once, with the gap or without, and never on the way its old index was on.
void tst_ReorderableListView::rowsAreUsedAgain_data()
{
    QTest::addColumn<double>("way");
    QTest::addColumn<double>("scroll");
    QTest::addColumn<bool>("goesBack");
    QTest::newRow("lower edge") << 130.0 << 60.0 << false;
    QTest::newRow("upper edge") << -180.0 << -60.0 << false;
    // The rows that made room go back to their places, and leave the view on that way. Those that
    // come at the other end have the same place to go to. In the source they are new items, and a
    // new one stands where it belongs without a motion (reorderable_list.dart:874-877, 1269-1273).
    QTest::newRow("on the way back") << -120.0 << 155.0 << true;
}

void tst_ReorderableListView::rowsAreUsedAgain()
{
    QFETCH(double, way);
    QFETCH(double, scroll);
    QFETCH(bool, goesBack);
    Page page;
    page.count = 80;
    page.list = "cacheBuffer: 0; reuseItems: true";
    SteppedScene scene(page.qml());
    scene.grab();
    QQuickItem *list = listOf(scene);
    const auto position = [list] { return list->property("contentY").toDouble(); };
    list->setProperty("contentY", 1500.0);
    scene.grab();
    ReorderArea *area = areaOf(scene);
    QVERIFY(area->dragBy(33, { 0, way }));
    if (goesBack) {
        run(scene, 300, 25);
        QCOMPARE(position(), 1500.0);
        QCOMPARE(seenAt(rowAt(scene, 32)).y(), 150.0);
        // past its middle: right at the old place the gap stays (RL:1094-1099)
        QVERIFY(area->dragBy(33, { 0, 30 }));
    }
    run(scene, 50, 25);
    QHash<const QQuickItem *, int> before;
    int used = 0;
    bool isShiftedOneUsed = false;
    const auto look = [&] {
        for (int index = 0; index < page.count; ++index) {
            const QQuickItem *row = index == 33 ? nullptr : rowAt(scene, index);
            if (!row)
                continue;
            const int old = before.value(row, index);
            before.insert(row, index);
            if (old == index)
                continue;
            ++used;
            isShiftedOneUsed |= old == 32;
            const double shift = seenAt(row).y() - (row->y() - position());
            QVERIFY2(shift == 0.0 || std::abs(shift) == 50.0,
                     qPrintable(QStringLiteral("row %1, which was %2, is %3 beside its place")
                                        .arg(index).arg(old).arg(shift)));
        }
    };
    look();
    if (goesBack) {
        const double place = seenAt(rowAt(scene, 32)).y();
        QVERIFY(place > 100.0 && place < 150.0);
    }
    for (int i = 0; i < (goesBack ? 1 : 12); ++i) {
        list->setProperty("contentY", position() + scroll);
        list->setProperty("contentY", position() + scroll);
        scene.grab();
        look();
        scene.step(25);
        scene.grab();
        look();
        if (QTest::currentTestFailed())
            return;
    }
    QVERIFY(area->isHeld());
    QVERIFY(used > 0);
    // the one that is on its way when it leaves
    if (goesBack)
        QVERIFY(isShiftedOneUsed);
}

// The rows between the old place and the gap have made room. Those that were farther from the view
// than its own height, and are in it by two jumps in one frame, have it at once also where the gap
// moves in that frame, and do not come in on their way over the next ones.
void tst_ReorderableListView::rowsComeBackWithTheGap()
{
    Page page;
    page.count = 80;
    page.list = "cacheBuffer: 0";
    SteppedScene scene(page.qml());
    scene.grab();
    QQuickItem *list = listOf(scene);
    const auto position = [list] { return list->property("contentY").toDouble(); };
    const auto shiftOf = [&](const QQuickItem *row) {
        return seenAt(row).y() - (row->y() - position());
    };
    list->setProperty("contentY", 1500.0);
    scene.grab();
    ReorderArea *area = areaOf(scene);
    QVERIFY(area->dragBy(33, { 0, 0 }));
    for (int i = 0; i < 5; ++i) {
        list->setProperty("contentY", position() + 250.0);
        run(scene, 25, 25);
    }
    QVERIFY(area->dragBy(33, { 0, 1 }));
    run(scene, 300, 25);
    QCOMPARE(position(), 2750.0);
    QCOMPARE(shiftOf(THERE(rowAt(scene, 56))), -50.0);
    QCOMPARE(shiftOf(THERE(rowAt(scene, 46))), 0.0);
    list->setProperty("contentY", 2500.0);
    list->setProperty("contentY", 2250.0);
    QVERIFY(area->dragBy(33, { 0, 0 }));
    for (int i = 0; i < 2; ++i) {
        scene.grab();
        for (const int index : { 45, 46, 47 })
            QCOMPARE(shiftOf(THERE(rowAt(scene, index))), -50.0);
        scene.step(25);
    }
    QVERIFY(area->isHeld());
}

// The list jumps back by two steps in one frame, to rows that made room and were far from the view.
void tst_ReorderableListView::gapAfterAJump_data()
{
    QTest::addColumn<bool>("moves");
    QTest::addColumn<int>("insertIndex");
    // Only the pointer and the list's own scrolling move the gap (RL:927-934, 1032-1039)
    QTest::newRow("no move") << false << 58;
    // The dragged row lies from 2310 to 2360, and row 47, which made room, from 2300 to 2350: its
    // start is in the first half of that one (RL:1094-1099)
    QTest::newRow("a move in the same frame") << true << 47;
}

void tst_ReorderableListView::gapAfterAJump()
{
    QFETCH(bool, moves);
    QFETCH(int, insertIndex);
    Page page;
    page.count = 80;
    page.list = "cacheBuffer: 0";
    SteppedScene scene(page.qml());
    scene.grab();
    QQuickItem *list = listOf(scene);
    const auto position = [list] { return list->property("contentY").toDouble(); };
    list->setProperty("contentY", 1500.0);
    scene.grab();
    ReorderArea *area = areaOf(scene);
    QVERIFY(area->dragBy(33, { 0, 0 }));
    for (int i = 0; i < 5; ++i) {
        list->setProperty("contentY", position() + 250.0);
        run(scene, 25, 25);
    }
    // to 2900, beside row 58, whose place that is
    QVERIFY(area->dragBy(33, { 0, 1 }));
    run(scene, 300, 25);
    list->setProperty("contentY", 2500.0);
    list->setProperty("contentY", 2250.0);
    if (moves)
        QVERIFY(area->dragBy(33, { 0, -90 }));
    area->letGo();
    run(scene, 300, 25);
    QCOMPARE(logOf(scene),
             (QStringList { "start 33", "end " + QString::number(insertIndex),
                            QStringLiteral("move 33 %1").arg(insertIndex - 1) }));
}

void tst_ReorderableListView::newRowsHaveTheGap()
{
    Page page;
    page.count = 60;
    page.list = "cacheBuffer: 0";
    page.delegate = "Rectangle { anchors.fill: parent; color: \"#0000ff\" }";
    SteppedScene scene(page.qml());
    listOf(scene)->setProperty("contentY", 1500.0);
    scene.grab();
    ReorderArea *area = areaOf(scene);
    QVERIFY(area->dragBy(33, { 0, -270 }));
    for (int i = 0; i < 40; ++i) {
        run(scene, 25, 25);
        QList<double> places;
        const QImage image = scene.grab();
        const double from = listOf(scene)->property("contentY").toDouble();
        for (int index = 0; index < 60; ++index) {
            const QQuickItem *row = index == 33 ? nullptr : rowAt(scene, index);
            if (!row || seenAt(row).bottom() < 0.0 || seenAt(row).y() > 300.0)
                continue;
            if (!places.isEmpty())
                QVERIFY2(seenAt(row).y() - places.last() >= 50.0 - 0.01,
                         qPrintable(QStringLiteral("row %1 at %2, the one before at %3, frame %4")
                                            .arg(index).arg(seenAt(row).y())
                                            .arg(places.last()).arg(i)));
            places.append(seenAt(row).y());
            // drawn, unless the list hides it by its own place (ReorderableListView.qml), and
            // where the dragged one does not lie over it
            const double middle = seenAt(row).center().y();
            if (row->y() + 50.0 > from + 1.0 && row->y() < from + 299.0 && middle > 0.0
                && middle < 300.0 && !seenAt(rowAt(scene, 33)).contains(150.0, middle))
                QCOMPARE(SteppedScene::colorAt(image, 150, middle), QColor(0, 0, 255));
        }
        QVERIFY(places.size() >= 5);
    }
}

void tst_ReorderableListView::releaseOutsideTheWindow()
{
    SteppedScene scene(Page {}.qml());
    Finger finger(scene, m_touch);
    finger.down({ 100, 75 });
    run(scene, 510);
    SKIP_IF_ACTIVATION_LOST(scene);
    finger.to({ -100, -300 });
    QVERIFY(isReordering(scene));
    QCOMPARE(seenAt(rowAt(scene, 1)).y(), -325.0);
    finger.up();
    run(scene, 260);
    QCOMPARE(logOf(scene), (QStringList { "start 1", "end 0", "move 1 0" }));
}

void tst_ReorderableListView::takenAway_data()
{
    QTest::addColumn<QByteArray>("how");
    // "grab": with the MouseArea in the row Qt has the finger as a mouse too, and takes the grab as
    // that of a mouse
    for (const char *how : { "system", "grab", "grab, no MouseArea", "app", "hidden", "disabled",
                             "removed",
                             "window hidden", "window closed" })
        QTest::newRow(how) << QByteArray(how);
}

// The row goes back at once, and nothing is told (RL:936-940, 869-873)
void tst_ReorderableListView::takenAway()
{
    QFETCH(QByteArray, how);
    Page page;
    page.taps = !how.contains("no MouseArea");
    SteppedScene scene(page.qml());
    Finger finger(scene, m_touch);
    finger.down({ 100, 75 });
    run(scene, 510);
    SKIP_IF_ACTIVATION_LOST(scene);
    finger.by(0, 80);
    run(scene, 100);
    QQuickItem *list = listOf(scene);
    QVERIFY(areaOf(scene)->isWatching());
    if (how == "system") {
        QTouchEvent cancel(QEvent::TouchCancel, m_touch);
        QCoreApplication::sendEvent(scene.root()->window(), &cancel);
    } else if (how.startsWith("grab")) {
        areaOf(scene)->ungrabTouchPoints();
    } else if (how == "app") {
        QMetaObject::invokeMethod(list, "cancelReorder");
    } else if (how == "hidden") {
        list->setVisible(false);
    } else if (how == "disabled") {
        list->setEnabled(false);
    } else if (how == "window hidden") {
        scene.root()->window()->hide();
    } else if (how == "window closed") {
        scene.root()->window()->close();
    } else {
        list->setParentItem(nullptr);
    }
    QVERIFY(!isReordering(scene));
    QVERIFY(!list->property("reorderArea").value<ReorderArea *>()->isWatching());
    if (how.startsWith("window")) {
        scene.root()->window()->show();
        QVERIFY(QTest::qWaitForWindowExposed(scene.root()->window()));
    }
    if (how == "hidden")
        list->setVisible(true);
    else if (how == "removed")
        list->setParentItem(scene.root());
    scene.grab();
    for (int i = 0; i < 6; ++i)
        QCOMPARE(seenAt(rowAt(scene, i)), QRectF(0, 50 * i, 300, 50));
    QCOMPARE(THERE(rowAt(scene, 1))->parentItem(),
             list->property("contentItem").value<QQuickItem *>());
    // the rest of the touch does nothing
    finger.by(0, 20);
    finger.up();
    run(scene, 600);
    QCOMPARE(logOf(scene), QStringList { "start 1" });
    QCOMPARE(names(scene).at(1), QStringLiteral("r1"));
}

void tst_ReorderableListView::pressEnds_data()
{
    QTest::addColumn<QByteArray>("how");
    for (const char *how : { "release", "moved", "scrolled", "system", "hidden", "disabled",
                             "removed", "model", "window hidden" })
        QTest::newRow(how) << QByteArray(how);
}

// Whatever ends a press that has not begun a drag, the events of the application are left alone
// from then on, and no drag begins
void tst_ReorderableListView::pressEnds()
{
    QFETCH(QByteArray, how);
    SteppedScene scene(Page {}.qml());
    ReorderArea *area = areaOf(scene);
    QQuickItem *list = listOf(scene);
    QVERIFY(!area->isWatching());
    Finger finger(scene, m_touch);
    finger.down({ 100, 75 });
    run(scene, 100);
    SKIP_IF_ACTIVATION_LOST(scene);
    QVERIFY(area->isWatching());
    if (how == "release") {
        finger.up();
    } else if (how == "moved") {
        finger.by(19, 0);
    } else if (how == "scrolled") {
        list->setProperty("contentY", 40.0);
    } else if (how == "system") {
        QTouchEvent cancel(QEvent::TouchCancel, m_touch);
        QCoreApplication::sendEvent(scene.root()->window(), &cancel);
    } else if (how == "hidden") {
        list->setVisible(false);
    } else if (how == "disabled") {
        list->setEnabled(false);
    } else if (how == "removed") {
        list->setParentItem(nullptr);
    } else if (how == "model") {
        list->setProperty("model", QVariant());
    } else {
        scene.root()->window()->hide();
    }
    QVERIFY(!area->isWatching());
    if (how == "removed")
        list->setParentItem(scene.root());
    list->setVisible(true);
    list->setEnabled(true);
    scene.step(600);
    QVERIFY(!isReordering(scene));
    if (how != "release")
        finger.up();
    QVERIFY(!logOf(scene).contains(QStringLiteral("start 1")));
}

// Nor after a drop, from the release on
void tst_ReorderableListView::watchesNoLonger()
{
    SteppedScene scene(Page {}.qml());
    Finger finger(scene, m_touch);
    finger.down({ 100, 75 });
    run(scene, 510);
    SKIP_IF_ACTIVATION_LOST(scene);
    finger.by(0, 30);
    QVERIFY(areaOf(scene)->isWatching());
    finger.up();
    QVERIFY(isReordering(scene));
    QVERIFY(!areaOf(scene)->isWatching());
    run(scene, 260);
    QVERIFY(!areaOf(scene)->isWatching());
}

// The list is destroyed under a press: listGoes() has it with a drag
void tst_ReorderableListView::goesWhilePressed()
{
    SteppedScene scene("Item { id: page; width: 300; height: 300; Theme.platform: Theme.IOS\n"
                       "property bool shown: true\n"
                       "Loader { active: page.shown; sourceComponent: ReorderableListView {\n"
                       "objectName: \"list\"; width: 300; height: 300; model: 5\n"
                       "delegate: Rectangle { width: 300; height: 50 } } } }");
    QVERIFY(scene.isValid());
    Finger finger(scene, m_touch);
    finger.down({ 100, 75 });
    run(scene, 100);
    SKIP_IF_ACTIVATION_LOST(scene);
    const QPointer<ReorderArea> area = areaOf(scene);
    QVERIFY(area && area->isWatching());
    scene.root()->setProperty("shown", false);
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QVERIFY(!area);
    finger.by(0, 5);
    run(scene, 600);
    finger.up();
}

void tst_ReorderableListView::toAnotherWindow()
{
    for (const bool dragging : { false, true }) {
        SteppedScene scene(Page {}.qml());
        SteppedScene other("Item { width: 300; height: 300 }");
        ReorderArea *area = areaOf(scene);
        QQuickItem *list = listOf(scene);
        Finger finger(scene, m_touch);
        finger.down({ 100, 75 });
        run(scene, dragging ? 510 : 100);
        SKIP_IF_ACTIVATION_LOST(scene);
        QCOMPARE(area->property("reordering").toBool(), dragging);
        QVERIFY(area->isWatching());
        list->setParentItem(other.root());
        QVERIFY(!area->isWatching());
        QVERIFY(!area->property("reordering").toBool());
        other.step(600);
        QVERIFY(!area->property("reordering").toBool());
        finger.up();
        list->setParentItem(scene.root());
    }
}

// Each list has a finger of its own, as each drag of the source has its pointer, and neither takes
// the other's for it
void tst_ReorderableListView::twoLists()
{
    const QByteArray list = "width: 150; height: 300; model: 6; property var ends: []\n"
                            "onReorderEnd: index => { ends = ends.concat([index]) }\n"
                            "delegate: Rectangle { width: 150; height: 50 } }\n";
    SteppedScene scene("Item { width: 300; height: 300; Theme.platform: Theme.IOS\n"
                       "ReorderableListView { objectName: \"list\"; " + list
                       + "ReorderableListView { objectName: \"right\"; x: 150; " + list + "}");
    QVERIFY(scene.isValid());
    QQuickWindow *window = scene.root()->window();
    QQuickItem *left = listOf(scene);
    auto *right = THERE(scene.find(QStringLiteral("right")));
    const auto isHeld = [](const QQuickItem *item) {
        return item->property("reorderArea").value<ReorderArea *>()->isHeld();
    };
    const auto place = [](QQuickItem *item) {
        QQuickItem *row = nullptr;
        QMetaObject::invokeMethod(item, "itemAtIndex", Q_RETURN_ARG(QQuickItem *, row),
                                  Q_ARG(int, 1));
        return row ? seenAt(row).y() : -1.0;
    };
    QTest::touchEvent(window, m_touch).press(0, QPoint(50, 75), window);
    run(scene, 510);
    SKIP_IF_ACTIVATION_LOST(scene);
    QVERIFY(isHeld(left) && !isHeld(right));
    QTest::touchEvent(window, m_touch).stationary(0).press(1, QPoint(200, 75), window);
    run(scene, 510);
    QVERIFY(isHeld(left) && isHeld(right));
    QTest::touchEvent(window, m_touch).move(0, QPoint(50, 105), window).stationary(1);
    scene.step(0);
    QCOMPARE(place(left), 80.0);
    QCOMPARE(place(right), 50.0);
    QTest::touchEvent(window, m_touch).stationary(0).move(1, QPoint(200, 60), window);
    scene.step(0);
    QCOMPARE(place(left), 80.0);
    QCOMPARE(place(right), 35.0);
    QTest::touchEvent(window, m_touch).stationary(0).release(1, QPoint(200, 60), window);
    run(scene, 260);
    QVERIFY(isHeld(left) && !right->property("reordering").toBool());
    QCOMPARE(right->property("ends").toList().size(), 1);
    QCOMPARE(left->property("ends").toList().size(), 0);
    QTest::touchEvent(window, m_touch).release(0, QPoint(50, 105), window);
    run(scene, 260);
    QCOMPARE(left->property("ends").toList().size(), 1);
    QVERIFY(!left->property("reordering").toBool());
}

// The events of one window are nothing to the list in the other
void tst_ReorderableListView::twoWindows()
{
    Page page;
    page.platform = "MacOS";
    SteppedScene scene(page.qml());
    SteppedScene other(page.qml());
    scene.grab();
    other.grab();
    QQuickWindow *window = scene.root()->window();
    QQuickWindow *second = other.root()->window();
    const QPoint handle = seenAt(areaOf(scene)->handleAt(1)).center().toPoint();
    QTest::mousePress(window, Qt::LeftButton, Qt::NoModifier, handle);
    SKIP_IF_ACTIVATION_LOST(scene);
    QTest::mouseMove(window, handle + QPoint(0, 30));
    scene.step(0);
    QCOMPARE(seenAt(rowAt(scene, 1)).y(), 80.0);
    // of the same device and with the same button. No release: that ends the grab of the device in
    // every window (qtdeclarative: qquickdeliveryagent.cpp:342-350), see below.
    const QPointF at(handle + QPoint(0, 90));
    QMouseEvent move(QEvent::MouseMove, at, second->mapToGlobal(at), Qt::NoButton, Qt::LeftButton,
                     Qt::NoModifier);
    QCoreApplication::sendEvent(second, &move);
    QCOMPARE(seenAt(rowAt(scene, 1)).y(), 80.0);
    QVERIFY(areaOf(scene)->isHeld());
    QTest::mouseRelease(window, Qt::LeftButton, Qt::NoModifier, handle + QPoint(0, 30));
    run(scene, 260);
    QCOMPARE(logOf(scene), (QStringList { "start 1", "end 3", "move 1 2" }));
    QCOMPARE(logOf(other), QStringList {});

    // and the other one is as good, with both on their way
    QTest::mousePress(window, Qt::LeftButton, Qt::NoModifier, handle);
    QTest::touchEvent(second, m_touch).press(0, handle, second);
    QTest::touchEvent(second, m_touch).move(0, handle - QPoint(0, 30), second);
    other.step(0);
    QVERIFY(areaOf(scene)->isHeld());
    QVERIFY(areaOf(other)->isHeld());
    QCOMPARE(seenAt(rowAt(scene, 1)).y(), 50.0);
    QCOMPARE(seenAt(rowAt(other, 1)).y(), 20.0);
    QTest::touchEvent(second, m_touch).release(0, handle - QPoint(0, 30), second);
    QVERIFY(areaOf(scene)->isHeld());
    QVERIFY(!areaOf(other)->isHeld());
    QTest::mouseRelease(window, Qt::LeftButton, Qt::NoModifier, handle);
    QVERIFY(!areaOf(scene)->isWatching());
    QVERIFY(!areaOf(other)->isWatching());

    // The button is let go over the other window: the drag is over, and moves nothing. The press
    // comes right after the drop, with no picture in between: the handle is there again.
    QTest::mousePress(window, Qt::LeftButton, Qt::NoModifier, handle);
    QVERIFY(areaOf(scene)->isHeld());
    const QStringList log = logOf(scene);
    QMouseEvent release(QEvent::MouseButtonRelease, at, second->mapToGlobal(at), Qt::LeftButton,
                        Qt::NoButton, Qt::NoModifier);
    QCoreApplication::sendEvent(second, &release);
    QVERIFY(!isReordering(scene));
    QVERIFY(!areaOf(scene)->isWatching());
    QCOMPARE(logOf(scene), log);
    QTest::mouseRelease(window, Qt::LeftButton, Qt::NoModifier, handle);
}

// The drag is that of the left button, and of that alone (flutter: gestures/multidrag.dart:231); a
// button more is a move of the same pointer there (gestures/converter.dart:151-160)
void tst_ReorderableListView::otherButton()
{
    Page page;
    page.platform = "MacOS";
    SteppedScene scene(page.qml());
    scene.grab();
    QQuickWindow *window = scene.root()->window();
    const QPoint handle = seenAt(areaOf(scene)->handleAt(1)).center().toPoint();
    QTest::mousePress(window, Qt::RightButton, Qt::NoModifier, handle);
    QVERIFY(!areaOf(scene)->isHeld());
    QVERIFY(!areaOf(scene)->isWatching());
    QTest::mouseRelease(window, Qt::RightButton, Qt::NoModifier, handle);
    QCOMPARE(logOf(scene), QStringList {});
    QTest::mousePress(window, Qt::LeftButton, Qt::NoModifier, handle);
    SKIP_IF_ACTIVATION_LOST(scene);
    const QPoint at = handle + QPoint(0, 30);
    QTest::mouseMove(window, at);
    scene.step(0);
    QCOMPARE(seenAt(rowAt(scene, 1)).y(), 80.0);
    QMouseEvent press(QEvent::MouseButtonPress, at, window->mapToGlobal(at), Qt::RightButton,
                      Qt::LeftButton | Qt::RightButton, Qt::NoModifier);
    QCoreApplication::sendEvent(window, &press);
    QMouseEvent release(QEvent::MouseButtonRelease, at, window->mapToGlobal(at), Qt::RightButton,
                        Qt::LeftButton, Qt::NoModifier);
    QCoreApplication::sendEvent(window, &release);
    QVERIFY(areaOf(scene)->isHeld());
    QCOMPARE(seenAt(rowAt(scene, 1)).y(), 80.0);
    QTest::mouseRelease(window, Qt::LeftButton, Qt::NoModifier, at);
    run(scene, 260);
    QCOMPARE(logOf(scene), (QStringList { "start 1", "end 3", "move 1 2" }));
}

// The list hears of the press on a handle, and has to hear of its end too: one that thinks it is
// pressed stays beyond its end when it grows
void tst_ReorderableListView::listIsLetGo()
{
    for (const bool byFinger : { false, true }) {
        Page page;
        page.platform = "MacOS";
        SteppedScene scene(page.qml());
        QQuickItem *list = listOf(scene);
        list->setProperty("contentY", 200.0);
        scene.grab();
        QQuickWindow *window = scene.root()->window();
        const QPoint handle = seenAt(areaOf(scene)->handleAt(6)).center().toPoint();
        if (byFinger) {
            Finger finger(scene, m_touch);
            finger.down(handle);
            finger.by(0, 25);
            QVERIFY(isReordering(scene));
            finger.up();
        } else {
            QTest::mousePress(window, Qt::LeftButton, Qt::NoModifier, handle);
            QTest::mouseMove(window, handle + QPoint(0, 5));
            QVERIFY(isReordering(scene));
            QTest::mouseRelease(window, Qt::LeftButton, Qt::NoModifier, handle + QPoint(0, 5));
        }
        SKIP_IF_ACTIVATION_LOST(scene);
        run(scene, 260);
        QVERIFY(!isReordering(scene));
        list->setHeight(400.0);
        run(scene, 1000, 20);
        QVERIFY(near(list->property("contentY").toDouble(), 100.0, 0.5));
    }
}

void tst_ReorderableListView::mouseTakenAway()
{
    for (const bool byGrab : { true, false }) {
        Page page;
        page.platform = "MacOS";
        SteppedScene scene(page.qml());
        scene.grab();
        QQuickWindow *window = scene.root()->window();
        const QPoint handle = seenAt(areaOf(scene)->handleAt(1)).center().toPoint();
        QTest::mousePress(window, Qt::LeftButton, Qt::NoModifier, handle);
        SKIP_IF_ACTIVATION_LOST(scene);
        QTest::mouseMove(window, handle + QPoint(0, 80));
        run(scene, 100);
        QVERIFY(isReordering(scene));
        if (byGrab) {
            THERE(areaOf(scene)->handleAt(1))->ungrabMouse();
        } else {
            // the release went elsewhere: the next move has no button
            QMouseEvent move(QEvent::MouseMove, handle, window->mapToGlobal(handle), Qt::NoButton,
                             Qt::NoButton, Qt::NoModifier);
            QCoreApplication::sendEvent(window, &move);
        }
        QVERIFY(!isReordering(scene));
        scene.grab();
        for (int i = 0; i < 6; ++i)
            QCOMPARE(seenAt(rowAt(scene, i)), QRectF(0, 50 * i, 300, 50));
        QTest::mouseRelease(window, Qt::LeftButton, Qt::NoModifier, handle);
        run(scene, 300);
        QCOMPARE(logOf(scene), QStringList { "start 1" });
    }
}

// While a second finger is beside the rows, the item the row lies in has the first one
// (ReorderArea::leaveTheList()), and to lose it ends the drag as it does without that second one
void tst_ReorderableListView::takenAwayFromTheRow_data()
{
    QTest::addColumn<bool>("isMouseToo");
    QTest::newRow("MouseArea in the row") << true;
    QTest::newRow("no MouseArea") << false;
}

void tst_ReorderableListView::takenAwayFromTheRow()
{
    QFETCH(bool, isMouseToo);
    Page page;
    page.taps = isMouseToo;
    page.list = "header: Item { width: 300; height: 100 }";
    SteppedScene scene(page.qml());
    scene.grab();
    QQuickWindow *window = scene.root()->window();
    const QPoint at(100, 175);
    Finger finger(scene, m_touch);
    finger.down(at);
    run(scene, 510);
    SKIP_IF_ACTIVATION_LOST(scene);
    QTest::touchEvent(window, m_touch).move(0, at).press(1, QPoint(200, 80), window);
    QTest::touchEvent(window, m_touch).move(0, at).release(1, QPoint(200, 80), window);
    scene.step(0);
    QVERIFY(areaOf(scene)->isHeld());
    THERE(THERE(rowAt(scene, 1))->parentItem())->ungrabTouchPoints();
    QVERIFY(!isReordering(scene));
    QVERIFY(!areaOf(scene)->isWatching());
    finger.up();
    run(scene, 600);
    QCOMPARE(logOf(scene), QStringList { "start 1" });
}

void tst_ReorderableListView::windowNotActive_data()
{
    QTest::addColumn<QByteArray>("press");
    for (const char *press : { "finger", "finger that waits", "finger beside another",
                               "finger on a handle", "finger on a handle that waits",
                               "mouse on a handle" })
        QTest::newRow(press) << QByteArray(press);
}

// Another window comes to the front, or another application. Qt takes every grab of the window then
// (qtdeclarative: qquickdeliveryagent.cpp:1439-1475); the source's drag goes on: it ends with the
// pointer or with a PointerCancelEvent (flutter: gestures/multidrag.dart:258-274), which nothing in
// the framework sends for that.
void tst_ReorderableListView::windowNotActive()
{
    QFETCH(QByteArray, press);
    const bool isMouse = press.startsWith("mouse");
    const bool onHandle = press.contains("handle");
    const bool waits = press.contains("waits");
    const bool besideAnother = press.contains("beside");
    Page page;
    page.platform = onHandle ? "MacOS" : "IOS";
    if (besideAnother)
        page.list = "header: Item { width: 300; height: 100 }";
    const int top = besideAnother ? 100 : 0;
    for (const bool hides : { false, true }) {
        SteppedScene scene(page.qml());
        scene.grab();
        QQuickWindow *window = scene.root()->window();
        const QPoint at(onHandle ? 280 : 100, 75 + top);
        Finger finger(scene, m_touch);
        if (isMouse)
            QTest::mousePress(window, Qt::LeftButton, Qt::NoModifier, at);
        else
            finger.down(at);
        if (!onHandle)
            run(scene, waits ? 200 : 510);
        else if (!isMouse && !waits)
            finger.by(0, 20);
        if (besideAnother) {
            QTest::touchEvent(window, m_touch).stationary(0).press(1, QPoint(200, 80), window);
            QTest::touchEvent(window, m_touch).stationary(0).release(1, QPoint(200, 80), window);
            scene.step(0);
        }
        SKIP_IF_ACTIVATION_LOST(scene);
        QCOMPARE(areaOf(scene)->isHeld(), !waits);

        QWindow front;
        front.resize(10, 10);
        front.show();
        scene.step(0);
        QVERIFY(!window->isActive());
        QCOMPARE(areaOf(scene)->isHeld(), !waits);
        // the application follows: Qt takes the grabs once more
        emit qGuiApp->applicationStateChanged(Qt::ApplicationInactive);
        scene.step(0);
        QCOMPARE(areaOf(scene)->isHeld(), !waits);

        if (hides) {
            // what ends a drag still does
            listOf(scene)->setVisible(false);
            QVERIFY(!isReordering(scene));
            QVERIFY(!areaOf(scene)->isWatching());
        } else {
            if (waits && !onHandle)
                run(scene, 310);
            if (isMouse)
                QTest::mouseMove(window, at + QPoint(0, 30));
            else
                finger.to(at + QPoint(0, 30));
            scene.step(0);
            QVERIFY(areaOf(scene)->isHeld());
            QCOMPARE(seenAt(rowAt(scene, 1)).y(), 80.0 + top);
            run(scene, 300);
        }
        if (isMouse)
            QTest::mouseRelease(window, Qt::LeftButton, Qt::NoModifier, at + QPoint(0, 30));
        else
            finger.up();
        run(scene, 260);
        QVERIFY(!isReordering(scene));
        QVERIFY(!areaOf(scene)->isWatching());
        if (!hides) {
            QCOMPARE(logOf(scene), (QStringList { "start 1", "end 3", "move 1 2" }));
            QCOMPARE(listOf(scene)->property("contentY").toDouble(), -double(top));
        }
        emit qGuiApp->applicationStateChanged(Qt::ApplicationActive);
    }
}

void tst_ReorderableListView::leavesNothing_data()
{
    QTest::addColumn<QByteArray>("how");
    QTest::addColumn<QByteArray>("when");
    for (const char *how : { "system", "system, window not active", "hidden", "removed",
                             "window hidden", "window closed", "list destroyed",
                             "window destroyed" }) {
        for (const char *when : { "waiting", "held", "scrolling", "landing" }) {
            // no finger is there any more
            if (QByteArray(how).startsWith("system") && QByteArray(when) == "landing")
                continue;
            QTest::addRow("%s, %s", how, when) << QByteArray(how) << QByteArray(when);
        }
    }
}

// What ends a drag from outside, at each of its times, leaves no row lifted, nothing in the overlay
// and no clock running. A touch that the system cancels, for a call, is the source's
// PointerCancelEvent (flutter: gestures/multidrag.dart:269-273), whether the window is the active
// one or not; a list that goes puts everything back (RL:813-817, 989-1008).
void tst_ReorderableListView::leavesNothing()
{
    QFETCH(QByteArray, how);
    QFETCH(QByteArray, when);
    Page page;
    page.count = 40;
    auto scene = std::make_unique<SteppedScene>(page.qml());
    SteppedScene other(Page {}.qml());
    scene->grab();
    QQuickWindow *window = scene->root()->window();
    const QPointer<QQuickItem> list = listOf(*scene);
    const QPointer<ReorderArea> area = areaOf(*scene);
    const QPointer<QQuickItem> row = THERE(rowAt(*scene, 1));
    auto finger = std::make_unique<Finger>(*scene, m_touch);
    finger->down({ 100, 75 });
    run(*scene, when == "waiting" ? 200 : 510);
    SKIP_IF_ACTIVATION_LOST(*scene);
    if (when == "held") {
        finger->by(0, 60);
    } else if (when == "landing") {
        // Not at once: there the proxy begins in the first half of the third row, which is its
        // own gap, while on the way its end comes into the second half of that row (RL:1094-1105)
        for (int i = 0; i < 6; ++i)
            finger->by(0, 10);
    } else if (when == "scrolling") {
        finger->by(0, 210);
    }
    // The proxy is behind the row after 250 ms (RL:1560). Its Material follows the elevation in
    // 200 ms after the last change of that (material.dart:515-524), and then nothing moves but the
    // list.
    if (when != "waiting") {
        run(*scene, 100);
        QVERIFY(area->isMoving());
        run(*scene, when == "held" ? 400 : 200);
    }
    if (when == "landing") {
        // from 110 to the place of the next row, in 250 ms too
        QCOMPARE(seenAt(row).y(), 110.0);
        finger->up();
        run(*scene, 100);
        QVERIFY(seenAt(row).y() > 100.0);
        QVERIFY(seenAt(row).y() < 110.0);
    }
    QCOMPARE(area->isReordering(), when != "waiting");
    QCOMPARE(area->isWatching(), when != "landing");
    QCOMPARE(area->isMoving(), when != "held");
    // what the overlay has
    const QPointer<QQuickItem> room = area->proxyItem() ? area->proxyItem()->parentItem() : nullptr;
    QCOMPARE(room != nullptr, when != "waiting");
    if (room)
        QVERIFY(room->isVisible());

    std::unique_ptr<QWindow> front;
    if (how.startsWith("system")) {
        if (how != "system") {
            front = std::make_unique<QWindow>();
            front->resize(10, 10);
            front->show();
            scene->step(0);
            QVERIFY(!window->isActive());
            QCOMPARE(area->isHeld(), when != "waiting");
        }
        QTouchEvent cancel(QEvent::TouchCancel, m_touch);
        QCoreApplication::sendEvent(window, &cancel);
    } else if (how == "hidden") {
        list->setVisible(false);
    } else if (how == "removed") {
        list->setParentItem(nullptr);
    } else if (how == "window hidden") {
        window->hide();
    } else if (how == "window closed") {
        window->close();
    } else if (how == "list destroyed") {
        delete list.data();
    } else {
        finger.reset();
        scene.reset();
    }

    if (how.endsWith("destroyed")) {
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
        QVERIFY(!list);
        QVERIFY(!area);
        QVERIFY(!row);
        QVERIFY(!room);
        // nor is anything called that is gone
        other.step(600);
        if (when != "landing")
            QTest::touchEvent(other.root()->window(), m_touch).release(0, { 100, 100 });
        other.step(0);
        QVERIFY(!isReordering(other));
        return;
    }
    // A row that was let go has no finger that a window could lose: it lands, as it would
    if (when == "landing" && how.startsWith("window"))
        scene->step(260);
    QVERIFY(!area->isReordering());
    QVERIFY(!area->isHeld());
    QVERIFY(!area->isWatching());
    QVERIFY(!area->isMoving());
    QVERIFY(!area->proxyItem());
    QVERIFY(row);
    QCOMPARE(row->parentItem(), list->property("contentItem").value<QQuickItem *>());
    if (room)
        QVERIFY(!room->isVisible());
    // in its place at once, and not on a way there
    const double place = when == "landing" && how.startsWith("window") ? 100.0 : 50.0;
    QCOMPARE(row->y(), place);
    scene->step(100);
    QCOMPARE(row->y(), place);
    QVERIFY(!area->isMoving());
    // and none comes later
    scene->step(500);
    QVERIFY(!area->isReordering());
    QVERIFY(!area->isMoving());
    const QVariantList log = list->property("log").toList();
    QCOMPARE(log.contains(QVariant(QStringLiteral("start 1"))), when != "waiting");
    if (when != "landing")
        QCOMPARE(log.size(), when == "waiting" ? 0 : 1);
    if (when != "landing") {
        window->show();
        QVERIFY(QTest::qWaitForWindowExposed(window));
        finger->up();
        QVERIFY(!area->isReordering());
    }
}

// A second finger that is on no row is the list's, as everywhere: it scrolls
void tst_ReorderableListView::secondFingerScrolls()
{
    Page page;
    page.count = 30;
    page.list = "header: Item { width: 300; height: 100 }";
    SteppedScene scene(page.qml());
    scene.grab();
    QQuickWindow *window = scene.root()->window();
    Finger finger(scene, m_touch);
    finger.down({ 100, 175 });
    run(scene, 510);
    SKIP_IF_ACTIVATION_LOST(scene);
    QVERIFY(isReordering(scene));
    QTest::touchEvent(window, m_touch).stationary(0).press(1, QPoint(200, 80), window);
    scene.step(0);
    for (int y = 70; y >= 20; y -= 10) {
        QTest::touchEvent(window, m_touch).stationary(0).move(1, QPoint(200, y), window);
        scene.step(10);
    }
    QVERIFY(isReordering(scene));
    QVERIFY(listOf(scene)->property("contentY").toDouble() > -100.0);
    // the row stays with its finger
    QCOMPARE(seenAt(rowAt(scene, 1)).y(), 150.0);
    QTest::touchEvent(window, m_touch).stationary(0).release(1, QPoint(200, 20), window);
    scene.step(0);
    QVERIFY(isReordering(scene));
    QTest::touchEvent(window, m_touch).release(0, QPoint(100, 175), window);
    scene.step(0);
}

// RL:838-845: also while a row is on its way to its place
void tst_ReorderableListView::secondPress()
{
    for (const bool dropping : { false, true }) {
        SteppedScene scene(Page {}.qml());
        Finger finger(scene, m_touch);
        finger.down({ 100, 75 });
        run(scene, 510);
        SKIP_IF_ACTIVATION_LOST(scene);
        finger.by(0, 30);
        // The way back takes no longer than the way up had (flutter:
        // animation/animation_controller.dart:659-666): a row let go at once is there at once
        run(scene, 300);
        if (dropping)
            finger.up();
        run(scene, 100);
        QVERIFY(isReordering(scene));
        QTest::touchEvent(scene.root()->window(), m_touch)
                .press(1, QPoint(100, 25), scene.root()->window());
        scene.step(0);
        QVERIFY(!isReordering(scene));
        QCOMPARE(seenAt(rowAt(scene, 1)).y(), 50.0);
        // it is a press like any other
        run(scene, 510);
        QVERIFY(isReordering(scene));
        QCOMPARE(logOf(scene).last(), QStringLiteral("start 0"));
        QVERIFY(!logOf(scene).contains(QStringLiteral("move 1 2")));
        QTest::touchEvent(scene.root()->window(), m_touch)
                .release(1, QPoint(100, 25), scene.root()->window());
        if (!dropping)
            finger.up();
    }
}

void tst_ReorderableListView::modelChanges_data()
{
    QTest::addColumn<QByteArray>("change");
    QTest::addColumn<bool>("goesOn");
    QTest::newRow("append") << QByteArray("songs.append({ name: \"new\", extent: 50 })") << false;
    QTest::newRow("remove another") << QByteArray("songs.remove(4)") << false;
    QTest::newRow("remove it") << QByteArray("songs.remove(1)") << false;
    QTest::newRow("clear") << QByteArray("songs.clear()") << false;
    QTest::newRow("move it") << QByteArray("songs.move(1, 4, 1)") << false;
    QTest::newRow("another model") << QByteArray("list.model = 10") << false;
    // the number is the same, and so is its index (RL:798-800)
    QTest::newRow("move two others") << QByteArray("songs.move(6, 5, 1)") << true;
    QTest::newRow("a value") << QByteArray("songs.setProperty(1, \"extent\", 60)") << true;
}

// RL:796-800
void tst_ReorderableListView::modelChanges()
{
    QFETCH(QByteArray, change);
    QFETCH(bool, goesOn);
    for (const bool dropping : { false, true }) {
        Page page;
        page.list = "function change() { " + change + " }";
        QByteArray qml = page.qml();
        if (change.contains("model = 10")) {
            qml.replace("required property string name;", "property string name: \"r\";");
            qml.replace("required property real extent;", "property real extent: 50;");
        }
        SteppedScene scene(qml);
        QVERIFY(scene.isValid());
        Finger finger(scene, m_touch);
        finger.down({ 100, 75 });
        run(scene, 510);
        SKIP_IF_ACTIVATION_LOST(scene);
        finger.by(0, 30);
        run(scene, 300); // as in secondPress()
        if (dropping)
            finger.up();
        run(scene, 50);
        QMetaObject::invokeMethod(listOf(scene), "change");
        scene.grab();
        scene.step(0);
        QCOMPARE(isReordering(scene), goesOn);
        if (!dropping)
            finger.up();
        run(scene, 400);
        QCOMPARE(logOf(scene).filter(QStringLiteral("move")).isEmpty(), !goesOn);
        QVERIFY(!isReordering(scene));
        // every row is in its place
        double at = 0.0;
        for (int i = 0; const QQuickItem *row = rowAt(scene, i); ++i) {
            QCOMPARE(seenAt(row).y(), at);
            at += row->height();
        }
    }
}

// What a list is told of the drag, for songList()
static QByteArray songLog()
{
    return "property var log: []\n"
           "function tell(what) { list.log = list.log.concat([what]) }\n"
           "onReorderStart: index => list.tell(\"start \" + index)\n"
           "onReorderEnd: index => list.tell(\"end \" + index)\n"
           "onReorderItem: (from, to) => list.tell(\"move \" + from + \" \" + to)\n";
}

// Every way in which the dragged row is no longer a row of the list, or the list no longer seen
static void takeRow(const QByteArray &how, const SteppedScene &scene, Songs *songs, Songs *others)
{
    QQuickItem *list = listOf(scene);
    if (how == "another model")
        scene.root()->setProperty("songs", QVariant::fromValue<QObject *>(others));
    else if (how == "no model")
        scene.root()->setProperty("songs", QVariant::fromValue<QObject *>(nullptr));
    else if (how == "reset")
        songs->reset();
    else if (how.startsWith("emptied"))
        songs->remove(0, songs->rowCount());
    else if (how.startsWith("removed"))
        songs->remove(1, 1);
    else if (how.startsWith("moved"))
        songs->moveSong(1, 4);
    else if (how == "hidden")
        list->setVisible(false);
    else if (how == "disabled")
        list->setEnabled(false);
    else if (how == "without a parent")
        list->setParentItem(nullptr);
    else
        QTest::qFail("no such way", __FILE__, __LINE__);
    if (how.contains("another in its place"))
        songs->add();
    if (how.contains("laid out"))
        QMetaObject::invokeMethod(list, "forceLayout");
    // what the list let go of is gone, and there was no picture since
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
}

void tst_ReorderableListView::rowGoesBeforeTheRelease_data()
{
    QTest::addColumn<QByteArray>("how");
    QTest::addColumn<QByteArray>("meanwhile");
    for (const char *how : { "another model", "no model", "reset", "emptied", "emptied, laid out",
                             "removed", "removed, laid out", "removed, another in its place",
                             "moved", "hidden", "disabled", "without a parent" }) {
        for (const char *meanwhile : { "nothing", "a move", "a cancel", "a grab taken away",
                                       "a step at the edge", "a second finger" }) {
            // a list that is not there gets no press
            if (QByteArray("hidden, disabled, without a parent").contains(how)
                && QByteArray(meanwhile).contains("finger"))
                continue;
            QTest::addRow("%s, %s", how, meanwhile) << QByteArray(how) << QByteArray(meanwhile);
        }
    }
}

// The row goes while it is held, and before the next picture, which would end the drag, something
// else comes, and the release: it ends the drag then, and nothing else (RL:796-800)
void tst_ReorderableListView::rowGoesBeforeTheRelease()
{
    QFETCH(QByteArray, how);
    QFETCH(QByteArray, meanwhile);
    Songs songs(60, false);
    Songs others(60, false);
    SteppedScene scene(songList("[50]", songLog(), false));
    QVERIFY(scene.isValid());
    scene.root()->setProperty("songs", QVariant::fromValue<QObject *>(&songs));
    scene.grab();
    QQuickWindow *window = scene.root()->window();
    QQuickItem *list = listOf(scene);
    ReorderArea *area = areaOf(scene);
    Finger finger(scene, m_touch);
    finger.down({ 100, 75 });
    run(scene, 510);
    SKIP_IF_ACTIVATION_LOST(scene);
    // 15 beyond the edge where the list is to scroll, and in it else
    const bool scrolls = meanwhile == "a step at the edge";
    finger.by(0, scrolls ? 215 : 110);
    run(scene, 105);
    QVERIFY(area->isHeld());
    QCOMPARE(list->property("contentY").toDouble() > 0.0, scrolls);

    takeRow(how, scene, &songs, &others);
    QPoint at(100, scrolls ? 290 : 185);
    if (meanwhile == "a move") {
        at.ry() += 20;
        QTest::touchEvent(window, m_touch, false).move(0, at, window).commit(false);
    } else if (meanwhile == "a cancel") {
        QTouchEvent cancel(QEvent::TouchCancel, m_touch);
        QCoreApplication::sendEvent(window, &cancel);
    } else if (meanwhile == "a grab taken away") {
        area->ungrabTouchPoints();
    } else if (scrolls) {
        steppedAnimationDriver()->advanceBy(10);
    } else if (meanwhile == "a second finger") {
        QTouchEvent press(QEvent::TouchUpdate, m_touch, Qt::NoModifier,
                          { QEventPoint(1, QEventPoint::Pressed, QPointF(100, 20),
                                        window->mapToGlobal(QPointF(100, 20))) });
        QCoreApplication::sendEvent(area, &press);
    }
    // at once, and without a round of events in which the window might draw
    QTest::touchEvent(window, m_touch, false).release(0, at, window).commit(false);
    QCOMPARE(logOf(scene), QStringList { "start 1" });
    QVERIFY(!isReordering(scene));
    QVERIFY(!area->isHeld());
    QCOMPARE(area->proxyItem(), nullptr);
    QVERIFY(!area->keepTouchGrab());
    // the second finger may have begun a press of its own
    QTouchEvent cancel(QEvent::TouchCancel, m_touch);
    QCoreApplication::sendEvent(window, &cancel);
    QVERIFY(!area->isWatching());
    run(scene, 400);
    QCOMPARE(logOf(scene), QStringList { "start 1" });

    // and the next one is a drag like any other
    list->setVisible(true);
    list->setEnabled(true);
    list->setParentItem(scene.root());
    if (songs.rowCount() == 0 || how == "no model")
        scene.root()->setProperty("songs", QVariant::fromValue<QObject *>(&others));
    scene.grab();
    finger.down({ 100, 75 });
    run(scene, 510);
    SKIP_IF_ACTIVATION_LOST(scene);
    QVERIFY(isReordering(scene));
    finger.by(0, 80);
    run(scene, 300);
    finger.up();
    run(scene, 300);
    QVERIFY(!isReordering(scene));
    QCOMPARE(logOf(scene).filter(QStringLiteral("start")).size(), 2);
    QCOMPARE(logOf(scene).filter(QStringLiteral("end")).size(), 1);
    QCOMPARE(logOf(scene).filter(QStringLiteral("move")).size(), 1);
}

void tst_ReorderableListView::rowGoesOnItsWay_data()
{
    QTest::addColumn<QByteArray>("how");
    QTest::addColumn<bool>("isHeld");
    for (const char *how : { "another model", "reset", "removed, laid out" }) {
        QTest::addRow("%s, held", how) << QByteArray(how) << true;
        QTest::addRow("%s, let go", how) << QByteArray(how) << false;
    }
}

// The same while the row is held or on its way to its place, with what else asks for it before the
// next picture: an app that scrolls, another drag, a move without one, the clock
void tst_ReorderableListView::rowGoesOnItsWay()
{
    QFETCH(QByteArray, how);
    QFETCH(bool, isHeld);
    Songs songs(60, false);
    Songs others(60, false);
    SteppedScene scene(songList("[50]", songLog(), false));
    QVERIFY(scene.isValid());
    scene.root()->setProperty("songs", QVariant::fromValue<QObject *>(&songs));
    scene.grab();
    ReorderArea *area = areaOf(scene);
    QVERIFY(area->dragBy(1, { 0, 110 }));
    run(scene, 300);
    if (!isHeld)
        area->letGo();
    run(scene, 100);
    QVERIFY(isReordering(scene));
    takeRow(how, scene, &songs, &others);
    listOf(scene)->setProperty("contentY", 20.0);
    area->dragBy(1, { 0, 130 });
    area->requestMove(2, 5);
    // the clock is at rest while the row is held in the list
    if (isHeld)
        scene.grab();
    else
        steppedAnimationDriver()->advanceBy(10);
    QVERIFY(!isReordering(scene));
    run(scene, 300);
    // nothing but the move that was asked for
    QCOMPARE(logOf(scene).filter(QStringLiteral("move")), QStringList { "move 2 4" });
    QVERIFY(area->dragBy(0, { 0, 60 }));
    QVERIFY(isReordering(scene));
}

void tst_ReorderableListView::changedInReorderStart()
{
    Page page;
    page.list = "Connections { target: list; function onReorderStart() { songs.remove(1) } }";
    SteppedScene scene(page.qml());
    Finger finger(scene, m_touch);
    finger.down({ 100, 75 });
    run(scene, 510);
    SKIP_IF_ACTIVATION_LOST(scene);
    QVERIFY(!isReordering(scene));
    finger.by(0, 80);
    finger.up();
    run(scene, 300);
    QCOMPARE(logOf(scene), QStringList { "start 1" });
}

// The list is destroyed with a row in the overlay, held and dropped
void tst_ReorderableListView::listGoes()
{
    for (const bool dropping : { false, true }) {
        SteppedScene scene("Item { id: page; width: 300; height: 300; Theme.platform: Theme.IOS\n"
                           "property bool shown: true\n"
                           "Loader { active: page.shown; sourceComponent: ReorderableListView {\n"
                           "objectName: \"list\"; width: 300; height: 300; model: 5\n"
                           "delegate: Rectangle { width: 300; height: 50 } } } }");
        QVERIFY(scene.isValid());
        Finger finger(scene, m_touch);
        finger.down({ 100, 75 });
        run(scene, 510);
        SKIP_IF_ACTIVATION_LOST(scene);
        QVERIFY(isReordering(scene));
        finger.by(0, 60);
        if (dropping)
            finger.up();
        scene.step(50);
        const QPointer<QQuickItem> list = listOf(scene);
        QVERIFY(list);
        scene.root()->setProperty("shown", false);
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
        QVERIFY(!list);
        run(scene, 300);
        if (!dropping)
            finger.up();
    }
}

void tst_ReorderableListView::listGoesInItsHandler_data()
{
    QTest::addColumn<bool>("atOnce");
    QTest::newRow("at once") << true;
    QTest::newRow("Loader") << false;
}

// An app that takes the list away when it is told of the move
void tst_ReorderableListView::listGoesInItsHandler()
{
    QFETCH(bool, atOnce);
    const QByteArray view = "ReorderableListView { objectName: \"list\"; width: 300; height: 300\n"
                            "model: 5; delegate: Rectangle { width: 300; height: 50 } }";
    // A Loader looks at its item once more when it goes itself (6.11.3: qquickloader.cpp:68), so
    // nobody else may delete that one
    const QByteArray loader = "Loader { active: page.shown; sourceComponent: " + view + " }";
    SteppedScene scene("Item { id: page; width: 300; height: 300; Theme.platform: Theme.IOS\n"
                       "property bool shown: true\n" + (atOnce ? view : loader) + " }");
    QVERIFY(scene.isValid());
    scene.grab();
    const QPointer<QQuickItem> list = listOf(scene);
    ReorderArea *area = areaOf(scene);
    int told = 0;
    connect(area, &ReorderArea::moved, this, [&] {
        ++told;
        if (atOnce)
            delete list.data();
        else
            scene.root()->setProperty("shown", false);
    });
    QVERIFY(area->dragBy(1, { 0, 110 }));
    run(scene, 300);
    area->letGo();
    run(scene, 260);
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QCOMPARE(told, 1);
    QVERIFY(!list);
    run(scene, 100);
}

void tst_ReorderableListView::listGoesWithAnotherModel_data()
{
    QTest::addColumn<QByteArray>("model");
    QTest::addColumn<bool>("hasFooter");
    QTest::addColumn<bool>("stays");
    QTest::newRow("array") << QByteArray("array") << false << false;
    QTest::newRow("array, a footer in sight") << QByteArray("array") << true << false;
    QTest::newRow("resets") << QByteArray("resets") << false << false;
    QTest::newRow("resets, a footer in sight") << QByteArray("resets") << true << false;
    QTest::newRow("moves") << QByteArray("moves") << false << false;
    QTest::newRow("a new row does it") << QByteArray("another") << false << false;
    QTest::newRow("array, the list stays") << QByteArray("array") << false << true;
    QTest::newRow("resets, the list stays") << QByteArray("resets") << false << true;
    QTest::newRow("moves, the list stays") << QByteArray("moves") << false << true;
    QTest::newRow("another with a new row, the list stays")
            << QByteArray("another") << false << true;
}

// An app that changes its model and turns the Loader of the list off when it is told of the move:
// the list crashed when it was deleted, if it had been scrolled after that
void tst_ReorderableListView::listGoesWithAnotherModel()
{
    QFETCH(QByteArray, model);
    QFETCH(bool, hasFooter);
    QFETCH(bool, stays);
    Songs songs(60, model == "resets");
    QStringList names;
    for (int i = 0; i < 60; ++i)
        names.append(QStringLiteral("r%1").arg(i));
    SteppedScene scene("Item { id: page; width: 300; height: 300; Theme.platform: Theme.IOS\n"
                       "property bool shown: true; property var songs: null\n"
                       "property bool leaves: false\n"
                       "Loader { active: page.shown; sourceComponent: ReorderableListView {\n"
                       "objectName: \"list\"; width: 300; height: 300; model: page.songs\n"
                       + QByteArray(hasFooter ? "footer: Item { width: 300; height: 200 }\n" : "")
                       + "delegate: Item { width: 300; height: 50\n"
                         "Component.onCompleted: if (page.leaves) page.shown = false } } } }");
    QVERIFY(scene.isValid());
    QQuickItem *page = scene.root();
    // One whose rows are laid out after the app was told, with a new one among them
    QStringListModel another(names);
    const bool isArray = model == "array" || model == "another";
    page->setProperty("songs", isArray ? QVariant(names) : QVariant::fromValue<QObject *>(&songs));
    scene.grab();
    const QPointer<QQuickItem> list = listOf(scene);
    const double place = hasFooter ? 2850.0 : 1000.0;
    list->setProperty("contentY", place);
    run(scene, 100);
    ReorderArea *area = areaOf(scene);
    int told = 0;
    std::unique_ptr<QSignalSpy> scrolls;
    connect(area, &ReorderArea::moved, this, [&](int from, int to) {
        ++told;
        names.move(from, to);
        if (model == "another") {
            page->setProperty("songs", QVariant::fromValue<QObject *>(&another));
            page->setProperty("leaves", !stays);
            another.insertRow(1);
        } else if (isArray) {
            page->setProperty("songs", names);
        } else {
            songs.moveSong(from, to);
        }
        if (model != "another")
            page->setProperty("shown", stays);
        scrolls = std::make_unique<QSignalSpy>(list.data(), SIGNAL(contentYChanged()));
    });
    const bool moves = model == "moves";
    QVERIFY(area->dragBy(hasFooter ? 58 : 22, { 0, hasFooter ? -40.0 : moves ? 0.0 : 110.0 }));
    if (moves) {
        // over the edge of the view: the list is scrolled for that when it is dropped
        list->setProperty("contentY", 1250.0);
        run(scene, 25);
        QVERIFY(area->dragBy(22, { 0, 1 }));
    }
    run(scene, 300);
    area->letGo();
    run(scene, 260);
    QCOMPARE(told, 1);
    QVERIFY(list);
    QCOMPARE(page->property("shown").toBool(), stays);
    if (stays) {
        // a list whose first rows move begins somewhere else
        const double begins = list->property("originY").toDouble();
        QCOMPARE(list->property("contentY").toDouble() - begins, moves ? 1250.0 : place);
        return;
    }
    QCOMPARE(scrolls->count(), 0);
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QVERIFY(!list);
    run(scene, 100);
}

// What a QQuickWidget is for a scene: the scene's window is never shown, and what a person does
// comes to the window of the widget first and is given on (6.11.3: qquickwidget.cpp:1637-1748)
class WidgetWindow : public QQuickRenderControl
{
public:
    QWindow *renderWindow(QPoint *) override { return &shown; }

    QWindow shown;
};

void tst_ReorderableListView::inAWidget_data()
{
    QTest::addColumn<QByteArray>("how");
    for (const char *how : { "let go", "grab taken away", "let go over a popup",
                             "pressed again at once" })
        QTest::newRow(how) << QByteArray(how);
}

void tst_ReorderableListView::inAWidget()
{
    QFETCH(QByteArray, how);
    WidgetWindow control;
    QQuickWindow window(&control);
    QWindow other;
    Page page;
    page.platform = how == "pressed again at once" ? "IOS" : "MacOS";
    // last, so that it goes first
    SteppedScene scene(page.qml());
    for (QWindow *shown : { &control.shown, &other }) {
        shown->setGeometry(0, 0, 300, 300);
        shown->show();
        QVERIFY(QTest::qWaitForWindowExposed(shown));
    }
    window.setGeometry(0, 0, 300, 300);
    scene.root()->setParentItem(window.contentItem());
    control.polishItems();
    control.shown.requestActivate();
    if (!QTest::qWaitForWindowActive(&control.shown))
        SKIP_IF_ACTIVATION_LOST(scene);
    QVERIFY(control.shown.isActive());
    QVERIFY(!window.isActive());

    ulong time = 1000;
    const auto send = [&](QEvent::Type type, const QPointF &at, Qt::MouseButton button,
                          Qt::MouseButtons buttons) {
        for (QWindow *to : { &control.shown, static_cast<QWindow *>(&window) }) {
            QMouseEvent event(type, at, at, control.shown.mapToGlobal(at), button, buttons,
                              Qt::NoModifier);
            event.setTimestamp(time);
            QCoreApplication::sendEvent(to, &event);
        }
    };
    if (how == "pressed again at once") {
        // a long press that waits, let go and begun anew before the event loop comes again: it is
        // the new one that waits then
        const QPointF at(100, 75);
        send(QEvent::MouseButtonPress, at, Qt::LeftButton, Qt::LeftButton);
        run(scene, 100);
        send(QEvent::MouseButtonRelease, at, Qt::LeftButton, Qt::NoButton);
        time = 2000;
        send(QEvent::MouseButtonPress, at, Qt::LeftButton, Qt::LeftButton);
        QCoreApplication::processEvents();
        run(scene, 510);
        SKIP_IF_ACTIVATION_LOST(scene);
        QVERIFY(areaOf(scene)->isHeld());
        areaOf(scene)->cancel();
        return;
    }
    QQuickItem *handle = THERE(areaOf(scene)->handleAt(1));
    const QPointF from = seenAt(handle).center();
    send(QEvent::MouseButtonPress, from, Qt::LeftButton, Qt::LeftButton);
    // its start goes to 160, into the first half of r3 (150 to 200)
    send(QEvent::MouseMove, from + QPointF(0, 110), Qt::NoButton, Qt::LeftButton);
    SKIP_IF_ACTIVATION_LOST(scene);
    QVERIFY(areaOf(scene)->isHeld());
    QCOMPARE(seenAt(rowAt(scene, 1)).y(), 160.0);
    run(scene, 300);
    if (how == "let go over a popup") {
        // The window of the widget has the release, and gives it to the popup and not to the scene
        // (6.11.3: qwidgetwindow.cpp:515-651)
        QMouseEvent release(QEvent::MouseButtonRelease, from + QPointF(0, 110),
                            from + QPointF(0, 110), from + QPointF(0, 110), Qt::LeftButton,
                            Qt::NoButton, Qt::NoModifier);
        QCoreApplication::sendEvent(&control.shown, &release);
        QCoreApplication::processEvents();
        QVERIFY(!areaOf(scene)->isHeld());
        QVERIFY(!areaOf(scene)->isWatching());
        QCOMPARE(logOf(scene), QStringList { "start 1" });
        return;
    }
    if (how == "let go") {
        send(QEvent::MouseButtonRelease, from + QPointF(0, 110), Qt::LeftButton, Qt::NoButton);
        run(scene, 260);
        QCOMPARE(logOf(scene), (QStringList { "start 1", "end 3", "move 1 2" }));
        QCOMPARE(names(scene).mid(0, 4), (QStringList { "r0", "r2", "r1", "r3" }));
        return;
    }
    // Qt takes every grab in a window that is not the active one, and the drag goes on; else it is
    // somebody who takes it (keepsGrab()). It is the window of the widget that is active or not.
    other.requestActivate();
    if (!QTest::qWaitForWindowActive(&other))
        SKIP_IF_ACTIVATION_LOST(scene);
    QVERIFY(other.isActive());
    handle->ungrabMouse();
    QVERIFY(areaOf(scene)->isHeld());
    control.shown.requestActivate();
    if (!QTest::qWaitForWindowActive(&control.shown))
        SKIP_IF_ACTIVATION_LOST(scene);
    QVERIFY(control.shown.isActive());
    handle->ungrabMouse();
    QVERIFY(!isReordering(scene));
    QCOMPARE(logOf(scene), QStringList { "start 1" });
}

// A ListView lets go of all its rows, also of the dragged one, when it is scrolled back over its
// header and they are further away than its cacheBuffer and a row (known differences)
void tst_ReorderableListView::dragEndsFarOverTheHeader()
{
    SteppedScene scene(songList("[50]", "header: Item { width: 300; height: 2000 }", true));
    QVERIFY(scene.isValid());
    scene.grab();
    QQuickItem *list = listOf(scene);
    list->setProperty("contentY", 0.0);
    run(scene, 25, 25);
    ReorderArea *area = areaOf(scene);
    QVERIFY(area->dragBy(3, { 0, 0 }));
    // the rows are 200 away from the view, and then 450; the cacheBuffer is 320
    for (const double place : { -250.0, -500.0 }) {
        list->setProperty("contentY", place);
        run(scene, 25, 25);
        QVERIFY(area->isHeld());
    }
    list->setProperty("contentY", -750.0);
    run(scene, 25, 25);
    QVERIFY(!isReordering(scene));
}

// The app is told of the move while the drag is not over, as in the source (RL:978-987)
void tst_ReorderableListView::moveBeforeTheEnd()
{
    Page page;
    page.list = "onReorderingChanged: list.tell(\"reordering \" + list.reordering)";
    SteppedScene scene(page.qml());
    scene.grab();
    ReorderArea *area = areaOf(scene);
    // its start goes to 160, into the first half of r3 (150 to 200)
    QVERIFY(area->dragBy(1, { 0, 110 }));
    run(scene, 300);
    area->letGo();
    run(scene, 260);
    QCOMPARE(logOf(scene), (QStringList { "reordering true", "start 1", "end 3", "move 1 2",
                                          "reordering false" }));
    QVERIFY(!isReordering(scene));
    QVERIFY(!listOf(scene)->property("proxyItem").value<QQuickItem *>());
    // no move, and the end all the same
    QVERIFY(area->dragBy(1, { 0, 5 }));
    run(scene, 300);
    area->letGo();
    run(scene, 260);
    QCOMPARE(logOf(scene).mid(5),
             (QStringList { "reordering true", "start 1", "end 1", "reordering false" }));
}

// An app that holds its changes back while a row is dragged: the row that was dropped is the one
// that moves
void tst_ReorderableListView::changeHeldBack()
{
    Page page;
    page.list = "onReorderingChanged: if (!list.reordering) songs.insert(0, { name: \"new\", "
                "extent: 50 })";
    SteppedScene scene(page.qml());
    scene.grab();
    ReorderArea *area = areaOf(scene);
    QVERIFY(area->dragBy(1, { 0, 110 }));
    run(scene, 300);
    area->letGo();
    run(scene, 260);
    QCOMPARE(names(scene).mid(0, 5), (QStringList { "new", "r0", "r2", "r1", "r3" }));
    scene.grab();
    for (int i = 0; i < 5; ++i)
        QCOMPARE(THERE(rowAt(scene, i))->objectName(), names(scene).at(i));
}

void tst_ReorderableListView::cancelledWhenItIsTold_data()
{
    QTest::addColumn<QByteArray>("list");
    QTest::newRow("reordering")
            << QByteArray("onReorderingChanged: if (list.reordering) list.cancelReorder()");
    QTest::newRow("proxyItem")
            << QByteArray("onProxyItemChanged: if (list.proxyItem) list.cancelReorder()");
}

// An app that ends the drag as soon as it hears of it. A binding loop would fail it too (init())
void tst_ReorderableListView::cancelledWhenItIsTold()
{
    QFETCH(QByteArray, list);
    Page page;
    page.list = list;
    SteppedScene scene(page.qml());
    QVERIFY(scene.isValid());
    scene.grab();
    for (int i = 0; i < 2; ++i) {
        QVERIFY(!areaOf(scene)->dragBy(1, { 0, 0 }));
        QVERIFY(!isReordering(scene));
        QCOMPARE(listOf(scene)->property("proxyItem").value<QQuickItem *>(), nullptr);
        run(scene, 100);
    }
    QCOMPARE(logOf(scene), QStringList());
    QCOMPARE(names(scene).mid(0, 3), (QStringList { "r0", "r1", "r2" }));
}

// The row has left it by then, and it is about to go
void tst_ReorderableListView::proxyItemInTheHandler()
{
    SteppedScene scene(Page {}.qml());
    QVERIFY(scene.isValid());
    scene.grab();
    const QQuickItem *list = listOf(scene);
    ReorderArea *area = areaOf(scene);
    int told = 0;
    connect(area, &ReorderArea::moved, this, [&told, list] {
        ++told;
        QCOMPARE(list->property("proxyItem").value<QQuickItem *>(), nullptr);
    });
    QVERIFY(area->dragBy(1, { 0, 110 }));
    QVERIFY(list->property("proxyItem").value<QQuickItem *>());
    run(scene, 300);
    area->letGo();
    run(scene, 260);
    QCOMPARE(told, 1);
}

void tst_ReorderableListView::toldOfChangesOnly_data()
{
    QTest::addColumn<QByteArray>("end");
    QTest::newRow("cancelled") << QByteArray("list.cancelReorder()");
    QTest::newRow("hidden") << QByteArray("list.visible = false");
}

// A drag that the decorator ends before the app was told that it began: the app hears nothing
void tst_ReorderableListView::toldOfChangesOnly()
{
    QFETCH(QByteArray, end);
    Page page;
    page.list = "onReorderingChanged: list.tell(\"reordering \" + list.reordering)\n"
                "onProxyItemChanged: list.tell(\"proxy\")\n"
                "proxyDecorator: Rectangle { onYChanged: " + end + " }";
    SteppedScene scene(page.qml());
    QVERIFY(scene.isValid());
    scene.grab();
    // a property of the list may have been told when it got its first value
    listOf(scene)->setProperty("log", QStringList());
    QVERIFY(!areaOf(scene)->dragBy(1, { 0, 0 }));
    run(scene, 100);
    QCOMPARE(logOf(scene), QStringList());
}

// Also of the proxy of a drag that the app begins in its handler of the last one, which is another
// one while the list is reordering all the time
void tst_ReorderableListView::proxyItemIsTold()
{
    Page page;
    page.list = "onProxyItemChanged: list.tell(list.proxyItem ? \"proxy\" : \"none\")";
    SteppedScene scene(page.qml());
    QVERIFY(scene.isValid());
    scene.grab();
    // a property of the list may have been told when it got its first value
    listOf(scene)->setProperty("log", QStringList());
    ReorderArea *area = areaOf(scene);
    connect(area, &ReorderArea::moved, area, [area] { area->dragBy(5, { 0, 0 }); });
    QVERIFY(area->dragBy(1, { 0, 110 }));
    run(scene, 300);
    area->letGo();
    run(scene, 260);
    area->letGo();
    run(scene, 300);
    QCOMPARE(logOf(scene), (QStringList { "proxy", "start 1", "end 3", "move 1 2", "proxy",
                                          "start 5", "end 5", "none" }));
}

// An app that drags the next row when it is told of a move: the list is not at rest in between
void tst_ReorderableListView::dragInTheHandler()
{
    Page page;
    page.list = "onReorderingChanged: list.tell(\"reordering \" + list.reordering)";
    SteppedScene scene(page.qml());
    scene.grab();
    ReorderArea *area = areaOf(scene);
    bool drags = false;
    connect(area, &ReorderArea::moved, area, [&] { drags = area->dragBy(5, { 0, 0 }); });
    QVERIFY(area->dragBy(1, { 0, 110 }));
    run(scene, 300);
    area->letGo();
    run(scene, 260);
    QVERIFY(drags);
    QVERIFY(isReordering(scene));
    QCOMPARE(listOf(scene)->property("proxyItem").value<QQuickItem *>(), area->proxyItem());
    QVERIFY(area->proxyItem());
    area->letGo();
    run(scene, 300);
    QVERIFY(!isReordering(scene));
    QCOMPARE(logOf(scene), (QStringList { "reordering true", "start 1", "end 3", "move 1 2",
                                          "start 5", "end 5", "reordering false" }));
    QCOMPARE(names(scene).mid(0, 4), (QStringList { "r0", "r2", "r1", "r3" }));
}

void tst_ReorderableListView::listGoesWhenItIsOver_data()
{
    QTest::addColumn<QByteArray>("when");
    QTest::newRow("destroy() in reorderItem") << QByteArray("item");
    QTest::newRow("destroy() in reorderingChanged") << QByteArray("end");
    QTest::newRow("deleted in reorderingChanged") << QByteArray("at once");
}

void tst_ReorderableListView::listGoesWhenItIsOver()
{
    QFETCH(QByteArray, when);
    SteppedScene scene("Item { id: page; width: 300; height: 300; Theme.platform: Theme.IOS\n"
                       "Component { id: maker; ReorderableListView { id: list\n"
                       "objectName: \"list\"; width: 300; height: 300\n"
                       "model: 5; delegate: Rectangle { width: 300; height: 50 }\n"
                       + QByteArray(when == "item" ? "onReorderItem: list.destroy()\n" : "")
                       + (when == "end"
                                  ? "onReorderingChanged: if (!list.reordering) list.destroy()\n"
                                  : "")
                       + "} }\nComponent.onCompleted: maker.createObject(page) }");
    QVERIFY(scene.isValid());
    scene.grab();
    const QPointer<QQuickItem> list = listOf(scene);
    ReorderArea *area = areaOf(scene);
    int told = 0;
    connect(area, &ReorderArea::moved, this, [&] { ++told; });
    if (when == "at once") {
        connect(area, &ReorderArea::reorderingChanged, this, [&] {
            if (!area->isReordering())
                delete list.data();
        });
    }
    QVERIFY(area->dragBy(1, { 0, 110 }));
    run(scene, 300);
    area->letGo();
    run(scene, 260);
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QCOMPARE(told, 1);
    QVERIFY(!list);
    run(scene, 100);
}

// A list that was scrolled away from the gap and not moved in since: by an app, a wheel, another
// finger. The row goes to the gap, or out of the view on its side where the list has let go of the
// rows there, and the rows in sight stay where they are.
void tst_ReorderableListView::letGoFarFromTheGap_data()
{
    QTest::addColumn<int>("index");
    // where the list is when the row is picked up, when the gap moves and when the row is let go
    QTest::addColumn<double>("lifted");
    QTest::addColumn<double>("moved");
    QTest::addColumn<double>("released");
    // with a buffer the list still has the rows beside the gap
    QTest::addColumn<int>("buffer");
    QTest::addColumn<int>("insertIndex");
    // Where the row lands in the view, and the list afterwards. Its rows are 50 high, those between
    // the old place and the gap are moved by that, and the list places them so for good: where the
    // moved ones are in sight and it keeps them, it has to be scrolled by it.
    QTest::addColumn<double>("lands");
    QTest::addColumn<double>("after");
    QTest::addColumn<bool>("reversed");
    for (const bool reversed : { false, true }) {
        const auto row = [reversed](const char *name) -> QTestData & {
            return QTest::newRow(qPrintable(QLatin1String(name)
                                            + QLatin1String(reversed ? ", from the bottom" : "")));
        };
        // behind row 5, whose end is at 250 without row 1
        row("before the view, a row there")
                << 1 << 0.0 << 250.0 << 1000.0 << 1000 << 6 << -750.0 << 1000.0 << reversed;
        // before row 28, whose start was at 1400
        row("behind the view, a row there")
                << 33 << 1500.0 << 1250.0 << 250.0 << 1000 << 28 << 1150.0 << 250.0 << reversed;
        row("behind the view")
                << 33 << 1500.0 << 2750.0 << 1500.0 << 0 << 58 << 300.0 << 1500.0 << reversed;
        row("before the view")
                << 33 << 1500.0 << 500.0 << 1500.0 << 0 << 13 << -50.0 << 1450.0 << reversed;
        row("behind the view, the old place before it")
                << 33 << 1500.0 << 2750.0 << 2000.0 << 0 << 58 << 300.0 << 2050.0 << reversed;
        row("before the view, the old place behind it")
                << 33 << 1500.0 << 500.0 << 1000.0 << 0 << 13 << -50.0 << 950.0 << reversed;
        // The list has the rows beside the gap, and lets go of the dropped one. Row 18, the first
        // in sight, is moved by the gap and back by the list: by two rows, if it were left there
        row("right before the view, rows there")
                << 33 << 1500.0 << 500.0 << 900.0 << 320 << 13 << -250.0 << 800.0 << reversed;
        // row 57 is the last one, and goes over the edge
        row("right behind the last row")
                << 33 << 1500.0 << 2750.0 << 2560.0 << 0 << 58 << 290.0 << 2610.0 << reversed;
        // Its own place is the first one in sight. The rows behind it go up in the transition, and
        // the list stays
        row("behind the view, transition")
                << 33 << 1500.0 << 2750.0 << 1660.0 << 0 << 58 << 300.0 << 1660.0 << reversed;
        // one that is switched off is none
        row("right before the view, rows there, transition off")
                << 33 << 1500.0 << 500.0 << 900.0 << 320 << 13 << -250.0 << 800.0 << reversed;
    }
}

void tst_ReorderableListView::letGoFarFromTheGap()
{
    QFETCH(int, index);
    QFETCH(double, lifted);
    QFETCH(double, moved);
    QFETCH(double, released);
    QFETCH(int, buffer);
    QFETCH(int, insertIndex);
    QFETCH(double, lands);
    QFETCH(double, after);
    QFETCH(bool, reversed);
    Page page;
    page.count = 80;
    page.list = "cacheBuffer: " + QByteArray::number(buffer);
    if (reversed)
        page.list += "\nverticalLayoutDirection: ListView.BottomToTop";
    const QByteArray tag = QTest::currentDataTag();
    const bool isOnTheWay = tag.contains("transition");
    if (isOnTheWay)
        page.list += QByteArray("\nmoveDisplaced: Transition { enabled: ")
                + (tag.contains("off") ? "false" : "true")
                + "; NumberAnimation { property: \"y\"; duration: 100 } }";
    SteppedScene scene(page.qml());
    scene.grab();
    QQuickItem *list = listOf(scene);
    // from the first row on, whichever way that is
    const auto turned = [reversed](double place) { return reversed ? -300.0 - place : place; };
    const auto position = [list, turned] { return turned(list->property("contentY").toDouble()); };
    const auto scrollTo = [&](double place) {
        for (int i = 0; i < 20 && position() != place; ++i) {
            const double way = std::max(-250.0, std::min(place - position(), 250.0));
            list->setProperty("contentY", turned(position() + way));
            run(scene, 25, 25);
        }
    };
    list->setProperty("contentY", turned(lifted));
    scene.grab();
    ReorderArea *area = areaOf(scene);
    QVERIFY(area->dragBy(index, { 0, 0 }));
    scrollTo(moved);
    QVERIFY(area->dragBy(index, { 0, reversed ? -1.0 : 1.0 }));
    run(scene, 300, 25);
    scrollTo(released);
    const QPointer<QQuickItem> row = rowAt(scene, index);
    QVERIFY(row);
    const double held = seenAt(row).y();
    QList<std::pair<QPointer<QQuickItem>, double>> inSight;
    for (int i = 0; i < page.count; ++i) {
        QQuickItem *other = i == index ? nullptr : rowAt(scene, i);
        // where it is seen: the gap moves some of them out of the view, and the list need not keep
        // those
        const double start = other ? seenAt(other).y() : 0.0;
        if (other && start > -50.0 && start < 300.0)
            inSight.append({ other, start });
    }
    QVERIFY(inSight.size() >= 5);
    area->letGo();
    run(scene, 249);
    QVERIFY(isReordering(scene));
    QVERIFY(row);
    const double last = seenAt(row).y();
    run(scene, 20);
    QVERIFY(!isReordering(scene));
    const int newIndex = insertIndex > index ? insertIndex - 1 : insertIndex;
    QCOMPARE(logOf(scene), (QStringList { QStringLiteral("start %1").arg(index),
                                          QStringLiteral("end %1").arg(insertIndex),
                                          QStringLiteral("move %1 %2").arg(index).arg(newIndex) }));
    QCOMPARE(position(), after);
    if (isOnTheWay)
        run(scene, 200);
    QCOMPARE(position(), after);
    for (const auto &[other, place] : std::as_const(inSight)) {
        QVERIFY(other);
        QCOMPARE(seenAt(other).y(), place);
    }
    const double landed = reversed ? 250.0 - lands : lands;
    QVERIFY(near(last, landed, leftAtTheEnd(held - landed)));
}

// The labels stay, and the rows go over them (ReorderableListView.qml)
void tst_ReorderableListView::letGoInTheFooter_data()
{
    QTest::addColumn<bool>("reversed");
    QTest::addColumn<double>("released");
    QTest::newRow("down") << false << 2200.0;
    QTest::newRow("bottom to top") << true << 2200.0;
    QTest::newRow("down, before the end") << false << 2100.0;
    QTest::newRow("bottom to top, before the end") << true << 2100.0;
    // the last rows are less than a view away
    QTest::newRow("down, rows near") << false << 1700.0;
    QTest::newRow("bottom to top, rows near") << true << 1700.0;
}

// No row is in sight, and none beside the gap, which is before the old place: the row leaves the
// view on that side, and the footer stays
void tst_ReorderableListView::letGoInTheFooter()
{
    QFETCH(bool, reversed);
    QFETCH(double, released);
    Page page;
    page.count = 30;
    page.list = "cacheBuffer: 0; footer: Item { width: 300; height: 1000 }";
    if (reversed)
        page.list += "\nverticalLayoutDirection: ListView.BottomToTop";
    SteppedScene scene(page.qml());
    scene.grab();
    QQuickItem *list = listOf(scene);
    const auto scrollTo = [&](double place) {
        list->setProperty("contentY", reversed ? -300.0 - place : place);
        run(scene, 25, 25);
    };
    for (const double place : { 250.0, 500.0, 750.0, 800.0 })
        scrollTo(place);
    ReorderArea *area = areaOf(scene);
    QVERIFY(dragTo(area, 20, 0.0, reversed ? 110.0 : -110.0));
    run(scene, 300);
    for (const double place : { 1050.0, 1300.0, 1550.0, 1800.0, 2050.0, released })
        scrollTo(place);
    const QPointer<QQuickItem> row = rowAt(scene, 20);
    QVERIFY(row);
    QVERIFY(!rowAt(scene, 17) && !rowAt(scene, 18));
    const double held = seenAt(row).y();
    const auto footer = [list] {
        return seenAt(list->property("footerItem").value<QQuickItem *>());
    };
    const QRectF before = footer();
    area->letGo();
    run(scene, 249);
    QVERIFY(isReordering(scene));
    QVERIFY(row);
    const double landed = reversed ? 300.0 : -50.0;
    QVERIFY(near(seenAt(row).y(), landed, leftAtTheEnd(held - landed)));
    run(scene, 20);
    QCOMPARE(logOf(scene), (QStringList { "start 20", "end 18", "move 20 18" }));
    QCOMPARE(footer(), before);
    run(scene, 100);
    QCOMPARE(footer(), before);
}

// Scrolled on towards the gap, whose rows are gone, while the row leaves the view: it is not taken
// back into it. And the next drag is one like any other
void tst_ReorderableListView::scrolledWhileItLeaves()
{
    Page page;
    page.count = 80;
    page.list = "cacheBuffer: 0";
    SteppedScene scene(page.qml());
    scene.grab();
    QQuickItem *list = listOf(scene);
    const auto scrollTo = [&](double place) {
        const auto position = [list] { return list->property("contentY").toDouble(); };
        for (int i = 0; i < 20 && position() != place; ++i) {
            const double way = std::max(-250.0, std::min(place - position(), 250.0));
            list->setProperty("contentY", position() + way);
            run(scene, 25, 25);
        }
    };
    scrollTo(1500.0);
    ReorderArea *area = areaOf(scene);
    QVERIFY(area->dragBy(33, { 0, 0 }));
    scrollTo(2750.0);
    QVERIFY(area->dragBy(33, { 0, 1 }));
    run(scene, 300, 25);
    scrollTo(1500.0);
    const QPointer<QQuickItem> row = rowAt(scene, 33);
    QVERIFY(row);
    const double held = seenAt(row).y();
    area->letGo();
    run(scene, 100);
    list->setProperty("contentY", 1600.0);
    run(scene, 149);
    QVERIFY(isReordering(scene));
    QVERIFY(row);
    QVERIFY(near(seenAt(row).y(), 300.0, leftAtTheEnd(held - 300.0)));
    run(scene, 20);
    QCOMPARE(logOf(scene), (QStringList { "start 33", "end 58", "move 33 57" }));

    const double position = list->property("contentY").toDouble();
    int first = 0;
    while (first < 80 && (!rowAt(scene, first) || seenAt(rowAt(scene, first)).y() < 0.0))
        ++first;
    QVERIFY(first < 80);
    QVERIFY(dragTo(area, first, 0.0, 110.0));
    run(scene, 300);
    area->letGo();
    run(scene, 260);
    QCOMPARE(logOf(scene).last(), QStringLiteral("move %1 %2").arg(first).arg(first + 2));
    QCOMPARE(list->property("contentY").toDouble(), position);
}

void tst_ReorderableListView::noRowInSight_data()
{
    QTest::addColumn<QByteArray>("part");
    QTest::addColumn<QByteArray>("scroll");
    QTest::addColumn<double>("place");
    QTest::newRow("footer") << QByteArray("footer") << QByteArray() << 3600.0;
    QTest::newRow("header") << QByteArray("header") << QByteArray() << 1000.0;
    QTest::newRow("footer, a header over it")
            << QByteArray("headerPositioning: ListView.OverlayHeader\nheader: Item { width: 300; "
                          "height: 30 }\nfooter")
            << QByteArray() << 3630.0;
    QTest::newRow("footer, the app scrolls")
            << QByteArray("footer")
            << QByteArray("list.positionViewAtIndex(5, ListView.Beginning)") << 250.0;
}

// Only the footer or the header is in sight, which is the same item when the array is replaced
void tst_ReorderableListView::noRowInSight()
{
    QFETCH(QByteArray, part);
    QFETCH(QByteArray, scroll);
    QFETCH(double, place);
    const bool isHeader = part == "header";
    // A ListView that is scrolled back by more than its cacheBuffer and a row before its first row
    // lets go of all of them, the dragged one too (6.11.3: qquicklistview.cpp, addVisibleItems())
    const QByteArray list = part + ": Item { width: 300; height: 2000 }"
            + (isHeader ? "\ncacheBuffer: 1000" : "");
    SteppedScene scene(songList("[50]", list, true, scroll));
    QVERIFY(scene.isValid());
    scene.grab();
    QQuickItem *view = listOf(scene);
    const auto scrollTo = [&](double to) {
        view->setProperty("contentY", to);
        run(scene, 25, 25);
    };
    scrollTo(isHeader ? 0.0 : 2700.0);
    ReorderArea *area = areaOf(scene);
    QVERIFY(dragTo(area, isHeader ? 3 : 57, 0.0, -110.0));
    run(scene, 300);
    const QList<double> places = isHeader ? QList<double> { -250.0, -500.0, -750.0, -1000.0 }
                                          : QList<double> { 2950.0, 3200.0, 3450.0, 3600.0 };
    for (const double to : places)
        scrollTo(to);
    QVERIFY(area->isHeld());
    area->letGo();
    run(scene, 260);
    QVERIFY(!isReordering(scene));
    run(scene, 100);
    QCOMPARE(view->property("contentY").toDouble() - view->property("originY").toDouble(), place);
}

// The same for a move without a drag
void tst_ReorderableListView::moveKeepsTheFooter()
{
    SteppedScene scene(songList("[50]", "footer: Item { width: 300; height: 2000 }", true));
    QVERIFY(scene.isValid());
    scene.grab();
    QQuickItem *view = listOf(scene);
    view->setProperty("contentY", 3600.0);
    scene.grab();
    QMetaObject::invokeMethod(view, "moveToEnd", Q_ARG(int, 5));
    QCOMPARE(view->property("items").toStringList().last(), QStringLiteral("r5"));
    QCOMPARE(view->property("contentY").toDouble() - view->property("originY").toDouble(), 3600.0);
}

void tst_ReorderableListView::sections()
{
    Page page;
    page.count = 9;
    page.heights = "[50, 50, 50, 60, 60, 60]";
    page.list = "section.property: \"extent\"\n"
                "section.delegate: Item { width: 300; height: 20 }";
    SteppedScene scene(page.qml());
    QVERIFY(scene.isValid());
    scene.grab();
    ReorderArea *area = areaOf(scene);
    const auto y = [&scene](int index) { return seenAt(rowAt(scene, index)).y(); };
    QCOMPARE(y(0), 20.0);
    QCOMPARE(y(3), 190.0);
    // to the place of the next row
    QVERIFY(dragTo(area, 0, 0.0, 40.0));
    run(scene, 300);
    QCOMPARE(y(1), 20.0);
    QCOMPARE(y(2), 120.0);
    QCOMPARE(y(3), 190.0);
    area->letGo();
    run(scene, 260);
    QCOMPARE(logOf(scene), (QStringList { "start 0", "end 2", "move 0 1" }));
    QCOMPARE(names(scene).mid(0, 3), (QStringList { "r1", "r0", "r2" }));
    const QList<double> places { 20.0, 70.0, 120.0, 190.0 };
    for (int i = 0; i < places.size(); ++i)
        QCOMPARE(y(i), places.at(i));
    // into the other section: the list makes the labels anew
    // its start goes to 245 and its end to 295, over r3 (190 to 250) and into the second half of r4
    // (280 to 310), so behind that (RL:1094-1105); not beyond 300, where the list would scroll
    QVERIFY(dragTo(area, 0, 0.0, 225.0));
    run(scene, 300);
    QCOMPARE(listOf(scene)->property("contentY").toDouble(), 0.0);
    area->letGo();
    run(scene, 260);
    QVERIFY(!isReordering(scene));
    scene.grab();
    QCOMPARE(logOf(scene).mid(3), (QStringList { "start 0", "end 5", "move 0 4" }));
    QCOMPARE(names(scene).at(4), QStringLiteral("r1"));
    for (int i = 0; i + 1 < 5; ++i)
        QVERIFY(y(i + 1) >= seenAt(rowAt(scene, i)).bottom() - 0.01);
}

// Three rows of a, three of b and so on
class Grouped : public Songs
{
public:
    using Songs::Songs;
    QVariant data(const QModelIndex &index, int role) const override
    {
        const QString name = Songs::data(index, Qt::DisplayRole).toString();
        if (role == Qt::DisplayRole)
            return name;
        return QString(QChar(QLatin1Char(char('a' + name.mid(1).toInt() / 3))));
    }
    QHash<int, QByteArray> roleNames() const override
    {
        return { { Qt::DisplayRole, "name" }, { Qt::UserRole, "group" } };
    }
};

void tst_ReorderableListView::sectionsMakeTheirHeadingsAnew_data()
{
    QTest::addColumn<bool>("resets");
    QTest::addColumn<QList<double>>("ways");
    // The ways of r0 and r3, which is dropped, and of r1, r2 and r4 behind it
    QTest::newRow("moves") << false << QList<double> { -20.0, 0.0, 20.0, 20.0, 20.0 };
    QTest::newRow("resets") << true << QList<double> { 0.0, 20.0, 40.0, 40.0, 40.0 };
}

// A guard for what docs/known-differences.md says: the first row of b goes between two of a, which
// makes three headings of one, and the rows in sight are one or two of them from where the drop
// left them
void tst_ReorderableListView::sectionsMakeTheirHeadingsAnew()
{
    QFETCH(bool, resets);
    QFETCH(QList<double>, ways);
    Grouped songs(60, resets);
    SteppedScene scene(songList("[50]",
                                "section.property: \"group\"\n"
                                "section.delegate: Item { width: 300; height: 20 }",
                                false));
    QVERIFY(scene.isValid());
    ReorderArea *area = areaOf(scene);
    connect(area, &ReorderArea::moved, &songs, &Songs::moveSong);
    scene.root()->setProperty("songs", QVariant::fromValue<QObject *>(&songs));
    scene.grab();
    // its start goes from 190 to 80, into the first half of r1
    QVERIFY(dragTo(area, 3, 0.0, -110.0));
    run(scene, 300);
    // 70 is the place of the gap
    QList<double> places { seenAt(rowAt(scene, 0)).y(), 70.0 };
    for (const int index : { 1, 2, 4 })
        places.append(seenAt(rowAt(scene, index)).y());
    area->letGo();
    run(scene, 260);
    QVERIFY(!isReordering(scene));
    QStringList order;
    for (int i = 0; i < 5; ++i)
        order.append(THERE(rowAt(scene, i))->objectName());
    QCOMPARE(order, (QStringList { "r0", "r3", "r1", "r2", "r4" }));
    for (int i = 0; i < places.size(); ++i)
        QCOMPARE(seenAt(rowAt(scene, i)).y(), places.at(i) + ways.at(i));
}

void tst_ReorderableListView::oneRow()
{
    Page page;
    page.count = 1;
    SteppedScene scene(page.qml());
    ReorderArea *area = areaOf(scene);
    for (const double way : { 200.0, -200.0 }) {
        QVERIFY(area->dragBy(0, { 0, way }));
        run(scene, 300);
        QCOMPARE(listOf(scene)->property("contentY").toDouble(), 0.0);
        area->letGo();
        run(scene, 260);
        QCOMPARE(seenAt(rowAt(scene, 0)), QRectF(0, 0, 300, 50));
    }
    QVERIFY(logOf(scene).filter(QStringLiteral("move")).isEmpty());
}

void tst_ReorderableListView::rowsGetTheirSizeLater_data()
{
    QTest::addColumn<bool>("horizontal");
    QTest::newRow("vertical") << false;
    QTest::newRow("horizontal") << true;
}

// Rows without a size across the list at first, as with a picture that is loaded or a layout
void tst_ReorderableListView::rowsGetTheirSizeLater()
{
    QFETCH(bool, horizontal);
    Page page;
    page.platform = "MacOS";
    page.count = 3;
    page.outer = "property real room: 0";
    if (horizontal)
        page.list = "orientation: ListView.Horizontal";
    QByteArray qml = page.qml();
    const QByteArray width = horizontal ? "row.extent : list.height" : "list.width : row.extent";
    QCOMPARE(qml.count(width), 1);
    qml.replace(width, horizontal ? "row.extent : page.room" : "page.room : row.extent");
    SteppedScene scene(qml);
    QVERIFY(scene.isValid());
    scene.grab();
    ReorderArea *area = areaOf(scene);
    QVERIFY(!area->handleAt(1));
    scene.root()->setProperty("room", 300.0);
    scene.grab();
    const QQuickItem *handle = area->handleAt(1);
    QVERIFY(handle && handle->isVisible());
    const QPoint from = seenAt(handle).center().toPoint();
    QTest::mousePress(scene.root()->window(), Qt::LeftButton, Qt::NoModifier, from);
    SKIP_IF_ACTIVATION_LOST(scene);
    QTest::mouseMove(scene.root()->window(), from + (horizontal ? QPoint(30, 0) : QPoint(0, 30)));
    QVERIFY(area->isHeld());
    QTest::mouseRelease(scene.root()->window(), Qt::LeftButton, Qt::NoModifier, from);
}

void tst_ReorderableListView::rowsWithoutASize_data()
{
    QTest::addColumn<bool>("isOwn");
    QTest::newRow("long press") << false;
    QTest::newRow("a listener of the app") << true;
}

// A guard for what docs/known-differences.md says of rows that stay without one
void tst_ReorderableListView::rowsWithoutASize()
{
    QFETCH(bool, isOwn);
    SteppedScene scene("Item { id: page; width: 300; height: 300; Theme.platform: Theme.IOS\n"
                       "ReorderableListView { objectName: \"list\"; width: 300; height: 300\n"
                       "buildDefaultDragHandles: " + QByteArray(isOwn ? "false" : "true") + "\n"
                       "model: 5; delegate: Item { height: 50\n"
                       "ReorderableDragStartListener { width: 300; height: 50; enabled: "
                       + QByteArray(isOwn ? "true" : "false") + " } } } }");
    QVERIFY(scene.isValid());
    scene.grab();
    const QPoint at(100, 75);
    QTest::mousePress(scene.root()->window(), Qt::LeftButton, Qt::NoModifier, at);
    SKIP_IF_ACTIVATION_LOST(scene);
    run(scene, 600);
    QCOMPARE(isReordering(scene), isOwn);
    QTest::mouseRelease(scene.root()->window(), Qt::LeftButton, Qt::NoModifier, at);
    run(scene, 300);
    QVERIFY(!isReordering(scene));
}

// Counts how often somebody begins to listen for its z, which only the list's area does
class HeardRow : public QQuickItem
{
    Q_OBJECT

public:
    static inline int heard = 0;

protected:
    void connectNotify(const QMetaMethod &signal) override
    {
        if (signal == QMetaMethod::fromSignal(&QQuickItem::zChanged))
            ++heard;
        QQuickItem::connectNotify(signal);
    }
};

void tst_ReorderableListView::rowsFarAwayAreNotHeard_data()
{
    QTest::addColumn<int>("margin");
    QTest::newRow("few") << 1000;
    QTest::newRow("many") << 20000;
}

// Only the footer is in sight, and the list has made the rows of the margin before the view, none
// of them near: it costs nothing that they are there, whatever their number
void tst_ReorderableListView::rowsFarAwayAreNotHeard()
{
    QFETCH(int, margin);
    qmlRegisterType<HeardRow>("ReorderTest", 1, 0, "HeardRow");
    // the scene draws its first picture when it is made
    HeardRow::heard = 0;
    SteppedScene scene("import ReorderTest\n"
                       "Item { id: page; width: 300; height: 300; Theme.platform: Theme.MacOS\n"
                       "ReorderableListView { objectName: \"list\"; width: 300; height: 300\n"
                       "cacheBuffer: 0; displayMarginBeginning: " + QByteArray::number(margin)
                       + "; model: 1000\n"
                       "delegate: HeardRow { width: 300; height: 50; objectName: \"heard\" }\n"
                       "footer: Item { width: 300; height: 2000 } } }");
    QVERIFY(scene.isValid());
    scene.grab();
    QVERIFY(HeardRow::heard > 0);
    QQuickItem *list = listOf(scene);
    list->setProperty("contentY", 50700.0);
    HeardRow::heard = 0;
    for (int i = 0; i < 3; ++i) {
        list->setProperty("contentY", list->property("contentY").toDouble() + 10.0);
        scene.grab();
    }
    const auto *lies = list->property("contentItem").value<QQuickItem *>();
    int made = 0;
    const QList<QQuickItem *> children = lies->childItems();
    for (const QQuickItem *child : children)
        made += child->objectName() == QStringLiteral("heard") ? 1 : 0;
    // the first of them is right before the footer, which begins at 50000
    QVERIFY(made >= (margin - 800) / 50);
    QCOMPARE(HeardRow::heard, 0);
}

void tst_ReorderableListView::emptyList()
{
    for (const QByteArray platform : { "MacOS", "IOS" }) {
        Page page;
        page.platform = platform;
        page.count = 0;
        page.list = "function add() { songs.append({ name: \"new\", extent: 50 }) }";
        SteppedScene scene(page.qml());
        Finger finger(scene, m_touch);
        finger.down({ 280, 25 });
        run(scene, 700);
        SKIP_IF_ACTIVATION_LOST(scene);
        finger.up();
        QVERIFY(!isReordering(scene));
        QVERIFY(!areaOf(scene)->dragBy(0, {}));
        // a row that comes later is one as any other
        QMetaObject::invokeMethod(listOf(scene), "add");
        scene.grab();
        QCOMPARE(areaOf(scene)->handleAt(0) != nullptr, platform == "MacOS");
        QVERIFY(areaOf(scene)->dragBy(0, {}));
        QCOMPARE(logOf(scene), QStringList { "start 0" });
    }
}

void tst_ReorderableListView::headerAndFooter()
{
    Page page;
    page.count = 3;
    page.list = "header: Rectangle { width: 300; height: 40 }\n"
                "footer: Rectangle { width: 300; height: 40 }";
    SteppedScene scene(page.qml());
    Finger finger(scene, m_touch);
    // no row
    finger.down({ 100, 20 });
    run(scene, 700);
    SKIP_IF_ACTIVATION_LOST(scene);
    QVERIFY(!isReordering(scene));
    finger.up();
    finger.down({ 100, 200 });
    run(scene, 700);
    QVERIFY(!isReordering(scene));
    finger.up();
    // over the header it is the first one, over the footer the last
    ReorderArea *area = areaOf(scene);
    QVERIFY(dragTo(area, 2, 0.0, -140.0));
    run(scene, 300);
    QCOMPARE(seenAt(rowAt(scene, 0)).y(), 90.0);
    area->letGo();
    run(scene, 260);
    QCOMPARE(names(scene), (QStringList { "r2", "r0", "r1" }));
    QCOMPARE(seenAt(rowAt(scene, 0)).y(), 40.0);
    QVERIFY(dragTo(area, 0, 0.0, 150.0));
    run(scene, 300);
    area->letGo();
    run(scene, 260);
    QCOMPARE(names(scene), (QStringList { "r0", "r1", "r2" }));
}

// RL:1590-1599, flutter: widgets/drag_boundary.dart:40-62
void tst_ReorderableListView::boundary()
{
    Page page;
    page.list = "dragBoundary: list";
    SteppedScene scene(page.qml());
    ReorderArea *area = areaOf(scene);
    QVERIFY(area->dragBy(1, { 0, -200 }));
    QCOMPARE(seenAt(rowAt(scene, 1)).y(), 0.0);
    QVERIFY(area->dragBy(1, { 0, 500 }));
    QCOMPARE(seenAt(rowAt(scene, 1)).y(), 250.0);
    // the way of the pointer counts on beyond it
    QVERIFY(area->dragBy(1, { 0, 199 }));
    QCOMPARE(seenAt(rowAt(scene, 1)).y(), 249.0);
}

void tst_ReorderableListView::ownDecorator()
{
    Page page;
    page.list = "proxyDecorator: Rectangle { objectName: \"mine\"; required property int index\n"
                "property real animation: 0; color: \"#ff0000\"; scale: 1 + 0.2 * animation }";
    page.delegate = "opacity: 0.99";
    SteppedScene scene(page.qml());
    ReorderArea *area = areaOf(scene);
    QVERIFY(area->dragBy(2, { 0, 0 }));
    auto *proxy = THERE(listOf(scene)->property("proxyItem").value<QQuickItem *>());
    QCOMPARE(proxy->objectName(), QStringLiteral("mine"));
    QCOMPARE(proxy->property("index").toInt(), 2);
    QCOMPARE(proxy->size(), QSizeF(300, 50));
    QCOMPARE(proxy->property("animation").toDouble(), 0.0);
    QVERIFY(proxy->isAncestorOf(rowAt(scene, 2)));
    scene.step(0);
    scene.step(100);
    // linear (RL:1560, 1652)
    QVERIFY(near(proxy->property("animation").toDouble(), 0.4));
    scene.step(200);
    QCOMPARE(proxy->property("animation").toDouble(), 1.0);
    // what is done to it is done to the row
    QCOMPARE(seenAt(rowAt(scene, 2)), QRectF(-30, 95, 360, 60));
    const QImage image = scene.grab();
    QCOMPARE(SteppedScene::colorAt(image, 150, 125), QColor(255, 0, 0));
    area->letGo();
    scene.step(0);
    scene.step(100);
    QVERIFY(near(proxy->property("animation").toDouble(), 0.6));
    run(scene, 160);
    QVERIFY(!isReordering(scene));
}

void tst_ReorderableListView::looks_data()
{
    QTest::addColumn<bool>("dark");
    QTest::newRow("light") << false;
    QTest::newRow("dark") << true;
}

// R:484-494: a Material, surface with square corners
void tst_ReorderableListView::looks()
{
    QFETCH(bool, dark);
    Page page;
    page.platform = "MacOS";
    page.outer = QByteArray("Theme.brightness: Theme.") + (dark ? "Dark" : "Light")
            + "\nreadonly property color wanted: Theme.colorScheme.surface";
    SteppedScene scene(page.qml());
    QVERIFY(scene.isValid());
    ReorderArea *area = areaOf(scene);
    scene.grab();
    QVERIFY(area->dragBy(1, { 0, 0 }));
    run(scene, 600);
    const auto *proxy = THERE(listOf(scene)->property("proxyItem").value<QQuickItem *>());
    const auto *background = THERE(proxy->property("background").value<QQuickItem *>());
    QCOMPARE(background->property("color").value<QColor>(),
             scene.root()->property("wanted").value<QColor>());
    QCOMPARE(background->property("radius").toDouble(), 0.0);
    QCOMPARE(background->size(), QSizeF(300, 50));
    const auto *grip = THERE(THERE(area->handleAt(1))->property("iconItem").value<QQuickItem *>());
    const QColor icon = grip->property("color").value<QColor>();
    QCOMPARE(icon, dark ? QColor(255, 255, 255) : QColor(0, 0, 0, 0xdd));
}

// The way of the elevation: Material's own 200 ms behind the 250 ms of the proxy, anew with every
// frame (reordermotion.h), written down here a second time
void tst_ReorderableListView::elevation()
{
    SteppedScene scene(Page {}.qml());
    ReorderArea *area = areaOf(scene);
    QVERIFY(area->dragBy(1, { 0, 0 }));
    scene.step(0);
    const auto *motion = THERE(area->property("motion").value<QObject *>());
    const auto shown = [motion] { return motion->property("elevation").toDouble(); };
    QCOMPARE(shown(), 0.0);
    double from = 0.0;
    double to = 0.0;
    int elapsed = 200;
    const auto now = [&] {
        return elapsed >= 200 ? to : from + (to - from) * fastOutSlowIn(elapsed / 200.0);
    };
    const auto frame = [&](double animation) {
        elapsed += 16;
        const double end = 6.0 * easeInOut(animation);
        if (end != to) {
            from = now();
            to = end;
            elapsed = 0;
        }
    };
    for (int time = 16; time <= 480; time += 16) {
        scene.step(16);
        frame(std::min(1.0, time / 250.0));
        QVERIFY(near(shown(), now(), 0.02));
    }
    QCOMPARE(shown(), 6.0);
    area->letGo();
    scene.step(0);
    for (int time = 16; time < 250; time += 16) {
        scene.step(16);
        frame(1.0 - time / 250.0);
        QVERIFY(near(shown(), now(), 0.02));
    }
    // it is not gone when the row is in its place, and goes with the item behind it
    QVERIFY(shown() > 1.0);
    scene.step(16);
    QVERIFY(!isReordering(scene));
    QCOMPARE(shown(), 0.0);
}

// compose material3: tokens/ReorderListTokens.kt, tokens/ListTokens.kt:84
void tst_ReorderableListView::expressive()
{
    Page page;
    page.platform = "MacOS";
    page.outer = "Theme.styleVariant: Theme.Material3Expressive\n"
                 "readonly property color wanted: Theme.colorScheme.tertiaryContainer\n"
                 "readonly property color icon: Theme.colorScheme.onTertiaryContainer";
    SteppedScene scene(page.qml());
    QVERIFY(scene.isValid());
    scene.grab();
    ReorderArea *area = areaOf(scene);
    QVERIFY(area->dragBy(1, { 0, 0 }));
    scene.step(0);
    const auto *proxy = THERE(listOf(scene)->property("proxyItem").value<QQuickItem *>());
    const auto *background = THERE(proxy->property("background").value<QQuickItem *>());
    const auto *motion = THERE(area->property("motion").value<QObject *>());
    QCOMPARE(background->property("radius").toDouble(), 0.0);
    scene.step(50);
    // the two springs are on their ways, each at its own speed
    QVERIFY(motion->property("shapeShare").toDouble() > 0.0);
    QVERIFY(motion->property("colorShare").toDouble() > 0.0);
    QVERIFY(motion->property("shapeShare").toDouble() != motion->property("colorShare").toDouble());
    run(scene, 1500);
    QCOMPARE(background->property("radius").toDouble(), 16.0);
    QCOMPARE(motion->property("elevation").toDouble(), 8.0);
    QCOMPARE(background->property("color").value<QColor>().rgba(),
             scene.root()->property("wanted").value<QColor>().rgba());
    const QObject *icon =
            THERE(THERE(area->handleAt(1))->property("iconItem").value<QQuickItem *>());
    QCOMPARE(icon->property("color").value<QColor>().rgba(),
             scene.root()->property("icon").value<QColor>().rgba());
    area->letGo();
    scene.step(0);
    scene.step(100);
    QVERIFY(motion->property("shapeShare").toDouble() < 0.9);
    run(scene, 160);
    QVERIFY(!isReordering(scene));
    QCOMPARE(icon->property("color").value<QColor>(), QColor(0, 0, 0, 0xdd));
}

// The row has the theme, the direction and the size of its list there too, and nothing that is
// bound to its parent changes on the way
void tst_ReorderableListView::inTheOverlay()
{
    Page page;
    page.outer = "LayoutMirroring.enabled: true; LayoutMirroring.childrenInherit: true";
    page.list = "Theme.brightness: Theme.Dark";
    page.delegate = "property int widths: 0; onWideChanged: ++row.widths\n"
                    "readonly property real wide: parent ? parent.width : 0\n"
                    "property color shown: Theme.colorScheme.surface\n"
                    "Item { objectName: \"end_\" + row.name; anchors.right: parent.right\n"
                    "width: 10; height: 10 }";
    SteppedScene scene(page.qml());
    QVERIFY(scene.isValid());
    ReorderArea *area = areaOf(scene);
    const QQuickItem *row = THERE(rowAt(scene, 1));
    const int widths = row->property("widths").toInt();
    const QColor surface = row->property("shown").value<QColor>();
    const QQuickItem *end = THERE(inRow(scene, 1, "end_r1"));
    const QRectF place = seenAt(end);
    QCOMPARE(place.x(), 0.0);
    QVERIFY(area->dragBy(1, { 0, 0 }));
    scene.grab();
    QCOMPARE(row->property("shown").value<QColor>(), surface);
    QCOMPARE(seenAt(end), place);
    QCOMPARE(row->property("widths").toInt(), widths);
    area->letGo();
    run(scene, 260);
    QCOMPARE(row->property("widths").toInt(), widths);
    QCOMPARE(row->property("shown").value<QColor>(), surface);
}

void tst_ReorderableListView::focusStays_data()
{
    QTest::addColumn<QByteArray>("where");
    for (const char *where : { "in the row", "the list in two scopes", "the row has a scope",
                               "taken by a field outside" })
        QTest::newRow(where) << QByteArray(where);
}

void tst_ReorderableListView::focusStays()
{
    QFETCH(QByteArray, where);
    const bool isTaken = where.startsWith("taken");
    const QByteArray field = "TextInput { objectName: \"text_\" + row.name; focus: "
            + QByteArray(where == "the row has a scope" ? "true" : "false")
            + "; width: 50; height: 20 }";
    Page page;
    page.delegate = where == "the row has a scope"
            ? "FocusScope { width: 50; height: 20; " + field + " }" : field;
    page.outer = "TextInput { objectName: \"outside\"; width: 50; height: 20 }";
    QByteArray qml = page.qml();
    if (where == "the list in two scopes")
        qml = "FocusScope { width: 300; height: 300; FocusScope { width: 300; height: 300\n" + qml
                + "\n} }";
    SteppedScene scene(qml);
    QVERIFY(scene.isValid());
    auto *text = THERE(inRow(scene, 1, "text_r1"));
    auto *outside = THERE(scene.find(QStringLiteral("outside")));
    scene.root()->window()->requestActivate();
    text->forceActiveFocus();
    QVERIFY(text->hasActiveFocus());
    ReorderArea *area = areaOf(scene);
    QVERIFY(area->dragBy(1, { 0, 30 }));
    // a row that gets another parent loses it, a known deviation
    QVERIFY(!text->hasActiveFocus());
    if (isTaken)
        outside->forceActiveFocus();
    run(scene, 300);
    area->letGo();
    run(scene, 260);
    QCOMPARE(names(scene).at(2), QStringLiteral("r1"));
    QCOMPARE(text->hasActiveFocus(), !isTaken);
    QCOMPARE(outside->hasActiveFocus(), isTaken);
}

// In a window that draws nothing every way is over at once
void tst_ReorderableListView::notSeen()
{
    SteppedScene scene(Page {}.qml());
    scene.root()->window()->hide();
    QTRY_VERIFY(!scene.root()->window()->isExposed());
    ReorderArea *area = areaOf(scene);
    QVERIFY(area->dragBy(1, { 0, 30 }));
    QCOMPARE(seenAt(rowAt(scene, 2)).y(), 50.0);
    QCOMPARE(area->property("motion").value<QObject *>()->property("elevation").toDouble(), 6.0);
    area->letGo();
    QVERIFY(!isReordering(scene));
    QCOMPARE(logOf(scene), (QStringList { "start 1", "end 3", "move 1 2" }));
}

// RL:1161-1167, and the conditions of 1172-1194
void tst_ReorderableListView::moveFunctions()
{
    Page page;
    page.count = 4;
    page.moves = false;
    SteppedScene scene(page.qml());
    const auto call = [&scene](const char *function, int index) {
        listOf(scene)->setProperty("log", QStringList());
        QMetaObject::invokeMethod(listOf(scene), function, Q_ARG(int, index));
        return logOf(scene).join(QLatin1Char(','));
    };
    QCOMPARE(call("moveToStart", 2), QStringLiteral("move 2 0"));
    QCOMPARE(call("moveBefore", 2), QStringLiteral("move 2 1"));
    QCOMPARE(call("moveAfter", 1), QStringLiteral("move 1 2"));
    QCOMPARE(call("moveToEnd", 1), QStringLiteral("move 1 3"));
    // where the source offers no action nothing is told
    QCOMPARE(call("moveToStart", 0), QString());
    QCOMPARE(call("moveBefore", 0), QString());
    QCOMPARE(call("moveAfter", 3), QString());
    QCOMPARE(call("moveToEnd", 3), QString());
    QCOMPARE(call("moveToStart", 4), QString());
    QCOMPARE(call("moveToStart", -1), QString());
}

// A JavaScript array: the app replaces it, and the rows are made anew
void tst_ReorderableListView::arrayModel()
{
    SteppedScene scene("Item { width: 300; height: 300; Theme.platform: Theme.IOS\n"
                       "ReorderableListView { id: list; objectName: \"list\"; width: 300; height: "
                       "300\n"
                       "property var items: [\"a\", \"b\", \"c\", \"d\"]\n"
                       "model: list.items\n"
                       "delegate: Item { id: row; required property string modelData\n"
                       "objectName: row.modelData; width: 300; height: 50 }\n"
                       "onReorderItem: (from, to) => { const next = list.items.slice()\n"
                       "next.splice(to, 0, next.splice(from, 1)[0]); list.items = next } } }");
    QVERIFY(scene.isValid());
    ReorderArea *area = areaOf(scene);
    for (int i = 0; i < 2; ++i) {
        QVERIFY(area->dragBy(0, { 0, 130 }));
        run(scene, 300);
        area->letGo();
        run(scene, 260);
        QVERIFY(!isReordering(scene));
    }
    QCOMPARE(listOf(scene)->property("items").toStringList(), (QStringList { "c", "d", "a", "b" }));
    for (int i = 0; i < 4; ++i)
        QCOMPARE(seenAt(rowAt(scene, i)), QRectF(0, 50 * i, 300, 50));
}

void tst_ReorderableListView::appModelIsNotTouched()
{
    Page page;
    page.moves = false;
    SteppedScene scene(page.qml());
    const QStringList before = names(scene);
    ReorderArea *area = areaOf(scene);
    QVERIFY(area->dragBy(0, { 0, 180 }));
    run(scene, 300);
    QCOMPARE(names(scene), before);
    area->letGo();
    run(scene, 260);
    QCOMPARE(names(scene), before);
}

// What a drag leaves behind when it ends: nothing in the list's popup, and the rows as they were
static bool isPutBack(const SteppedScene &scene)
{
    const ReorderArea *area = areaOf(scene);
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    return !area->isReordering() && !isReordering(scene) && !area->isHeld()
            && area->findChildren<Material3::ReorderSlot *>().isEmpty();
}

// The first five rows of the list in the order in which they are drawn
static QStringList rowsDrawn(const SteppedScene &scene)
{
    QStringList found;
    const auto *lies = listOf(scene)->property("contentItem").value<QQuickItem *>();
    const QList<QQuickItem *> children = lies->childItems();
    for (const QQuickItem *child : children) {
        const QString name = child->objectName();
        if (name.size() == 2 && name >= QLatin1String("r0") && name <= QLatin1String("r4"))
            found.append(name);
    }
    return found;
}

void tst_ReorderableListView::decoratorEndsTheDrag_data()
{
    QTest::addColumn<bool>("begins");
    QTest::addColumn<QByteArray>("decorator");
    QTest::addColumn<QByteArray>("delegate");
    const auto when = [](const char *signal, const char *condition, const char *what) {
        return QByteArray("proxyDecorator: Rectangle {\n"
                          "readonly property real deepest: childrenRect.y\n")
                + signal + ": if (" + condition + ") " + what + " }";
    };
    const char *made = "Component.onCompleted";
    const char *held = "y > 120";
    const char *leaves = "!list.reorderArea.held && y > 0 && y < 155";
    const char *cancels = "list.cancelReorder()";
    const char *replaces = "list.model = others";
    const char *hides = "list.visible = false";
    const char *disables = "list.enabled = false";
    const QByteArray none;
    QTest::newRow("placed the first time") << false << when("onYChanged", "true", cancels) << none;
    QTest::newRow("held") << true << when("onYChanged", held, cancels) << none;
    QTest::newRow("another size")
            << true << when("onHeightChanged", "height > 55", cancels) << none;
    QTest::newRow("another place in the list")
            << true << when("onDeepestChanged", "deepest < -55", cancels) << none;
    QTest::newRow("on its way") << true << when("onYChanged", leaves, cancels) << none;
    QTest::newRow("the row itself")
            << false << none
            << QByteArray("onParentChanged: if (list.reorderArea?.reordering) "
                          "list.cancelReorder()");
    QTest::newRow("hidden, made") << false << when(made, "true", hides) << none;
    QTest::newRow("hidden, held") << true << when("onYChanged", held, hides) << none;
    QTest::newRow("disabled, made") << false << when(made, "true", disables) << none;
    QTest::newRow("another model, given a parent")
            << false << when("onParentChanged", "parent", replaces) << none;
    QTest::newRow("another model, made") << false << when(made, "true", replaces) << none;
    QTest::newRow("another model, placed the first time")
            << false << when("onYChanged", "true", replaces) << none;
    // these two are guards only: the list looks at its rows with the next picture
    QTest::newRow("another model, held")
            << true << when("onYChanged", held, replaces) << none;
    QTest::newRow("another model, on its way")
            << true << when("onYChanged", leaves, replaces) << none;
}

// An app that ends the drag, or takes the rows away, in a handler of its decorator or of the row,
// while the list places them
void tst_ReorderableListView::decoratorEndsTheDrag()
{
    QFETCH(bool, begins);
    QFETCH(QByteArray, decorator);
    QFETCH(QByteArray, delegate);
    Page page;
    page.platform = "MacOS";
    page.list = decorator
            + "\nfunction grow() { for (const i of [0, 1]) songs.setProperty(i, \"extent\", 60) }\n"
              "ListModel { id: others; Component.onCompleted: { for (let i = 0; i < 10; ++i)\n"
              "others.append({ name: \"o\" + i, extent: 50 }) } }";
    page.delegate = delegate;
    SteppedScene scene(page.qml());
    QVERIFY(scene.isValid());
    scene.grab();
    const QStringList drawn = rowsDrawn(scene);
    ReorderArea *area = areaOf(scene);
    QCOMPARE(area->dragBy(1, { 0, 0 }), begins);
    QCOMPARE(area->isReordering(), begins);
    // a drag that does not begin is not told
    QCOMPARE(logOf(scene), begins ? QStringList { "start 1" } : QStringList());
    if (begins) {
        run(scene, 100);
        area->dragBy(1, { 0, 110 });
        QMetaObject::invokeMethod(listOf(scene), "grow");
        run(scene, 300);
        area->letGo();
        run(scene, 100);
    }
    QVERIFY(isPutBack(scene));
    listOf(scene)->setVisible(true);
    listOf(scene)->setEnabled(true);
    run(scene, 300);
    QVERIFY(logOf(scene).filter(QStringLiteral("move")).isEmpty());
    const auto *lies = listOf(scene)->property("contentItem").value<QQuickItem *>();
    double at = 0.0;
    for (int i = 0; i < 5; ++i) {
        const QQuickItem *row = THERE(rowAt(scene, i));
        QCOMPARE(row->parentItem(), lies);
        QCOMPARE(seenAt(row).y(), at);
        QCOMPARE(THERE(area->handleAt(i))->parentItem(), lies);
        at += row->height();
    }
    if (!QByteArray(QTest::currentDataTag()).startsWith("another model"))
        QCOMPARE(rowsDrawn(scene), drawn);
}

// A row that is dragged loses the keyboard before it has its new parent: an app that cancels the
// drag then
void tst_ReorderableListView::rowEndsTheDragWithoutTheKeyboard()
{
    Page page;
    page.delegate = "TextInput { objectName: \"text_\" + row.name; width: 50; height: 20\n"
                    "onActiveFocusChanged: if (!activeFocus && list.reorderArea.reordering) {\n"
                    "list.tell(\"lost\"); list.cancelReorder() } }";
    SteppedScene scene(page.qml());
    QVERIFY(scene.isValid());
    scene.grab();
    auto *text = THERE(inRow(scene, 1, "text_r1"));
    scene.root()->window()->requestActivate();
    text->forceActiveFocus();
    QVERIFY(text->hasActiveFocus());
    const QStringList drawn = rowsDrawn(scene);
    const QQuickItem *row = rowAt(scene, 1);
    QVERIFY(!areaOf(scene)->dragBy(1, { 0, 0 }));
    QCOMPARE(logOf(scene), QStringList { "lost" });
    QVERIFY(isPutBack(scene));
    QCOMPARE(row->parentItem(), listOf(scene)->property("contentItem").value<QQuickItem *>());
    QCOMPARE(rowsDrawn(scene), drawn);
    QVERIFY(text->hasActiveFocus());
}

void tst_ReorderableListView::rowEndsTheDragWithItsPicture_data()
{
    QTest::addColumn<QByteArray>("handler");
    QTest::newRow("beside it")
            << QByteArray("onChildrenChanged() { if (row.parent.children.length > 1");
    QTest::newRow("shown")
            << QByteArray("onVisibleChildrenChanged() { if (row.parent.visibleChildren.length > 1");
}

// The row is drawn from a picture once its old place is out of the view, which comes to lie beside
// it: an app that cancels the drag then
void tst_ReorderableListView::rowEndsTheDragWithItsPicture()
{
    QFETCH(QByteArray, handler);
    Page page;
    page.delegate = "Connections { target: row.parent; function " + handler
            + "\n&& row.parent !== list.contentItem) list.cancelReorder() } }";
    SteppedScene scene(page.qml());
    QVERIFY(scene.isValid());
    scene.grab();
    ReorderArea *area = areaOf(scene);
    QVERIFY(area->dragBy(1, { 0, 50 }));
    run(scene, 100);
    QVERIFY(area->isHeld());
    // The picture is hidden again while its binding shows it, and it goes at once
    if (handler.startsWith("onVisible"))
        QTest::ignoreMessage(QtWarningMsg, QRegularExpression("Binding loop .*\"visible\""));
    listOf(scene)->setProperty("contentY", 200.0);
    QVERIFY(!area->isHeld());
    QVERIFY(isPutBack(scene));
    run(scene, 300);
    QCOMPARE(logOf(scene), QStringList { "start 1" });
}

static int runningClocks()
{
    int count = 0;
    const auto animations = qApp->findChildren<QAbstractAnimation *>();
    for (const QAbstractAnimation *animation : animations)
        count += animation->state() == QAbstractAnimation::Running;
    return count;
}

void tst_ReorderableListView::nothingIsLeftOnTheRow()
{
    Page page;
    page.delegate = "property bool kept: ListView.delayRemove\n"
                    "transform: Translate { x: 0 }";
    SteppedScene scene(page.qml());
    QVERIFY(scene.isValid());
    ReorderArea *area = areaOf(scene);
    QList<double> z;
    for (int i = 0; i < 6; ++i)
        z.append(THERE(rowAt(scene, i))->z());
    for (const bool cancel : { false, true }) {
        QVERIFY(area->dragBy(1, { 0, 180 }));
        run(scene, 300);
        QCOMPARE(QQmlListReference(rowAt(scene, 2), "transform").count(), 2);
        if (cancel)
            area->cancel();
        else
            area->letGo();
        run(scene, 260);
        QVERIFY(!isReordering(scene));
        for (int i = 0; i < 6; ++i) {
            QQuickItem *row = THERE(rowAt(scene, i));
            QCOMPARE(QQmlListReference(row, "transform").count(), 1);
            QCOMPARE(row->z(), z.at(i));
            QCOMPARE(row->property("kept").toBool(), false);
            QCOMPARE(row->opacity(), 1.0);
        }
    }
}

// A row that is held still costs no frame, nor does the list after the drop
void tst_ReorderableListView::atRest()
{
    SteppedScene scene(Page {}.qml());
    const int rest = runningClocks();
    ReorderArea *area = areaOf(scene);
    QVERIFY(area->dragBy(1, { 0, 80 }));
    scene.step(0);
    scene.step(16);
    QVERIFY(runningClocks() > rest);
    run(scene, 700);
    QCOMPARE(runningClocks(), rest);
    area->letGo();
    run(scene, 270);
    QCOMPARE(runningClocks(), rest);
    // a press that is lost leaves nothing behind
    Finger finger(scene, m_touch);
    finger.down({ 100, 75 });
    finger.up();
    scene.step(16);
    QCOMPARE(runningClocks(), rest);
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_ReorderableListView>(argc, argv);
}

#include "tst_reorderablelistview.moc"
