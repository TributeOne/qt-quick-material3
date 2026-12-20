// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include "gesture/pointervelocity.h"
#include "sidesheet/sidesheetmotion.h"

#include <QtQuick/QQuickWindow>
#include <QtGui/QAccessible>
#include <QtGui/QPointingDevice>
#include <QtGui/qpa/qwindowsysteminterface.h>
#include <QtTest/QSignalSpy>

#include <cmath>

using Material3::ReleaseVelocity;
using Material3::SideSheetMotion;

// The style's SideSheet at moments of its motion, on the test's own clock
// (ink/steppedscene.h): the place of its surface, which is its background, the coplanar
// margin and the pixels of the modal sheet's scrim. And what assistive technology is told.
//
// The origins (docs/decisions/0025; SS is mdc-android:
// lib/java/com/google/android/material/sidesheet, VDH androidx customview 1.2.0:
// androidx/customview/widget/ViewDragHelper.java):
// - the modal sheet slides its whole way in and out in 275 ms along the emphasized curve
//   (SS/res/anim/m3_side_sheet_enter_from_right.xml:18-23, m3_side_sheet_exit_to_right.xml:
//   18-23), over the scrim at 32 % (mdc-android:
//   lib/java/com/google/android/material/dialog/res/values/tokens.xml:34), whose share is
//   the progress here (neither origin gives the fade)
// - the standard sheet slides as the drag helper slides without a velocity: (distance / way +
//   1) x 256 ms, at most 600, along t -= 1; t^5 + 1 (VDH:341-346, 591-603, 748-768;
//   SS/SideSheetBehavior.java:765-772)
// - after a slow release, whose velocity the drag helper takes as 0 (VDH:1556-1564), it goes
//   back the same way
// - the release velocity is Android's VelocityTracker's from the events' times (VDH:1556-1564),
//   none when the pointer stood still more than 40 ms before the lift (ASSUME_POINTER_STOPPED,
//   android frameworks/native android-16.0.0_r1: libs/input/VelocityTracker.cpp:83, 309-329);
//   toward the edge it hides the sheet above SIGNIFICANT_VEL_THRESHOLD, 500 device pixels a
//   second (SS/SideSheetBehavior.java:87, SS/RightSheetDelegate.java:70-73), taken at the
//   density 3.0 as 500 / 3 logical pixels a second (docs/decisions/0025); the sheet then slides
//   in 4 x round(1000 x distance' / velocity) ms, at most 600 (VDH:727-768, 804-808)
//
// The expected values of the curves were computed outside of this project's code: the
// emphasized curve by the framework's rule (motion/tst_curves.cpp), the quintic one by hand.
// The scene is a phone's window, 360 x 640, white; the sheet is 256 wide.
class tst_SideSheetAnimation : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void modalOpening_data();
    void modalOpening();
    void modalClosing_data();
    void modalClosing();
    void standardOpening();
    void standardClosing();
    void backAfterASlowRelease();
    void releaseVelocity_data();
    void releaseVelocity();
    void settleAfterAFling_data();
    void settleAfterAFling();
    void flingAtTheOtherEdge_data();
    void flingAtTheOtherEdge();
    void modalFling();
    void unfollowedPressHasNoVelocity_data();
    void unfollowedPressHasNoVelocity();
    void secondFingerHasNoVelocity();
    void anotherDeviceTakesOver();
    void canceledTouchHasNoVelocity();
    void modalAccessible();
    void standardAccessible();

private:
    QPointingDevice *m_touch = nullptr;
};

static QByteArray modalScene()
{
    return "Item { id: root; width: 360; height: 640\n"
           "function openSheet() { sheet.open() }\n"
           "function closeSheet() { sheet.close() }\n"
           "SideSheet { id: sheet; objectName: \"sheet\"; modal: true; headline: \"Filters\"\n"
           "Theme.platform: Theme.MacOS; Theme.brightness: Theme.Light } }";
}

static QByteArray standardScene()
{
    return "Item { id: root; width: 360; height: 640\n"
           "function openSheet() { sheet.open() }\n"
           "function closeSheet() { sheet.close() }\n"
           "SideSheet { id: sheet; objectName: \"sheet\"; coplanar: true; headline: \"Filters\"\n"
           "Theme.platform: Theme.MacOS; Theme.brightness: Theme.Light } }";
}

