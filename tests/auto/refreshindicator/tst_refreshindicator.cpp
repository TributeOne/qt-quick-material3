// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include "refreshindicator/refreshcircle.h"
#include "refreshindicator/refreshpull.h"

#include <QtGui/QAccessible>
#include <QtGui/QPointingDevice>
#include <QtQuick/QQuickWindow>
#include <QtTest/QSignalSpy>

#include <cmath>

using Material3::RefreshPull;
namespace RefreshCircle = Material3::RefreshCircle;

// RefreshIndicator on the test's own clock (ink/steppedscene.h): when a pull begins, arms,
// refreshes and goes back, told by a scroller of the app's and read from a plain Flickable, and
// what the circle shows. The lines named are those of refresh_indicator.dart of material_ui 1.13.0.
class tst_RefreshIndicator : public QObject
{
    Q_OBJECT

private slots:
    void arc();
    void arrowHead();

    void onlyAtTheStart();
    void scrolledAwayFromTheStart();
    void released_data();
    void released();
    void bounceOfAnArmedList();
    void finishedAtOnce();
    void finishedTooEarly();
    void dragWhileRefreshing();
    void shown();
    void place();
    void stretch();
    void finger();
    void fingerFromFurtherDown();
    void accessible();
};

static bool near(double a, double b, double tolerance = 0.001)
{
    return std::abs(a - b) <= tolerance;
}

// A list of 400, so that 100 is the whole way and 66.7 arms it
static QByteArray listQml(const QByteArray &properties = {})
{
    return "Item { width: 300; height: 400; Theme.brightness: Theme.Light\n"
           "ListView { id: list; objectName: \"list\"; anchors.fill: parent; model: 40\n"
           "delegate: Item { width: 300; height: 50 } }\n"
           "RefreshIndicator { objectName: \"indicator\"; anchors.fill: list; target: list; "
            + properties + " } }";
}

static const QByteArray told = "dragging: false; dragDistance: 0; scrolling: false";

// The indicator as a scroller of the app's talks to it
struct Pull
{
    explicit Pull(const SteppedScene &scene)
        : indicator(scene.find<RefreshPull>(QStringLiteral("indicator"))),
          list(scene.find(QStringLiteral("list")))
    {
    }

    void drag(std::initializer_list<qreal> distances) const
    {
        indicator->setDragDistance(0);
        indicator->setDragging(true);
        indicator->setScrolling(true);
        for (const qreal distance : distances)
            indicator->setDragDistance(distance);
    }
    void rest() const
    {
        indicator->setDragging(false);
        indicator->setScrolling(false);
    }
    QQuickItem *circle() const
    {
        return indicator->property("indicatorItem").value<QQuickItem *>();
    }

    RefreshPull *indicator;
    QQuickItem *list;
};

// The source's numbers, worked out from its tweens: head = fastOutSlowIn over the first half of a
// cycle, which the value runs through between 0.1 and 0.33 (progress_indicator.dart:1391-1429)
void tst_RefreshIndicator::arc()
{
    const double full = 1.05 * 3 / 2 * M_PI;
    const RefreshCircle::Look whole = RefreshCircle::pulled(0.5);
    QVERIFY(near(whole.arc.sweep, full));
    QCOMPARE(whole.head, 1.0);
    // the offset and the turn of 666.5 ms, and the additional rotation of 0.5
    const double start = -M_PI / 2 + 0.5 * 0.5 * M_PI + 666.5 / 2222 * 2 * M_PI
            + M_PI * (-0.2 + 1.55 * (0.5 - 0.33) / 0.67);
    QVERIFY(near(whole.arc.start, start));

    const RefreshCircle::Look little = RefreshCircle::pulled(0.05);
    QVERIFY(near(little.arc.sweep, 0.001));
    QCOMPARE(little.head, 0.0);
    QVERIFY(near(little.arc.start, -M_PI / 2 + M_PI * (-0.1 - 0.1 * 0.05 / 0.33)));

    // turning goes on from where the pull has left it
    const RefreshCircle::Look begins = RefreshCircle::turning(0.5, 0);
    QCOMPARE(begins.arc.start, whole.arc.start);
    QCOMPARE(begins.arc.sweep, whole.arc.sweep);
    QCOMPARE(begins.head, 0.0);
    const RefreshCircle::Look later = RefreshCircle::turning(0.5, 333.25);
    const double tail = Material3::ProgressMotion::fastOutSlowIn.transform(0.5);
    QVERIFY(near(later.arc.sweep, full - tail * 3 / 2 * M_PI));
}

