// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"
#include "scrollbar/scrollbarinput.h"
#include "scrollbar/scrollbarlook.h"

#include <QtGui/QColor>
#include <QtGui/QPointingDevice>
#include <QtTest/QSignalSpy>

#include <array>
#include <cmath>

using namespace Material3;

// A bar is laid out with a frame, in the polish before it: every step has one
class Scene : public SteppedScene
{
public:
    // The driver goes on counting from scene to scene, and the first step brings all of that at
    // once to what runs: it is over before the test begins
    explicit Scene(const QByteArray &qml) : SteppedScene(qml)
    {
        if (isValid())
            step(1);
    }

    void step(int milliseconds)
    {
        SteppedScene::step(milliseconds);
        grab();
        // what began to move in the frame is there for the next step
        SteppedScene::step(0);
    }
};

// The presses, the hover and the track of a ScrollBar, in a scene whose time is stepped. The
// places and the times are those of the original's Scrollbar after the same events (flutter
// 3.47.9, a widget test) unless a test says otherwise.
class tst_ScrollBar : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void neverSeen();
    void dragWithMouse_data();
    void dragWithMouse();
    void dragStopsAtTheEnds();
    void dragSideways();
    void hoverColors();
    void hoverBringsItBack();
    void rowsKeepTheirHover();
    void paging();
    void pagingEndsForAnother();
    void doubleClick();
    void cupertinoGrows();
    void cupertinoTrack();
    void fingerOnTheThumb();
    void fingerBesideTaps_data();
    void fingerBesideTaps();
    void fingerBesideDrags_data();
    void fingerBesideDrags();
    void fingerBesideRightToLeft();
    void fingerBesideCanceled();
    void fingerBesideAControlThatKeepsIt();
    void fingerElsewhereScrolls();
    void hiddenTakesNoPress();
    void android();
    void alwaysOn();
    void alwaysOff();
    void policyLater();
    void track();
    void trackIsNotCupertinos();
    void twoBars();
    void secondWriter();
    void flickIsStopped();
    void contentGrowsDuringDrag();
    void snaps();
    void increaseAndDecrease();
    void notInteractive();
    void ownContentItem();

private:
    // 25 rows of 40 in a list of 100 x 400: the thumb is 160 long and has 240 to go
    static QByteArray list(const QByteArray &platform, const QByteArray &bar = {},
                           const QByteArray &more = {})
    {
        return "ListView { id: list; width: 100; height: 400; model: 25; cacheBuffer: 2000\n"
               "property int taps: 0; property int hovered: -1\n"
               "Theme.brightness: Theme.Light; Theme.platform: Theme." + platform + "\n"
               "delegate: Item { id: row; required property int index; width: 100; height: 40\n"
               "HoverHandler { onHoveredChanged: if (hovered) list.hovered = row.index\n"
               "else if (list.hovered === row.index) list.hovered = -1 }\n"
               "MouseArea { anchors.fill: parent; onClicked: ++list.taps } }\n"
               "ScrollBar.vertical: ScrollBar { objectName: \"bar\"; " + bar + " }\n"
                + more + "}";
    }
    static QQuickItem *part(const QQuickItem *bar, const char *name)
    {
        return bar->property(name).value<QQuickItem *>();
    }
    static QQuickItem *thumb(const QQuickItem *bar) { return part(bar, "thumbItem"); }
    static double opacity(const QQuickItem *bar) { return part(bar, "background")->opacity(); }
    static QRectF rect(const QQuickItem *item)
    {
        return item ? item->mapRectToScene(item->boundingRect()) : QRectF();
    }
    static double contentY(const Scene &scene)
    {
        return scene.root()->property("contentY").toDouble();
    }
    // Moves the list by the app and waits until the bar is all there
    static void show(Scene &scene, double contentY = 1.0)
    {
        scene.root()->setProperty("contentY", contentY);
        scene.step(0);
        scene.step(300);
    }
    void press(const Scene &scene, QPoint at)
    {
        QTest::touchEvent(scene.root()->window(), m_touch).press(0, at);
    }
    // Qt Quick gives a move of a finger on with the next frame
    void move(Scene &scene, QPoint at)
    {
        QTest::touchEvent(scene.root()->window(), m_touch).move(0, at);
        QQuickWindow *window = scene.root()->window();
        QSignalSpy frames(window, &QQuickWindow::afterAnimating);
        window->update();
        (void)frames.wait(1000);
        scene.step(0);
    }
    void release(const Scene &scene, QPoint at)
    {
        QTest::touchEvent(scene.root()->window(), m_touch).release(0, at);
    }

    QPointingDevice *m_touch = nullptr;
};

#define COMPARE_RECT(actual, expected)                                                        \
    do {                                                                                      \
        const QRectF a = (actual);                                                            \
        const QRectF e = (expected);                                                          \
        const bool same = std::abs(a.x() - e.x()) < 1e-6 && std::abs(a.y() - e.y()) < 1e-6    \
                && std::abs(a.width() - e.width()) < 1e-6                                     \
                && std::abs(a.height() - e.height()) < 1e-6;                                  \
        if (!same)                                                                            \
            qWarning() << a << "instead of" << e;                                             \
        QVERIFY(same);                                                                        \
    } while (false)

