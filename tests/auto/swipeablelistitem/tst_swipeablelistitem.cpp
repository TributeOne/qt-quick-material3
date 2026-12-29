// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include "swipeablelistitem/swipearea.h"

#include <QtQuick/QQuickWindow>
#include <QtQml/QQmlContext>
#include <QtQml/QQmlExpression>
#include <QtQml/QQmlProperty>
#include <QtCore/QRegularExpression>
#include <QtGui/QPointingDevice>
#include <QtGui/QVector4D>
#include <QtGui/qpa/qwindowsysteminterface.h>
#include <QtTest/QSignalSpy>
#include <QtCore/QEasingCurve>
#include <QtCore/QFile>

#include <cmath>
#include <functional>
#include <utility>

// SwipeableListItem on the test's own clock (ink/steppedscene.h): its layout, its slides, the
// reveal of its buttons, the fade of its content, and its presses under a mouse and a finger,
// alone and in a Flickable. The numbers are those of material-components-android 1.14.0 and
// what it inherits (src/material3/swipeablelistitem/swipemotion.h has the references); the
// functions themselves are tested in tst_swipemotion.cpp.
//
// The row is 400 wide. Its start side has two buttons 64 wide with 2 at each side, Indirect:
// open at 136, the full swipe at 400, the drag stops at 416. Its end side has one such button,
// Disabled: open at 68, the drag stops at 84. The drag range of a slide is 136 + 16 + 68 + 16 =
// 236. The expected values of the curves were computed outside of this project's code: the
// open slide by solving the cubic Bezier curve (0.42, 1.67, 0.21, 0.9) for x = t / 350, the
// other slides as (t - 1)^5 + 1 of t / duration; the content is at that value rounded to whole
// device pixels while it slides.
class tst_SwipeableListItem : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void init();
    void closedAtFirst();
    void openAtOnce();
    void openAtOnceMirrored();
    void openSlide_data();
    void openSlide();
    void closeSlide_data();
    void closeSlide();
    void closeSlideShowsNoButtonAtRest();
    void closeSlideCoversTheWiderSide();
    void slideIsStableInTheFrameItArrives_data();
    void slideIsStableInTheFrameItArrives();
    void openSlideOfTheDefaultPassesTheOpenPlace();
    void openSlideWithoutOvershoot_data();
    void openSlideWithoutOvershoot();
    void openOvershootLeavesTheOtherSlides();
    void tapAfterTheArrivalReachesTheContent();
    void closeAskedWhenTheFullSwipeArrives();
    void revealChildrenAreInset();
    void explicitChildHeightIsOverridden();
    void iconButtonChildrenTakeTheirIconSize();
    void primarySlide_data();
    void primarySlide();
    void keepsItsPlaceWhenTheWidthChanges();
    void dragBeginsAfterTheSlop();
    void dragStopsPastTheFullSwipe();
    void dragStopsPastOpenWhenDisabled();
    void buttonsTakeTheirShare();
    void contentFades();
    void slowRelease_data();
    void slowRelease();
    void flingFromClosed_data();
    void flingFromClosed();
    void flingFromOpenIsThePrimaryAction();
    void flingBackFromThePrimaryActionOnAButton();
    void dragTakenAwayIsReleased();
    void swipeDisabled();
    void tapReachesTheContent();
    void tapReachesARevealedButton();
    void dragCancelsTheContentsPress();
    void fingerPressReachesTheContentAfterTheTapTimeout();
    void fingerTapBeforeTheTapTimeoutClicksOnce();
    void fingerPressReachesTheContentAfterALongerTapTimeout();
    void fingerTapBeforeALongerTapTimeoutClicksOnce();
    void swipeBeforeTheTapTimeoutPressesNothing();
    void scrollBeforeTheTapTimeoutPressesNothing();
    void mousePressReachesTheContentAtOnce();
    void heldPressKeepsTheGrabInTheRow();
    void listStealsTheGrabOfAHeldPress();
    void fingerTapThatWobblesBeforeTheTapTimeoutClicksOnce();
    void windowFilterSeesOnePressForATap_data();
    void windowFilterSeesOnePressForATap();
    void pressGivenAgainIsNotHeldAgain();
    void tapOnAButtonInTheContent_data();
    void tapOnAButtonInTheContent();
    void longPressOnAButtonInTheContentShowsItsTooltip_data();
    void longPressOnAButtonInTheContentShowsItsTooltip();
    void earlyDragOnARowMovesABottomSheet();
    void slowSwipeWithADriftAtTheSlop_data();
    void slowSwipeWithADriftAtTheSlop();
    void liftAtTheDriftClicksNothing();
    void pathThatIsNotTheRowsIsHandedOn_data();
    void pathThatIsNotTheRowsIsHandedOn();
    void earlyDragOnARowReachesAnAncestorsHandler();
    void earlyDragOnAFixedRowMovesASideSheet();
    void tooltipWhoseTouchDoesNotComeBack();
    void handlerSeesItsLostGrabAtItsPlace();
    void quickTapShowsTheRipple();
    void popupDuringTheHoldLeavesTheRowClean();
    void contentMovedDuringTheHoldLeavesTheRowClean();
    void ignoredPressOfAFixedRowLeavesItClean();
    void contentHiddenOrDisabledDuringTheHold_data();
    void contentHiddenOrDisabledDuringTheHold();
    void contentDestroyedDuringTheHold();
    void touchCancelDuringTheHold();
    void heldPressOutsideAList();
    void secondFingerDuringTheHold();
    void controlsInTheContentHaveTheirPress_data();
    void controlsInTheContentHaveTheirPress();
    void verticalMoveScrollsTheList();
    void slantedMoveScrollsTheList();
    void turnedMoveScrollsTheList();
    void sidewaysMoveKeepsTheRow();
    void fastSwipeReachesTheRow();
    void listFlingsFromARow();
    void rowsOfAListView();
    void readmeExampleClosesFromTheStateHandler();
    void closeAskedDuringAStateChangeSlides();
    void noStateChangeAtCreation();
    void hiddenButtonsDoNotCount();
    void secondFingerLeavesTheDrag();
    void otherPointerAfterAStolenPress();
    void openSlideRestsAtTheRealWidth();
    void resizeDuringASlide();
    void removedLayoutCloses();
    void emptiedLayoutCloses();
    void mirroringFlipCloses();
    void closingSideGivesTheFocusToTheContent();
    void mouseClickWithJitterClicks();
    void mouseInAFlickable();
    void rowClipsItsContent();
    void fingerFlingFromOpen();
    void mouseReleaseVelocity_data();
    void mouseReleaseVelocity();
    void fingerHeldBeforeTheLiftHasNoVelocity();
    void fingerReleaseVelocity_data();
    void fingerReleaseVelocity();
    void fingerFlingThroughALongFrame_data();
    void fingerFlingThroughALongFrame();
    void fingerFlingWithASecondFinger_data();
    void fingerFlingWithASecondFinger();
    void quickSwipeAfterAnotherStroke();
    void movesDoNotPileUp_data();
    void movesDoNotPileUp();
    void quickSwipes_data();
    void quickSwipes();
    void flingInARotatedParent();
    void unanimatedCallFromTheSettlingHandler();
    void controlInTheContent_data();
    void controlInTheContent();
    void primaryActionDisablesTheContent();

private:
    QPointingDevice *m_touch = nullptr;
};

static QByteArray rowQml(const QByteArray &startMode = "Indirect", const QByteArray &extra = {},
                         const QByteArray &content =
                                 "ListTile { objectName: \"tile\"; title: \"Track\" }")
{
    const QByteArray button = "implicitWidth: 64\n"
                              "Layout.leftMargin: 2; Layout.rightMargin: 2\n";
    return "SwipeableListItem { id: row; objectName: \"row\"; width: 400; y: 100\n"
           "property string told: \"\"\n"
           // the states from the row's creation on
           "property bool made: false\n"
           "Component.onCompleted: made = true\n"
           "onSwipeStateChanged: if (made) told += swipeState\n"
           "readonly property color surface: Theme.colorScheme.surface\n"
           "function go(state, side, animate) { row.setSwipeState(state, side > 0 ? startLayout"
           " : side < 0 ? endLayout : null, animate) }\n"
            + extra
            + "swipeableItem: " + content
            + "\n"
              "startRevealLayout: ListItemRevealLayout { id: startLayout; objectName: \"start\"\n"
              "primaryActionSwipeMode: ListItemRevealLayout."
            + startMode
            + "\n"
              "IconButton { objectName: \"play\"; variant: IconButton.Filled\n"
              "icon.name: \"play_arrow\"\n"
            + button
            + "}\n"
              "IconButton { objectName: \"queue\"; variant: IconButton.FilledTonal\n"
              "icon.name: \"queue_music\"\n"
            + button
            + "} }\n"
              "endRevealLayout: ListItemRevealLayout { id: endLayout; objectName: \"end\"\n"
              "IconButton { objectName: \"playlist\"; variant: IconButton.FilledTonal\n"
              "icon.name: \"playlist_add\"\n"
            + button + "} } }";
}

static QByteArray inWindow(const QByteArray &qml)
{
    return "import QtQuick.Layouts\n"
           "Item { width: 400; height: 300; Theme.platform: Theme.MacOS\n"
           "Theme.brightness: Theme.Light\n"
            + qml + "\n}";
}

static QByteArray inList(const QByteArray &qml)
{
    return "Flickable { objectName: \"list\"; anchors.fill: parent; contentHeight: 1000\n" + qml
            + "}";
}

// A mouse or a finger
struct Pointer
{
    Pointer(QQuickWindow *w, QPointingDevice *touch) : window(w), device(touch) { }
    void press(QPoint to)
    {
        at = to;
        if (device)
            QTest::touchEvent(window, device).press(0, at, window);
        else
            QTest::mousePress(window, Qt::LeftButton, Qt::NoModifier, at);
    }
    // A mouse's events have the given milliseconds between them on their clock, which the
    // velocity is computed from; a finger's are a frame apart
    void move(QPoint by, int milliseconds = 10)
    {
        at += by;
        if (device) {
            QTest::qWait(milliseconds);
            QTest::touchEvent(window, device).move(0, at, window);
            waitForFrame(window);
        } else {
            QTest::mouseMove(window, at, milliseconds);
        }
    }
    static void waitForFrame(QQuickWindow *window)
    {
        QSignalSpy frames(window, &QQuickWindow::afterAnimating);
        window->update();
        (void)frames.wait(1000);
    }
    void release(int milliseconds = 10)
    {
        if (device)
            QTest::touchEvent(window, device).release(0, at, window);
        else
            QTest::mouseRelease(window, Qt::LeftButton, Qt::NoModifier, at, milliseconds);
    }

    QQuickWindow *window;
    QPointingDevice *device;
    QPoint at;
};

struct Row
{
    explicit Row(const SteppedScene &scene)
        : item(scene.find(QStringLiteral("row"))),
          tile(scene.find(QStringLiteral("tile"))),
          start(scene.find(QStringLiteral("start"))),
          end(scene.find(QStringLiteral("end"))),
          play(scene.find(QStringLiteral("play"))),
          queue(scene.find(QStringLiteral("queue"))),
          playlist(scene.find(QStringLiteral("playlist")))
    {
    }

    qreal offset() const { return item->property("swipeOffset").toReal(); }
    int state() const { return item->property("swipeState").toInt(); }
    QString told() const { return item->property("told").toString(); }
    QQuickItem *container() const
    {
        return item->property("containerItem").value<QQuickItem *>();
    }
    void go(int state, int side, bool animate) const
    {
        QVERIFY(QMetaObject::invokeMethod(item, "go", Q_ARG(QVariant, state),
                                          Q_ARG(QVariant, side), Q_ARG(QVariant, animate)));
    }
    // The middle of the row in the window
    QPoint center() const { return item->mapToScene({ 200, item->height() / 2 }).toPoint(); }
    static qreal iconOpacity(QQuickItem *button)
    {
        return button->property("iconItem").value<QQuickItem *>()->opacity();
    }

    QQuickItem *item;
    QQuickItem *tile;
    QQuickItem *start;
    QQuickItem *end;
    QQuickItem *play;
    QQuickItem *queue;
    QQuickItem *playlist;
};

enum { Dragging = 1, Settling = 2, Closed = 3, Open = 4, Primary = 5 };

// A slide's place: the curve's value rounded to whole device pixels of the item's window, as
// ViewDragHelper's scroller rounds it (SwipeableListItem.qml)
#define ON_PIXEL(item, actual, expected)                                                      \
    do {                                                                                      \
        const qreal ratio_ = (item)->window()->effectiveDevicePixelRatio();                   \
        QCOMPARE(actual, std::round((expected) * ratio_) / ratio_);                           \
    } while (false)

#define SCENE(qml)                                                                            \
    SteppedScene scene(inWindow(qml));                                                        \
    QVERIFY(scene.isValid());                                                                 \
    Row row(scene);                                                                           \
    QVERIFY(row.item && row.tile && row.start && row.end && row.play && row.queue            \
            && row.playlist && row.container())

void tst_SwipeableListItem::initTestCase()
{
    m_touch = QTest::createTouchDevice();
    SteppedScene scene("Item { width: 10; height: 10 }");
    QVERIFY(scene.isValid());
    (void)QTest::qWaitFor([] {
        return QGuiApplication::applicationState() == Qt::ApplicationActive;
    }, 1000);
}

// A binding loop or a script error of the row fails any test
void tst_SwipeableListItem::init()
{
    QTest::failOnWarning(
            QRegularExpression(QStringLiteral("Binding loop|TypeError|ReferenceError")));
}

void tst_SwipeableListItem::closedAtFirst()
{
    SCENE(rowQml());
    QCOMPARE(row.state(), int(Closed));
    QCOMPARE(row.offset(), 0.0);
    QCOMPARE(row.item->height(), row.tile->implicitHeight());
    QCOMPARE(row.tile->x(), 0.0);
    QCOMPARE(row.tile->width(), 400.0);
    QCOMPARE(row.tile->opacity(), 1.0);
    for (QQuickItem *layout : { row.start, row.end }) {
        QCOMPARE(layout->width(), 0.0);
        QVERIFY(!layout->isVisible());
    }
    QCOMPARE(row.start->property("intrinsicWidth").toReal(), 136.0);
    QCOMPARE(row.end->property("intrinsicWidth").toReal(), 68.0);
    // transparent while closed (m3_list_item_background_color_selector.xml:21)
    QCOMPARE(row.container()->property("color").value<QColor>().alpha(), 0);
    QCOMPARE(row.told(), QString());
}

void tst_SwipeableListItem::openAtOnce()
{
    SCENE(rowQml());
    row.go(Open, 1, false);
    QCOMPARE(row.offset(), 136.0);
    QCOMPARE(row.state(), int(Open));
    QCOMPARE(row.told(), QStringLiteral("4"));
    QCOMPARE(row.tile->x(), 136.0);
    QCOMPARE(row.container()->x(), 136.0);
    QCOMPARE(row.item->property("activeRevealLayout").value<QQuickItem *>(), row.start);
    QCOMPARE(row.start->x(), 0.0);
    QCOMPARE(row.start->width(), 136.0);
    QVERIFY(row.start->isVisible());
    QVERIFY(!row.end->isVisible());
    QCOMPARE(row.play->x(), 2.0);
    QCOMPARE(row.play->width(), 64.0);
    QCOMPARE(row.queue->x(), 70.0);
    QCOMPARE(row.queue->width(), 64.0);
    QCOMPARE(Row::iconOpacity(row.play), 1.0);
    // colorSurface while swiped (tokens.xml:24)
    QCOMPARE(row.container()->property("color").value<QColor>(),
             row.item->property("surface").value<QColor>());
    QCOMPARE(row.end->width(), 0.0);

    row.go(Open, -1, false);
    QCOMPARE(row.offset(), -68.0);
    QCOMPARE(row.end->x(), 332.0);
    QCOMPARE(row.end->width(), 68.0);
    QCOMPARE(row.playlist->x(), 2.0);
    QCOMPARE(row.start->width(), 0.0);
    // the state stays Open: activeRevealLayout tells the side
    QCOMPARE(row.item->property("activeRevealLayout").value<QQuickItem *>(), row.end);
    row.go(Closed, 0, false);
    QCOMPARE(row.offset(), 0.0);
    QCOMPARE(row.told(), QStringLiteral("43"));
}

// The start side is the right one with LayoutMirroring, and its first button, the primary one,
// lies at the outer edge
void tst_SwipeableListItem::openAtOnceMirrored()
{
    SCENE(rowQml("Indirect", "LayoutMirroring.enabled: true\n"));
    row.go(Open, 1, false);
    QCOMPARE(row.offset(), -136.0);
    QCOMPARE(row.start->x(), 264.0);
    QCOMPARE(row.start->width(), 136.0);
    QCOMPARE(row.play->x(), 70.0);
    QCOMPARE(row.queue->x(), 2.0);
    row.go(Open, -1, false);
    QCOMPARE(row.offset(), 68.0);
    QCOMPARE(row.end->x(), 0.0);
}

void tst_SwipeableListItem::openSlide_data()
{
    QTest::addColumn<int>("milliseconds");
    QTest::addColumn<qreal>("value");
    QTest::newRow("35") << 35 << 0.396854817;
    QTest::newRow("70") << 70 << 0.772594689;
    QTest::newRow("105") << 105 << 1.035918427;
    QTest::newRow("175") << 175 << 1.061086481;
    QTest::newRow("245") << 245 << 1.003646703;
    QTest::newRow("315") << 315 << 0.991513087;
    QTest::newRow("350") << 350 << 1.0;
}

void tst_SwipeableListItem::openSlide()
{
    QFETCH(int, milliseconds);
    QFETCH(qreal, value);
    SCENE(rowQml());
    row.go(Open, 1, true);
    scene.step(0);
    QCOMPARE(row.state(), int(Settling));
    QCOMPARE(row.offset(), 0.0);
    scene.step(milliseconds);
    ON_PIXEL(row.item, row.offset(), 136.0 * value);
    QCOMPARE(row.state(), milliseconds >= 350 ? int(Open) : int(Settling));
    QCOMPARE(row.told(), milliseconds >= 350 ? QStringLiteral("24") : QStringLiteral("2"));
}

void tst_SwipeableListItem::closeSlide_data()
{
    // floor((136 / 236 + 1) * 256) = 403
    QTest::addColumn<int>("milliseconds");
    QTest::addColumn<qreal>("value");
    QTest::newRow("40") << 40 << 0.407063897;
    QTest::newRow("100") << 100 << 0.759736438;
    QTest::newRow("200") << 200 << 0.967569402;
    QTest::newRow("402") << 402 << -1.0;
    QTest::newRow("403") << 403 << 1.0;
}