// paintArrowhead() (progress_indicator.dart:1284-1310): as deep as it is wide to each side
void tst_RefreshIndicator::arrowHead()
{
    RefreshCircle::Look look;
    QVERIFY(RefreshCircle::arrowHead(look, 8.5, 2.5).isEmpty());
    look.head = 1.0;
    const QPolygonF head = RefreshCircle::arrowHead(look, 8.5, 2.5);
    QVERIFY(near(head.at(0).x(), 3.5) && near(head.at(0).y(), 0));
    QVERIFY(near(head.at(1).x(), 13.5) && near(head.at(1).y(), 0));
    QVERIFY(near(head.at(2).x(), 8.5) && near(head.at(2).y(), 5));
}

// :459-473
void tst_RefreshIndicator::onlyAtTheStart()
{
    SteppedScene scene(listQml(told));
    QVERIFY(scene.isValid());
    const Pull pull(scene);
    pull.list->setProperty("contentY", 30);
    pull.drag({ 30, 90 });
    QCOMPARE(pull.indicator->status(), RefreshPull::None);
    QVERIFY(!pull.circle());
    pull.rest();
    pull.list->setProperty("contentY", 0);
    pull.drag({ 30 });
    QCOMPARE(pull.indicator->status(), RefreshPull::Drag);
    QVERIFY(pull.circle());
}

// The finger goes up: the drag may still turn into a pull, as in the source, but a circle that
// nobody sees is not made in the first frames of a scroll
void tst_RefreshIndicator::scrolledAwayFromTheStart()
{
    SteppedScene scene(listQml(told));
    QVERIFY(scene.isValid());
    const Pull pull(scene);
    pull.drag({ 0, -5, -60 });
    QCOMPARE(pull.indicator->status(), RefreshPull::Drag);
    QVERIFY(!pull.circle());
    pull.indicator->setDragDistance(10);
    QVERIFY(pull.circle());
}

void tst_RefreshIndicator::released_data()
{
    QTest::addColumn<qreal>("distance");
    QTest::addColumn<bool>("armed");
    // 25 % / 1.5 of the height: 66.67 (:23, 27, 582)
    QTest::newRow("unarmed") << 66.0 << false;
    QTest::newRow("armed") << 67.0 << true;
}

// :524-540, 591-646
void tst_RefreshIndicator::released()
{
    QFETCH(qreal, distance);
    QFETCH(bool, armed);
    SteppedScene scene(listQml(told));
    QVERIFY(scene.isValid());
    const Pull pull(scene);
    QSignalSpy refresh(pull.indicator, &RefreshPull::refresh);
    pull.drag({ 90, distance });
    QCOMPARE(pull.indicator->status(), armed ? RefreshPull::Armed : RefreshPull::Drag);
    QVERIFY(near(pull.indicator->share(), distance / 100));
    pull.rest();
    QCOMPARE(pull.indicator->status(), armed ? RefreshPull::Snap : RefreshPull::Canceled);
    scene.step(0);
    scene.step(100);
    QVERIFY(near(pull.indicator->share(), armed ? 0.67 + (2.0 / 3 - 0.67) * 2 / 3 : 0.33));
    QCOMPARE(refresh.count(), 0);
    scene.step(100);
    QCOMPARE(refresh.count(), armed ? 1 : 0);
    QCOMPARE(pull.indicator->status(), armed ? RefreshPull::Refresh : RefreshPull::None);
    QCOMPARE(pull.circle() != nullptr, armed);
    if (!armed)
        return;
    QCOMPARE(pull.circle()->property("indeterminate").toBool(), true);
    pull.indicator->finish();
    scene.step(0);
    scene.step(100);
    QVERIFY(near(pull.circle()->scale(), 0.5));
    scene.step(100);
    QCOMPARE(pull.indicator->status(), RefreshPull::None);
    QVERIFY(!pull.circle());
}