#define COMPARE_NEAR(actual, expected, distance)                                              \
    QVERIFY2(std::abs((actual) - (expected)) < (distance),                                    \
             qPrintable(QString::number(actual) + " instead of " + QString::number(expected)))

static double alpha(const QQuickItem *item)
{
    return item->property("color").value<QColor>().alphaF();
}

void tst_ScrollBar::initTestCase()
{
    m_touch = QTest::createTouchDevice();
}

void tst_ScrollBar::neverSeen()
{
    Scene scene(list("MacOS"));
    QVERIFY(scene.isValid());
    const auto *bar = scene.find("bar");
    scene.step(1000);
    QCOMPARE(thumb(bar), nullptr);
    QCOMPARE(bar->findChild<ScrollbarInput *>(), nullptr);
    QCOMPARE(bar->childItems().size(), 2); // what shows it, and the hover sensor
}

void tst_ScrollBar::dragWithMouse_data()
{
    QTest::addColumn<QByteArray>("more");
    QTest::newRow("a list") << QByteArray();
    QTest::newRow("that an app scrolls") << QByteArray("interactive: false\n");
}

void tst_ScrollBar::dragWithMouse()
{
    QFETCH(const QByteArray, more);
    Scene scene(list("MacOS", {}, more));
    QVERIFY(scene.isValid());
    const auto *bar = scene.find("bar");
    QWindow *window = scene.root()->window();
    show(scene, 100); // the thumb from 40 to 200
    COMPARE_RECT(rect(thumb(bar)), QRectF(90, 40, 8, 160));
    QTest::mousePress(window, Qt::LeftButton, {}, { 94, 50 });
    QVERIFY(bar->property("pressed").toBool());
    QCOMPARE(contentY(scene), 100.0);
    QTest::mouseMove(window, { 94, 51 });
    COMPARE_NEAR(contentY(scene), 102.5, 1e-6);
    QTest::mouseMove(window, { 60, 90 });
    COMPARE_NEAR(contentY(scene), 200.0, 1e-6);
    scene.step(0);
    COMPARE_RECT(rect(thumb(bar)), QRectF(90, 80, 8, 160));
    scene.step(5000);
    QCOMPARE(opacity(bar), 1.0);
    QTest::mouseRelease(window, Qt::LeftButton, {}, { 60, 90 });
    QVERIFY(!bar->property("pressed").toBool());
    COMPARE_NEAR(contentY(scene), 200.0, 1e-6);
    QCOMPARE(scene.root()->property("taps").toInt(), 0);
}

void tst_ScrollBar::dragStopsAtTheEnds()
{
    for (const QByteArray platform : { "MacOS", "IOS" }) {
        Scene scene(list(platform));
        QVERIFY(scene.isValid());
        QWindow *window = scene.root()->window();
        show(scene);
        QTest::mousePress(window, Qt::LeftButton, {}, { 95, 50 });
        QTest::mouseMove(window, { 95, 350 });
        COMPARE_NEAR(contentY(scene), 600.0, 1e-6);
        // the way back begins where the pointer has the thumb again, and goes on from there
        // (SB:1669-1675)
        QTest::mouseMove(window, { 95, 290 });
        COMPARE_NEAR(contentY(scene), 600.0, 1e-6);
        QTest::mouseMove(window, { 95, 170 });
        const bool ios = platform == "IOS";
        const double travel = ios ? 394 * 0.6 : 240;
        COMPARE_NEAR(contentY(scene), 600.0 - 600.0 / travel * 120, 1e-6);
        QTest::mouseMove(window, { 95, -300 });
        COMPARE_NEAR(contentY(scene), 0.0, 1e-6);
        QTest::mouseRelease(window, Qt::LeftButton, {}, { 95, -300 });
        scene.step(500);
        COMPARE_NEAR(contentY(scene), 0.0, 1e-6);
    }
}

void tst_ScrollBar::dragSideways()
{
    Scene scene("Flickable { width: 400; height: 100; contentWidth: 1000; contentHeight: 100\n"
                       "Theme.brightness: Theme.Light; Theme.platform: Theme.MacOS\n"
                       "ScrollBar.horizontal: ScrollBar { objectName: \"bar\" } }");
    QVERIFY(scene.isValid());
    QWindow *window = scene.root()->window();
    const auto *bar = scene.find("bar");
    scene.root()->setProperty("contentX", 100);
    scene.step(0);
    scene.step(300);
    COMPARE_RECT(rect(thumb(bar)), QRectF(40, 90, 160, 8));
    QTest::mousePress(window, Qt::LeftButton, {}, { 50, 94 });
    QTest::mouseMove(window, { 90, 94 });
    COMPARE_NEAR(scene.root()->property("contentX").toDouble(), 200.0, 1e-6);
    QTest::mouseRelease(window, Qt::LeftButton, {}, { 90, 94 });
}