static QByteArray leftScene(bool mirrored)
{
    return QByteArray("Item { id: root; width: 360; height: 640\n"
                      "function openSheet() { sheet.open() }\n"
                      "LayoutMirroring.enabled: ")
            + (mirrored ? "true" : "false")
            + "; LayoutMirroring.childrenInherit: true\n"
              "SideSheet { id: sheet; objectName: \"sheet\"; coplanar: true; headline: \"Filters\"\n"
              "sheetEdge: "
            + (mirrored ? "SideSheet.EndEdge" : "SideSheet.LeftEdge")
            + "; Theme.platform: Theme.MacOS; Theme.brightness: Theme.Light } }";
}

static QObject *sheetOf(const SteppedScene &scene)
{
    return scene.find<QObject>(QStringLiteral("sheet"));
}

static QQuickItem *part(QObject *sheet, const char *name)
{
    return sheet->property(name).value<QQuickItem *>();
}

static qreal leftOf(QObject *sheet)
{
    return part(sheet, "background")->mapToScene(QPointF(0, 0)).x();
}

static ReleaseVelocity *releaseVelocityOf(QObject *sheet)
{
    return sheet->findChild<ReleaseVelocity *>();
}

static void call(const SteppedScene &scene, const char *function)
{
    QVERIFY(QMetaObject::invokeMethod(scene.root(), function));
}

// The red of a pixel of the scrim (#000000 in the light baseline scheme) over the white
// window with the scrim's opacity 0.32 times the given share
static qreal scrimRed(qreal share)
{
    return 255.0 * (1.0 - 0.32 * share);
}

static constexpr qreal computedTolerance = 1e-6;

static bool isAt(QObject *sheet, qreal left, qreal tolerance = computedTolerance)
{
    return qAbs(leftOf(sheet) - left) < tolerance;
}

// The modal sheet is drawn at its place by a translation of the popup's item, which Qt keeps
// in a matrix of floats: its place is that close
static constexpr qreal translationTolerance = 1e-4;

void tst_SideSheetAnimation::initTestCase()
{
    // Qt Quick gives an item its role and its name only while accessibility is in use
    QAccessible::setActive(true);
    m_touch = QTest::createTouchDevice();
}

// A finger of a touch event at a place of the window
struct Finger
{
    int id;
    QEventPoint::State state;
    QPoint at;
};

// The touch event of the fingers at the time, through the platform's path. A move is kept by
// the window until its next frame (its touch compression): the next frame is waited for, and
// a frame that does not come fails the test instead of leaving the move undelivered.
static void sendTouches(QQuickWindow *window, ulong time, const QPointingDevice *device,
                        const QList<Finger> &fingers)
{
    QList<QWindowSystemInterface::TouchPoint> points;
    bool moves = false;
    for (const Finger &finger : fingers) {
        QWindowSystemInterface::TouchPoint point;
        point.id = finger.id;
        point.state = finger.state;
        point.pressure = finger.state == QEventPoint::State::Released ? 0.0 : 1.0;
        point.area = QRectF(0, 0, 1, 1);
        point.area.moveCenter(window->mapToGlobal(QPointF(finger.at)));
        points.append(point);
        moves = moves || finger.state == QEventPoint::State::Updated;
    }
    QWindowSystemInterface::handleTouchEvent<QWindowSystemInterface::SynchronousDelivery>(
            window, time, device, points);
    if (moves) {
        QSignalSpy frames(window, &QQuickWindow::afterAnimating);
        window->update();
        QVERIFY2(frames.wait(1000), "the window drew no frame after a move of a finger");
    }
}

// A mouse or a finger whose events have the times the test gives: QTest's mouse events have
// the times of their delays; a finger's go through the platform's own path
// (QWindowSystemInterface), since QTest gives a touch event the time of its delivery
struct TimedPointer
{
    TimedPointer(QQuickWindow *w, const QPointingDevice *touch) : window(w), device(touch) { }