void tst_SwipeableListItem::closeSlide()
{
    QFETCH(int, milliseconds);
    QFETCH(qreal, value);
    SCENE(rowQml());
    row.go(Open, 1, false);
    row.go(Closed, 0, true);
    scene.step(0);
    scene.step(milliseconds);
    if (value < 0) {
        // a moment before the nominal end the slide has already ended, in the frame the
        // content arrived on its last pixel (slideIsStableInTheFrameItArrives)
        QCOMPARE(row.offset(), 0.0);
        QVERIFY(!row.start->isVisible());
        QCOMPARE(row.state(), int(Closed));
        QCOMPARE(row.told(), QStringLiteral("423"));
        return;
    }
    ON_PIXEL(row.item, row.offset(), 136.0 * (1.0 - value));
    QCOMPARE(row.state(), milliseconds >= 403 ? int(Closed) : int(Settling));
    if (milliseconds >= 403) {
        QCOMPARE(row.told(), QStringLiteral("423"));
        QCOMPARE(row.container()->property("color").value<QColor>().alpha(), 0);
        QVERIFY(!row.start->isVisible());
    }
}

// A content that draws nothing of its own, 56 high
static const QByteArray transparentContent =
        "Item { objectName: \"tile\"; implicitHeight: 56 }";
static const QByteArray rowColors = "readonly property color primary: Theme.colorScheme.primary\n";

static bool nearColor(const QColor &a, const QColor &b, int tolerance)
{
    return std::abs(a.red() - b.red()) <= tolerance && std::abs(a.green() - b.green()) <= tolerance
            && std::abs(a.blue() - b.blue()) <= tolerance;
}

// The pixels of the row's band of the window in the given color
static int pixelsOfColor(const QImage &image, const QQuickItem *row, const QColor &color)
{
    const qreal ratio = image.devicePixelRatio();
    const QRectF band = row->mapRectToScene(QRectF(0, 0, row->width(), row->height()));
    int count = 0;
    for (int y = int(band.top() * ratio); y < int(band.bottom() * ratio); ++y) {
        for (int x = int(band.left() * ratio); x < int(band.right() * ratio); ++x) {
            if (nearColor(image.pixelColor(x, y), color, 8))
                ++count;
        }
    }
    return count;
}

// The slide to Closed moves the content by whole device pixels, as ViewDragHelper's settle
// does (its Scroller rounds the position): once the rounded position is 0 the content rests
// at 0 and the side is invisible. Before that, while the content is within a device pixel of
// rest, the side's part wider than the gap lies under the content's opaque container: no
// pixel of the primary button shows through a content that draws nothing, and none shows
// once the content is closer to rest than a device pixel
void tst_SwipeableListItem::closeSlideShowsNoButtonAtRest()
{
    SCENE(rowQml("Indirect", rowColors, transparentContent));
    const QColor primary = row.item->property("primary").value<QColor>();
    const qreal ratio = row.item->window()->effectiveDevicePixelRatio();
    row.go(Open, 1, false);
    row.go(Closed, 0, true);
    scene.step(0);
    // floor((136 / 236 + 1) * 256) = 403
    bool reachedZero = false;
    for (int t = 1; t <= 403; ++t) {
        scene.step(1);
        const qreal q = std::pow(t / 403.0 - 1.0, 5) + 1.0;
        const qreal rounded = std::round(136.0 * (1.0 - q) * ratio) / ratio;
        if (rounded == 0.0 && !reachedZero) {
            reachedZero = true;
            QVERIFY2(row.offset() == 0.0,
                     qPrintable(QStringLiteral("at %1 ms the offset is %2, the rounded position 0")
                                        .arg(t)
                                        .arg(row.offset())));
        }
        if (row.offset() == 0.0)
            QVERIFY2(!row.start->isVisible(), qPrintable(QStringLiteral("at %1 ms").arg(t)));
        // closer than a device pixel: a gap of a whole pixel shows a pixel of the button in
        // the original too
        if (std::abs(row.offset()) < 1.0 / ratio) {
            const int shown = pixelsOfColor(scene.grab(), row.item, primary);
            QVERIFY2(shown == 0,
                     qPrintable(QStringLiteral("at %1 ms, offset %2: %3 pixels of the button")
                                        .arg(t)
                                        .arg(row.offset())
                                        .arg(shown)));
        }
    }
    QVERIFY(reachedZero);
    QCOMPARE(row.state(), int(Closed));
}

// A few pixels before rest the side is at its children's minimum, 6 wide, wider than the gap
// the content leaves: what lies under the content is the content's container, the surface,
// not the button (ListItemLayout.java:256-258 of the original puts the reveal layouts below
// the card)
void tst_SwipeableListItem::closeSlideCoversTheWiderSide()
{
    SCENE(rowQml("Indirect", rowColors, transparentContent));
    const QColor primary = row.item->property("primary").value<QColor>();
    const QColor surface = row.item->property("surface").value<QColor>();
    row.go(Open, 1, false);
    row.go(Closed, 0, true);
    scene.step(0);
    int t = 0;
    while (row.offset() > 4.0 && t < 403) {
        scene.step(1);
        ++t;
    }
    QVERIFY2(row.offset() >= 2.0, qPrintable(QString::number(row.offset())));
    QCOMPARE(row.play->width(), 6.0);
    const qreal offset = row.offset();
    const QPointF playRight = row.play->mapToItem(row.item, { row.play->width(), 0 });
    QVERIFY2(playRight.x() > offset + 1.0, qPrintable(QString::number(playRight.x())));
    const QImage image = scene.grab();
    const qreal y = row.item->mapToScene({ 0, row.item->height() / 2 }).y();
    for (qreal x = std::ceil(offset) + 0.5; x < playRight.x() - 0.5; x += 1.0) {
        const QColor color = SteppedScene::colorAt(image, row.item->mapToScene({ x, 0 }).x(), y);
        QVERIFY2(!nearColor(color, primary, 8) && nearColor(color, surface, 2),
                 qPrintable(QStringLiteral("at x %1, offset %2: %3, the surface is %4")
                                    .arg(x)
                                    .arg(offset)
                                    .arg(color.name(), surface.name())));
    }
}

void tst_SwipeableListItem::slideIsStableInTheFrameItArrives_data()
{
    QTest::addColumn<int>("from");
    QTest::addColumn<int>("to");
    QTest::addColumn<qreal>("target");
    QTest::addColumn<int>("duration");
    QTest::addColumn<QString>("told");
    // floor((136 / 236 + 1) * 256) = 403; (400 / 236 + 1) * 256 = 689.9: at most 600. The row
    // is 400 wide, so 400 is the longest full-swipe return it has
    QTest::newRow("closed from open, 136") << int(Open) << int(Closed) << 0.0 << 403
                                          << QStringLiteral("423");
    QTest::newRow("closed from the full swipe, 400")
            << int(Primary) << int(Closed) << 0.0 << 600 << QStringLiteral("523");
    QTest::newRow("full swipe from closed, 400")
            << int(Closed) << int(Primary) << 400.0 << 600 << QStringLiteral("25");
}

// The slides to Closed and to SwipePrimaryAction end in the frame the content arrives on its
// last pixel, as ViewDragHelper's settle stops once the scroller's rounded position is the
// final one: the state is stable then, not at the slide's nominal end
void tst_SwipeableListItem::slideIsStableInTheFrameItArrives()
{
    QFETCH(int, from);
    QFETCH(int, to);
    QFETCH(qreal, target);
    QFETCH(int, duration);
    QFETCH(QString, told);
    SCENE(rowQml());
    if (from != Closed)
        row.go(from, 1, false);
    row.go(to, to == Closed ? 0 : 1, true);
    scene.step(0);
    QCOMPARE(row.state(), int(Settling));
    int arrived = 0;
    for (int t = 1; t <= duration && arrived == 0; ++t) {
        scene.step(1);
        if (row.offset() == target)
            arrived = t;
        else
            QCOMPARE(row.state(), int(Settling));
    }
    QVERIFY(arrived > 0);
    qInfo("arrived and stable at %d ms of %d", arrived, duration);
    QVERIFY2(row.state() == to,
             qPrintable(QStringLiteral("at %1 ms of %2 the offset is %3 and the state %4")
                                .arg(arrived)
                                .arg(duration)
                                .arg(row.offset())
                                .arg(row.state())));
    QVERIFY(arrived < duration);
    QCOMPARE(row.told(), told);
    // the rest of the nominal slide changes nothing
    scene.step(duration);
    QCOMPARE(row.offset(), target);
    QCOMPARE(row.told(), told);
}

// The default slide to Open is the original's: its curve (0.42, 1.67, 0.21, 0.9) passes the
// open place by 9.2 % of the way, 148.5 for 136, and the row is Settling for the full 350 ms
void tst_SwipeableListItem::openSlideOfTheDefaultPassesTheOpenPlace()
{
    SCENE(rowQml());
    QCOMPARE(row.item->property("openOvershoot").toBool(), true);
    row.go(Open, 1, true);
    scene.step(0);
    qreal peak = 0;
    QString frames = QStringLiteral("0");
    for (int t = 1; t < 350; ++t) {
        scene.step(1);
        frames += QLatin1Char(' ') + QString::number(row.offset());
        peak = std::max(peak, row.offset());
        QCOMPARE(row.state(), int(Settling));
    }
    qInfo("frames: %s", qPrintable(frames));
    QVERIFY2(std::abs(peak - 136.0 * 1.0920938) <= 0.5 + 1e-9, qPrintable(QString::number(peak)));
    scene.step(1);
    QCOMPARE(row.offset(), 136.0);
    QCOMPARE(row.state(), int(Open));
    QCOMPARE(row.told(), QStringLiteral("24"));
}

void tst_SwipeableListItem::openSlideWithoutOvershoot_data()
{
    // the side, and where a slow drag is released (0: setSwipeState() from Closed). The start
    // side opens at 136 and is Indirect: a release at 200, nearer to open than to the full
    // swipe, opens it. The end side opens at 68 and is Disabled: the drag stops at 84
    QTest::addColumn<int>("side");
    QTest::addColumn<int>("released");
    QTest::newRow("start, from closed") << 1 << 0;
    QTest::newRow("end, from closed") << -1 << 0;
    QTest::newRow("start, below the open place") << 1 << 72;
    QTest::newRow("start, beyond the open place") << 1 << 200;
    QTest::newRow("end, at the drag's stop beyond the open place") << -1 << -84;
}

// With openOvershoot false the slide to Open takes 350 ms along M3's legacy decelerate curve
// (0, 0, 0.2, 1): the content moves toward the open place in every frame and never passes it,
// and the slide ends, Open, in the frame the content arrives on the open place's pixel, as
// ViewDragHelper's settle ends
void tst_SwipeableListItem::openSlideWithoutOvershoot()
{
    QFETCH(int, side);
    QFETCH(int, released);
    SCENE(rowQml("Indirect", "openOvershoot: false\n"));
    const qreal open = side > 0 ? 136.0 : -68.0;
    if (released == 0) {
        row.go(Open, side, true);
    } else {
        Pointer pointer(scene.root()->window(), nullptr);
        pointer.press(row.center() - QPoint(150 * side, 0));
        pointer.move({ 9 * side, 0 }, 40);
        while (side * row.offset() < side * released)
            pointer.move({ 4 * side, 0 }, 40);
        pointer.release(40);
    }
    QCOMPARE(row.state(), int(Settling));
    scene.step(0);
    const qreal from = row.offset();
    QCOMPARE(row.state(), int(Settling));
    QVERIFY(from != open);
    QEasingCurve curve(QEasingCurve::BezierSpline);
    curve.addCubicBezierSegment({ 0.0, 0.0 }, { 0.2, 1.0 }, { 1.0, 1.0 });
    QString frames = QString::number(from);
    qreal before = from;
    int arrived = 0;
    for (int t = 1; t <= 350 && arrived == 0; ++t) {
        scene.step(1);
        const qreal offset = row.offset();
        frames += QLatin1Char(' ') + QString::number(offset);
        // on the way in, never past the open place
        QVERIFY2((offset - open) * (from - open) >= 0.0,
                 qPrintable(QStringLiteral("at %1 ms: %2").arg(t).arg(offset)));
        QVERIFY2(std::abs(offset - open) <= std::abs(before - open),
                 qPrintable(QStringLiteral("at %1 ms: %2 after %3").arg(t).arg(offset).arg(before)));
        ON_PIXEL(row.item, offset, from + (open - from) * curve.valueForProgress(t / 350.0));
        before = offset;
        if (offset == open)
            arrived = t;
        else
            QCOMPARE(row.state(), int(Settling));
    }
    qInfo("from %g, frames: %s", from, qPrintable(frames));
    QVERIFY(arrived > 0);
    qInfo("arrived and Open at %d ms of 350", arrived);
    QVERIFY(arrived < 350);
    QCOMPARE(row.state(), int(Open));
    QCOMPARE(row.offset(), open);
    QCOMPARE(row.offset(), std::round(row.offset()));
    QVERIFY(row.told().endsWith(QStringLiteral("24")));
    const QString told = row.told();
    // the rest of the nominal slide changes nothing
    scene.step(350);
    QCOMPARE(row.offset(), open);
    QCOMPARE(row.told(), told);
}

// openOvershoot is of the slide to Open only: the slides to Closed and to SwipePrimaryAction
// are the same, frame by frame
void tst_SwipeableListItem::openOvershootLeavesTheOtherSlides()
{
    const auto series = [](const QByteArray &extra, int from, int to) {
        QStringList frames;
        SteppedScene scene(inWindow(rowQml("Indirect", extra)));
        if (!scene.isValid())
            return frames;
        Row row(scene);
        if (from != Closed)
            row.go(from, 1, false);
        row.go(to, to == Closed ? 0 : 1, true);
        scene.step(0);
        for (int t = 0; t <= 600; ++t) {
            frames << QStringLiteral("%1/%2").arg(row.offset()).arg(row.state());
            scene.step(1);
        }
        frames << row.told();
        return frames;
    };
    for (const auto &[from, to] : { std::pair { int(Open), int(Closed) },
                                    std::pair { int(Primary), int(Closed) },
                                    std::pair { int(Closed), int(Primary) } }) {
        const QStringList original = series({}, from, to);
        QVERIFY(!original.isEmpty());
        QCOMPARE(series("openOvershoot: false\n", from, to), original);
    }
}

// A tap in the frame after the content arrived from Open reaches the content, which sees the
// row closed
void tst_SwipeableListItem::tapAfterTheArrivalReachesTheContent()
{
    SCENE(rowQml("Indirect", "property int tapState: 0\n",
                 "ListTile { objectName: \"tile\"; title: \"Track\"\n"
                 "onClicked: row.tapState = row.swipeState }"));
    row.go(Open, 1, false);
    row.go(Closed, 0, true);
    scene.step(0);
    int t = 0;
    while (row.offset() != 0.0 && t < 403) {
        scene.step(1);
        ++t;
    }
    scene.step(1);
    QSignalSpy clicked(row.tile, SIGNAL(clicked()));
    Pointer pointer(scene.root()->window(), nullptr);
    pointer.press(row.center());
    pointer.release();
    QCOMPARE(clicked.count(), 1);
    QVERIFY2(row.item->property("tapState").toInt() == int(Closed),
             qPrintable(QStringLiteral("tapped at %1 ms in the state %2")
                                .arg(t + 1)
                                .arg(row.item->property("tapState").toInt())));
    QCOMPARE(row.state(), int(Closed));
    QCOMPARE(row.told(), QStringLiteral("423"));
}

// A handler that closes the row when the slide to the full swipe arrives (the pattern of
// docs/components.md) starts the close slide from inside the frame that ended the first one
void tst_SwipeableListItem::closeAskedWhenTheFullSwipeArrives()
{
    SCENE(rowQml("Indirect",
                 "Connections { target: row; function onSwipeStateChanged() {"
                 " if (row.swipeState === SwipeableListItem.SwipePrimaryAction)"
                 " row.setSwipeState(SwipeableListItem.Closed, null, true) } }\n"));
    QTest::failOnWarning();
    row.go(Primary, 1, true);
    scene.step(0);
    int t = 0;
    while (row.state() == Settling && row.told() == QStringLiteral("2") && t < 600) {
        scene.step(1);
        ++t;
    }
    QCOMPARE(row.told(), QStringLiteral("252"));
    QCOMPARE(row.state(), int(Settling));
    QCOMPARE(row.offset(), 400.0);
    scene.step(1);
    QVERIFY(row.offset() < 400.0);
    scene.step(600);
    QCOMPARE(row.offset(), 0.0);
    QCOMPARE(row.state(), int(Closed));
    QCOMPARE(row.told(), QStringLiteral("2523"));
}

// The layout places its children 4 below its top and 4 above its bottom: the original's icon
// buttons of a reveal layout keep the insets 4 at the top and the bottom (m3_btn_inset), only
// those at the sides are 0. In a row 68 high they are 60 high
void tst_SwipeableListItem::revealChildrenAreInset()
{
    SCENE(rowQml("Indirect", {}, "Item { objectName: \"tile\"; implicitHeight: 68 }"));
    QCOMPARE(row.item->height(), 68.0);
    row.go(Open, 1, false);
    for (QQuickItem *child : { row.play, row.queue }) {
        QCOMPARE(child->y(), 4.0);
        QCOMPARE(child->height(), 60.0);
    }
    row.go(Open, -1, false);
    QCOMPARE(row.playlist->y(), 4.0);
    QCOMPARE(row.playlist->height(), 60.0);
    // the row's height changes: the children follow
    row.tile->setProperty("implicitHeight", 56);
    QCOMPARE(row.item->height(), 56.0);
    QCOMPARE(row.playlist->y(), 4.0);
    QCOMPARE(row.playlist->height(), 48.0);
}

// The layout decides the children's height as it decides their width: an app's own height
// is replaced
void tst_SwipeableListItem::explicitChildHeightIsOverridden()
{
    SteppedScene scene(inWindow(
            "SwipeableListItem { objectName: \"row\"; width: 400\n"
            "function openStart() {"
            " setSwipeState(SwipeableListItem.Open, startLayout, false) }\n"
            "swipeableItem: Item { implicitHeight: 68 }\n"
            "startRevealLayout: ListItemRevealLayout { id: startLayout\n"
            "IconButton { objectName: \"fixed\"; implicitWidth: 64; height: 30; y: 20\n"
            "icon.name: \"delete\" }\n"
            "IconButton { objectName: \"bound\"; implicitWidth: 64\n"
            "height: parent ? parent.height : 0; icon.name: \"add\" } } }"));
    QVERIFY(scene.isValid());
    QQuickItem *row = scene.find(QStringLiteral("row"));
    QQuickItem *fixed = scene.find(QStringLiteral("fixed"));
    QQuickItem *bound = scene.find(QStringLiteral("bound"));
    QVERIFY(row && fixed && bound);
    QVERIFY(QMetaObject::invokeMethod(row, "openStart"));
    QCOMPARE(row->property("swipeOffset").toReal(), 128.0);
    for (QQuickItem *child : { fixed, bound }) {
        QCOMPARE(child->y(), 4.0);
        QCOMPARE(child->height(), 60.0);
    }
}