void tst_ScrollBar::hoverColors()
{
    Scene scene(list("MacOS"));
    QVERIFY(scene.isValid());
    const auto *bar = scene.find("bar");
    QWindow *window = scene.root()->window();
    QTest::mouseMove(window, { 20, 300 });
    show(scene);
    COMPARE_NEAR(alpha(thumb(bar)), 0.1, 2e-3);
    QTest::mouseMove(window, { 94, 20 });
    scene.step(0);
    COMPARE_NEAR(alpha(thumb(bar)), 0.1, 2e-3);
    scene.step(50);
    COMPARE_NEAR(alpha(thumb(bar)), 0.2, 2e-3);
    scene.step(50);
    COMPARE_NEAR(alpha(thumb(bar)), 0.3, 2e-3);
    scene.step(100);
    COMPARE_NEAR(alpha(thumb(bar)), 0.5, 2e-3);
    QTest::mousePress(window, Qt::LeftButton, {}, { 94, 20 });
    COMPARE_NEAR(alpha(thumb(bar)), 0.6, 2e-3);
    QTest::mouseMove(window, { 20, 60 });
    scene.step(300);
    COMPARE_NEAR(alpha(thumb(bar)), 0.6, 2e-3);
    // it was away from the bar during the drag, and the hover shows that now
    QTest::mouseRelease(window, Qt::LeftButton, {}, { 20, 60 });
    QTest::mouseMove(window, { 20, 61 });
    scene.step(0);
    scene.step(100);
    COMPARE_NEAR(alpha(thumb(bar)), 0.3, 2e-3);
    scene.step(100);
    COMPARE_NEAR(alpha(thumb(bar)), 0.1, 2e-3);
}

void tst_ScrollBar::hoverBringsItBack()
{
    Scene scene(list("MacOS"));
    QVERIFY(scene.isValid());
    const auto *bar = scene.find("bar");
    QWindow *window = scene.root()->window();
    QTest::mouseMove(window, { 60, 300 });
    scene.step(300);
    QCOMPARE(thumb(bar), nullptr);
    // 30 from the edge, beside all of the track
    QTest::mouseMove(window, { 69, 300 });
    scene.step(300);
    QCOMPARE(thumb(bar), nullptr);
    QTest::mouseMove(window, { 71, 300 });
    scene.step(0);
    scene.step(300);
    QCOMPARE(opacity(bar), 1.0);
    scene.step(5000);
    QCOMPARE(opacity(bar), 1.0);
    // once it is seen, only its track keeps it
    QTest::mouseMove(window, { 89, 300 });
    scene.step(0);
    scene.step(5000);
    QCOMPARE(opacity(bar), 1.0);
    QTest::mouseMove(window, { 86, 300 });
    scene.step(0);
    scene.step(599);
    QCOMPARE(opacity(bar), 1.0);
    scene.step(1);
    scene.step(0);
    scene.step(300);
    QCOMPARE(opacity(bar), 0.0);
}

// Also under the place of the bar, seen or not
void tst_ScrollBar::rowsKeepTheirHover()
{
    Scene scene(list("MacOS"));
    QVERIFY(scene.isValid());
    QWindow *window = scene.root()->window();
    QTest::mouseMove(window, { 20, 60 });
    QCOMPARE(scene.root()->property("hovered").toInt(), 1);
    QTest::mouseMove(window, { 94, 100 });
    QCOMPARE(scene.root()->property("hovered").toInt(), 2);
    scene.step(0);
    scene.step(300);
    QCOMPARE(opacity(scene.find("bar")), 1.0);
    QTest::mouseMove(window, { 94, 140 });
    QCOMPARE(scene.root()->property("hovered").toInt(), 3);
}

void tst_ScrollBar::paging()
{
    Scene scene(list("MacOS"));
    QVERIFY(scene.isValid());
    const auto *bar = scene.find("bar");
    QWindow *window = scene.root()->window();
    show(scene);
    scene.root()->setProperty("contentY", 0);
    scene.step(0);
    QTest::mousePress(window, Qt::LeftButton, {}, { 94, 390 });
    QVERIFY(bar->property("pressed").toBool());
    COMPARE_NEAR(contentY(scene), 0.0, 1e-6);
    // Curves.easeInOut over 320, four fifths of the view
    scene.step(0);
    scene.step(25);
    COMPARE_NEAR(contentY(scene), 320 * 0.1292, 0.5);
    scene.step(25);
    COMPARE_NEAR(contentY(scene), 160.0, 0.5);
    scene.step(50);
    COMPARE_NEAR(contentY(scene), 320.0, 1e-6);
    scene.step(300);
    COMPARE_NEAR(contentY(scene), 320.0, 1e-6);
    QTest::mouseRelease(window, Qt::LeftButton, {}, { 94, 390 });
    QVERIFY(!bar->property("pressed").toBool());
    // not past the end, and back
    QTest::mouseClick(window, Qt::LeftButton, {}, { 94, 390 });
    scene.step(0);
    scene.step(100);
    COMPARE_NEAR(contentY(scene), 600.0, 1e-6);
    QTest::mouseClick(window, Qt::LeftButton, {}, { 94, 5 });
    scene.step(0);
    scene.step(100);
    COMPARE_NEAR(contentY(scene), 280.0, 1e-6);
    QCOMPARE(scene.root()->property("taps").toInt(), 0);
}

void tst_ScrollBar::pagingEndsForAnother()
{
    Scene scene(list("MacOS"));
    QVERIFY(scene.isValid());
    show(scene);
    QTest::mouseClick(scene.root()->window(), Qt::LeftButton, {}, { 94, 390 });
    scene.step(0);
    scene.step(50);
    scene.root()->setProperty("contentY", 20);
    scene.step(50);
    scene.step(100);
    QCOMPARE(contentY(scene), 20.0);
}