    void press(QPoint to)
    {
        at = to;
        if (device)
            sendTouch(QEventPoint::State::Pressed);
        else
            QTest::mousePress(window, Qt::LeftButton, Qt::NoModifier, at);
    }
    void move(QPoint by, int milliseconds)
    {
        at += by;
        time += ulong(milliseconds);
        if (device)
            sendTouch(QEventPoint::State::Updated);
        else
            QTest::mouseMove(window, at, milliseconds);
    }
    void release(int milliseconds)
    {
        time += ulong(milliseconds);
        if (device)
            sendTouch(QEventPoint::State::Released);
        else
            QTest::mouseRelease(window, Qt::LeftButton, Qt::NoModifier, at, milliseconds);
    }

    void sendTouch(QEventPoint::State state)
    {
        sendTouches(window, time, device, { { 0, state, at } });
    }

    QQuickWindow *window;
    const QPointingDevice *device;
    QPoint at;
    ulong time = 100000;
};

void tst_SideSheetAnimation::modalOpening_data()
{
    QTest::addColumn<int>("milliseconds");
    QTest::addColumn<qreal>("value");
    // the emphasized curve at t / 275
    QTest::newRow("25") << 25 << 0.075226545;
    QTest::newRow("100") << 100 << 0.891616211;
    QTest::newRow("200") << 200 << 0.989455861;
    QTest::newRow("275") << 275 << 1.0;
}

void tst_SideSheetAnimation::modalOpening()
{
    QFETCH(int, milliseconds);
    QFETCH(qreal, value);

    SteppedScene scene(modalScene());
    QVERIFY(scene.isValid());
    QObject *sheet = sheetOf(scene);
    call(scene, "openSheet");
    scene.step(0);
    QVERIFY2(isAt(sheet, 360.0), qPrintable(QString::number(leftOf(sheet))));
    scene.step(milliseconds);
    QVERIFY2(isAt(sheet, 360.0 - 256.0 * value, translationTolerance),
             qPrintable(QString::number(leftOf(sheet))));
    QVERIFY(qAbs(sheet->property("progress").toReal() - value) < computedTolerance);
    QObject *popup = sheet->property("popup").value<QObject *>();
    QCOMPARE(popup->property("opened").toBool(), milliseconds >= 275);
    const QImage image = scene.grab();
    QVERIFY(qAbs(SteppedScene::colorAt(image, 10, 320).red() - scrimRed(value)) <= 1.0);
}

void tst_SideSheetAnimation::modalClosing_data()
{
    QTest::addColumn<int>("milliseconds");
    QTest::addColumn<qreal>("value");
    // the emphasized curve at t / 275, the way out
    QTest::newRow("50") << 50 << 0.529277725;
    QTest::newRow("150") << 150 << 0.962223680;
}

void tst_SideSheetAnimation::modalClosing()
{
    QFETCH(int, milliseconds);
    QFETCH(qreal, value);

    SteppedScene scene(modalScene());
    QVERIFY(scene.isValid());
    QObject *sheet = sheetOf(scene);
    QSignalSpy closed(sheet, SIGNAL(closed()));
    call(scene, "openSheet");
    scene.step(0);
    scene.step(SideSheetMotion::modalDuration);
    call(scene, "closeSheet");
    scene.step(0);
    scene.step(milliseconds);
    QVERIFY2(isAt(sheet, 104.0 + 256.0 * value, translationTolerance),
             qPrintable(QString::number(leftOf(sheet))));
    const QImage image = scene.grab();
    QVERIFY(qAbs(SteppedScene::colorAt(image, 10, 320).red() - scrimRed(1.0 - value)) <= 1.0);
    scene.step(SideSheetMotion::modalDuration - milliseconds);
    QCOMPARE(sheet->property("popup").value<QObject *>()->property("visible").toBool(), false);
    QCOMPARE(closed.size(), 1);
}