// An IconButton child takes the original's icon size of an icon button, 20, unless the app
// gave it a size of its own; also one added later
void tst_SwipeableListItem::iconButtonChildrenTakeTheirIconSize()
{
    SteppedScene scene(inWindow(
            "SwipeableListItem { objectName: \"row\"; width: 400\n"
            "function addButton() { return Qt.createQmlObject("
            "'import Material3; IconButton { objectName: \"added\"; implicitWidth: 64 }',"
            " startLayout) }\n"
            "swipeableItem: Item { implicitHeight: 68 }\n"
            "startRevealLayout: ListItemRevealLayout { id: startLayout\n"
            "IconButton { objectName: \"plain\"; implicitWidth: 64; icon.name: \"delete\" }\n"
            "IconButton { objectName: \"own\"; implicitWidth: 64; iconSize: 28\n"
            "icon.name: \"add\" }\n"
            "IconButton { objectName: \"ownBound\"; implicitWidth: 64; iconSize: 2 * 9\n"
            "icon.name: \"star\" } } }"));
    QVERIFY(scene.isValid());
    QQuickItem *row = scene.find(QStringLiteral("row"));
    QVERIFY(row);
    QCOMPARE(scene.find(QStringLiteral("plain"))->property("iconSize").toReal(), 20.0);
    QCOMPARE(scene.find(QStringLiteral("own"))->property("iconSize").toReal(), 28.0);
    QCOMPARE(scene.find(QStringLiteral("ownBound"))->property("iconSize").toReal(), 18.0);
    QVariant added;
    QVERIFY(QMetaObject::invokeMethod(row, "addButton", Q_RETURN_ARG(QVariant, added)));
    QQuickItem *button = added.value<QQuickItem *>();
    QVERIFY(button);
    QCOMPARE(button->property("iconSize").toReal(), 20.0);
}

void tst_SwipeableListItem::primarySlide_data()
{
    // (400 / 236 + 1) * 256 = 689.9: at most 600
    QTest::addColumn<int>("milliseconds");
    QTest::addColumn<qreal>("value");
    QTest::newRow("50") << 50 << 0.352772151;
    QTest::newRow("150") << 150 << 0.762695312;
    QTest::newRow("300") << 300 << 0.968750000;
    QTest::newRow("600") << 600 << 1.0;
}

void tst_SwipeableListItem::primarySlide()
{
    QFETCH(int, milliseconds);
    QFETCH(qreal, value);
    SCENE(rowQml());
    row.go(Primary, 1, true);
    scene.step(0);
    scene.step(milliseconds);
    ON_PIXEL(row.item, row.offset(), 400.0 * value);
    QCOMPARE(row.state(), milliseconds >= 600 ? int(Primary) : int(Settling));
    if (milliseconds >= 600) {
        // the full swipe: the content has faded out, the primary button fills the row
        QCOMPARE(row.tile->opacity(), 0.0);
        QCOMPARE(row.container()->opacity(), 0.0);
        QCOMPARE(row.play->width(), 386.0);
        QCOMPARE(row.queue->width(), 6.0);
        QCOMPARE(Row::iconOpacity(row.queue), 0.0);
        QCOMPARE(row.told(), QStringLiteral("25"));
    }
}

void tst_SwipeableListItem::keepsItsPlaceWhenTheWidthChanges()
{
    SCENE(rowQml());
    row.go(Primary, 1, false);
    row.item->setWidth(300);
    QCOMPARE(row.offset(), 300.0);
    row.go(Open, -1, false);
    row.item->setWidth(400);
    QCOMPARE(row.offset(), -68.0);
    QCOMPARE(row.end->x(), 332.0);
}

// The way up to the slop does not count: with a finger the drag begins after 18 pixels, here
// at the move to 21
void tst_SwipeableListItem::dragBeginsAfterTheSlop()
{
    SCENE(rowQml());
    Pointer pointer(scene.root()->window(), m_touch);
    pointer.press(row.center());
    for (int i = 0; i < 6; ++i)
        pointer.move({ 3, 0 });
    SKIP_IF_ACTIVATION_LOST(scene);
    QCOMPARE(row.offset(), 0.0);
    QCOMPARE(row.state(), int(Closed));
    // nothing kept before the slop (SwipeArea: no early keep)
    QQuickItem *area = row.item->property("contentItem").value<QQuickItem *>();
    QVERIFY(!area->keepTouchGrab());
    QVERIFY(!row.tile->keepTouchGrab());
    pointer.move({ 3, 0 });
    QCOMPARE(row.state(), int(Dragging));
    QCOMPARE(row.offset(), 0.0);
    for (int i = 0; i < 3; ++i)
        pointer.move({ 3, 0 });
    QCOMPARE(row.offset(), 9.0);
    QVERIFY(row.item->property("contentItem").value<QQuickItem *>()->keepTouchGrab());
    // held still before the lift, longer than the 40 ms after which a pointer counts as
    // stopped: the place decides
    QTest::qWait(100);
    pointer.release();
    scene.step(0);
    scene.step(600);
    QCOMPARE(row.state(), int(Closed));
}

void tst_SwipeableListItem::dragStopsPastTheFullSwipe()
{
    SCENE(rowQml());
    Pointer pointer(scene.root()->window(), nullptr);
    pointer.press(row.center() - QPoint(190, 0));
    pointer.move({ 9, 0 });
    for (int i = 0; i < 10; ++i)
        pointer.move({ 50, 0 });
    QCOMPARE(row.offset(), 416.0);
    pointer.release();
}

void tst_SwipeableListItem::dragStopsPastOpenWhenDisabled()
{
    SCENE(rowQml());
    Pointer pointer(scene.root()->window(), nullptr);
    pointer.press(row.center() + QPoint(150, 0));
    pointer.move({ -9, 0 });
    for (int i = 0; i < 10; ++i)
        pointer.move({ -30, 0 });
    QCOMPARE(row.offset(), -84.0);
    // 84 / 68 of the button's width, 79.06; the margins keep their 2 beyond the open place,
    // and the button, which ends at the content less its margin, takes the rest: 80
    QCOMPARE(row.playlist->width(), 80.0);
    pointer.release();
}

void tst_SwipeableListItem::buttonsTakeTheirShare()
{
    SCENE(rowQml());
    Pointer pointer(scene.root()->window(), nullptr);
    pointer.press(row.center());
    pointer.move({ 9, 0 });
    pointer.move({ 51, 0 });
    QCOMPARE(row.offset(), 51.0);
    QCOMPARE(row.start->width(), 51.0);
    QCOMPARE(Row::iconOpacity(row.play), 0.5);
    QCOMPARE(Row::iconOpacity(row.queue), 0.5);
    pointer.move({ 17, 0 });
    QCOMPARE(row.play->x(), 1.0);
    QCOMPARE(row.play->width(), 32.0);
    QCOMPARE(row.queue->x(), 35.0);
    QCOMPARE(row.queue->width(), 32.0);
    QCOMPARE(Row::iconOpacity(row.play), 1.0);
    // beyond E = 136 + 16 the primary button grows from its width at E: progress
    // (268 - 152) / 248, the primary button lerp(71.53, 386, 0.468) = 218.62, the other
    // lerp(72.47, 6, 0.468) = 41.38 (docs/components.md, "Full swipe from the zone's end")
    pointer.move({ 200, 0 });
    QCOMPARE(row.offset(), 268.0);
    QCOMPARE(row.play->width(), 219.0);
    QCOMPARE(row.queue->x(), 225.0);
    QCOMPARE(row.queue->width(), 41.0);
    QCOMPARE(Row::iconOpacity(row.queue), 1.0 - 116.0 / 248.0);
    pointer.release();
}

// From the middle between open and the full swipe, 268, to the full swipe at 400
void tst_SwipeableListItem::contentFades()
{
    SCENE(rowQml());
    Pointer pointer(scene.root()->window(), nullptr);
    pointer.press(row.center() - QPoint(150, 0));
    pointer.move({ 9, 0 });
    pointer.move({ 268, 0 });
    QCOMPARE(row.tile->opacity(), 1.0);
    pointer.move({ 66, 0 });
    QCOMPARE(row.tile->opacity(), 0.5);
    QCOMPARE(row.container()->opacity(), 0.5);
    pointer.move({ 66, 0 });
    QCOMPARE(row.tile->opacity(), 0.0);
    pointer.release();
}

// A slow mouse, 4 pixels each 40 ms of the events' clock (100 px/s): the place decides
void tst_SwipeableListItem::slowRelease_data()
{
    QTest::addColumn<int>("offset");
    QTest::addColumn<int>("state");
    QTest::newRow("nearer to closed") << 64 << int(Closed);
    QTest::newRow("nearer to open") << 72 << int(Open);
    QTest::newRow("nearer to open than to the full swipe") << 264 << int(Open);
    QTest::newRow("nearer to the full swipe") << 272 << int(Primary);
}

void tst_SwipeableListItem::slowRelease()
{
    QFETCH(int, offset);
    QFETCH(int, state);
    SCENE(rowQml());
    Pointer pointer(scene.root()->window(), nullptr);
    pointer.press(row.center() - QPoint(150, 0));
    pointer.move({ 9, 0 }, 40);
    while (row.offset() < offset)
        pointer.move({ 4, 0 }, 40);
    QCOMPARE(row.offset(), qreal(offset));
    pointer.release(40);
    QCOMPARE(row.state(), int(Settling));
    scene.step(0);
    scene.step(600);
    QCOMPARE(row.state(), state);
    QCOMPARE(row.offset(), state == Closed ? 0.0 : state == Open ? 136.0 : 400.0);
}

// A fast mouse, 40 pixels each 8 ms (5000 px/s), from closed
void tst_SwipeableListItem::flingFromClosed_data()
{
    QTest::addColumn<QByteArray>("mode");
    QTest::addColumn<int>("state");
    QTest::newRow("Indirect") << QByteArray("Indirect") << int(Open);
    QTest::newRow("Direct") << QByteArray("Direct") << int(Primary);
    QTest::newRow("Disabled") << QByteArray("Disabled") << int(Open);
}

void tst_SwipeableListItem::flingFromClosed()
{
    QFETCH(QByteArray, mode);
    QFETCH(int, state);
    SCENE(rowQml(mode));
    Pointer pointer(scene.root()->window(), nullptr);
    pointer.press(row.center() - QPoint(150, 0));
    pointer.move({ 9, 0 }, 8);
    pointer.move({ 40, 0 }, 8);
    pointer.release(8);
    scene.step(0);
    scene.step(600);
    QCOMPARE(row.state(), state);
}

void tst_SwipeableListItem::flingFromOpenIsThePrimaryAction()
{
    SCENE(rowQml());
    row.go(Open, 1, false);
    Pointer pointer(scene.root()->window(), nullptr);
    pointer.press(row.center());
    pointer.move({ 9, 0 }, 8);
    pointer.move({ 40, 0 }, 8);
    pointer.release(8);
    scene.step(0);
    scene.step(600);
    QCOMPARE(row.state(), int(Primary));
    QCOMPARE(row.told(), QStringLiteral("4125"));
}

// A drag that begins on a revealed button moves the row too; a fast one back from the full
// swipe stops at open with Indirect
void tst_SwipeableListItem::flingBackFromThePrimaryActionOnAButton()
{
    SCENE(rowQml());
    row.go(Primary, 1, false);
    QSignalSpy clicked(row.play, SIGNAL(clicked()));
    Pointer pointer(scene.root()->window(), nullptr);
    pointer.press(row.center());
    pointer.move({ -9, 0 }, 8);
    pointer.move({ -40, 0 }, 8);
    QCOMPARE(row.state(), int(Dragging));
    pointer.release(8);
    scene.step(0);
    scene.step(600);
    QCOMPARE(row.state(), int(Open));
    QCOMPARE(clicked.count(), 0);
}

void tst_SwipeableListItem::dragTakenAwayIsReleased()
{
    SCENE(rowQml());
    Pointer pointer(scene.root()->window(), nullptr);
    pointer.press(row.center());
    pointer.move({ 9, 0 }, 40);
    pointer.move({ 100, 0 }, 40);
    QCOMPARE(row.state(), int(Dragging));
    // something else takes the mouse: a release without a velocity, nearer to open
    row.item->property("contentItem").value<QQuickItem *>()->ungrabMouse();
    QCOMPARE(row.state(), int(Settling));
    scene.step(0);
    scene.step(600);
    QCOMPARE(row.state(), int(Open));
    pointer.release();
}

void tst_SwipeableListItem::swipeDisabled()
{
    SCENE(rowQml("Indirect", "swipeEnabled: false\n"));
    QSignalSpy clicked(row.tile, SIGNAL(clicked()));
    Pointer pointer(scene.root()->window(), m_touch);
    pointer.press(row.center());
    for (int i = 0; i < 10; ++i)
        pointer.move({ 5, 0 });
    QCOMPARE(row.offset(), 0.0);
    pointer.release();
    clicked.clear();
    pointer.press(row.center());
    pointer.release();
    QCOMPARE(clicked.count(), 1);
}

void tst_SwipeableListItem::tapReachesTheContent()
{
    SCENE(inList(rowQml()));
    QSignalSpy clicked(row.tile, SIGNAL(clicked()));
    for (QPointingDevice *device : { m_touch, static_cast<QPointingDevice *>(nullptr) }) {
        Pointer pointer(scene.root()->window(), device);
        pointer.press(row.center());
        pointer.release();
    }
    QCOMPARE(clicked.count(), 2);
    QCOMPARE(row.state(), int(Closed));
}

void tst_SwipeableListItem::tapReachesARevealedButton()
{
    SCENE(inList(rowQml()));
    row.go(Open, 1, false);
    QSignalSpy clicked(row.play, SIGNAL(clicked()));
    Pointer pointer(scene.root()->window(), m_touch);
    pointer.press(row.play->mapToScene({ 32, 20 }).toPoint());
    pointer.release();
    QCOMPARE(clicked.count(), 1);
}

void tst_SwipeableListItem::dragCancelsTheContentsPress()
{
    SCENE(inList(rowQml()));
    QSignalSpy clicked(row.tile, SIGNAL(clicked()));
    QSignalSpy canceled(row.tile, SIGNAL(canceled()));
    Pointer pointer(scene.root()->window(), m_touch);
    pointer.press(row.center());
    // the content has a finger's press after the tap timeout
    scene.step(0);
    scene.step(100);
    QVERIFY(row.tile->property("pressed").toBool());
    for (int i = 0; i < 10; ++i)
        pointer.move({ 3, 0 });
    SKIP_IF_ACTIVATION_LOST(scene);
    QVERIFY(!row.tile->property("pressed").toBool());
    QCOMPARE(canceled.count(), 1);
    pointer.release();
    QCOMPARE(clicked.count(), 0);
}

// What the content hears of, in the order it is told
static const QByteArray loggingTile =
        "ListTile { objectName: \"tile\"; title: \"Track\"; property string log: \"\"\n"
        "onPressed: log += \"p\"; onReleased: log += \"r\"; onClicked: log += \"c\"\n"
        "onCanceled: log += \"x\" }";

// A finger's press reaches the content after the tap timeout of 100 ms, as Android's view
// shows its press in a scrolling container only then (View.java:18172-18183,
// ViewConfiguration.java:132): the default of tapTimeout
void tst_SwipeableListItem::fingerPressReachesTheContentAfterTheTapTimeout()
{
    SCENE(inList(rowQml("Indirect", {}, loggingTile)));
    QCOMPARE(row.item->property("tapTimeout").toInt(), 100);
    Pointer pointer(scene.root()->window(), m_touch);
    pointer.press(row.center());
    scene.step(0);
    QVERIFY(!row.tile->property("pressed").toBool());
    scene.step(99);
    SKIP_IF_ACTIVATION_LOST(scene);
    QVERIFY(!row.tile->property("pressed").toBool());
    QCOMPARE(row.tile->property("log").toString(), QString());
    scene.step(1);
    QVERIFY(row.tile->property("pressed").toBool());
    QCOMPARE(row.tile->property("log").toString(), QStringLiteral("p"));
    pointer.release();
    QVERIFY(!row.tile->property("pressed").toBool());
    QCOMPARE(row.tile->property("log").toString(), QStringLiteral("prc"));
    QCOMPARE(row.state(), int(Closed));
}

// A lift before the timeout is a tap all the same: the press, then the release, at once
void tst_SwipeableListItem::fingerTapBeforeTheTapTimeoutClicksOnce()
{
    SCENE(inList(rowQml("Indirect", {}, loggingTile)));
    Pointer pointer(scene.root()->window(), m_touch);
    pointer.press(row.center());
    scene.step(0);
    scene.step(50);
    SKIP_IF_ACTIVATION_LOST(scene);
    QCOMPARE(row.tile->property("log").toString(), QString());
    pointer.release();
    QCOMPARE(row.tile->property("log").toString(), QStringLiteral("prc"));
    QVERIFY(!row.tile->property("pressed").toBool());
    // and nothing more when the timeout would have been over
    scene.step(100);
    QCOMPARE(row.tile->property("log").toString(), QStringLiteral("prc"));
    QVERIFY(!row.tile->property("pressed").toBool());
}

// An app that lengthens the tap timeout has the content pressed after its own time
void tst_SwipeableListItem::fingerPressReachesTheContentAfterALongerTapTimeout()
{
    SCENE(inList(rowQml("Indirect", "tapTimeout: 150\n", loggingTile)));
    QCOMPARE(row.item->property("tapTimeout").toInt(), 150);
    Pointer pointer(scene.root()->window(), m_touch);
    pointer.press(row.center());
    scene.step(0);
    scene.step(149);
    SKIP_IF_ACTIVATION_LOST(scene);
    QVERIFY(!row.tile->property("pressed").toBool());
    QCOMPARE(row.tile->property("log").toString(), QString());
    scene.step(1);
    QVERIFY(row.tile->property("pressed").toBool());
    QCOMPARE(row.tile->property("log").toString(), QStringLiteral("p"));
    pointer.release();
    QVERIFY(!row.tile->property("pressed").toBool());
    QCOMPARE(row.tile->property("log").toString(), QStringLiteral("prc"));
    QCOMPARE(row.state(), int(Closed));
}

// and a lift before that time, past the default's 100 ms, is a tap that clicks once
void tst_SwipeableListItem::fingerTapBeforeALongerTapTimeoutClicksOnce()
{
    SCENE(inList(rowQml("Indirect", "tapTimeout: 150\n", loggingTile)));
    Pointer pointer(scene.root()->window(), m_touch);
    pointer.press(row.center());
    scene.step(0);
    scene.step(120);
    SKIP_IF_ACTIVATION_LOST(scene);
    QCOMPARE(row.tile->property("log").toString(), QString());
    pointer.release();
    QCOMPARE(row.tile->property("log").toString(), QStringLiteral("prc"));
    QVERIFY(!row.tile->property("pressed").toBool());
    scene.step(100);
    QCOMPARE(row.tile->property("log").toString(), QStringLiteral("prc"));
    QVERIFY(!row.tile->property("pressed").toBool());
}