void tst_ScrollBar::doubleClick()
{
    Scene scene(list("MacOS"));
    QVERIFY(scene.isValid());
    show(scene);
    QTest::mouseDClick(scene.root()->window(), Qt::LeftButton, {}, { 94, 390 });
    scene.step(0);
    scene.step(100);
    QVERIFY(contentY(scene) > 300);
    QCOMPARE(scene.root()->property("taps").toInt(), 0);
    QVERIFY(!scene.find("bar")->property("pressed").toBool());
}

// From the press on, without a wait: 100 ms to 8, and back (cupertino_ui: scrollbar.dart:
// 148-233)
void tst_ScrollBar::cupertinoGrows()
{
    Scene scene(list("IOS"));
    QVERIFY(scene.isValid());
    const auto *bar = scene.find("bar");
    show(scene);
    press(scene, { 95, 50 });
    scene.step(0);
    COMPARE_NEAR(rect(thumb(bar)).width(), 3.0, 1e-6);
    scene.step(50);
    scene.step(0);
    COMPARE_NEAR(rect(thumb(bar)).width(), 5.5, 1e-6);
    COMPARE_NEAR(rect(thumb(bar)).right(), 97.0, 1e-6);
    COMPARE_NEAR(thumb(bar)->property("radius").toDouble(), 2.75, 1e-6);
    scene.step(50);
    scene.step(0);
    COMPARE_NEAR(rect(thumb(bar)).width(), 8.0, 1e-6);
    COMPARE_NEAR(thumb(bar)->property("radius").toDouble(), 4.0, 1e-6);
    QCOMPARE(bar->width(), 9.0); // the list is not laid out anew
    QCOMPARE(thumb(bar)->property("color").value<QColor>(), QColor(0, 0, 0, 0x59));
    move(scene, { 95, 90 });
    COMPARE_NEAR(contentY(scene), 1 + 600.0 / (394 * 0.6) * 40, 1e-6);
    release(scene, { 95, 90 });
    scene.step(50);
    scene.step(0);
    COMPARE_NEAR(rect(thumb(bar)).width(), 5.5, 1e-6);
    scene.step(50);
    scene.step(0);
    COMPARE_NEAR(rect(thumb(bar)).width(), 3.0, 1e-6);
    scene.step(1100);
    scene.step(0);
    scene.step(250);
    QCOMPARE(opacity(bar), 0.0);
}

// A press beside the thumb does nothing on iOS, and the list does not get it either
void tst_ScrollBar::cupertinoTrack()
{
    Scene scene(list("IOS"));
    QVERIFY(scene.isValid());
    show(scene);
    press(scene, { 96, 380 });
    move(scene, { 96, 340 });
    move(scene, { 96, 300 });
    release(scene, { 96, 300 });
    scene.step(0);
    scene.step(200);
    COMPARE_NEAR(contentY(scene), 1.0, 1e-6);
    QCOMPARE(scene.root()->property("taps").toInt(), 0);
}

void tst_ScrollBar::fingerOnTheThumb()
{
    Scene scene(list("MacOS"));
    QVERIFY(scene.isValid());
    show(scene);
    press(scene, { 94, 50 });
    move(scene, { 94, 51 });
    COMPARE_NEAR(contentY(scene), 3.5, 1e-6);
    move(scene, { 94, 90 });
    COMPARE_NEAR(contentY(scene), 101.0, 1e-6);
    // another finger is of no interest
    QTest::touchEvent(scene.root()->window(), m_touch).move(0, { 94, 90 }).press(1, { 94, 380 });
    QTest::touchEvent(scene.root()->window(), m_touch).move(0, { 94, 90 }).release(1, { 94, 380 });
    scene.step(150);
    COMPARE_NEAR(contentY(scene), 101.0, 1e-6);
    move(scene, { 94, 50 });
    COMPARE_NEAR(contentY(scene), 1.0, 1e-6);
    release(scene, { 94, 50 });
    QCOMPARE(scene.root()->property("taps").toInt(), 0);
}

// 48 by 48 around the middle of the thumb, here from 57 (iOS: 60) to the edge and from 56 to 104
void tst_ScrollBar::fingerBesideTaps_data()
{
    QTest::addColumn<QByteArray>("platform");
    QTest::newRow("MacOS") << QByteArray("MacOS");
    QTest::newRow("IOS") << QByteArray("IOS");
}

void tst_ScrollBar::fingerBesideTaps()
{
    QFETCH(const QByteArray, platform);
    Scene scene(list(platform));
    QVERIFY(scene.isValid());
    const auto *bar = scene.find("bar");
    show(scene);
    press(scene, { 78, 80 });
    release(scene, { 78, 80 });
    QCOMPARE(scene.root()->property("taps").toInt(), 1);
    QVERIFY(!bar->property("pressed").toBool());
    COMPARE_NEAR(contentY(scene), 1.0, 1e-6);
    scene.step(0);
    scene.step(100);
    scene.step(0);
    COMPARE_NEAR(rect(thumb(bar)).width(), platform == "IOS" ? 3.0 : 8.0, 1e-6);
    // and it is ready for the next one
    press(scene, { 78, 80 });
    release(scene, { 78, 80 });
    QCOMPARE(scene.root()->property("taps").toInt(), 2);
}