// open() slides the whole way of 256 in (256 / 256 + 1) x 256 = 512 ms along the quintic
// curve; the coplanar margin follows the sheet
void tst_SideSheetAnimation::standardOpening()
{
    SteppedScene scene(standardScene());
    QVERIFY(scene.isValid());
    QObject *sheet = sheetOf(scene);
    QSignalSpy opened(sheet, SIGNAL(opened()));
    call(scene, "openSheet");
    scene.step(0);
    QVERIFY2(isAt(sheet, 360.0), qPrintable(QString::number(leftOf(sheet))));
    QCOMPARE(sheet->property("sheetState").toInt(), 3); // Settling
    scene.step(100);
    QVERIFY2(isAt(sheet, 360.0 - 256.0 * 0.662606839), qPrintable(QString::number(leftOf(sheet))));
    QVERIFY(qAbs(sheet->property("coplanarMargin").toReal() - 256.0 * 0.662606839)
            < computedTolerance);
    scene.step(156);
    QVERIFY2(isAt(sheet, 360.0 - 256.0 * 0.96875), qPrintable(QString::number(leftOf(sheet))));
    QCOMPARE(opened.size(), 0);
    scene.step(256);
    QCOMPARE(leftOf(sheet), 104.0);
    QCOMPARE(sheet->property("sheetState").toInt(), 1); // Expanded
    QCOMPARE(opened.size(), 1);
}

void tst_SideSheetAnimation::standardClosing()
{
    SteppedScene scene(standardScene());
    QVERIFY(scene.isValid());
    QObject *sheet = sheetOf(scene);
    QSignalSpy closed(sheet, SIGNAL(closed()));
    call(scene, "openSheet");
    scene.step(0);
    scene.step(512);
    call(scene, "closeSheet");
    scene.step(0);
    scene.step(100);
    QVERIFY2(isAt(sheet, 104.0 + 256.0 * 0.662606839), qPrintable(QString::number(leftOf(sheet))));
    scene.step(412);
    QCOMPARE(leftOf(sheet), 360.0);
    QCOMPARE(sheet->property("sheetState").toInt(), 0); // Hidden
    QCOMPARE(closed.size(), 1);
    QCOMPARE(part(sheet, "background")->isVisible(), false);
}

// A slow drag of 64 toward the edge, after the 10 that begin it, leaves the progress 0.75;
// released slowly the velocity is 0, the sheet goes back in (64 / 256 + 1) x 256 = 320 ms
void tst_SideSheetAnimation::backAfterASlowRelease()
{
    SteppedScene scene(standardScene());
    QVERIFY(scene.isValid());
    QObject *sheet = sheetOf(scene);
    call(scene, "openSheet");
    scene.step(0);
    scene.step(512);
    QWindow *window = scene.root()->window();
    QTest::mousePress(window, Qt::LeftButton, Qt::NoModifier, QPoint(200, 320));
    QTest::mouseMove(window, QPoint(210, 320), 100);
    for (int x = 212; x <= 274; x += 2)
        QTest::mouseMove(window, QPoint(x, 320), 100);
    scene.step(0);
    SKIP_IF_ACTIVATION_LOST(scene);
    QVERIFY2(isAt(sheet, 104.0 + 64.0), qPrintable(QString::number(leftOf(sheet))));
    QTest::mouseRelease(window, Qt::LeftButton, Qt::NoModifier, QPoint(274, 320), 100);
    scene.step(0);
    scene.step(100);
    QVERIFY2(isAt(sheet, 360.0 - 256.0 * 0.961602449), qPrintable(QString::number(leftOf(sheet))));
    scene.step(220);
    QCOMPARE(leftOf(sheet), 104.0);
    QCOMPARE(sheet->property("sheetState").toInt(), 1); // Expanded
}

// A drag toward the edge at 300 px/s, 3 every 10 ms, 20 times from 200, leaves the sheet before
// the middle of its way (its left at 232). 300 is above 500 / 3 and below 500: lifted within
// 40 ms of the last move, the velocity hides the sheet; lifted later the pointer counts as
// stopped, the velocity is 0 and the place decides, back to expanded. The same for a mouse and
// a finger. With 6 down every 10 ms after the first 8 moves, 600 px/s along over the tracker's
// 100 ms, the drag is more along than across (SS/SheetUtils.java:32-34): the velocity does not
// hide it, the place decides.
void tst_SideSheetAnimation::releaseVelocity_data()
{
    QTest::addColumn<bool>("touch");
    QTest::addColumn<int>("liftAfter");
    QTest::addColumn<int>("down");
    QTest::addColumn<int>("expected");
    QTest::addRow("mouse, lift 25 ms after") << false << 25 << 0 << 0; // Hidden
    QTest::addRow("mouse, lift 41 ms after") << false << 41 << 0 << 1; // Expanded
    QTest::addRow("finger, lift 25 ms after") << true << 25 << 0 << 0;
    QTest::addRow("finger, lift 41 ms after") << true << 41 << 0 << 1;
    QTest::addRow("mouse, more along, lift 25 ms after") << false << 25 << 6 << 1;
    QTest::addRow("finger, more along, lift 25 ms after") << true << 25 << 6 << 1;
}