// A swipe that begins before the timeout was never the content's
void tst_SwipeableListItem::swipeBeforeTheTapTimeoutPressesNothing()
{
    SCENE(inList(rowQml("Indirect", {}, loggingTile)));
    Pointer pointer(scene.root()->window(), m_touch);
    pointer.press(row.center());
    scene.step(0);
    scene.step(60);
    for (int i = 0; i < 7; ++i)
        pointer.move({ 3, 0 });
    SKIP_IF_ACTIVATION_LOST(scene);
    QCOMPARE(row.state(), int(Dragging));
    scene.step(100);
    QCOMPARE(row.tile->property("log").toString(), QString());
    QVERIFY(!row.tile->property("pressed").toBool());
    pointer.release();
    scene.step(0);
    scene.step(600);
    QCOMPARE(row.tile->property("log").toString(), QString());
}

// Nor is a touch that the list takes for its scroll before the timeout
void tst_SwipeableListItem::scrollBeforeTheTapTimeoutPressesNothing()
{
    SCENE(inList(rowQml("Indirect", {}, loggingTile)));
    QQuickItem *list = scene.find(QStringLiteral("list"));
    Pointer pointer(scene.root()->window(), m_touch);
    pointer.press(row.center());
    scene.step(0);
    scene.step(30);
    for (int i = 0; i < 10; ++i)
        pointer.move({ 0, -4 });
    SKIP_IF_ACTIVATION_LOST(scene);
    QVERIFY(list->property("contentY").toReal() > 10);
    scene.step(200);
    QCOMPARE(row.tile->property("log").toString(), QString());
    pointer.release();
    scene.step(0);
    scene.step(2000);
    QCOMPARE(row.tile->property("log").toString(), QString());
    QCOMPARE(row.offset(), 0.0);
}

// The exclusive grabber of the touch point as the device tells it (QPointingDevice::grabChanged)
struct GrabLog
{
    explicit GrabLog(QPointingDevice *device)
    {
        const auto changed = [this](QObject *grabber, QPointingDevice::GrabTransition transition,
                                    const QPointerEvent *, const QEventPoint &) {
            switch (transition) {
            case QPointingDevice::GrabExclusive:
                exclusive = grabber;
                break;
            case QPointingDevice::UngrabExclusive:
            case QPointingDevice::CancelGrabExclusive:
                if (exclusive == grabber)
                    exclusive = nullptr;
                break;
            default:
                break;
            }
        };
        watch = QObject::connect(device, &QPointingDevice::grabChanged, changed);
    }
    ~GrabLog() { QObject::disconnect(watch); }
    GrabLog(const GrabLog &) = delete;
    GrabLog &operator=(const GrabLog &) = delete;

    QMetaObject::Connection watch;
    QObject *exclusive = nullptr;
};

// While the press is held the row's area has the exclusive grab, so that a list around it sees
// a grabber and does not begin its own scroll at the first move; it keeps nothing against the
// list. After the timeout the content has the grab.
void tst_SwipeableListItem::heldPressKeepsTheGrabInTheRow()
{
    SCENE(inList(rowQml("Indirect", {}, loggingTile)));
    QQuickItem *area = row.item->property("contentItem").value<QQuickItem *>();
    QVERIFY(area);
    GrabLog grab(m_touch);
    Pointer pointer(scene.root()->window(), m_touch);
    pointer.press(row.center());
    scene.step(0);
    scene.step(50);
    SKIP_IF_ACTIVATION_LOST(scene);
    QCOMPARE(grab.exclusive, area);
    QVERIFY(!area->keepTouchGrab());
    scene.step(50);
    QCOMPARE(grab.exclusive, row.tile);
    QVERIFY(row.tile->property("pressed").toBool());
    pointer.release();
    QCOMPARE(row.tile->property("log").toString(), QStringLiteral("prc"));
}

// A list's vertical drag takes the grab from the area during the held 100 ms: the press is
// dropped, and the content never had it
void tst_SwipeableListItem::listStealsTheGrabOfAHeldPress()
{
    SCENE(inList(rowQml("Indirect", {}, loggingTile)));
    QQuickItem *list = scene.find(QStringLiteral("list"));
    QQuickItem *area = row.item->property("contentItem").value<QQuickItem *>();
    GrabLog grab(m_touch);
    Pointer pointer(scene.root()->window(), m_touch);
    pointer.press(row.center());
    scene.step(0);
    scene.step(20);
    QCOMPARE(grab.exclusive, area);
    for (int i = 0; i < 10; ++i)
        pointer.move({ 0, -4 });
    SKIP_IF_ACTIVATION_LOST(scene);
    QCOMPARE(grab.exclusive, list);
    QVERIFY(list->property("contentY").toReal() > 10);
    scene.step(200);
    QCOMPARE(row.tile->property("log").toString(), QString());
    pointer.release();
    QCOMPARE(row.tile->property("log").toString(), QString());
}

// A move of 2 at 30 ms and the lift at 80: one tap
void tst_SwipeableListItem::fingerTapThatWobblesBeforeTheTapTimeoutClicksOnce()
{
    SCENE(inList(rowQml("Indirect", {}, loggingTile)));
    Pointer pointer(scene.root()->window(), m_touch);
    pointer.press(row.center());
    scene.step(0);
    scene.step(30);
    pointer.move({ 2, 0 }, 1);
    scene.step(50);
    SKIP_IF_ACTIVATION_LOST(scene);
    QCOMPARE(row.tile->property("log").toString(), QString());
    pointer.release();
    QCOMPARE(row.tile->property("log").toString(), QStringLiteral("prc"));
    scene.step(100);
    QCOMPARE(row.tile->property("log").toString(), QStringLiteral("prc"));
    QCOMPARE(row.state(), int(Closed));
}

static void touch(QQuickWindow *window, QPointingDevice *device, int id, QPoint at,
                  QEventPoint::State state, bool otherHeld);

// The presses a window is given, with whether each came from the system and its time (an
// app's or a toolkit's event filter)
struct WindowTouches : QObject
{
    QList<bool> spontaneous;
    QList<quint64> times;
    int lifts = 0;
    int skippedLifts = 0;
    bool eventFilter(QObject *, QEvent *event) override
    {
        if (event->type() == QEvent::TouchBegin) {
            spontaneous << event->spontaneous();
            times << static_cast<QTouchEvent *>(event)->timestamp();
        } else if (event->type() == QEvent::TouchEnd) {
            ++(event->spontaneous() ? lifts : skippedLifts);
        }
        return false;
    }
};

// The held press goes to the window again as an event that is not spontaneous, with the time
// of the finger's press: a filter of the window that skips such events sees one press and one
// lift for a tap
void tst_SwipeableListItem::windowFilterSeesOnePressForATap_data()
{
    QTest::addColumn<int>("liftAt");
    QTest::addRow("lift before the timeout") << 50;
    QTest::addRow("lift after the timeout") << 150;
}

void tst_SwipeableListItem::windowFilterSeesOnePressForATap()
{
    QFETCH(int, liftAt);
    SCENE(inList(rowQml("Indirect", {}, loggingTile)));
    QQuickWindow *window = scene.root()->window();
    WindowTouches touches;
    window->installEventFilter(&touches);
    Pointer pointer(window, m_touch);
    pointer.press(row.center());
    scene.step(0);
    scene.step(liftAt);
    pointer.release();
    window->removeEventFilter(&touches);
    SKIP_IF_ACTIVATION_LOST(scene);
    QCOMPARE(row.tile->property("log").toString(), QStringLiteral("prc"));
    QCOMPARE(touches.spontaneous, (QList<bool> { true, false }));
    QCOMPARE(touches.times.at(1), touches.times.at(0));
    QCOMPARE(touches.lifts, 1);
    QCOMPARE(touches.skippedLifts, liftAt < 100 ? 1 : 0);
}

// A press that is not spontaneous itself, one that a scroller around held and gives again, is
// not held a second time: the content shows pressed at once, and the window has it once
void tst_SwipeableListItem::pressGivenAgainIsNotHeldAgain()
{
    SCENE(inList(rowQml("Indirect", {}, loggingTile)));
    QQuickWindow *window = scene.root()->window();
    // a scroller of the app that holds the finger's press and gives it again: a copy of the
    // window's own event, sent
    struct Holder : QObject
    {
        std::unique_ptr<QTouchEvent> held;
        bool eventFilter(QObject *, QEvent *event) override
        {
            if (event->type() != QEvent::TouchBegin || !event->spontaneous() || held)
                return false;
            held.reset(static_cast<QTouchEvent *>(event->clone()));
            return true;
        }
    } holder;
    WindowTouches touches;
    // the filter installed last sees an event first: the counter before the holder
    window->installEventFilter(&holder);
    window->installEventFilter(&touches);
    Pointer pointer(window, m_touch);
    pointer.press(row.center());
    QVERIFY(holder.held);
    QCOMPARE(row.tile->property("log").toString(), QString());
    QCoreApplication::sendEvent(window, holder.held.get());
    SKIP_IF_ACTIVATION_LOST(scene);
    QCOMPARE(row.tile->property("log").toString(), QStringLiteral("p"));
    scene.step(0);
    scene.step(200);
    QCOMPARE(row.tile->property("log").toString(), QStringLiteral("p"));
    pointer.release();
    window->removeEventFilter(&holder);
    window->removeEventFilter(&touches);
    QCOMPARE(row.tile->property("log").toString(), QStringLiteral("prc"));
    // the finger's press, which the holder kept, and the one press given again
    QCOMPARE(touches.spontaneous, (QList<bool> { true, false }));
}

// A finger's tap on a button inside the row's content, the three dots of a ListTile that open
// a Menu or a button of an Item, is a tap as without the hold: it clicks once, the Menu it opens
// stays open, the focus it gives away stays given. On iOS, in a ListView, a lift right after
// the press, 1 ms, 50 ms and 150 ms after it on the row's clock.
void tst_SwipeableListItem::tapOnAButtonInTheContent_data()
{
    QTest::addColumn<bool>("trailing");
    QTest::addColumn<bool>("menuInside");
    QTest::addColumn<bool>("field");
    QTest::addColumn<bool>("tooltip");
    QTest::addColumn<int>("liftAfter");
    for (bool trailing : { true, false }) {
        for (bool inside : { false, true }) {
            for (bool field : { false, true }) {
                for (bool tooltip : { false, true }) {
                    for (int after : { 0, 1, 50, 150 }) {
                        QTest::addRow("%s, menu %s%s%s, lift after %d",
                                      trailing ? "ListTile's trailing" : "Item's child",
                                      inside ? "in the button" : "in the window",
                                      field ? ", a search bar with the focus" : "",
                                      tooltip ? ", a tooltip" : "", after)
                                << trailing << inside << field << tooltip << after;
                    }
                }
            }
        }
    }
}

// An item by its name among the visual children, also of a view's delegates
static QQuickItem *findItem(QQuickItem *item, const QString &name)
{
    if (!item || item->objectName() == name)
        return item;
    const QList<QQuickItem *> children = item->childItems();
    for (QQuickItem *child : children) {
        if (QQuickItem *found = findItem(child, name))
            return found;
    }
    return nullptr;
}

void tst_SwipeableListItem::tapOnAButtonInTheContent()
{
    QFETCH(bool, trailing);
    QFETCH(bool, menuInside);
    QFETCH(bool, field);
    QFETCH(bool, tooltip);
    QFETCH(int, liftAfter);
    const QByteArray menuQml =
            "Menu { id: menu; objectName: \"menu\"; MenuItem { text: \"One\" } }";
    const QByteArray button =
            QByteArray("IconButton { objectName: \"dots\"; icon.name: \"more_vert\"\n"
                       "text: \"More\"; property string log: \"\"\n")
            + QByteArray(tooltip ? "tooltip: \"Options of Track\"\n" : "")
            + "onPressed: log += \"p\"; onReleased: log += \"r\"; onCanceled: log += \"x\"\n"
            "onClicked: { log += \"c\"; menu.popup()"
            + QByteArray(field ? "" : "; target.forceActiveFocus()") + " }\n"
            + (menuInside ? menuQml : QByteArray()) + " }";
    const QByteArray content = trailing
            ? "ListTile { title: \"Track\"; trailing: " + button + " }"
            : "Item { implicitHeight: 56\n" + button.left(button.size() - 2)
                    + "\nx: 300; y: 4 } }";
    SteppedScene scene(QByteArray("import QtQuick.Layouts\n"
                                  "Item { width: 400; height: 300; Theme.platform: Theme.IOS\n")
                       + QByteArray(field ? "SearchBar { id: bar; objectName: \"bar\"; width: 400\n"
                                            "focus: true }\n"
                                          : "")
                       + "ListView { anchors.fill: parent; anchors.topMargin: 80; model: 1\n"
                       "delegate: SwipeableListItem { width: ListView.view.width\n"
                       "swipeableItem: " + content + "\n"
                       "startRevealLayout: ListItemRevealLayout { IconButton { implicitWidth: 64\n"
                       "height: parent.height; icon.name: \"delete\" } } } }\n"
                       "Item { id: target; objectName: \"target\"; focus: false }\n"
                       + (menuInside ? QByteArray() : menuQml) + " }");
    QVERIFY(scene.isValid());
    QQuickItem *dots = findItem(scene.root(), QStringLiteral("dots"));
    QQuickItem *target = scene.find(QStringLiteral("target"));
    QObject *menu = menuInside ? dots->findChild<QObject *>(QStringLiteral("menu"))
                               : scene.root()->findChild<QObject *>(QStringLiteral("menu"));
    QVERIFY(dots && target && menu);
    QQuickWindow *window = scene.root()->window();
    QQuickItem *bar = scene.find(QStringLiteral("bar"));
    if (field) {
        QVERIFY(bar);
        bar->forceActiveFocus();
        QVERIFY(bar->hasActiveFocus());
    }
    const QPoint at = dots->mapToScene({ dots->width() / 2, dots->height() / 2 }).toPoint();
    QTest::touchEvent(window, m_touch).press(0, at, window).commit();
    if (liftAfter > 0) {
        scene.step(0);
        scene.step(liftAfter);
    }
    QTest::touchEvent(window, m_touch).release(0, at, window).commit();
    SKIP_IF_ACTIVATION_LOST(scene);
    QCOMPARE(dots->property("log").toString(), QStringLiteral("prc"));
    QVERIFY(menu->property("opened").toBool() || menu->property("visible").toBool());
    for (int i = 0; i < 5; ++i) {
        scene.step(0);
        scene.step(100);
    }
    QCOMPARE(dots->property("log").toString(), QStringLiteral("prc"));
    QVERIFY(menu->property("opened").toBool());
    if (field) {
        // the open menu has the focus, not the search bar (as an unheld tap leaves it)
        QVERIFY(!bar->hasActiveFocus());
        QVERIFY(window->activeFocusItem() != bar);
    } else {
        QVERIFY(target->hasActiveFocus());
    }
}

// A finger held still on a button with a tooltip inside the row's content: the tooltip's long
// press counts from the finger's press, not from the press the row gives again after 100 ms, as
// Android's view counts its long press from the real press (CheckForTap starts the long-click
// check with getLongPressTimeout() - getTapTimeout(), android frameworks/base 1cdfff555f4a:
// core/java/android/view/View.java:31499-31511). The tooltip shows 500 ms after the press
// (Tooltip.qml, TooltipMotion.longPressTimeout), takes the press, so the lift clicks nothing,
// and hides 1500 ms after the lift (showDuration) with its fade. A row with a longer tap
// timeout times the long press from the finger's press all the same.
void tst_SwipeableListItem::longPressOnAButtonInTheContentShowsItsTooltip_data()
{
    QTest::addColumn<QByteArray>("tapTimeout");
    QTest::newRow("default") << QByteArray();
    QTest::newRow("150") << QByteArray("tapTimeout: 150\n");
}

void tst_SwipeableListItem::longPressOnAButtonInTheContentShowsItsTooltip()
{
    QFETCH(QByteArray, tapTimeout);
    SteppedScene scene(
            "Item { width: 400; height: 300; Theme.platform: Theme.IOS\n"
            "ListView { anchors.fill: parent; model: 1\n"
            "delegate: SwipeableListItem { width: ListView.view.width\n"
            + tapTimeout
            + "swipeableItem: ListTile { title: \"Track\"\n"
            "trailing: IconButton { objectName: \"dots\"; icon.name: \"more_vert\"\n"
            "tooltip: \"Options of Track\"; property string log: \"\"\n"
            "onPressed: log += \"p\"; onReleased: log += \"r\"; onCanceled: log += \"x\"\n"
            "onClicked: { log += \"c\"; menu.popup() } } }\n"
            "startRevealLayout: ListItemRevealLayout { IconButton { implicitWidth: 64\n"
            "height: parent.height; icon.name: \"delete\" } } } }\n"
            "Menu { id: menu; objectName: \"menu\"; MenuItem { text: \"One\" } } }");
    QVERIFY(scene.isValid());
    QQuickItem *dots = findItem(scene.root(), QStringLiteral("dots"));
    QObject *menu = scene.root()->findChild<QObject *>(QStringLiteral("menu"));
    QVERIFY(dots && menu);
    // the button's AttachedTooltip, which makes the Tooltip when a finger comes down
    QObject *attached = nullptr;
    for (QObject *child : dots->children()) {
        if (child->metaObject()->indexOfProperty("tooltip") >= 0
            && child->metaObject()->indexOfProperty("watchers") >= 0)
            attached = child;
    }
    QVERIFY(attached);
    const auto tooltip = [attached] {
        return attached->property("tooltip").value<QObject *>();
    };
    const auto shown = [&tooltip] { return tooltip() && tooltip()->property("visible").toBool(); };
    QQuickWindow *window = scene.root()->window();
    const QPoint at = dots->mapToScene({ dots->width() / 2, dots->height() / 2 }).toPoint();
    QTest::touchEvent(window, m_touch).press(0, at, window).commit();
    scene.step(0);
    scene.step(495);
    SKIP_IF_ACTIVATION_LOST(scene);
    QVERIFY(!shown());
    // shown from 500 ms after the press on, within a frame of the stepped clock: 520
    scene.step(25);
    QVERIFY2(shown(), "the tooltip shows 500 ms after the finger's press");
    scene.step(80);
    QVERIFY(shown());
    QTest::touchEvent(window, m_touch).release(0, at, window).commit();
    scene.step(0);
    scene.step(100);
    QVERIFY(!dots->property("log").toString().contains(u'c'));
    QVERIFY(!menu->property("visible").toBool());
    QVERIFY(shown());
    // still shown 1400 ms after the lift, hidden 1500 ms after it with its fade over 100 ms
    // later (steps of a frame's size: a fade that starts within a step runs in the next ones)
    for (int t = 100; t < 1400; t += 100)
        scene.step(100);
    QVERIFY(shown());
    for (int t = 1400; t < 1700; t += 100)
        scene.step(100);
    QVERIFY(!shown());
    QVERIFY(!menu->property("visible").toBool());
    QVERIFY(!dots->property("log").toString().contains(u'c'));
}