// On iOS the list bounces back for longer than the circle needs: the refresh begins with its
// first movement (:506-512). A fling at the start may arm it after the finger has left.
void tst_RefreshIndicator::bounceOfAnArmedList()
{
    SteppedScene scene(listQml(told));
    QVERIFY(scene.isValid());
    const Pull pull(scene);
    pull.drag({ 80 });
    pull.indicator->setDragging(false);
    QCOMPARE(pull.indicator->status(), RefreshPull::Armed);
    pull.indicator->setDragDistance(60);
    QCOMPARE(pull.indicator->status(), RefreshPull::Snap);
    // not back with the list
    QVERIFY(near(pull.indicator->share(), 2.0 / 3));
}

void tst_RefreshIndicator::finishedAtOnce()
{
    SteppedScene scene(listQml("onRefresh: finish()"));
    QVERIFY(scene.isValid());
    const Pull pull(scene);
    pull.indicator->show();
    scene.step(0);
    scene.step(150);
    QCOMPARE(pull.indicator->status(), RefreshPull::Done);
    scene.step(200);
    QCOMPARE(pull.indicator->status(), RefreshPull::None);
}

// Nothing has been asked for during the snap, so nothing ends
void tst_RefreshIndicator::finishedTooEarly()
{
    SteppedScene scene(listQml(told));
    QVERIFY(scene.isValid());
    const Pull pull(scene);
    QSignalSpy refresh(pull.indicator, &RefreshPull::refresh);
    pull.drag({ 80 });
    pull.rest();
    scene.step(0);
    scene.step(50);
    pull.indicator->finish();
    QCOMPARE(pull.indicator->status(), RefreshPull::Snap);
    scene.step(100);
    QCOMPARE(refresh.count(), 1);
    QCOMPARE(pull.indicator->status(), RefreshPull::Refresh);
}

void tst_RefreshIndicator::dragWhileRefreshing()
{
    SteppedScene scene(listQml(told));
    QVERIFY(scene.isValid());
    const Pull pull(scene);
    QSignalSpy refresh(pull.indicator, &RefreshPull::refresh);
    pull.indicator->show();
    scene.step(0);
    scene.step(150);
    pull.drag({ 90 });
    pull.rest();
    scene.step(0);
    scene.step(300);
    QCOMPARE(pull.indicator->status(), RefreshPull::Refresh);
    QVERIFY(near(pull.indicator->share(), 2.0 / 3));
    QCOMPARE(refresh.count(), 1);
}

// show() while the circle goes
void tst_RefreshIndicator::shown()
{
    SteppedScene scene(listQml());
    QVERIFY(scene.isValid());
    const Pull pull(scene);
    QSignalSpy refresh(pull.indicator, &RefreshPull::refresh);
    pull.indicator->show();
    pull.indicator->show();
    scene.step(0);
    scene.step(150);
    QCOMPARE(refresh.count(), 1);
    pull.indicator->finish();
    scene.step(0);
    scene.step(100);
    pull.indicator->show();
    QCOMPARE(pull.circle()->scale(), 1.0);
    scene.step(0);
    scene.step(150);
    QCOMPARE(refresh.count(), 2);
    QCOMPARE(pull.indicator->status(), RefreshPull::Refresh);
}