void tst_SideSheetAnimation::releaseVelocity()
{
    QFETCH(bool, touch);
    QFETCH(int, liftAfter);
    QFETCH(int, down);
    QFETCH(int, expected);
    SteppedScene scene(standardScene());
    QVERIFY(scene.isValid());
    QObject *sheet = sheetOf(scene);
    call(scene, "openSheet");
    scene.step(0);
    scene.step(512);
    TimedPointer pointer(scene.root()->window(), touch ? m_touch : nullptr);
    pointer.press(QPoint(200, 320));
    // across first, as Qt's drag handler begins a drag only across (yAxis disabled)
    for (int i = 0; i < 20; ++i)
        pointer.move(QPoint(3, i < 8 ? 0 : down), 10);
    scene.step(0);
    SKIP_IF_ACTIVATION_LOST(scene);
    QCOMPARE(sheet->property("sheetState").toInt(), 2); // Dragging
    QVERIFY2(leftOf(sheet) > 104.0 && leftOf(sheet) < 232.0,
             qPrintable(QString::number(leftOf(sheet))));
    pointer.release(liftAfter);
    // the tracker's line through positions that grow evenly with the time
    const ReleaseVelocity *velocity = releaseVelocityOf(sheet);
    QVERIFY(velocity);
    const bool stopped = liftAfter > 40;
    QVERIFY2(qAbs(velocity->x() - (stopped ? 0.0 : 300.0)) < 1e-6,
             qPrintable(QString::number(velocity->x())));
    QVERIFY2(qAbs(velocity->y() - (stopped ? 0.0 : 100.0 * down)) < 1e-6,
             qPrintable(QString::number(velocity->y())));
    scene.step(0);
    scene.step(600);
    QCOMPARE(sheet->property("sheetState").toInt(), expected);
}

// A fling toward the edge at 1500 px/s, 15 every 10 ms, lifted 5 ms after the last move: the
// sheet hides in the drag helper's time, 4 x round(1000 x distance' / 1500) ms, where
// distance' = 180 + 180 x sin((distance / 360 - 0.5) x 0.3 x pi / 2) of the window 360 wide,
// along the quintic curve
void tst_SideSheetAnimation::settleAfterAFling_data()
{
    QTest::addColumn<bool>("touch");
    QTest::addRow("mouse") << false;
    QTest::addRow("finger") << true;
}

void tst_SideSheetAnimation::settleAfterAFling()
{
    QFETCH(bool, touch);
    SteppedScene scene(standardScene());
    QVERIFY(scene.isValid());
    QObject *sheet = sheetOf(scene);
    call(scene, "openSheet");
    scene.step(0);
    scene.step(512);
    TimedPointer pointer(scene.root()->window(), touch ? m_touch : nullptr);
    pointer.press(QPoint(150, 320));
    for (int i = 0; i < 6; ++i)
        pointer.move(QPoint(15, 0), 10);
    scene.step(0);
    SKIP_IF_ACTIVATION_LOST(scene);
    QCOMPARE(sheet->property("sheetState").toInt(), 2); // Dragging
    const qreal left = leftOf(sheet);
    pointer.release(5);
    const qreal distance = 360.0 - left;
    const double snap = 180.0 + 180.0 * std::sin((distance / 360.0 - 0.5) * 0.3 * M_PI / 2.0);
    const int duration = qMin(600, 4 * int(std::lround(1000.0 * snap / 1500.0)));
    QVERIFY2(duration < 600, qPrintable(QString::number(duration)));
    scene.step(0);
    QCOMPARE(sheet->property("sheetState").toInt(), 3); // Settling
    const int half = duration / 2;
    scene.step(half);
    const qreal share = 1.0 - std::pow(1.0 - half / double(duration), 5);
    QVERIFY2(qAbs(leftOf(sheet) - (left + distance * share)) < 1e-3,
             qPrintable(QString::number(leftOf(sheet))));
    scene.step(duration - half - 1);
    QCOMPARE(sheet->property("sheetState").toInt(), 3); // Settling
    scene.step(1);
    QCOMPARE(leftOf(sheet), 360.0);
    QCOMPARE(sheet->property("sheetState").toInt(), 0); // Hidden
}