// A finger's events at places the test gives, also between pixels, through the platform's own
// path (QWindowSystemInterface), with a frame after each move as Pointer::move()
struct ExactFinger
{
    ExactFinger(QQuickWindow *w, const QPointingDevice *touch) : window(w), device(touch) { }
    void send(QEventPoint::State state)
    {
        QWindowSystemInterface::TouchPoint point;
        point.id = 0;
        point.state = state;
        point.pressure = state == QEventPoint::State::Released ? 0.0 : 1.0;
        point.area = QRectF(0, 0, 1, 1);
        point.area.moveCenter(window->mapToGlobal(at));
        QWindowSystemInterface::handleTouchEvent<QWindowSystemInterface::SynchronousDelivery>(
                window, time += 8, device, { point });
        if (state == QEventPoint::State::Updated)
            Pointer::waitForFrame(window);
    }
    void moveTo(QPointF to)
    {
        at = to;
        send(QEventPoint::State::Updated);
    }

    QQuickWindow *window;
    const QPointingDevice *device;
    QPointF at;
    ulong time = 200000;
};

// A slow sideways swipe, a point per event, that drifts by a little at the slop: the way leaves
// the 18 of a tap (Strayed) while it is not yet more than 18 sideways, the row's drag. It is
// the row's all the same, never handed on: the row swipes at the next move, the list does not
// have the finger, the content is never pressed, and the lift clicks nothing. Both sides, on
// whole and on fractional places: sqrt(18^2 - dy^2) < dx <= 18.
void tst_SwipeableListItem::slowSwipeWithADriftAtTheSlop_data()
{
    QTest::addColumn<qreal>("side");
    QTest::addColumn<qreal>("driftAt");
    QTest::addColumn<qreal>("drift");
    for (qreal side : { 1.0, -1.0 }) {
        const char *name = side > 0 ? "toward the end" : "toward the start";
        QTest::addRow("%s, dy 1 at dx 18", name) << side << 18.0 << 1.0;
        QTest::addRow("%s, dy 1.5 at dx 17.95", name) << side << 17.95 << 1.5;
        QTest::addRow("%s, dy 0.5 at dx 17.995", name) << side << 17.995 << 0.5;
    }
}

void tst_SwipeableListItem::slowSwipeWithADriftAtTheSlop()
{
    QFETCH(qreal, side);
    QFETCH(qreal, driftAt);
    QFETCH(qreal, drift);
    QVERIFY(std::hypot(driftAt, drift) > 18.0 && driftAt <= 18.0);
    SCENE(inList(rowQml("Indirect", {}, loggingTile)));
    QQuickItem *list = scene.find(QStringLiteral("list"));
    ExactFinger finger(scene.root()->window(), m_touch);
    const QPointF start = QPointF(row.center());
    finger.at = start;
    finger.send(QEventPoint::State::Pressed);
    for (int dx = 1; dx < 18; ++dx)
        finger.moveTo(start + QPointF(side * dx, 0));
    finger.moveTo(start + QPointF(side * driftAt, drift));
    SKIP_IF_ACTIVATION_LOST(scene);
    QCOMPARE(row.state(), int(Closed));
    for (int dx = 19; dx <= 40; ++dx)
        finger.moveTo(start + QPointF(side * dx, drift));
    QCOMPARE(row.state(), int(Dragging));
    QVERIFY2(std::abs(row.offset()) > 0, qPrintable(QString::number(row.offset())));
    QCOMPARE(list->property("contentY").toReal(), 0.0);
    QVERIFY(!list->property("dragging").toBool());
    QCOMPARE(row.tile->property("log").toString(), QString());
    finger.send(QEventPoint::State::Released);
    scene.step(0);
    scene.step(600);
    QCOMPARE(row.tile->property("log").toString(), QString());
}

// Lifted at (18, 1): past a tap's 18, so the tap is lost and nothing is clicked, and not yet the
// row's drag, nor a way that is not the row's: nothing is handed on either
void tst_SwipeableListItem::liftAtTheDriftClicksNothing()
{
    SCENE(rowQml("Indirect", {}, loggingTile)
                  .replace("SwipeableListItem { id: row;",
                           "Item { width: 400; height: 300\n"
                           "DragHandler { objectName: \"pull\"; target: null; dragThreshold: 1 }\n"
                           "SwipeableListItem { id: row;")
          + "}");
    QObject *pull = scene.root()->findChild<QObject *>(QStringLiteral("pull"));
    QVERIFY(pull);
    QSignalSpy activated(pull, SIGNAL(activeChanged()));
    ExactFinger finger(scene.root()->window(), m_touch);
    const QPointF start = QPointF(row.center());
    finger.at = start;
    finger.send(QEventPoint::State::Pressed);
    for (int dx = 1; dx < 18; ++dx)
        finger.moveTo(start + QPointF(dx, 0));
    finger.moveTo(start + QPointF(18, 1));
    finger.send(QEventPoint::State::Released);
    SKIP_IF_ACTIVATION_LOST(scene);
    scene.step(0);
    scene.step(200);
    QCOMPARE(row.tile->property("log").toString(), QString());
    QCOMPARE(activated.count(), 0);
    QCOMPARE(row.state(), int(Closed));
}

// A way that is not the row's is handed on at the slop, to an app's DragHandler around the row:
// up or down, steeper than 45 degrees, and any way on a row that cannot be swiped. At exactly
// 45 degrees the row's sideways drag wins, as DragFilter decides that tie (its early keep).
void tst_SwipeableListItem::pathThatIsNotTheRowsIsHandedOn_data()
{
    QTest::addColumn<QPointF>("step");
    QTest::addColumn<bool>("swipes");
    QTest::addColumn<bool>("handedOn");
    QTest::addRow("down") << QPointF(0, 1) << true << true;
    QTest::addRow("up") << QPointF(0, -1) << true << true;
    QTest::addRow("steeper than 45 degrees") << QPointF(0.9, 1) << true << true;
    QTest::addRow("45 degrees") << QPointF(1, 1) << true << false;
    QTest::addRow("sideways, the row cannot be swiped") << QPointF(1, 0) << false << true;
    QTest::addRow("down, the row cannot be swiped") << QPointF(0, 1) << false << true;
}

void tst_SwipeableListItem::pathThatIsNotTheRowsIsHandedOn()
{
    QFETCH(QPointF, step);
    QFETCH(bool, swipes);
    QFETCH(bool, handedOn);
    SCENE(rowQml("Indirect", swipes ? QByteArray() : QByteArray("swipeEnabled: false\n"),
                 loggingTile)
                  .replace("SwipeableListItem { id: row;",
                           "Item { width: 400; height: 300\n"
                           "DragHandler { objectName: \"pull\"; target: null; dragThreshold: 1 }\n"
                           "SwipeableListItem { id: row;")
          + "}");
    QObject *pull = scene.root()->findChild<QObject *>(QStringLiteral("pull"));
    QVERIFY(pull);
    ExactFinger finger(scene.root()->window(), m_touch);
    const QPointF start = QPointF(row.center());
    finger.at = start;
    finger.send(QEventPoint::State::Pressed);
    for (int i = 1; i <= 30; ++i)
        finger.moveTo(start + step * i);
    SKIP_IF_ACTIVATION_LOST(scene);
    QCOMPARE(pull->property("active").toBool(), handedOn);
    QCOMPARE(row.state(), int(handedOn ? Closed : Dragging));
    QCOMPARE(row.tile->property("log").toString(), QString());
    finger.send(QEventPoint::State::Released);
    QCOMPARE(row.tile->property("log").toString(), QString());
}

// A finger that goes past the slop before the 100 ms in a direction the row does not take is
// handed on: the press goes to the window again, kept from the row's content, so that the
// handlers behind the row and around it have it, and the moves after it. The content never
// shows pressed. A drag on a row moves a bottom sheet (BottomSheet.qml: "A drag that begins on
// a button or a tile moves the sheet and does not press it").
void tst_SwipeableListItem::earlyDragOnARowMovesABottomSheet()
{
    SteppedScene scene("import QtQuick.Layouts\n"
                       "Item { width: 400; height: 600; Theme.platform: Theme.IOS\n"
                       "BottomSheet { id: sheet; objectName: \"sheet\"\n"
                       "ColumnLayout { width: sheet.availableWidth; spacing: 0\n"
                       "SwipeableListItem { objectName: \"row\"; Layout.fillWidth: true\n"
                       "swipeableItem: " + loggingTile + "\n"
                       "startRevealLayout: ListItemRevealLayout { IconButton {\n"
                       "implicitWidth: 64; icon.name: \"delete\" } } }\n"
                       "Item { Layout.preferredHeight: 200 } } } }");
    QVERIFY(scene.isValid());
    QObject *sheet = scene.root()->findChild<QObject *>(QStringLiteral("sheet"));
    QVERIFY(sheet);
    QVERIFY(QMetaObject::invokeMethod(sheet, "open"));
    for (int i = 0; i < 10; ++i)
        scene.step(50);
    QVERIFY(sheet->property("opened").toBool());
    QQuickItem *rowItem = findItem(sheet->property("contentItem").value<QQuickItem *>(),
                                   QStringLiteral("row"));
    QQuickItem *tile = findItem(rowItem, QStringLiteral("tile"));
    auto *background = sheet->property("background").value<QQuickItem *>();
    QVERIFY(rowItem && tile && background);
    const qreal top = background->mapToScene({ 0, 0 }).y();
    Pointer pointer(scene.root()->window(), m_touch);
    pointer.press(rowItem->mapToScene({ 200, rowItem->height() / 2 }).toPoint());
    for (int i = 0; i < 12; ++i)
        pointer.move({ 0, 6 });
    SKIP_IF_ACTIVATION_LOST(scene);
    const qreal moved = background->mapToScene({ 0, 0 }).y() - top;
    QVERIFY2(moved > 20, qPrintable(QString::number(moved)));
    QCOMPARE(tile->property("log").toString(), QString());
    pointer.release();
    for (int i = 0; i < 10; ++i)
        scene.step(50);
    QCOMPARE(tile->property("log").toString(), QString());
}

// The same for an app's handler on an item around the row
void tst_SwipeableListItem::earlyDragOnARowReachesAnAncestorsHandler()
{
    SCENE(rowQml("Indirect", {}, loggingTile).replace(
            "SwipeableListItem { id: row;",
            "Item { width: 400; height: 300\n"
            "DragHandler { objectName: \"pull\"; target: null; xAxis.enabled: false }\n"
            "SwipeableListItem { id: row;")
          + "}");
    QObject *pull = scene.root()->findChild<QObject *>(QStringLiteral("pull"));
    QVERIFY(pull);
    QSignalSpy activated(pull, SIGNAL(activeChanged()));
    Pointer pointer(scene.root()->window(), m_touch);
    pointer.press(row.center());
    for (int i = 0; i < 10; ++i)
        pointer.move({ 0, 6 });
    SKIP_IF_ACTIVATION_LOST(scene);
    QVERIFY(pull->property("active").toBool());
    QCOMPARE(row.tile->property("log").toString(), QString());
    pointer.release();
    QVERIFY(!pull->property("active").toBool());
    QCOMPARE(row.tile->property("log").toString(), QString());
    QCOMPARE(row.state(), int(Closed));
}

// A row that cannot be swiped in a side sheet: a sideways drag on it, past the slop before the
// 100 ms, drags the sheet
void tst_SwipeableListItem::earlyDragOnAFixedRowMovesASideSheet()
{
    SteppedScene scene("Item { width: 600; height: 400; Theme.platform: Theme.IOS\n"
                       "SideSheet { id: sheet; objectName: \"sheet\"\n"
                       "Column { width: sheet.availableWidth\n"
                       "SwipeableListItem { objectName: \"row\"; width: parent.width\n"
                       "swipeEnabled: false\n"
                       "swipeableItem: " + loggingTile + " } } } }");
    QVERIFY(scene.isValid());
    QObject *sheet = scene.root()->findChild<QObject *>(QStringLiteral("sheet"));
    QVERIFY(sheet);
    QVERIFY(QMetaObject::invokeMethod(sheet, "open"));
    for (int i = 0; i < 10; ++i)
        scene.step(50);
    QVERIFY(sheet->property("progress").toReal() > 0.999);
    QQuickItem *rowItem = findItem(scene.root(), QStringLiteral("row"));
    QQuickItem *tile = findItem(rowItem, QStringLiteral("tile"));
    QVERIFY(rowItem && tile);
    Pointer pointer(scene.root()->window(), m_touch);
    // toward the sheet's edge, the right one
    pointer.press(rowItem->mapToScene({ 60, rowItem->height() / 2 }).toPoint());
    for (int i = 0; i < 12; ++i)
        pointer.move({ 6, 0 });
    SKIP_IF_ACTIVATION_LOST(scene);
    QVERIFY2(sheet->property("progress").toReal() < 0.95,
             qPrintable(QString::number(sheet->property("progress").toReal())));
    QCOMPARE(tile->property("log").toString(), QString());
    pointer.release();
}

// A tooltip whose touch does not come back in the press given again (a modal popup covers the
// row then): the touch ended for it, its long press does not show it, and a later long press
// on the button, outside the popup, does
void tst_SwipeableListItem::tooltipWhoseTouchDoesNotComeBack()
{
    SteppedScene scene(
            "import QtQuick.Controls\n"
            "Item { width: 400; height: 300; Theme.platform: Theme.IOS\n"
            "SwipeableListItem { width: 400; y: 100\n"
            "swipeableItem: ListTile { title: \"Track\"\n"
            "trailing: IconButton { objectName: \"dots\"; icon.name: \"more_vert\"\n"
            "tooltip: \"Options of Track\"; property string log: \"\"\n"
            "onPressed: log += \"p\"; onClicked: log += \"c\" } } }\n"
            "Popup { objectName: \"cover\"; modal: true; width: 400; height: 300 } }");
    QVERIFY(scene.isValid());
    QQuickItem *dots = findItem(scene.root(), QStringLiteral("dots"));
    QObject *cover = scene.root()->findChild<QObject *>(QStringLiteral("cover"));
    QVERIFY(dots && cover);
    QObject *attached = nullptr;
    for (QObject *child : dots->children()) {
        if (child->metaObject()->indexOfProperty("tooltip") >= 0
            && child->metaObject()->indexOfProperty("watchers") >= 0)
            attached = child;
    }
    QVERIFY(attached);
    const auto shown = [attached] {
        auto *tooltip = attached->property("tooltip").value<QObject *>();
        return tooltip && tooltip->property("visible").toBool();
    };
    QQuickWindow *window = scene.root()->window();
    const QPoint at = dots->mapToScene({ dots->width() / 2, dots->height() / 2 }).toPoint();
    QTest::touchEvent(window, m_touch).press(0, at, window).commit();
    scene.step(0);
    scene.step(50);
    QVERIFY(QMetaObject::invokeMethod(cover, "open"));
    for (int t = 50; t < 800; t += 50)
        scene.step(50);
    SKIP_IF_ACTIVATION_LOST(scene);
    QVERIFY(!shown());
    QTest::touchEvent(window, m_touch).release(0, at, window).commit();
    QVERIFY(QMetaObject::invokeMethod(cover, "close"));
    for (int t = 0; t < 600; t += 50)
        scene.step(50);
    QVERIFY(!cover->property("visible").toBool());
    QVERIFY(!shown());
    QTest::touchEvent(window, m_touch).press(0, at, window).commit();
    for (int t = 0; t < 550; t += 50)
        scene.step(50);
    QVERIFY2(shown(), "a long press after the cover shows the tooltip");
    QTest::touchEvent(window, m_touch).release(0, at, window).commit();
    QVERIFY(!dots->property("log").toString().contains(u'c'));
}

// A handler in the content that had the finger's press is told of its lost grab at its own
// place, also in a window away from the screen's corner
void tst_SwipeableListItem::handlerSeesItsLostGrabAtItsPlace()
{
    SCENE(rowQml("Indirect", {},
                 "ListTile { objectName: \"tile\"; title: \"Track\"\n"
                 "Item { x: 200; y: 28; width: 0; height: 0\n"
                 "PointHandler { objectName: \"watch\"; margin: 20\n"
                 "property point lost: Qt.point(-1, -1)\n"
                 "onGrabChanged: (transition, point) => {\n"
                 "if (transition === PointerDevice.UngrabPassive) lost = point.position } } } }"));
    QQuickWindow *window = scene.root()->window();
    window->setPosition(300, 200);
    QTRY_COMPARE(window->position(), QPoint(300, 200));
    QObject *watch = scene.root()->findChild<QObject *>(QStringLiteral("watch"));
    QVERIFY(watch);
    Pointer pointer(window, m_touch);
    pointer.press(row.center());
    scene.step(0);
    scene.step(100);
    SKIP_IF_ACTIVATION_LOST(scene);
    auto *place = qobject_cast<QQuickItem *>(watch->parent());
    QVERIFY(place);
    QCOMPARE(watch->property("lost").toPointF(), place->mapFromScene(QPointF(row.center())));
    pointer.release();
}

// A quick tap through the held press shows the ripple all the same: the press and the release
// in one moment start it, and it runs out whole (ink/tst_shorttap.cpp)
void tst_SwipeableListItem::quickTapShowsTheRipple()
{
    SCENE(inList(rowQml()));
    const auto rippleOf = [](const QQuickItem *item) {
        qreal ripple = 0;
        std::function<void(const QQuickItem *)> collect = [&](const QQuickItem *at) {
            for (const QObject *object : at->children()) {
                if (object->inherits("Material3::InkFeatures"))
                    ripple = qMax(ripple,
                                  qreal(object->property("ripple0").value<QVector4D>().w()));
            }
            const QList<QQuickItem *> children = at->childItems();
            for (const QQuickItem *child : children)
                collect(child);
        };
        collect(item);
        return ripple;
    };
    Pointer pointer(scene.root()->window(), m_touch);
    pointer.press(row.center());
    scene.step(0);
    scene.step(50);
    pointer.release();
    scene.step(0);
    scene.step(75);
    SKIP_IF_ACTIVATION_LOST(scene);
    QVERIFY2(rippleOf(row.tile) > 0, "the ripple shows after a quick tap");
}

// After a held press, whoever took it, the row follows the next press as a new one: a press
// 100 to the right that moves 2 is a tap, no swipe
static void nextTapIsATap(const SteppedScene &scene, const Row &row, QPointingDevice *touch)
{
    row.tile->setProperty("log", QString());
    Pointer pointer(scene.root()->window(), touch);
    pointer.press(row.center() + QPoint(100, 0));
    pointer.move({ 2, 0 }, 1);
    QCOMPARE(row.state(), int(Closed));
    pointer.release();
    QCOMPARE(row.state(), int(Closed));
    QCOMPARE(row.tile->property("log").toString(), QStringLiteral("prc"));
}