void tst_ScrollBar::fingerBesideDrags_data()
{
    QTest::addColumn<QByteArray>("more");
    QTest::addColumn<int>("first");
    for (const QByteArray more : { "", "interactive: false\n" }) {
        for (const int first : { 1, 7, 40 }) {
            QTest::addRow("%s first move %d", more.isEmpty() ? "a list," : "that an app scrolls,",
                          first)
                    << more << first;
        }
    }
}

// The finger goes over from the row to the thumb with its first move, also with one so long that
// the Flickable wants it too
void tst_ScrollBar::fingerBesideDrags()
{
    QFETCH(const QByteArray, more);
    QFETCH(const int, first);
    Scene scene(list("IOS", {}, more));
    QVERIFY(scene.isValid());
    const auto *bar = scene.find("bar");
    show(scene);
    press(scene, { 78, 80 });
    scene.step(20);
    const double pixel = 600.0 / (394 * 0.6);
    move(scene, { 78, 80 + first });
    COMPARE_NEAR(contentY(scene), 1 + pixel * first, 1e-6);
    QVERIFY(bar->property("pressed").toBool());
    move(scene, { 78, 80 + first + 30 });
    COMPARE_NEAR(contentY(scene), 1 + pixel * (first + 30), 1e-6);
    move(scene, { 60, 80 + 20 });
    COMPARE_NEAR(contentY(scene), 1 + pixel * 20, 1e-6);
    release(scene, { 60, 80 + 20 });
    QVERIFY(!bar->property("pressed").toBool());
    scene.step(500);
    COMPARE_NEAR(contentY(scene), 1 + pixel * 20, 1e-6);
    QCOMPARE(scene.root()->property("taps").toInt(), 0);
    // the list is its own again
    press(scene, { 20, 300 });
    release(scene, { 20, 300 });
    QCOMPARE(scene.root()->property("taps").toInt(), 1);
}

void tst_ScrollBar::fingerBesideRightToLeft()
{
    Scene scene(list("IOS", {}, "LayoutMirroring.enabled: true\n"
                                       "LayoutMirroring.childrenInherit: true\n"));
    QVERIFY(scene.isValid());
    // a press before there is a bar, so that Qt has looked where the list's items are
    press(scene, { 50, 300 });
    release(scene, { 50, 300 });
    show(scene);
    COMPARE_NEAR(rect(thumb(scene.find("bar"))).left(), 3.0, 1e-6);
    press(scene, { 22, 80 });
    move(scene, { 22, 90 });
    COMPARE_NEAR(contentY(scene), 1 + 6000.0 / (394 * 0.6), 1e-6);
    release(scene, { 22, 90 });
}

// A touch the system takes back leaves no thick thumb that stays for good
void tst_ScrollBar::fingerBesideCanceled()
{
    Scene scene(list("IOS"));
    QVERIFY(scene.isValid());
    const auto *bar = scene.find("bar");
    show(scene);
    press(scene, { 78, 80 });
    scene.step(100);
    scene.step(0);
    COMPARE_NEAR(rect(thumb(bar)).width(), 8.0, 1e-6);
    QTouchEvent cancel(QEvent::TouchCancel, m_touch);
    QCoreApplication::sendEvent(scene.root()->window(), &cancel);
    scene.step(0);
    scene.step(100);
    scene.step(0);
    COMPARE_NEAR(rect(thumb(bar)).width(), 3.0, 1e-6);
    scene.step(1200);
    scene.step(0);
    scene.step(250);
    QCOMPARE(opacity(bar), 0.0);
}

// What a Slider in a row does, for one
void tst_ScrollBar::fingerBesideAControlThatKeepsIt()
{
    Scene scene(list("IOS", {},
                            "header: MouseArea { objectName: \"keeper\"; width: 100; height: 400\n"
                            "preventStealing: true }\n"));
    QVERIFY(scene.isValid());
    show(scene, 0);
    scene.root()->setProperty("contentY", -399);
    scene.step(0);
    const double place = contentY(scene);
    const QRectF at = rect(thumb(scene.find("bar")));
    press(scene, QPoint(78, qRound(at.center().y())));
    move(scene, QPoint(78, qRound(at.center().y()) + 20));
    QCOMPARE(contentY(scene), place);
    release(scene, QPoint(78, qRound(at.center().y()) + 20));
}

void tst_ScrollBar::fingerElsewhereScrolls()
{
    Scene scene(list("IOS"));
    QVERIFY(scene.isValid());
    show(scene);
    press(scene, { 78, 350 });
    for (int y = 345; y >= 250; y -= 5) {
        scene.step(10);
        move(scene, { 78, y });
    }
    QVERIFY(contentY(scene) > 60);
    QVERIFY(contentY(scene) < 101);
    release(scene, { 78, 250 });
}