// A fling of 15 every 10 ms, lifted 5 ms after the last move, toward the edge of a sheet at
// the left edge, set as LeftEdge or as EndEdge in a mirrored layout: the velocity is negative
// on the scene's axis and hides the sheet as at the right edge
void tst_SideSheetAnimation::flingAtTheOtherEdge_data()
{
    QTest::addColumn<bool>("mirrored");
    QTest::addColumn<bool>("touch");
    QTest::addRow("left edge, mouse") << false << false;
    QTest::addRow("left edge, finger") << false << true;
    QTest::addRow("end edge mirrored, mouse") << true << false;
}

void tst_SideSheetAnimation::flingAtTheOtherEdge()
{
    QFETCH(bool, mirrored);
    QFETCH(bool, touch);
    SteppedScene scene(leftScene(mirrored));
    QVERIFY(scene.isValid());
    QObject *sheet = sheetOf(scene);
    QCOMPARE(sheet->property("rightEdge").toBool(), false);
    call(scene, "openSheet");
    scene.step(0);
    scene.step(512);
    QCOMPARE(leftOf(sheet), 0.0);
    TimedPointer pointer(scene.root()->window(), touch ? m_touch : nullptr);
    pointer.press(QPoint(200, 320));
    for (int i = 0; i < 6; ++i)
        pointer.move(QPoint(-15, 0), 10);
    scene.step(0);
    SKIP_IF_ACTIVATION_LOST(scene);
    QCOMPARE(sheet->property("sheetState").toInt(), 2); // Dragging
    pointer.release(5);
    QVERIFY2(qAbs(releaseVelocityOf(sheet)->x() + 1500.0) < 1e-6,
             qPrintable(QString::number(releaseVelocityOf(sheet)->x())));
    scene.step(0);
    scene.step(600);
    QCOMPARE(sheet->property("sheetState").toInt(), 0); // Hidden
    QCOMPARE(leftOf(sheet), -256.0);
}

// The modal sheet's surface lies in the popup: a fling toward the edge there closes it
void tst_SideSheetAnimation::modalFling()
{
    SteppedScene scene(modalScene());
    QVERIFY(scene.isValid());
    QObject *sheet = sheetOf(scene);
    QSignalSpy closed(sheet, SIGNAL(closed()));
    call(scene, "openSheet");
    scene.step(0);
    scene.step(SideSheetMotion::modalDuration);
    TimedPointer pointer(scene.root()->window(), m_touch);
    pointer.press(QPoint(150, 320));
    for (int i = 0; i < 6; ++i)
        pointer.move(QPoint(15, 0), 10);
    scene.step(0);
    SKIP_IF_ACTIVATION_LOST(scene);
    QCOMPARE(sheet->property("sheetState").toInt(), 2); // Dragging
    pointer.release(5);
    QVERIFY2(qAbs(releaseVelocityOf(sheet)->x() - 1500.0) < 1e-6,
             qPrintable(QString::number(releaseVelocityOf(sheet)->x())));
    scene.step(0);
    scene.step(600);
    QCOMPARE(sheet->property("sheetState").toInt(), 0); // Hidden
    QCOMPARE(closed.size(), 1);
}

// A fling hides the sheet (velocity 1500) and it is opened again. A pointer pressed beside it
// that moves onto it fast and is lifted at once was not followed by the tracker: its release
// has the velocity 0, never the earlier fling's, and the place decides, back to expanded
void tst_SideSheetAnimation::unfollowedPressHasNoVelocity_data()
{
    QTest::addColumn<bool>("touch");
    QTest::addRow("mouse") << false;
    QTest::addRow("finger") << true;
}