// A modal popup opened during the hold covers the row: the press given again is the popup's,
// the content never has it, and the row is clean after the touch
void tst_SwipeableListItem::popupDuringTheHoldLeavesTheRowClean()
{
    SteppedScene scene("import QtQuick.Controls\n"
                       + inWindow(inList(rowQml("Indirect", {}, loggingTile))
                                  + "\nPopup { objectName: \"cover\"; modal: true\n"
                                    "width: 400; height: 300 }"));
    QVERIFY(scene.isValid());
    Row row(scene);
    QObject *cover = scene.root()->findChild<QObject *>(QStringLiteral("cover"));
    QVERIFY(row.tile && cover);
    Pointer pointer(scene.root()->window(), m_touch);
    pointer.press(row.center());
    scene.step(0);
    scene.step(50);
    QVERIFY(QMetaObject::invokeMethod(cover, "open"));
    scene.step(100);
    scene.step(500);
    pointer.release();
    SKIP_IF_ACTIVATION_LOST(scene);
    QCOMPARE(row.tile->property("log").toString(), QString());
    QVERIFY(QMetaObject::invokeMethod(cover, "close"));
    scene.step(0);
    scene.step(500);
    QVERIFY(!cover->property("visible").toBool());
    nextTapIsATap(scene, row, m_touch);
}

// The row moves away from under the finger during the hold: the press given again at its place
// finds no item of the row, the content never has it, and the row is clean after the touch
void tst_SwipeableListItem::contentMovedDuringTheHoldLeavesTheRowClean()
{
    SCENE(rowQml("Indirect", {}, loggingTile));
    Pointer pointer(scene.root()->window(), m_touch);
    pointer.press(row.center());
    scene.step(0);
    scene.step(50);
    row.item->setY(200);
    scene.step(100);
    pointer.release();
    SKIP_IF_ACTIVATION_LOST(scene);
    QCOMPARE(row.tile->property("log").toString(), QString());
    nextTapIsATap(scene, row, m_touch);
}

// A row that cannot be swiped, whose content ignores the press (a Flickable that does not
// move): after the timeout no one has the press, and the row is clean
void tst_SwipeableListItem::ignoredPressOfAFixedRowLeavesItClean()
{
    SCENE(rowQml("Indirect", "swipeEnabled: false\n",
                 "Item { objectName: \"tile\"; implicitHeight: 56\n"
                 "property string log: \"\"\n"
                 "Flickable { objectName: \"still\"; anchors.fill: parent; interactive: false }\n"
                 "}"));
    Pointer pointer(scene.root()->window(), m_touch);
    pointer.press(row.center());
    scene.step(0);
    scene.step(150);
    pointer.release();
    SKIP_IF_ACTIVATION_LOST(scene);
    // the row swipes again: a fresh press that goes 2 sideways is no swipe
    row.item->setProperty("swipeEnabled", true);
    pointer.press(row.center() + QPoint(100, 0));
    pointer.move({ 2, 0 }, 1);
    QCOMPARE(row.state(), int(Closed));
    pointer.release();
    QCOMPARE(row.state(), int(Closed));
}

// The content hidden or disabled during the hold never has the press; the next tap does
void tst_SwipeableListItem::contentHiddenOrDisabledDuringTheHold_data()
{
    QTest::addColumn<QByteArray>("property");
    QTest::addRow("hidden") << QByteArray("visible");
    QTest::addRow("disabled") << QByteArray("enabled");
}

void tst_SwipeableListItem::contentHiddenOrDisabledDuringTheHold()
{
    QFETCH(QByteArray, property);
    SCENE(inList(rowQml("Indirect", {}, loggingTile)));
    Pointer pointer(scene.root()->window(), m_touch);
    pointer.press(row.center());
    scene.step(0);
    scene.step(50);
    row.tile->setProperty(property.constData(), false);
    scene.step(100);
    pointer.release();
    SKIP_IF_ACTIVATION_LOST(scene);
    QCOMPARE(row.tile->property("log").toString(), QString());
    row.tile->setProperty(property.constData(), true);
    nextTapIsATap(scene, row, m_touch);
}

// The content destroyed during the hold: nothing has the press, nothing breaks
void tst_SwipeableListItem::contentDestroyedDuringTheHold()
{
    SCENE(inList(rowQml("Indirect", {}, loggingTile)));
    Pointer pointer(scene.root()->window(), m_touch);
    pointer.press(row.center());
    scene.step(0);
    scene.step(50);
    delete row.tile;
    scene.step(100);
    pointer.release();
    SKIP_IF_ACTIVATION_LOST(scene);
    scene.step(0);
    scene.step(600);
    QCOMPARE(row.state(), int(Closed));
}

// A canceled touch during the hold: the content never has the press
void tst_SwipeableListItem::touchCancelDuringTheHold()
{
    SCENE(inList(rowQml("Indirect", {}, loggingTile)));
    QQuickWindow *window = scene.root()->window();
    Pointer pointer(window, m_touch);
    pointer.press(row.center());
    scene.step(0);
    scene.step(50);
    QTouchEvent cancel(QEvent::TouchCancel, m_touch);
    QCoreApplication::sendEvent(window, &cancel);
    scene.step(100);
    SKIP_IF_ACTIVATION_LOST(scene);
    QCOMPARE(row.tile->property("log").toString(), QString());
    pointer.release();
    QCOMPARE(row.tile->property("log").toString(), QString());
    nextTapIsATap(scene, row, m_touch);
}

// The row holds the press also outside a list
void tst_SwipeableListItem::heldPressOutsideAList()
{
    SCENE(rowQml("Indirect", {}, loggingTile));
    Pointer pointer(scene.root()->window(), m_touch);
    pointer.press(row.center());
    scene.step(0);
    scene.step(99);
    SKIP_IF_ACTIVATION_LOST(scene);
    QCOMPARE(row.tile->property("log").toString(), QString());
    scene.step(1);
    QCOMPARE(row.tile->property("log").toString(), QStringLiteral("p"));
    pointer.release();
    QCOMPARE(row.tile->property("log").toString(), QStringLiteral("prc"));
    // and a lift before the timeout
    row.tile->setProperty("log", QString());
    pointer.press(row.center());
    scene.step(0);
    scene.step(40);
    pointer.release();
    QCOMPARE(row.tile->property("log").toString(), QStringLiteral("prc"));
}

// A second finger during the hold is no press the row follows; the first finger's press still
// reaches the content after the timeout, and the row never swipes
void tst_SwipeableListItem::secondFingerDuringTheHold()
{
    SCENE(inList(rowQml("Indirect", {}, loggingTile)));
    QQuickWindow *window = scene.root()->window();
    const QPoint first = row.center();
    const QPoint second = row.center() + QPoint(120, 0);
    touch(window, m_touch, 0, first, QEventPoint::Pressed, false);
    scene.step(0);
    scene.step(30);
    touch(window, m_touch, 1, second, QEventPoint::Pressed, true);
    touch(window, m_touch, 1, second + QPoint(30, 0), QEventPoint::Updated, true);
    touch(window, m_touch, 1, second + QPoint(30, 0), QEventPoint::Released, true);
    SKIP_IF_ACTIVATION_LOST(scene);
    QCOMPARE(row.state(), int(Closed));
    scene.step(100);
    QVERIFY(row.tile->property("log").toString().endsWith(u'p'));
    touch(window, m_touch, 0, first, QEventPoint::Released, false);
    QCOMPARE(row.state(), int(Closed));
    QVERIFY(row.tile->property("log").toString().endsWith(QStringLiteral("prc")));
}

// When the controls in the content have a finger's press: a Switch and a Slider, which wait
// with their pressed look themselves and keep their drag, at once; a SwitchListTile beside its
// switch, on its title, after the timeout
void tst_SwipeableListItem::controlsInTheContentHaveTheirPress_data()
{
    QTest::addColumn<QByteArray>("content");
    QTest::addColumn<QString>("pressed");
    QTest::addColumn<QPointF>("at");
    QTest::addColumn<bool>("atOnce");
    const QByteArray switchTile = "SwitchListTile { objectName: \"tile\"; title: \"Wi-Fi\" }";
    const QByteArray slider = "Item { objectName: \"tile\"; implicitHeight: 56\n"
                              "Slider { objectName: \"control\"; x: 150; y: 8; width: 200 } }";
    const QByteArray plainSwitch = "Item { objectName: \"tile\"; implicitHeight: 56\n"
                                   "Switch { objectName: \"control\"; x: 150; y: 4 } }";
    // places in the row; the SwitchListTile's switch is at its end
    QTest::addRow("SwitchListTile, on the switch") << switchTile << "tile" << QPointF(370, 28)
                                                    << true;
    QTest::addRow("SwitchListTile, on the title") << switchTile << "tile" << QPointF(60, 28)
                                                   << false;
    QTest::addRow("Slider") << slider << "control" << QPointF(250, 28) << true;
    QTest::addRow("Switch") << plainSwitch << "control" << QPointF(175, 28) << true;
}

void tst_SwipeableListItem::controlsInTheContentHaveTheirPress()
{
    QFETCH(QByteArray, content);
    QFETCH(QString, pressed);
    QFETCH(QPointF, at);
    QFETCH(bool, atOnce);
    SteppedScene scene(inWindow(inList(
            "SwipeableListItem { objectName: \"row\"; width: 400; y: 100\n"
            "swipeableItem: " + content + "\n"
            "startRevealLayout: ListItemRevealLayout { IconButton { implicitWidth: 64\n"
            "height: parent.height; icon.name: \"delete\" } } }")));
    QVERIFY(scene.isValid());
    QQuickItem *rowItem = scene.find(QStringLiteral("row"));
    QQuickItem *target = scene.find(pressed);
    QVERIFY(rowItem && target);
    Pointer pointer(scene.root()->window(), m_touch);
    pointer.press(rowItem->mapToScene(at).toPoint());
    scene.step(0);
    SKIP_IF_ACTIVATION_LOST(scene);
    QCOMPARE(target->property("pressed").toBool(), atOnce);
    scene.step(100);
    QVERIFY(target->property("pressed").toBool());
    pointer.release();
}

// A mouse's press reaches the content at once: the delay is a finger's, in a scrolling list
void tst_SwipeableListItem::mousePressReachesTheContentAtOnce()
{
    SCENE(inList(rowQml("Indirect", {}, loggingTile)));
    QQuickWindow *window = scene.root()->window();
    // events of their own, a second after anything before, so that no velocity carries over
    const QPoint at = row.center();
    QTest::mouseMove(window, at, 1000);
    QTest::mousePress(window, Qt::LeftButton, Qt::NoModifier, at, 10);
    QVERIFY(row.tile->property("pressed").toBool());
    QCOMPARE(row.tile->property("log").toString(), QStringLiteral("p"));
    QTest::mouseRelease(window, Qt::LeftButton, Qt::NoModifier, at, 10);
    QCOMPARE(row.tile->property("log").toString(), QStringLiteral("prc"));
}

void tst_SwipeableListItem::verticalMoveScrollsTheList()
{
    SCENE(inList(rowQml()));
    QQuickItem *list = scene.find(QStringLiteral("list"));
    Pointer pointer(scene.root()->window(), m_touch);
    pointer.press(row.center());
    for (int i = 0; i < 20; ++i)
        pointer.move({ i % 4 == 0 ? 1 : 0, -4 });
    SKIP_IF_ACTIVATION_LOST(scene);
    QVERIFY(list->property("contentY").toReal() > 20);
    QCOMPARE(row.offset(), 0.0);
    // sideways now: the finger is the list's
    for (int i = 0; i < 10; ++i)
        pointer.move({ 5, 0 });
    QCOMPARE(row.offset(), 0.0);
    pointer.release();
    QCOMPARE(row.told(), QString());
}

// At 45 degrees the list's 10 pixels come before the row's 18
void tst_SwipeableListItem::slantedMoveScrollsTheList()
{
    SCENE(inList(rowQml()));
    QQuickItem *list = scene.find(QStringLiteral("list"));
    Pointer pointer(scene.root()->window(), m_touch);
    pointer.press(row.center());
    for (int i = 0; i < 15; ++i)
        pointer.move({ 3, -3 });
    SKIP_IF_ACTIVATION_LOST(scene);
    QVERIFY(list->property("contentY").toReal() > 10);
    QCOMPARE(row.offset(), 0.0);
    pointer.release();
    QCOMPARE(row.told(), QString());
}

// Sideways first, less than the 18 pixels, then up: the list's
void tst_SwipeableListItem::turnedMoveScrollsTheList()
{
    SCENE(inList(rowQml()));
    QQuickItem *list = scene.find(QStringLiteral("list"));
    Pointer pointer(scene.root()->window(), m_touch);
    pointer.press(row.center());
    for (int i = 0; i < 4; ++i)
        pointer.move({ 4, 0 });
    for (int i = 0; i < 10; ++i)
        pointer.move({ 0, -4 });
    SKIP_IF_ACTIVATION_LOST(scene);
    QVERIFY(list->property("contentY").toReal() > 10);
    QCOMPARE(row.offset(), 0.0);
    pointer.release();
    QCOMPARE(row.told(), QString());
}

// Past the 18 pixels sideways the touch is the row's for good
void tst_SwipeableListItem::sidewaysMoveKeepsTheRow()
{
    SCENE(inList(rowQml()));
    QQuickItem *list = scene.find(QStringLiteral("list"));
    Pointer pointer(scene.root()->window(), m_touch);
    pointer.press(row.center());
    for (int i = 0; i < 24; ++i)
        pointer.move({ 4, 1 });
    SKIP_IF_ACTIVATION_LOST(scene);
    // 96 less the 20 of the slop: nearer to open than to closed
    QCOMPARE(row.offset(), 76.0);
    for (int i = 0; i < 10; ++i)
        pointer.move({ 0, -5 });
    QCOMPARE(list->property("contentY").toReal(), 0.0);
    QVERIFY(!list->property("dragging").toBool());
    pointer.release();
    scene.step(0);
    scene.step(600);
    QCOMPARE(row.state(), int(Open));
}

// Three moves of 40 pixels in about 24 ms: whether Qt's estimate of the velocity finds the
// fling or not, the row opens
void tst_SwipeableListItem::fastSwipeReachesTheRow()
{
    SCENE(inList(rowQml()));
    QQuickItem *list = scene.find(QStringLiteral("list"));
    Pointer pointer(scene.root()->window(), m_touch);
    pointer.press(row.center() - QPoint(150, 0));
    for (int i = 0; i < 3; ++i)
        pointer.move({ 40, 3 }, 8);
    pointer.release();
    SKIP_IF_ACTIVATION_LOST(scene);
    scene.step(0);
    scene.step(600);
    QCOMPARE(row.state(), int(Open));
    QCOMPARE(list->property("contentY").toReal(), 0.0);
}

void tst_SwipeableListItem::listFlingsFromARow()
{
    SCENE(inList(rowQml()));
    QQuickItem *list = scene.find(QStringLiteral("list"));
    Pointer pointer(scene.root()->window(), m_touch);
    pointer.press(row.center());
    for (int i = 0; i < 4; ++i)
        pointer.move({ 0, -25 }, 8);
    pointer.release();
    SKIP_IF_ACTIVATION_LOST(scene);
    const qreal released = list->property("contentY").toReal();
    QVERIFY2(released > 20, qPrintable(QString::number(released)));
    scene.step(0);
    scene.step(100);
    QVERIFY(list->property("contentY").toReal() > released);
    QCOMPARE(row.offset(), 0.0);
    QCOMPARE(row.told(), QString());
}

// Rows as the delegates of a ListView: a finger up scrolls it, one sideways swipes the row
// under it and no other
void tst_SwipeableListItem::rowsOfAListView()
{
    SteppedScene scene(inWindow(
            "ListView { objectName: \"list\"; anchors.fill: parent; model: 20\n"
            "delegate: SwipeableListItem { required property int index\n"
            "objectName: \"row\" + index; width: ListView.view.width\n"
            "swipeableItem: ListTile { title: \"Track\" }\n"
            "startRevealLayout: ListItemRevealLayout { IconButton { implicitWidth: 64\n"
            "height: parent.height; icon.name: \"play_arrow\" } } } }"));
    QVERIFY(scene.isValid());
    QQuickItem *list = scene.find(QStringLiteral("list"));
    QVERIFY(list);
    QQuickItem *second = nullptr;
    QQuickItem *third = nullptr;
    QVERIFY(QMetaObject::invokeMethod(list, "itemAtIndex", Q_RETURN_ARG(QQuickItem *, second),
                                      Q_ARG(int, 1)));
    QVERIFY(QMetaObject::invokeMethod(list, "itemAtIndex", Q_RETURN_ARG(QQuickItem *, third),
                                      Q_ARG(int, 2)));
    QVERIFY(second && third);
    const QPoint onSecond = second->mapToScene({ 100, second->height() / 2 }).toPoint();
    Pointer pointer(scene.root()->window(), m_touch);
    pointer.press(onSecond);
    for (int i = 0; i < 10; ++i)
        pointer.move({ 0, -4 });
    SKIP_IF_ACTIVATION_LOST(scene);
    QVERIFY(list->property("contentY").toReal() > 10);
    pointer.release();
    scene.step(0);
    scene.step(1000);
    const qreal scrolled = list->property("contentY").toReal();

    pointer.press(third->mapToScene({ 100, third->height() / 2 }).toPoint());
    for (int i = 0; i < 20; ++i)
        pointer.move({ 4, 0 });
    QCOMPARE(third->property("swipeOffset").toReal(), 60.0);
    QCOMPARE(second->property("swipeOffset").toReal(), 0.0);
    QCOMPARE(list->property("contentY").toReal(), scrolled);
    pointer.release();
}

// The usage of the section "Swipeable list item" of docs/components.md, as it is written there: the
// ListView whose rows close from their state handler after the primary action
static QByteArray readmeExample()
{
    QFile file(QFINDTESTDATA("../../../docs/components.md"));
    if (!file.open(QIODevice::ReadOnly))
        return {};
    const QByteArray readme = file.readAll();
    const qsizetype section = readme.indexOf("#### Swipeable list item");
    const qsizetype begin = readme.indexOf("```qml\n", section);
    const qsizetype end = readme.indexOf("```\n", begin + 7);
    if (section < 0 || begin < 0 || end < 0)
        return {};
    QByteArray qml = readme.mid(begin + 7, end - begin - 7);
    // the scene has its imports
    for (const char *line :
         { "import QtQuick\n", "import QtQuick.Layouts\n", "import Material3\n" })
        qml.replace(line, "");
    return qml;
}

void tst_SwipeableListItem::readmeExampleClosesFromTheStateHandler()
{
    const QByteArray example = readmeExample();
    QVERIFY(example.contains("row.setSwipeState(SwipeableListItem.Closed, null, true)"));
    SteppedScene scene(inWindow("property string told: \"\"\n"
                                "ListModel { id: tracks; ListElement { title: \"One\" }\n"
                                "ListElement { title: \"Two\" } }\n"
                                "function play(title) { told += \"play \" + title + \";\" }\n"
                                "function playNext(title) { told += \"next \" + title + \";\" }\n"
                                "function addToQueue(title) { }\n"
                                "function addToPlaylist(title) { }\n"
                                + example));
    QVERIFY(scene.isValid());
    QQuickItem *list = nullptr;
    for (QQuickItem *child : scene.root()->childItems()) {
        if (child->property("model").isValid())
            list = child;
    }
    QVERIFY(list);
    list->setSize({ 400, 300 });
    list->ensurePolished();
    QQuickItem *row = nullptr;
    QVERIFY(QMetaObject::invokeMethod(list, "itemAtIndex", Q_RETURN_ARG(QQuickItem *, row),
                                      Q_ARG(int, 0)));
    QVERIFY(row);
    // whatever is warned from here on fails the test: a binding loop above all
    QTest::failOnWarning();
    QQmlExpression primary(qmlContext(row), row,
                           "setSwipeState(SwipeableListItem.SwipePrimaryAction, "
                           "startRevealLayout, false)");
    primary.evaluate();
    QVERIFY2(!primary.hasError(), qPrintable(primary.error().toString()));
    QCOMPARE(scene.root()->property("told").toString(), QStringLiteral("next One;"));
    // the close the handler asked for slides: from 400 in 600 ms
    QCOMPARE(row->property("swipeState").toInt(), int(Settling));
    scene.step(0);
    scene.step(300);
    ON_PIXEL(row, row->property("swipeOffset").toReal(), 400.0 * (1.0 - 0.96875));
    scene.step(300);
    QCOMPARE(row->property("swipeOffset").toReal(), 0.0);
    QCOMPARE(row->property("swipeState").toInt(), int(Closed));
}