void tst_ScrollBar::hiddenTakesNoPress()
{
    Scene scene(list("IOS"));
    QVERIFY(scene.isValid());
    const auto *bar = scene.find("bar");
    const auto tap = [&] {
        press(scene, { 96, 50 });
        release(scene, { 96, 50 });
        return scene.root()->property("taps").toInt();
    };
    // never seen, seen, gone
    QCOMPARE(tap(), 1);
    show(scene);
    QCOMPARE(tap(), 1);
    scene.step(1200);
    scene.step(0);
    scene.step(250);
    scene.step(0);
    QCOMPARE(opacity(bar), 0.0);
    QCOMPARE(tap(), 2);
    QTest::mouseClick(scene.root()->window(), Qt::LeftButton, {}, { 96, 50 });
    QCOMPARE(scene.root()->property("taps").toInt(), 3);
}

// MS:242-244
void tst_ScrollBar::android()
{
    for (const bool interactive : { false, true }) {
        Scene scene(list("Android", interactive ? "interactive: true" : ""));
        QVERIFY(scene.isValid());
        QCOMPARE(scene.find("bar")->property("interactive").toBool(), interactive);
        show(scene);
        press(scene, { 98, 60 });
        move(scene, { 98, 61 });
        move(scene, { 98, 80 });
        if (interactive)
            COMPARE_NEAR(contentY(scene), 51.0, 1e-6);
        else
            QVERIFY(contentY(scene) <= 1.0);
        release(scene, { 98, 80 });
    }
}

void tst_ScrollBar::alwaysOn()
{
    Scene scene(list("MacOS", "policy: ScrollBar.AlwaysOn"));
    QVERIFY(scene.isValid());
    auto *bar = scene.find("bar");
    scene.step(0);
    QVERIFY(thumb(bar));
    scene.step(300);
    QCOMPARE(opacity(bar), 1.0);
    scene.step(10000);
    QCOMPARE(opacity(bar), 1.0);
    QCOMPARE(part(bar, "trackItem"), nullptr);
    // not where there is nothing to scroll
    scene.root()->setProperty("model", 5);
    scene.step(0);
    QVERIFY(opacity(bar) == 0.0 || !thumb(bar)->isVisible());
    scene.root()->setProperty("model", 25);
    scene.step(0);
    scene.step(300);
    QCOMPARE(opacity(bar), 1.0);
    QVERIFY(thumb(bar)->isVisible());
}

void tst_ScrollBar::alwaysOff()
{
    Scene scene(list("MacOS", "policy: ScrollBar.AlwaysOff"));
    QVERIFY(scene.isValid());
    const auto *bar = scene.find("bar");
    QVERIFY(!bar->isVisible());
    QTest::mouseMove(scene.root()->window(), { 94, 50 });
    show(scene, 100);
    QCOMPARE(thumb(bar), nullptr);
    QTest::mouseClick(scene.root()->window(), Qt::LeftButton, {}, { 94, 50 });
    QCOMPARE(scene.root()->property("taps").toInt(), 1);
}

// SB:1596-1609: without the wait
void tst_ScrollBar::policyLater()
{
    Scene scene(list("MacOS"));
    QVERIFY(scene.isValid());
    auto *bar = scene.find("bar");
    bar->setProperty("policy", Qt::ScrollBarAlwaysOn);
    scene.step(0);
    scene.step(300);
    QCOMPARE(opacity(bar), 1.0);
    bar->setProperty("policy", Qt::ScrollBarAsNeeded);
    scene.step(0);
    scene.step(300);
    QCOMPARE(opacity(bar), 0.0);
    bar->setProperty("policy", Qt::ScrollBarAlwaysOn);
    scene.step(0);
    scene.step(300);
    bar->setProperty("policy", Qt::ScrollBarAlwaysOff);
    QVERIFY(!bar->isVisible());
    bar->setProperty("policy", Qt::ScrollBarAlwaysOn);
    scene.step(0);
    scene.step(300);
    QCOMPARE(opacity(bar), 1.0);
}

void tst_ScrollBar::track()
{
    Scene scene(list("MacOS", "policy: ScrollBar.AlwaysOn; trackVisibility: true"));
    QVERIFY(scene.isValid());
    auto *bar = scene.find("bar");
    QWindow *window = scene.root()->window();
    QTest::mouseMove(window, { 20, 300 });
    scene.step(0);
    scene.step(300);
    const auto *track = part(bar, "trackItem");
    QVERIFY(track);
    COMPARE_RECT(rect(track), QRectF(88, 0, 12, 400));
    COMPARE_NEAR(alpha(track), 0.03, 2e-3);
    const auto *border = track->property("borderItem").value<QQuickItem *>();
    COMPARE_RECT(rect(border), QRectF(87.5, 0, 1, 400));
    COMPARE_NEAR(alpha(border), 0.1, 2e-3);
    COMPARE_RECT(rect(thumb(bar)), QRectF(90, 0, 8, 160));
    COMPARE_NEAR(alpha(thumb(bar)), 0.5, 2e-3); // at once, hovered or not
    QVERIFY(track->parentItem()->childItems().indexOf(track)
            < track->parentItem()->childItems().indexOf(thumb(bar)));
    // under the mouse the thumb is 12 thick and the track 16
    QTest::mouseMove(window, { 94, 300 });
    scene.step(0);
    COMPARE_RECT(rect(track), QRectF(84, 0, 16, 400));
    COMPARE_RECT(rect(thumb(bar)), QRectF(86, 0, 12, 160));
    QCOMPARE(bar->width(), 12.0);
    QTest::mouseMove(window, { 20, 300 });
    scene.step(0);
    COMPARE_RECT(rect(thumb(bar)), QRectF(90, 0, 8, 160));
    bar->setProperty("trackVisibility", false);
    scene.step(0);
    QVERIFY(!track->isVisible());
    scene.step(200);
    COMPARE_NEAR(alpha(thumb(bar)), 0.1, 2e-3);
}