void tst_SideSheetAnimation::unfollowedPressHasNoVelocity()
{
    QFETCH(bool, touch);
    SteppedScene scene(standardScene());
    QVERIFY(scene.isValid());
    QObject *sheet = sheetOf(scene);
    const ReleaseVelocity *velocity = releaseVelocityOf(sheet);
    QVERIFY(velocity);
    call(scene, "openSheet");
    scene.step(0);
    scene.step(512);
    TimedPointer fling(scene.root()->window(), touch ? m_touch : nullptr);
    fling.press(QPoint(150, 320));
    for (int i = 0; i < 6; ++i)
        fling.move(QPoint(15, 0), 10);
    fling.release(5);
    QVERIFY2(qAbs(velocity->x() - 1500.0) < 1e-6, qPrintable(QString::number(velocity->x())));
    scene.step(0);
    scene.step(600);
    QCOMPARE(sheet->property("sheetState").toInt(), 0); // Hidden
    call(scene, "openSheet");
    scene.step(0);
    scene.step(512);
    QCOMPARE(leftOf(sheet), 104.0);

    TimedPointer beside(scene.root()->window(), touch ? m_touch : nullptr);
    beside.time = fling.time + 1000;
    beside.press(QPoint(40, 320));
    QCOMPARE(velocity->x(), 0.0);
    for (int i = 0; i < 6; ++i)
        beside.move(QPoint(20, 0), 10);
    scene.step(0);
    SKIP_IF_ACTIVATION_LOST(scene);
    beside.release(5);
    QCOMPARE(velocity->x(), 0.0);
    QCOMPARE(velocity->y(), 0.0);
    scene.step(0);
    scene.step(600);
    QCOMPARE(sheet->property("sheetState").toInt(), 1); // Expanded
}

// Two fingers: the first, which the tracker follows, flings and lifts with its velocity; the
// second, pressed on the sheet meanwhile, goes on and is lifted fast. The tracker follows one
// press at a time and did not follow the second: its release has the velocity 0, not the
// first finger's
void tst_SideSheetAnimation::secondFingerHasNoVelocity()
{
    SteppedScene scene(standardScene());
    QVERIFY(scene.isValid());
    QObject *sheet = sheetOf(scene);
    const ReleaseVelocity *velocity = releaseVelocityOf(sheet);
    QVERIFY(velocity);
    call(scene, "openSheet");
    scene.step(0);
    scene.step(512);
    auto *window = qobject_cast<QQuickWindow *>(scene.root()->window());
    using State = QEventPoint::State;
    ulong time = 100000;
    QPoint first(150, 300);
    QPoint second(150, 400);
    sendTouches(window, time, m_touch, { { 0, State::Pressed, first } });
    time += 10;
    first += QPoint(15, 0);
    sendTouches(window, time, m_touch,
                { { 0, State::Updated, first }, { 1, State::Pressed, second } });
    for (int i = 0; i < 4; ++i) {
        time += 10;
        first += QPoint(15, 0);
        sendTouches(window, time, m_touch,
                    { { 0, State::Updated, first }, { 1, State::Stationary, second } });
    }
    time += 5;
    sendTouches(window, time, m_touch,
                { { 0, State::Released, first }, { 1, State::Stationary, second } });
    QVERIFY2(qAbs(velocity->x() - 1500.0) < 1e-6, qPrintable(QString::number(velocity->x())));
    for (int i = 0; i < 4; ++i) {
        time += 10;
        second += QPoint(15, 0);
        sendTouches(window, time, m_touch, { { 1, State::Updated, second } });
    }
    time += 5;
    sendTouches(window, time, m_touch, { { 1, State::Released, second } });
    QCOMPARE(velocity->x(), 0.0);
    QCOMPARE(velocity->y(), 0.0);
}