// setSwipeState() from a handler of swipeStateChanged() runs right after the change has been
// told to everyone: every handler sees the state it was told of
void tst_SwipeableListItem::closeAskedDuringAStateChangeSlides()
{
    SCENE(rowQml("Indirect",
                 "property string seen: \"\"\n"
                 "Connections { target: row; function onSwipeStateChanged() {"
                 " if (row.swipeState === SwipeableListItem.Open)"
                 " row.setSwipeState(SwipeableListItem.Closed, null, true) } }\n"
                 "Connections { target: row; function onSwipeStateChanged() {"
                 " row.seen += row.swipeState } }\n"));
    QTest::failOnWarning();
    row.go(Open, 1, false);
    QCOMPARE(row.told(), QStringLiteral("42"));
    QCOMPARE(row.item->property("seen").toString(), QStringLiteral("42"));
    QCOMPARE(row.state(), int(Settling));
    QCOMPARE(row.offset(), 136.0);
    scene.step(0);
    // floor((136 / 236 + 1) * 256) = 403
    scene.step(100);
    ON_PIXEL(row.item, row.offset(), 136.0 * (1.0 - 0.759736438));
    scene.step(303);
    QCOMPARE(row.state(), int(Closed));
    QCOMPARE(row.told(), QStringLiteral("423"));
}

// The state is told when it changes, not when the row is made
void tst_SwipeableListItem::noStateChangeAtCreation()
{
    SCENE(rowQml("Indirect", "property int changes: 0\nConnections { target: row\n"
                             "function onSwipeStateChanged() { row.changes++ } }\n"));
    QCOMPARE(row.item->property("changes").toInt(), 0);
}

// A button hidden while its side is revealed does not count, also after the side closed; the
// open state follows the new width
void tst_SwipeableListItem::hiddenButtonsDoNotCount()
{
    SCENE(rowQml());
    QCOMPARE(row.start->property("intrinsicWidth").toReal(), 136.0);
    row.go(Open, 1, false);
    row.queue->setVisible(false);
    QCOMPARE(row.start->property("intrinsicWidth").toReal(), 68.0);
    QCOMPARE(row.offset(), 68.0);
    QCOMPARE(row.play->width(), 64.0);
    row.go(Closed, 0, false);
    QVERIFY(!row.start->isVisible());
    QCOMPARE(row.start->property("intrinsicWidth").toReal(), 68.0);
    row.go(Open, 1, false);
    QCOMPARE(row.offset(), 68.0);
    row.queue->setVisible(true);
    QCOMPARE(row.start->property("intrinsicWidth").toReal(), 136.0);
    QCOMPARE(row.offset(), 136.0);
}

// Finger presses of their own, with their ids
static void touch(QQuickWindow *window, QPointingDevice *device, int id, QPoint at,
                  QEventPoint::State state, bool otherHeld)
{
    auto sequence = QTest::touchEvent(window, device);
    if (otherHeld)
        sequence.stationary(id == 0 ? 1 : 0);
    switch (state) {
    case QEventPoint::Pressed:
        sequence.press(id, at, window);
        break;
    case QEventPoint::Released:
        sequence.release(id, at, window);
        break;
    default:
        sequence.move(id, at, window);
        break;
    }
    sequence.commit();
    Pointer::waitForFrame(window);
}

// A second finger on the row while the first one drags it is no new press of the row: the drag
// goes on with the first finger and ends with its release
void tst_SwipeableListItem::secondFingerLeavesTheDrag()
{
    SCENE(rowQml());
    QQuickWindow *window = scene.root()->window();
    QPoint first = row.center() - QPoint(150, 0);
    touch(window, m_touch, 0, first, QEventPoint::Pressed, false);
    for (int i = 0; i < 10; ++i) {
        QTest::qWait(10);
        first += QPoint(4, 0);
        touch(window, m_touch, 0, first, QEventPoint::Updated, false);
    }
    SKIP_IF_ACTIVATION_LOST(scene);
    QCOMPARE(row.state(), int(Dragging));
    QCOMPARE(row.offset(), 20.0);
    const QPoint second = row.center() + QPoint(100, 0);
    touch(window, m_touch, 1, second, QEventPoint::Pressed, true);
    touch(window, m_touch, 1, second, QEventPoint::Released, true);
    QCOMPARE(row.state(), int(Dragging));
    for (int i = 0; i < 15; ++i) {
        QTest::qWait(10);
        first += QPoint(4, 0);
        touch(window, m_touch, 0, first, QEventPoint::Updated, false);
    }
    QCOMPARE(row.offset(), 80.0);
    touch(window, m_touch, 0, first, QEventPoint::Released, false);
    QVERIFY(!row.item->property("contentItem").value<QQuickItem *>()->property("dragging")
                     .toBool());
    scene.step(0);
    scene.step(600);
    QCOMPARE(row.state(), int(Open));
}

// A finger that a Flickable took from the content leaves the row free for a mouse
void tst_SwipeableListItem::otherPointerAfterAStolenPress()
{
    SCENE(inList(rowQml()));
    QQuickItem *list = scene.find(QStringLiteral("list"));
    Pointer finger(scene.root()->window(), m_touch);
    finger.press(row.center());
    for (int i = 0; i < 10; ++i)
        finger.move({ 0, -4 });
    SKIP_IF_ACTIVATION_LOST(scene);
    QVERIFY(list->property("contentY").toReal() > 10);
    finger.release();
    scene.step(0);
    scene.step(2000);
    Pointer mouse(scene.root()->window(), nullptr);
    mouse.press(row.center() - QPoint(150, 0));
    mouse.move({ 9, 0 }, 40);
    mouse.move({ 60, 0 }, 40);
    QCOMPARE(row.state(), int(Dragging));
    QCOMPARE(row.offset(), 60.0);
    mouse.release(40);
}

// A button that the app hid while its side was closed counts again from the moment the side is
// revealed: the slide to Open rests at the side's real width
void tst_SwipeableListItem::openSlideRestsAtTheRealWidth()
{
    SCENE(rowQml());
    row.queue->setVisible(false);
    row.go(Open, 1, true);
    scene.step(0);
    scene.step(350);
    QCOMPARE(row.state(), int(Open));
    QCOMPARE(row.start->property("intrinsicWidth").toReal(), 68.0);
    QCOMPARE(row.offset(), 68.0);
    QCOMPARE(row.play->width(), 64.0);
}

void tst_SwipeableListItem::resizeDuringASlide()
{
    SCENE(rowQml());
    row.go(Primary, 1, true);
    scene.step(0);
    scene.step(100);
    row.item->setWidth(300);
    scene.step(600);
    QCOMPARE(row.state(), int(Primary));
    QCOMPARE(row.offset(), 300.0);
}

// A fast fling of a closed Indirect side opens it: the state before was Closed
static void flingOpens(SteppedScene &scene, const Row &row)
{
    Pointer pointer(scene.root()->window(), nullptr);
    pointer.press(row.center() - QPoint(150, 0));
    pointer.move({ 9, 0 }, 8);
    pointer.move({ 40, 0 }, 8);
    pointer.release(8);
    scene.step(0);
    scene.step(600);
    QCOMPARE(row.state(), int(Open));
}

void tst_SwipeableListItem::removedLayoutCloses()
{
    SCENE(rowQml());
    QQuickItem *start = row.start;
    row.go(Open, 1, false);
    QVERIFY(QQmlProperty(row.item, QStringLiteral("startRevealLayout"))
                    .write(QVariant::fromValue<QObject *>(nullptr)));
    QCOMPARE(row.state(), int(Closed));
    QCOMPARE(row.offset(), 0.0);
    QVERIFY(QQmlProperty(row.item, QStringLiteral("startRevealLayout"))
                    .write(QVariant::fromValue<QObject *>(start)));
    flingOpens(scene, row);
}

void tst_SwipeableListItem::emptiedLayoutCloses()
{
    SCENE(rowQml());
    row.go(Open, 1, false);
    row.play->setVisible(false);
    row.queue->setVisible(false);
    // the row closes right after the change that emptied the side has been told
    scene.step(0);
    QCOMPARE(row.state(), int(Closed));
    QCOMPARE(row.offset(), 0.0);
}

void tst_SwipeableListItem::mirroringFlipCloses()
{
    SCENE(rowQml("Indirect", "property bool flip: false\nLayoutMirroring.enabled: flip\n"));
    row.go(Open, 1, false);
    row.item->setProperty("flip", true);
    QCOMPARE(row.state(), int(Closed));
    QCOMPARE(row.offset(), 0.0);
    flingOpens(scene, row);
    // the fling to the right reveals the end side now
    QCOMPARE(row.offset(), 68.0);
}

// A side that closes while one of its buttons has the focus gives the focus to the content
void tst_SwipeableListItem::closingSideGivesTheFocusToTheContent()
{
    SCENE(rowQml());
    QQuickWindow *window = scene.root()->window();
    window->requestActivate();
    QVERIFY(QTest::qWaitForWindowActive(window));
    row.go(Open, 1, false);
    // opening moves no focus by itself
    QVERIFY(!row.play->hasActiveFocus());
    row.play->forceActiveFocus(Qt::TabFocusReason);
    QVERIFY(row.play->hasActiveFocus());
    row.go(Closed, 0, true);
    scene.step(0);
    scene.step(600);
    QVERIFY(!row.play->hasActiveFocus());
    QVERIFY(window->activeFocusItem());
    QVERIFY(window->activeFocusItem() == row.tile
            || row.tile->isAncestorOf(window->activeFocusItem()));
}

// A click with the mouse that wobbles a few pixels is a click: the mouse's slop is 8 here
void tst_SwipeableListItem::mouseClickWithJitterClicks()
{
    SCENE(rowQml());
    QSignalSpy clicked(row.tile, SIGNAL(clicked()));
    Pointer pointer(scene.root()->window(), nullptr);
    pointer.press(row.center());
    pointer.move({ 2, 1 });
    pointer.move({ 1, -1 });
    pointer.release();
    QCOMPARE(clicked.count(), 1);
    QCOMPARE(row.state(), int(Closed));
}

void tst_SwipeableListItem::mouseInAFlickable()
{
    SCENE(inList(rowQml()));
    QQuickItem *list = scene.find(QStringLiteral("list"));
    Pointer pointer(scene.root()->window(), nullptr);
    // a vertical drag that wobbles sideways scrolls the list
    pointer.press(row.center());
    for (int i = 0; i < 10; ++i)
        pointer.move({ i % 2 == 0 ? 2 : -1, -4 });
    QVERIFY(list->property("contentY").toReal() > 10);
    QCOMPARE(row.offset(), 0.0);
    pointer.release();
    scene.step(0);
    scene.step(2000);
    const qreal scrolled = list->property("contentY").toReal();
    // sideways past 8 swipes the row, and the list stays
    pointer.press(row.center() - QPoint(150, 0));
    for (int i = 0; i < 4; ++i)
        pointer.move({ 3, 0 });
    QCOMPARE(row.state(), int(Dragging));
    QCOMPARE(row.offset(), 3.0);
    for (int i = 0; i < 10; ++i)
        pointer.move({ 0, -5 });
    QCOMPARE(list->property("contentY").toReal(), scrolled);
    pointer.release();
}

// The content moved out of the row is neither drawn nor pressed there
void tst_SwipeableListItem::rowClipsItsContent()
{
    SCENE(rowQml());
    row.item->setWidth(300);
    QVERIFY(row.item->clip());
    row.go(Primary, 1, false);
    QSignalSpy clicked(row.tile, SIGNAL(clicked()));
    Pointer pointer(scene.root()->window(), nullptr);
    pointer.press(row.item->mapToScene({ 350, row.item->height() / 2 }).toPoint());
    pointer.release();
    QCOMPARE(clicked.count(), 0);
}

// The velocity at the release is Android's VelocityTracker's (swipemotion.h, SwipeVelocity),
// from the events' times: the mouse's here, which QTest gives as said. From Open on the start
// side (open 136, full 400, Indirect) the mouse goes 9 to begin the drag, then 3 each 10 ms,
// 300 a second, 42 times: the content at 262, nearer to open (126) than to the full swipe
// (138). A velocity above the threshold of about 167 is a fling to the primary action; none
// leaves the place to decide, Open.
void tst_SwipeableListItem::mouseReleaseVelocity_data()
{
    QTest::addColumn<int>("liftAfter");
    QTest::addColumn<int>("expected");
    QTest::addRow("lift with the last move") << 1 << int(Primary);
    // below the 40 ms after which a pointer counts as stopped, the velocity is kept
    QTest::addRow("lift 25 ms after") << 25 << int(Primary);
    QTest::addRow("lift 40 ms after") << 40 << int(Primary);
    QTest::addRow("lift 41 ms after") << 41 << int(Open);
    QTest::addRow("held 0.4 s") << 400 << int(Open);
}

void tst_SwipeableListItem::mouseReleaseVelocity()
{
    QFETCH(int, liftAfter);
    QFETCH(int, expected);
    SCENE(rowQml());
    row.go(Open, 1, false);
    QQuickWindow *window = scene.root()->window();
    QPoint at = row.center() - QPoint(100, 0);
    // a second after anything before: no velocity of earlier events carries over
    QTest::mouseMove(window, at, 1000);
    QTest::mousePress(window, Qt::LeftButton, Qt::NoModifier, at, 10);
    at += QPoint(9, 0);
    QTest::mouseMove(window, at, 10);
    QCOMPARE(row.state(), int(Dragging));
    for (int i = 0; i < 42; ++i) {
        at += QPoint(3, 0);
        QTest::mouseMove(window, at, 10);
    }
    QCOMPARE(row.offset(), 262.0);
    QTest::mouseRelease(window, Qt::LeftButton, Qt::NoModifier, at, liftAfter);
    scene.step(0);
    scene.step(600);
    QCOMPARE(row.state(), expected);
}

// A finger's events have the real times of their delivery: held 0.4 s before the lift, the
// drag has no velocity whatever came before, and the place decides
void tst_SwipeableListItem::fingerHeldBeforeTheLiftHasNoVelocity()
{
    SCENE(rowQml());
    row.go(Open, 1, false);
    Pointer pointer(scene.root()->window(), m_touch);
    pointer.press(row.center() - QPoint(100, 0));
    for (int i = 0; i < 7; ++i)
        pointer.move({ 3, 0 }, 1);
    QCOMPARE(row.state(), int(Dragging));
    for (int i = 0; i < 14; ++i)
        pointer.move({ 9, 0 }, 1);
    SKIP_IF_ACTIVATION_LOST(scene);
    QCOMPARE(row.offset(), 262.0);
    QTest::qWait(400);
    pointer.release();
    scene.step(0);
    scene.step(600);
    QCOMPARE(row.state(), int(Open));
}

// A finger's events at times the test gives, through the platform's own path
// (QWindowSystemInterface): QTest gives a touch event the time of its delivery
struct TimedFinger
{
    TimedFinger(QQuickWindow *w, const QPointingDevice *touch) : window(w), device(touch) { }
    void send(QEventPoint::State state, ulong milliseconds)
    {
        QWindowSystemInterface::TouchPoint point;
        point.id = id;
        point.state = state;
        point.pressure = state == QEventPoint::State::Released ? 0.0 : 1.0;
        point.area = QRectF(0, 0, 1, 1);
        point.area.moveCenter(window->mapToGlobal(QPointF(at)));
        QList<QWindowSystemInterface::TouchPoint> points { point };
        if (second != QEventPoint::State::Unknown) {
            point.id = secondId;
            point.state = second;
            point.pressure = second == QEventPoint::State::Released ? 0.0 : 1.0;
            point.area.moveCenter(window->mapToGlobal(secondAt));
            points.append(point);
            second = second == QEventPoint::State::Released ? QEventPoint::State::Unknown
                                                            : QEventPoint::State::Stationary;
        }
        QWindowSystemInterface::handleTouchEvent<QWindowSystemInterface::SynchronousDelivery>(
                window, milliseconds, device, points);
        // the window keeps a move until its next frame (as Pointer::move())
        if (state == QEventPoint::State::Updated && frames)
            Pointer::waitForFrame(window);
    }

    QQuickWindow *window;
    const QPointingDevice *device;
    QPointF at;
    int id = 0;
    // false: no frame comes between the moves, as while the app is busy
    bool frames = true;
    int secondId = 1;
    // what a second finger does in the next event; it lies still after its press
    QEventPoint::State second = QEventPoint::State::Unknown;
    QPointF secondAt;
};

// A finger's fast fling from Open is the primary action; by its place alone, 216, it would be
// Open again
void tst_SwipeableListItem::fingerFlingFromOpen()
{
    SCENE(rowQml());
    row.go(Open, 1, false);
    TimedFinger finger(scene.root()->window(), m_touch);
    finger.at = row.center();
    ulong t = 100000;
    finger.send(QEventPoint::State::Pressed, t);
    for (int i = 0; i < 3; ++i) {
        finger.at += QPoint(40, 0);
        finger.send(QEventPoint::State::Updated, t += 8);
    }
    finger.send(QEventPoint::State::Released, t + 8);
    SKIP_IF_ACTIVATION_LOST(scene);
    scene.step(0);
    scene.step(600);
    QCOMPARE(row.state(), int(Primary));
}

// The same release as mouseReleaseVelocity's, by a finger: from Open on the start side the
// finger goes 3 each 10 ms, 300 a second, 7 times to begin the drag and 42 times more, the
// content at 262. Lifted within 40 ms of the last move, the velocity flings to the primary
// action; later the pointer counts as stopped, and the place decides, Open.
void tst_SwipeableListItem::fingerReleaseVelocity_data()
{
    QTest::addColumn<int>("liftAfter");
    QTest::addColumn<int>("expected");
    QTest::addRow("lift 25 ms after") << 25 << int(Primary);
    QTest::addRow("lift 41 ms after") << 41 << int(Open);
}