// The SizeTransition (:703-721): cut off at the upper edge, at its place 40 below it
void tst_RefreshIndicator::place()
{
    SteppedScene scene(listQml("edgeOffset: 10; " + told));
    QVERIFY(scene.isValid());
    const Pull pull(scene);
    pull.drag({ 100.0 / 1.5 / 2 });
    const QQuickItem *circle = pull.circle();
    QCOMPARE(circle->size(), QSizeF(49, 49));
    const QQuickItem *box = circle->parentItem();
    QVERIFY(box->clip());
    QVERIFY(near(box->height(), 89.0 / 2));
    QVERIFY(near(circle->mapToItem(pull.indicator, QPointF()).y(), 10 - 4.5));
    QVERIFY(near(circle->mapToItem(pull.indicator, QPointF()).x(), (300 - 49) / 2.0));
    // half of its opacity (:450-456)
    QVERIFY(near(circle->property("color").value<QColor>().alphaF(), 0.5, 0.01));
    pull.indicator->setDragDistance(100);
    QVERIFY(near(circle->mapToItem(pull.indicator, QPointF()).y(), 10 + 40 + 44.5));
}

// :542-551
void tst_RefreshIndicator::stretch()
{
    SteppedScene scene(listQml(told));
    QVERIFY(scene.isValid());
    const Pull pull(scene);
    QVERIFY(pull.indicator->allowsStretch());
    pull.drag({ 60 });
    QVERIFY(!pull.indicator->allowsStretch());
    pull.indicator->setDragDistance(70);
    QVERIFY(pull.indicator->allowsStretch());
}

// Draws a frame: Qt holds the moves of a touch back until the next one
static void frame(QQuickWindow *window)
{
    QSignalSpy spy(window, &QQuickWindow::afterAnimating);
    window->update();
    QVERIFY(spy.wait(5000));
    QCoreApplication::processEvents();
}

// A finger pulls a plain Flickable, whose content goes half of its way beyond the start; returns
// the status before it leaves
static RefreshPull::Status pullBy(SteppedScene &scene, int way)
{
    static QPointingDevice *touch = QTest::createTouchDevice();
    QQuickWindow *window = scene.root()->window();
    QPoint at(150, 100);
    QTest::touchEvent(window, touch).press(0, at, window);
    for (int moved = 0; moved < way; moved += 20) {
        at.ry() += 20;
        QTest::touchEvent(window, touch).move(0, at, window);
        frame(window);
        scene.step(16);
    }
    const RefreshPull::Status status = Pull(scene).indicator->status();
    QTest::touchEvent(window, touch).release(0, at, window);
    return status;
}

void tst_RefreshIndicator::finger()
{
    SteppedScene scene(listQml());
    QVERIFY(scene.isValid());
    const Pull pull(scene);
    QSignalSpy refresh(pull.indicator, &RefreshPull::refresh);
    const RefreshPull::Status status = pullBy(scene, 240);
    SKIP_IF_ACTIVATION_LOST(scene);
    QCOMPARE(status, RefreshPull::Armed);
    for (int i = 0; i < 100 && refresh.isEmpty(); ++i)
        scene.step(16);
    QCOMPARE(refresh.count(), 1);
}

void tst_RefreshIndicator::fingerFromFurtherDown()
{
    SteppedScene scene(listQml());
    QVERIFY(scene.isValid());
    const Pull pull(scene);
    pull.list->setProperty("contentY", 40);
    const RefreshPull::Status status = pullBy(scene, 280);
    SKIP_IF_ACTIVATION_LOST(scene);
    QVERIFY(pull.list->property("contentY").toReal() < -67);
    QCOMPARE(status, RefreshPull::None);
}

void tst_RefreshIndicator::accessible()
{
    SteppedScene scene(listQml("semanticsLabel: \"Load anew\""));
    QVERIFY(scene.isValid());
    const Pull pull(scene);
    pull.indicator->show();
    scene.step(0);
    scene.step(150);
    QAccessibleInterface *circle = QAccessible::queryAccessibleInterface(pull.circle());
    QVERIFY(circle);
    QCOMPARE(circle->text(QAccessible::Name), QStringLiteral("Load anew"));
    QCOMPARE(circle->role(), QAccessible::Indicator);
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_RefreshIndicator>(argc, argv);
}

#include "tst_refreshindicator.moc"