void tst_ScrollBar::trackIsNotCupertinos()
{
    Scene scene(list("IOS", "policy: ScrollBar.AlwaysOn; trackVisibility: true"));
    QVERIFY(scene.isValid());
    const auto *bar = scene.find("bar");
    QTest::mouseMove(scene.root()->window(), { 94, 300 });
    scene.step(0);
    scene.step(300);
    QCOMPARE(part(bar, "trackItem"), nullptr);
    COMPARE_NEAR(rect(thumb(bar)).width(), 3.0, 1e-6);
}

void tst_ScrollBar::twoBars()
{
    Scene scene("Flickable { width: 400; height: 400; contentWidth: 1000; contentHeight: 800\n"
                       "Theme.brightness: Theme.Light; Theme.platform: Theme.MacOS\n"
                       "ScrollBar.horizontal: ScrollBar { objectName: \"horizontal\" }\n"
                       "ScrollBar.vertical: ScrollBar { objectName: \"vertical\" } }");
    QVERIFY(scene.isValid());
    const auto *horizontal = scene.find("horizontal");
    const auto *vertical = scene.find("vertical");
    QWindow *window = scene.root()->window();
    scene.root()->setProperty("contentY", 90);
    scene.step(0);
    scene.step(300);
    QCOMPARE(opacity(vertical), 1.0);
    QCOMPARE(thumb(horizontal), nullptr);
    scene.root()->setProperty("contentX", 100);
    scene.root()->setProperty("contentY", 100);
    scene.step(0);
    scene.step(300);
    QCOMPARE(opacity(horizontal), 1.0);
    QTest::mousePress(window, Qt::LeftButton, {}, { 394, 100 });
    QTest::mouseMove(window, { 300, 150 });
    QTest::mouseRelease(window, Qt::LeftButton, {}, { 300, 150 });
    COMPARE_NEAR(contentY(scene), 200.0, 1e-6);
    COMPARE_NEAR(scene.root()->property("contentX").toDouble(), 100.0, 1e-6);
    QTest::mousePress(window, Qt::LeftButton, {}, { 100, 394 });
    QTest::mouseMove(window, { 148, 300 });
    QTest::mouseRelease(window, Qt::LeftButton, {}, { 148, 300 });
    COMPARE_NEAR(contentY(scene), 200.0, 1e-6);
    COMPARE_NEAR(scene.root()->property("contentX").toDouble(), 220.0, 1e-6);
}

// A scroller of an app's, which has switched the list off and writes contentY itself with
// every frame: it hears of the drag with the press, and whatever it writes after that stays only
// until the next move
void tst_ScrollBar::secondWriter()
{
    Scene scene(list("IOS", {}, "interactive: false\n"));
    QVERIFY(scene.isValid());
    QWindow *window = scene.root()->window();
    show(scene, 100);
    QSignalSpy writes(scene.root(), SIGNAL(contentYChanged()));
    QTest::mousePress(window, Qt::LeftButton, {}, { 95, 80 });
    QVERIFY(writes.size() > 0);
    QCOMPARE(contentY(scene), 100.0);
    const double pixel = 600.0 / (394 * 0.6);
    for (int i = 1; i <= 10; ++i) {
        scene.root()->setProperty("contentY", 100 + i);
        scene.step(10);
        QTest::mouseMove(window, { 95, 80 + 5 * i });
        COMPARE_NEAR(contentY(scene), 100 + pixel * 5 * i, 1e-6);
    }
    QTest::mouseRelease(window, Qt::LeftButton, {}, { 95, 130 });
    // the bar does not write by itself
    scene.root()->setProperty("contentY", 55);
    scene.step(200);
    QCOMPARE(contentY(scene), 55.0);
}

void tst_ScrollBar::flickIsStopped()
{
    Scene scene(list("MacOS"));
    QVERIFY(scene.isValid());
    QWindow *window = scene.root()->window();
    QVERIFY(QMetaObject::invokeMethod(scene.root(), "flick", Q_ARG(qreal, 0.0),
                                      Q_ARG(qreal, -1500.0)));
    scene.step(16);
    scene.step(300);
    QVERIFY(scene.root()->property("moving").toBool());
    const double place = contentY(scene);
    const QRectF at = rect(thumb(scene.find("bar")));
    QTest::mousePress(window, Qt::LeftButton, {}, at.center().toPoint());
    scene.step(16);
    scene.step(200);
    COMPARE_NEAR(contentY(scene), place, 1.0);
    QVERIFY(!scene.root()->property("moving").toBool());
    QTest::mouseRelease(window, Qt::LeftButton, {}, at.center().toPoint());
}