void tst_SwipeableListItem::fingerReleaseVelocity()
{
    QFETCH(int, liftAfter);
    QFETCH(int, expected);
    SCENE(rowQml());
    row.go(Open, 1, false);
    TimedFinger finger(scene.root()->window(), m_touch);
    finger.at = row.center() - QPoint(100, 0);
    ulong t = 100000;
    finger.send(QEventPoint::State::Pressed, t);
    for (int i = 0; i < 7; ++i) {
        finger.at += QPoint(3, 0);
        finger.send(QEventPoint::State::Updated, t += 10);
    }
    SKIP_IF_ACTIVATION_LOST(scene);
    QCOMPARE(row.state(), int(Dragging));
    for (int i = 0; i < 42; ++i) {
        finger.at += QPoint(3, 0);
        finger.send(QEventPoint::State::Updated, t += 10);
    }
    QCOMPARE(row.offset(), 262.0);
    finger.send(QEventPoint::State::Released, t + ulong(liftAfter));
    scene.step(0);
    scene.step(600);
    QCOMPARE(row.state(), expected);
}

// The path of fingerReleaseVelocity, its last moves, 10 ms apart, all in one long frame: Qt
// Quick gives the row only the last of them, 80 ms after the one before. The velocity is that of
// all of them, as Android's tracker has it (swipearea.cpp, TouchRecord), and a finger that
// rested more than 40 ms has none, in the frame as outside it.
void tst_SwipeableListItem::fingerFlingThroughALongFrame_data()
{
    QTest::addColumn<int>("restBefore"); // before the last move
    QTest::addColumn<int>("liftAfter");
    QTest::addColumn<bool>("turned");
    QTest::addColumn<bool>("pressGivenAgain");
    QTest::addColumn<double>("velocity");
    QTest::addColumn<int>("expected");
    QTest::addRow("moves up to the lift") << 10 << 10 << false << false << 300.0 << int(Primary);
    QTest::addRow("in a turned parent") << 10 << 10 << true << false << 300.0 << int(Primary);
    QTest::addRow("the press given again") << 10 << 10 << false << true << 300.0 << int(Primary);
    QTest::addRow("rest before the lift") << 10 << 41 << false << false << 0.0 << int(Open);
    QTest::addRow("rest before the last move") << 41 << 10 << false << false << 0.0 << int(Open);
}

void tst_SwipeableListItem::fingerFlingThroughALongFrame()
{
    QFETCH(int, restBefore);
    QFETCH(int, liftAfter);
    QFETCH(bool, turned);
    QFETCH(bool, pressGivenAgain);
    QFETCH(double, velocity);
    QFETCH(int, expected);
    SteppedScene scene(inWindow("Item { width: 400; height: 300; rotation: "
                                + QByteArray(turned ? "180" : "0") + "\n" + rowQml() + "}"));
    QVERIFY(scene.isValid());
    Row row(scene);
    row.go(Open, 1, false);
    const auto *area = row.item->property("contentItem").value<QQuickItem *>();
    QVERIFY(area);
    QSignalSpy ended(area, SIGNAL(dragEnded(qreal)));
    TimedFinger finger(scene.root()->window(), m_touch);
    const QPoint by(turned ? -3 : 3, 0);
    finger.at = row.center() - by * 33;
    ulong t = 100000;
    finger.send(QEventPoint::State::Pressed, t);
    if (pressGivenAgain) {
        scene.step(0);
        scene.step(100);
        t += 100;
    }
    for (int i = 0; i < 7 + 34; ++i) {
        finger.at += by;
        finger.send(QEventPoint::State::Updated, t += 10);
    }
    SKIP_IF_ACTIVATION_LOST(scene);
    QCOMPARE(row.state(), int(Dragging));
    finger.frames = false;
    const qreal before = row.offset();
    for (int i = 0; i < 8; ++i) {
        finger.at += by;
        finger.send(QEventPoint::State::Updated, t += ulong(i < 7 ? 10 : restBefore));
    }
    // none of them reached the row: the frame is still to come
    QCOMPARE(row.offset(), before);
    finger.send(QEventPoint::State::Released, t + ulong(liftAfter));
    QCOMPARE(ended.count(), 1);
    QCOMPARE(ended.at(0).at(0).toDouble(), velocity);
    QCOMPARE(row.offset(), 262.0);
    scene.step(0);
    scene.step(600);
    QCOMPARE(row.state(), expected);
}

// Another finger is pressed or lifted beside the row in the long frame, in one event with a move
// of the row's finger: Qt Quick delivers the move it held back only then, when the window has had
// the later one already. The finger speeds up, since a steady one has the same velocity from its
// moves in any order and with one of them twice. 752.77 is that of its moves in their order
// (PointerVelocity over the last 100 ms: moves of 3, then those below, each after 10 ms).
void tst_SwipeableListItem::fingerFlingWithASecondFinger_data()
{
    QTest::addColumn<bool>("down"); // before the frame
    QTest::addColumn<int>("state"); // in it
    QTest::addRow("one finger") << false << int(QEventPoint::State::Unknown);
    QTest::addRow("a second one is pressed") << false << int(QEventPoint::State::Pressed);
    QTest::addRow("a second one is lifted") << true << int(QEventPoint::State::Released);
}

void tst_SwipeableListItem::fingerFlingWithASecondFinger()
{
    QFETCH(bool, down);
    QFETCH(int, state);
    SCENE(rowQml());
    row.go(Open, 1, false);
    const auto *area = row.item->property("contentItem").value<QQuickItem *>();
    QVERIFY(area);
    QSignalSpy ended(area, SIGNAL(dragEnded(qreal)));
    TimedFinger finger(scene.root()->window(), m_touch);
    finger.at = row.center() - QPoint(100, 0);
    finger.secondAt = row.center() + QPoint(0, 100);
    ulong t = 100000;
    finger.send(QEventPoint::State::Pressed, t);
    for (int i = 0; i < 7 + 34; ++i) {
        if (down && i == 20)
            finger.second = QEventPoint::State::Pressed;
        finger.at += QPointF(3, 0);
        finger.send(QEventPoint::State::Updated, t += 10);
    }
    SKIP_IF_ACTIVATION_LOST(scene);
    QCOMPARE(row.state(), int(Dragging));
    finger.frames = false;
    const qreal before = row.offset();
    const QList<int> ways { 1, 1, 1, 1, 1, 9, 9, 9 };
    for (int i = 0; i < ways.size(); ++i) {
        // none of the held moves reached the row before the last event
        QCOMPARE(row.offset(), before);
        if (i == ways.size() - 1 && state != int(QEventPoint::State::Unknown))
            finger.second = QEventPoint::State(state);
        finger.at += QPointF(ways.at(i), 0);
        finger.send(QEventPoint::State::Updated, t += 10);
    }
    finger.send(QEventPoint::State::Released, t += 10);
    if (finger.second == QEventPoint::State::Stationary) {
        // the device's second finger is not left pressed for the next test
        QWindowSystemInterface::TouchPoint point;
        point.id = 1;
        point.state = QEventPoint::State::Released;
        point.area = QRectF(0, 0, 1, 1);
        point.area.moveCenter(finger.window->mapToGlobal(finger.secondAt));
        QWindowSystemInterface::handleTouchEvent<QWindowSystemInterface::SynchronousDelivery>(
                finger.window, t + 10, finger.device, { point });
    }
    QCOMPARE(ended.count(), 1);
    const double velocity = ended.at(0).at(0).toDouble();
    QVERIFY2(qAbs(velocity - 752.774) < 0.01, qPrintable(QString::number(velocity, 'f', 3)));
    scene.step(0);
    scene.step(600);
    QCOMPARE(row.state(), int(Primary));
}

// Every touch event of the window goes to it as a sent one, as QQuickWidget::event() gives its
// touches to the window it draws
struct SentTouches : QObject
{
    bool eventFilter(QObject *window, QEvent *event) override
    {
        if (!event->spontaneous()
            || (event->type() != QEvent::TouchBegin && event->type() != QEvent::TouchUpdate
                && event->type() != QEvent::TouchEnd))
            return false;
        const std::unique_ptr<QEvent> sent(event->clone());
        QCoreApplication::sendEvent(window, sent.get());
        return true;
    }
};

// A stroke beside the row, which no row takes the moves of, then a quick swipe of the row by a
// finger with the same id, its press, one move and its lift, all of them sent: the first stroke's
// moves are not the swipe's, whose velocity is 60 in 16 ms.
void tst_SwipeableListItem::quickSwipeAfterAnotherStroke()
{
    SCENE(rowQml());
    const auto *area = row.item->property("contentItem").value<QQuickItem *>();
    QVERIFY(area);
    QSignalSpy ended(area, SIGNAL(dragEnded(qreal)));
    QQuickWindow *window = scene.root()->window();
    SentTouches sent;
    window->installEventFilter(&sent);
    TimedFinger finger(window, m_touch);
    finger.at = row.center() + QPoint(-100, 100);
    ulong t = 100000;
    finger.send(QEventPoint::State::Pressed, t);
    for (int i = 0; i < 25; ++i) {
        finger.at += QPointF(3, 0);
        finger.send(QEventPoint::State::Updated, t += 10);
    }
    finger.send(QEventPoint::State::Released, t += 10);
    finger.at = row.center() - QPoint(100, 0);
    finger.send(QEventPoint::State::Pressed, t += 500);
    finger.at += QPointF(60, 0);
    finger.send(QEventPoint::State::Updated, t += 16);
    finger.send(QEventPoint::State::Released, t += 10);
    window->removeEventFilter(&sent);
    SKIP_IF_ACTIVATION_LOST(scene);
    QCOMPARE(ended.count(), 1);
    QCOMPARE(ended.at(0).at(0).toDouble(), 3750.0);
    scene.step(0);
    scene.step(600);
    // one move only begins the drag (quickSwipes())
    QCOMPARE(row.state(), int(Closed));
}

// Strokes beside the row, each with an id of its own, as on iOS: the window's record keeps the
// last moves of the last stroke and none of the strokes before, also while another finger rests
// on the display all the time and no stroke is the first finger's
void tst_SwipeableListItem::movesDoNotPileUp_data()
{
    QTest::addColumn<bool>("resting");
    QTest::addRow("one finger") << false;
    QTest::addRow("beside a resting one") << true;
}

void tst_SwipeableListItem::movesDoNotPileUp()
{
    QFETCH(bool, resting);
    SCENE(rowQml());
    QQuickWindow *window = scene.root()->window();
    TimedFinger finger(window, m_touch);
    finger.frames = false;
    if (resting) {
        finger.second = QEventPoint::State::Pressed;
        finger.secondAt = row.center() + QPoint(100, 100);
    }
    ulong t = 100000;
    const int strokes = 50;
    for (int stroke = 0; stroke < strokes; ++stroke) {
        finger.id = 10 + stroke;
        finger.at = row.center() + QPoint(-100, 100);
        finger.send(QEventPoint::State::Pressed, t += 100);
        QCOMPARE(Material3::keptMoves(window), 0);
        for (int i = 0; i < 25; ++i) {
            finger.at += QPointF(3, 0);
            finger.send(QEventPoint::State::Updated, t += 10);
        }
        if (resting && stroke == strokes - 1)
            finger.second = QEventPoint::State::Released;
        finger.send(QEventPoint::State::Released, t += 10);
        // of the 25 as many as the tracker looks at (PointerVelocity::historySize)
        QCOMPARE(Material3::keptMoves(window), 20);
    }
}

// Quick strokes from Closed, with the events and the frames of displays of 60 and 120 Hz. Each
// that the original takes for a fling is one here. The original has the stroke's own velocity from
// its events, whatever the frames, 750 a second at the least where 500 dp / 3 (LIL) are enough;
// the lift adds nothing to it (VelocityTracker.cpp:321-329). A stroke with a single move stays
// Closed whatever its velocity: that move begins the drag and does not shift the content yet
// (ViewDragHelper.java:1151-1173), the lift drags nothing (1359-1364), and a content that is where
// it was is not settled (ListItemLayout.java:449-453, onViewReleased()).
void tst_SwipeableListItem::quickSwipes_data()
{
    QTest::addColumn<int>("duration");
    QTest::addColumn<int>("way");
    QTest::addColumn<int>("events");
    QTest::addColumn<int>("frames");
    QTest::addColumn<bool>("list");
    for (int duration : { 16, 25, 33, 50, 80 }) {
        for (int way : { 60, 100 }) {
            for (int events : { 60, 120 }) {
                for (int frames : { 60, 120 }) {
                    for (bool list : { false, true }) {
                        QTest::addRow("%d ms, %d, events %d Hz, frames %d Hz%s", duration, way,
                                      events, frames, list ? ", in a list" : "")
                                << duration << way << events << frames << list;
                    }
                }
            }
        }
    }
}

void tst_SwipeableListItem::quickSwipes()
{
    QFETCH(int, duration);
    QFETCH(int, way);
    QFETCH(int, events);
    QFETCH(int, frames);
    QFETCH(bool, list);
    SCENE(list ? inList(rowQml()) : rowQml());
    const auto *area = row.item->property("contentItem").value<QQuickItem *>();
    QVERIFY(area);
    QSignalSpy ended(area, SIGNAL(dragEnded(qreal)));
    TimedFinger finger(scene.root()->window(), m_touch);
    // the frames are those of the display alone
    finger.frames = false;
    const QPointF from = row.center() - QPoint(150, 0);
    finger.at = from;
    finger.send(QEventPoint::State::Pressed, 100000);
    // the first frame half a frame after the press
    double frame = 500.0 / frames;
    const auto drawUntil = [&](int time) {
        if (frame > time)
            return;
        Pointer::waitForFrame(scene.root()->window());
        while (frame <= time)
            frame += 1000.0 / frames;
    };
    int moves = 0;
    for (int time; (time = (moves + 1) * 1000 / events) < duration; ++moves) {
        drawUntil(time);
        finger.at = from + QPointF(double(way) * time / duration, 0);
        finger.send(QEventPoint::State::Updated, 100000 + ulong(time));
    }
    drawUntil(duration);
    finger.send(QEventPoint::State::Released, 100000 + ulong(duration));
    SKIP_IF_ACTIVATION_LOST(scene);
    QCOMPARE(moves > 0, duration != 16 || events != 60);
    QCOMPARE(ended.count(), moves > 0 ? 1 : 0);
    if (moves > 0) {
        const double velocity = ended.at(0).at(0).toDouble();
        QVERIFY2(qAbs(velocity - 1000.0 * way / duration) < 1.0,
                 qPrintable(QString::number(velocity)));
    }
    scene.step(0);
    scene.step(600);
    QCOMPARE(row.state(), moves > 1 ? int(Open) : int(Closed));
}

// The velocity counts along the row, not along the screen: in a parent turned by 180 degrees a
// fling to the left of the screen goes toward the row's right
void tst_SwipeableListItem::flingInARotatedParent()
{
    SteppedScene scene(inWindow("Item { width: 400; height: 300; rotation: 180\n" + rowQml()
                                + "}"));
    QVERIFY(scene.isValid());
    Row row(scene);
    row.go(Open, 1, false);
    Pointer pointer(scene.root()->window(), nullptr);
    pointer.press(row.center());
    pointer.move({ -9, 0 }, 8);
    pointer.move({ -40, 0 }, 8);
    pointer.move({ -40, 0 }, 8);
    QCOMPARE(row.offset(), 216.0);
    pointer.release(8);
    scene.step(0);
    scene.step(600);
    QCOMPARE(row.state(), int(Primary));
}

// A call without a slide, held while Settling is told, is where the row ends
void tst_SwipeableListItem::unanimatedCallFromTheSettlingHandler()
{
    SCENE(rowQml("Indirect",
                 "Connections { target: row; function onSwipeStateChanged() {"
                 " if (row.swipeState === SwipeableListItem.Settling)"
                 " row.setSwipeState(SwipeableListItem.Closed, null, false) } }\n"));
    row.go(Open, 1, true);
    QCOMPARE(row.state(), int(Closed));
    QCOMPARE(row.offset(), 0.0);
    scene.step(0);
    scene.step(400);
    QCOMPARE(row.state(), int(Closed));
    QCOMPARE(row.offset(), 0.0);
    QCOMPARE(row.told(), QStringLiteral("23"));
}

void tst_SwipeableListItem::controlInTheContent_data()
{
    QTest::addColumn<bool>("slider");
    QTest::addColumn<bool>("finger");
    for (bool slider : { false, true }) {
        for (bool finger : { true, false }) {
            QTest::addRow("%s, %s", slider ? "Slider" : "Switch", finger ? "finger" : "mouse")
                    << slider << finger;
        }
    }
}

// A Switch or a Slider in the content keeps its sideways drag, with a finger and with a mouse;
// a drag beside it swipes the row
void tst_SwipeableListItem::controlInTheContent()
{
    QFETCH(bool, slider);
    QFETCH(bool, finger);
    const QByteArray content = slider
            ? "Item { objectName: \"tile\"; implicitHeight: 56\n"
              "Slider { objectName: \"control\"; x: 150; y: 8; width: 200 } }"
            : "SwitchListTile { objectName: \"tile\"; title: \"Wi-Fi\" }";
    SteppedScene scene(inWindow(
            "SwipeableListItem { objectName: \"row\"; width: 400; y: 100\n"
            "swipeableItem: " + content + "\n"
            "startRevealLayout: ListItemRevealLayout { IconButton { implicitWidth: 64\n"
            "height: parent.height; icon.name: \"delete\" } } }"));
    QVERIFY(scene.isValid());
    QQuickItem *row = scene.find(QStringLiteral("row"));
    QQuickItem *tile = scene.find(QStringLiteral("tile"));
    QVERIFY(row && tile);
    QQuickItem *control = slider ? scene.find(QStringLiteral("control"))
                                 : tile->property("indicator").value<QQuickItem *>();
    QVERIFY(control);
    const QPoint start = slider ? control->mapToScene({ 100, control->height() / 2 }).toPoint()
                                : control->mapToScene({ 30, 20 }).toPoint();
    Pointer pointer(scene.root()->window(), finger ? m_touch : nullptr);
    pointer.press(start);
    for (int i = 0; i < 12; ++i)
        pointer.move({ 3, 0 });
    SKIP_IF_ACTIVATION_LOST(scene);
    QCOMPARE(row->property("swipeOffset").toReal(), 0.0);
    QCOMPARE(row->property("swipeState").toInt(), int(Closed));
    pointer.release();
    if (slider)
        QVERIFY(control->property("value").toReal() > 0.6);
    else
        QVERIFY(tile->property("checked").toBool());

    pointer.press(tile->mapToScene({ 50, tile->height() / 2 }).toPoint());
    for (int i = 0; i < 12; ++i)
        pointer.move({ 3, 0 });
    QCOMPARE(row->property("swipeState").toInt(), int(Dragging));
    pointer.release();
}

// At the primary action the content, faded out, takes no press and no focus
void tst_SwipeableListItem::primaryActionDisablesTheContent()
{
    SCENE(rowQml());
    row.go(Primary, 1, false);
    QVERIFY(!row.tile->isEnabled());
    row.go(Closed, 0, false);
    QVERIFY(row.tile->isEnabled());
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_SwipeableListItem>(argc, argv);
}

#include "tst_swipeablelistitem.moc"