// A mouse press on the sheet whose release never comes to the window (a popup window took it)
// does not keep the tracker: a finger pressed later takes over, and its fling hides the sheet
void tst_SideSheetAnimation::anotherDeviceTakesOver()
{
    SteppedScene scene(standardScene());
    QVERIFY(scene.isValid());
    QObject *sheet = sheetOf(scene);
    const ReleaseVelocity *velocity = releaseVelocityOf(sheet);
    QVERIFY(velocity);
    call(scene, "openSheet");
    scene.step(0);
    scene.step(512);
    QWindow *window = scene.root()->window();
    QTest::mousePress(window, Qt::LeftButton, Qt::NoModifier, QPoint(300, 600));
    TimedPointer finger(scene.root()->window(), m_touch);
    finger.press(QPoint(150, 320));
    for (int i = 0; i < 6; ++i)
        finger.move(QPoint(15, 0), 10);
    scene.step(0);
    SKIP_IF_ACTIVATION_LOST(scene);
    finger.release(5);
    const qreal x = velocity->x();
    QTest::mouseRelease(window, Qt::LeftButton, Qt::NoModifier, QPoint(300, 600));
    QVERIFY2(qAbs(x - 1500.0) < 1e-6, qPrintable(QString::number(x)));
    scene.step(0);
    scene.step(600);
    QCOMPARE(sheet->property("sheetState").toInt(), 0); // Hidden
}

// A fast drag that the platform cancels ends without a velocity, as the drag helper releases a
// canceled drag (VDH:1367-1371): the place decides, back to expanded
void tst_SideSheetAnimation::canceledTouchHasNoVelocity()
{
    SteppedScene scene(standardScene());
    QVERIFY(scene.isValid());
    QObject *sheet = sheetOf(scene);
    const ReleaseVelocity *velocity = releaseVelocityOf(sheet);
    QVERIFY(velocity);
    call(scene, "openSheet");
    scene.step(0);
    scene.step(512);
    TimedPointer finger(scene.root()->window(), m_touch);
    finger.press(QPoint(150, 320));
    for (int i = 0; i < 6; ++i)
        finger.move(QPoint(10, 0), 10);
    scene.step(0);
    SKIP_IF_ACTIVATION_LOST(scene);
    QCOMPARE(sheet->property("sheetState").toInt(), 2); // Dragging
    QWindowSystemInterface::handleTouchCancelEvent<QWindowSystemInterface::SynchronousDelivery>(
            finger.window, finger.time + 5, m_touch);
    QCOMPARE(velocity->x(), 0.0);
    QCOMPARE(velocity->y(), 0.0);
    scene.step(0);
    scene.step(600);
    QCOMPARE(sheet->property("sheetState").toInt(), 1); // Expanded
}

// The site: the role Dialog, the headline as the name, a close button named "Close"
// (m3.material.io/components/side-sheets/accessibility, read 2026-12-19)
void tst_SideSheetAnimation::modalAccessible()
{
    SteppedScene scene(modalScene());
    QVERIFY(scene.isValid());
    QObject *sheet = sheetOf(scene);
    call(scene, "openSheet");
    scene.step(0);
    scene.step(SideSheetMotion::modalDuration);
    QQuickItem *popupItem = part(sheet, "background")->parentItem()->parentItem()->parentItem();
    QAccessibleInterface *dialog = QAccessible::queryAccessibleInterface(popupItem);
    QVERIFY(dialog);
    QCOMPARE(dialog->role(), QAccessible::Dialog);
    QCOMPARE(dialog->text(QAccessible::Name), QStringLiteral("Filters"));
    QAccessibleInterface *close =
            QAccessible::queryAccessibleInterface(part(sheet, "closeButtonItem"));
    QVERIFY(close);
    QCOMPARE(close->role(), QAccessible::Button);
    QCOMPARE(close->text(QAccessible::Name), QStringLiteral("Close"));
}

void tst_SideSheetAnimation::standardAccessible()
{
    SteppedScene scene(standardScene());
    QVERIFY(scene.isValid());
    QObject *sheet = sheetOf(scene);
    call(scene, "openSheet");
    scene.step(0);
    scene.step(512);
    QAccessibleInterface *surface =
            QAccessible::queryAccessibleInterface(part(sheet, "background")->parentItem());
    QVERIFY(surface);
    QCOMPARE(surface->role(), QAccessible::Dialog);
    QCOMPARE(surface->text(QAccessible::Name), QStringLiteral("Filters"));
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_SideSheetAnimation>(argc, argv);
}

#include "tst_sidesheetanimation.moc"