// SB:1669-1675: while the thumb goes down, the list never goes up
void tst_ScrollBar::contentGrowsDuringDrag()
{
    Scene scene("Flickable { width: 100; height: 400; contentHeight: 1000\n"
                       "Theme.brightness: Theme.Light; Theme.platform: Theme.MacOS\n"
                       "ScrollBar.vertical: ScrollBar { objectName: \"bar\" } }");
    QVERIFY(scene.isValid());
    QWindow *window = scene.root()->window();
    show(scene, 300); // the thumb from 120 to 280
    QTest::mousePress(window, Qt::LeftButton, {}, { 94, 130 });
    QTest::mouseMove(window, { 94, 170 });
    COMPARE_NEAR(contentY(scene), 400.0, 1e-6);
    // shorter: the way from the start would lead back to 320 / 2, so it goes on from here
    scene.root()->setProperty("contentHeight", 900);
    QTest::mouseMove(window, { 94, 171 });
    QVERIFY(contentY(scene) > 400.0);
    QTest::mouseRelease(window, Qt::LeftButton, {}, { 94, 171 });
}

// Qt's: steps of stepSize of the way
void tst_ScrollBar::snaps()
{
    Scene scene(list("MacOS", "stepSize: 0.25; snapMode: ScrollBar.SnapAlways"));
    QVERIFY(scene.isValid());
    auto *bar = scene.find("bar");
    QWindow *window = scene.root()->window();
    show(scene);
    QTest::mousePress(window, Qt::LeftButton, {}, { 94, 50 });
    QTest::mouseMove(window, { 94, 70 });
    COMPARE_NEAR(contentY(scene), 0.0, 1e-6);
    QTest::mouseMove(window, { 94, 105 });
    COMPARE_NEAR(contentY(scene), 150.0, 1e-6);
    QTest::mouseMove(window, { 94, 180 });
    COMPARE_NEAR(contentY(scene), 300.0, 1e-6);
    QTest::mouseMove(window, { 94, 120 });
    COMPARE_NEAR(contentY(scene), 150.0, 1e-6);
    QTest::mouseMove(window, { 94, 55 });
    COMPARE_NEAR(contentY(scene), 0.0, 1e-6);
    QTest::mouseRelease(window, Qt::LeftButton, {}, { 94, 55 });

    bar->setProperty("snapMode", 2); // SnapOnRelease
    QTest::mousePress(window, Qt::LeftButton, {}, { 94, 50 });
    QTest::mouseMove(window, { 94, 100 });
    COMPARE_NEAR(contentY(scene), 125.0, 1e-6);
    QTest::mouseRelease(window, Qt::LeftButton, {}, { 94, 100 });
    COMPARE_NEAR(contentY(scene), 150.0, 1e-6);
}

void tst_ScrollBar::increaseAndDecrease()
{
    Scene scene(list("MacOS"));
    QVERIFY(scene.isValid());
    auto *bar = scene.find("bar");
    QVERIFY(QMetaObject::invokeMethod(bar, "increase"));
    COMPARE_NEAR(contentY(scene), 100.0, 1e-6);
    scene.step(0);
    scene.step(300);
    QCOMPARE(opacity(bar), 1.0);
    bar->setProperty("stepSize", 0.05);
    QVERIFY(QMetaObject::invokeMethod(bar, "decrease"));
    COMPARE_NEAR(contentY(scene), 50.0, 1e-6);
    scene.step(0);
    scene.step(600);
    scene.step(0);
    scene.step(300);
    QCOMPARE(opacity(bar), 0.0);
}

void tst_ScrollBar::notInteractive()
{
    Scene scene(list("MacOS", "interactive: false; policy: ScrollBar.AlwaysOn"));
    QVERIFY(scene.isValid());
    auto *bar = scene.find("bar");
    QWindow *window = scene.root()->window();
    scene.step(0);
    scene.step(300);
    QTest::mouseMove(window, { 94, 50 });
    scene.step(200);
    COMPARE_NEAR(alpha(thumb(bar)), 0.1, 2e-3);
    QTest::mouseClick(window, Qt::LeftButton, {}, { 94, 50 });
    QCOMPARE(scene.root()->property("taps").toInt(), 1);
    // and later it is, without the press of Qt's template
    bar->setProperty("interactive", true);
    scene.step(0);
    QCOMPARE(bar->acceptedMouseButtons(), Qt::NoButton);
    QVERIFY(!bar->acceptTouchEvents());
    QTest::mouseClick(window, Qt::LeftButton, {}, { 94, 50 });
    QCOMPARE(scene.root()->property("taps").toInt(), 1);
    QCOMPARE(contentY(scene), 0.0);
}

void tst_ScrollBar::ownContentItem()
{
    Scene scene(list("MacOS", "contentItem: Rectangle { color: \"red\" }"));
    QVERIFY(scene.isValid());
    const auto *bar = scene.find("bar");
    QWindow *window = scene.root()->window();
    show(scene);
    QCOMPARE(thumb(bar), nullptr);
    COMPARE_RECT(rect(part(bar, "contentItem")), QRectF(88, 0.4, 12, 160));
    QTest::mousePress(window, Qt::LeftButton, {}, { 94, 50 });
    QVERIFY(bar->property("pressed").toBool());
    QTest::mouseMove(window, { 94, 90 });
    COMPARE_NEAR(contentY(scene), 101.0, 1e-6); // Qt's thumb is not longer than its share
    QTest::mouseRelease(window, Qt::LeftButton, {}, { 94, 90 });
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_ScrollBar>(argc, argv);
}

#include "tst_scrollbar.moc"
