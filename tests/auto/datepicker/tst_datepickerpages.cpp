// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include "datepicker/calendardates.h"
#include "datepicker/datepickerpages.h"
#include "motion/easings.h"
#include "reveal/flickablevelocity_p.h"

#include <QtGui/QPointingDevice>
#include <QtQuick/QQuickWindow>
#include <QtTest/QSignalSpy>
#include <QtGui/QWheelEvent>
#include <QtCore/QElapsedTimer>
#include <QtCore/QRegularExpression>

#include <cmath>

using Material3::CalendarDates;
using Material3::DatePickerPages;

// The months of a CalendarDatePicker on the test's own clock (ink/steppedscene.h): the 200 ms of an
// arrow (calendar_date_picker.dart:29, 829-840), what a finger does, and the fades of Material 3
// Expressive (compose material3: DatePicker.kt:763-787, 959-1019).
class tst_DatePickerPages : public QObject
{
    Q_OBJECT

private slots:
    void init();

    void arrow();
    void arrowTwice();
    void arrowMirrored();
    void swipe();
    void swipeMirrored();
    void shortStroke();
    void quickStroke();
    void swipeAtTheEnds();
    void swipeUnderAScroller();
    void arrowUnderAFinger();
    void fingerOnTheWay();
    void tapOnTheWay();
    void expressiveRest();
    void neighbours();
    void resized();
    void resizedOnTheWay();
    void rangeOnTheWay();
    void widthUnderAFinger();
    void rangeUnderAFinger();
    void wheel();
    void wheelOnTheWay();
    void wheelBackOnTheWay();
    void touchpad();
    void touchpadGoesOneMonth_data();
    void touchpadGoesOneMonth();
    void rangeUnderATouchpad();
    void touchpadUpAndDown();
    void resetFromTheHandlerByAnArrow();
    void resetFromTheHandlerByASwipe();
    void heldReturn_data();
    void heldReturn();
    void hidden();
    void inkOfAPress();
    void inkWhereNothingScrolls();
    void colors();
    void colorsExpressive();
    void colorsOfAYearExpressive();
};

static const int january = 2016 * 12;

void tst_DatePickerPages::init()
{
    QTest::failOnWarning(QRegularExpression(
            QStringLiteral("TypeError|ReferenceError|Binding loop|Unable to|activeFocusOnTab")));
}

static QByteArray pickerQml(const QByteArray &more = {})
{
    return "CalendarDatePicker { objectName: \"picker\"; width: 360; height: 388\n"
           "Theme.brightness: Theme.Light; landscape: false; locale: Qt.locale(\"en_US\")\n"
           "firstDate: new Date(2015, 10, 1); lastDate: new Date(2016, 11, 31)\n"
           "currentDate: new Date(2016, 0, 3); initialDate: new Date(2016, 0, 15)\n"
           "property int given: 0; onDateChanged: given++\n"
           "function darken() { Theme.brightness = Theme.Dark }\n"
           "property int told: 0; onDisplayedMonthChanged: told++\n"
           + more + " }";
}

static QPointingDevice *touchDevice()
{
    static QPointingDevice *device = QTest::createTouchDevice();
    return device;
}

static void frame(const SteppedScene &scene)
{
    QQuickWindow *window = scene.root()->window();
    QSignalSpy spy(window, &QQuickWindow::afterAnimating);
    window->update();
    QVERIFY(spy.wait(5000));
    QCoreApplication::processEvents();
}

struct Picker
{
    explicit Picker(const SteppedScene &scene)
        : scene(scene), item(scene.find(QStringLiteral("picker"))),
          pages(item->property("pagesItem").value<DatePickerPages *>()), dates(pages->dates())
    {
        frame(scene);
        frame(scene);
    }

    // Where a month lies, or something far away where there is none
    double x(int month) const
    {
        const QQuickItem *found = pages->monthItem(month);
        return found && found->isVisible() ? found->x() : 10000.0;
    }
    QQuickItem *button(const char *name) const
    {
        return item->property(name).value<QQuickItem *>();
    }
    QQuickItem *day(int month, int number) const
    {
        QQuickItem *found = nullptr;
        QQuickItem *of = pages->monthItem(month);
        if (!of)
            return nullptr;
        QMetaObject::invokeMethod(of, "dayItem",
                                  Q_RETURN_ARG(QQuickItem *, found),
                                  Q_ARG(int, CalendarDates::firstDayOf(month) + number - 1));
        return found;
    }
    QPoint middle(const QQuickItem *of) const
    {
        // one that is not there is a failure and no crash
        if (!of) {
            QTest::qFail("no such item in the picker", __FILE__, __LINE__);
            return {};
        }
        return of->mapToScene(QPointF(of->width() / 2, of->height() / 2)).toPoint();
    }
    void tap(const QQuickItem *of) const
    {
        QTest::mouseClick(scene.root()->window(), Qt::LeftButton, {}, middle(of));
        QCoreApplication::processEvents();
    }
    int told() const { return item->property("told").toInt(); }

    const SteppedScene &scene;
    QQuickItem *item;
    DatePickerPages *pages;
    CalendarDates *dates;
};

// A finger that goes in steps of 16 ms
struct Finger
{
    Finger(SteppedScene &scene, QPoint at) : scene(scene), window(scene.root()->window()), at(at)
    {
        QTest::touchEvent(window, touchDevice()).press(0, at, window);
        QCoreApplication::processEvents();
    }
    void go(QPoint by, int steps)
    {
        for (int i = 0; i < steps; ++i) {
            at += by;
            QTest::touchEvent(window, touchDevice()).move(0, at, window);
            frame(scene);
            scene.step(16);
        }
    }
    void lift() { QTest::touchEvent(window, touchDevice()).release(0, at, window); }

    SteppedScene &scene;
    QQuickWindow *window;
    QPoint at;
};

static void rest(SteppedScene &scene, const Picker &picker)
{
    for (int i = 0; i < 200 && picker.pages->isMoving(); ++i)
        scene.step(16);
    QVERIFY(!picker.pages->isMoving());
}

static double eased(double t)
{
    return Material3::Cubic { 0.25, 0.1, 0.25, 1.0 }.transform(t);
}

// The shown month changes in the middle of the way, once (flutter: widgets/page_view.dart)
void tst_DatePickerPages::arrow()
{
    SteppedScene scene(pickerQml());
    QVERIFY(scene.isValid());
    const Picker picker(scene);
    QCOMPARE(picker.x(january), 0.0);
    picker.tap(picker.button("nextButton"));
    scene.step(0);
    int before = 0;
    for (const int at : { 20, 50, 100, 150 }) {
        scene.step(at - before);
        before = at;
        const double way = 360 * eased(at / 200.0);
        QVERIFY2(std::abs(picker.x(january) + way) < 0.1,
                 qPrintable(QStringLiteral("%1: %2").arg(at).arg(picker.x(january))));
        QVERIFY(std::abs(picker.x(january + 1) - 360 + way) < 0.1);
        QCOMPARE(picker.dates->shownMonth(), way > 180 ? january + 1 : january);
    }
    scene.step(50);
    QCOMPARE(picker.x(january + 1), 0.0);
    QVERIFY(!picker.pages->isMoving());
    QCOMPARE(picker.x(january), 10000.0);
    QCOMPARE(picker.told(), 1);
}

// The next one after the page that is the nearest at that moment
void tst_DatePickerPages::arrowTwice()
{
    SteppedScene scene(pickerQml());
    QVERIFY(scene.isValid());
    const Picker picker(scene);
    picker.tap(picker.button("nextButton"));
    scene.step(0);
    scene.step(150);
    QCOMPARE(picker.dates->shownMonth(), january + 1);
    picker.tap(picker.button("nextButton"));
    rest(scene, picker);
    QCOMPARE(picker.dates->shownMonth(), january + 2);
    QCOMPARE(picker.x(january + 2), 0.0);
    QCOMPARE(picker.told(), 2);
    // back while it goes on
    picker.tap(picker.button("previousButton"));
    scene.step(0);
    scene.step(20);
    picker.tap(picker.button("previousButton"));
    rest(scene, picker);
    QCOMPARE(picker.dates->shownMonth(), january + 1);
}

void tst_DatePickerPages::arrowMirrored()
{
    SteppedScene scene(pickerQml("LayoutMirroring.enabled: true"));
    QVERIFY(scene.isValid());
    const Picker picker(scene);
    QCOMPARE(picker.x(january), 0.0);
    picker.tap(picker.button("nextButton"));
    scene.step(0);
    scene.step(100);
    QVERIFY(picker.x(january) > 200);
    QVERIFY(picker.x(january + 1) < 0);
    rest(scene, picker);
    QCOMPARE(picker.x(january + 1), 0.0);
}

void tst_DatePickerPages::swipe()
{
    SteppedScene scene(pickerQml());
    QVERIFY(scene.isValid());
    const Picker picker(scene);
    Finger finger(scene, picker.middle(picker.day(january, 15)));
    // more than half of the way, whatever the velocity is
    finger.go(QPoint(-20, 0), 12);
    SKIP_IF_ACTIVATION_LOST(scene);
    // Then the page goes with the finger, 20 for each move, as in the source. How much is lost
    // before that is Flickable's: a drag begins with the second move that is more than 10 away
    // (startDragDistance), and from its place on, so two of the twelve are lost here. The source
    // begins with the first that is more than 18 away, and would be at -220 (flutter:
    // gestures/events.dart:2552-2562, gestures/monodrag.dart:806-809).
    const double dragged = picker.x(january);
    QCOMPARE(dragged, -200.0);
    QVERIFY(std::abs(picker.x(january + 1) - dragged - 360) < 0.02);
    finger.lift();
    rest(scene, picker);
    QCOMPARE(picker.x(january + 1), 0.0);
    QCOMPARE(picker.told(), 1);
    // the day below the finger was not tapped
    QCOMPARE(picker.item->property("given").toInt(), 0);
}

void tst_DatePickerPages::swipeMirrored()
{
    SteppedScene scene(pickerQml("LayoutMirroring.enabled: true"));
    QVERIFY(scene.isValid());
    const Picker picker(scene);
    Finger finger(scene, picker.middle(picker.day(january, 15)));
    finger.go(QPoint(20, 0), 12);
    finger.lift();
    SKIP_IF_ACTIVATION_LOST(scene);
    rest(scene, picker);
    QCOMPARE(picker.dates->shownMonth(), january + 1);
    QCOMPARE(picker.x(january + 1), 0.0);
}

// Too short and too slow: back to where it was
void tst_DatePickerPages::shortStroke()
{
    SteppedScene scene(pickerQml());
    QVERIFY(scene.isValid());
    const Picker picker(scene);
    Finger finger(scene, picker.middle(picker.day(january, 15)));
    finger.go(QPoint(-10, 0), 8);
    // The finger stands: it has stopped, and the Flickable keeps its last velocity
    // (reveal/flickablevelocity_p.h)
    QElapsedTimer stands;
    stands.start();
    QTest::qWait(4 * int(Material3::FlickableVelocity::stoppedTime));
    QVERIFY(picker.x(january) < -20);
    const double kept = picker.pages->view()->property("horizontalVelocity").toReal();
    const QByteArray said = QStringLiteral("stood for %1 ms, the Flickable says %2 px/s, month %3")
                                    .arg(stands.elapsed()).arg(kept).arg(picker.x(january))
                                    .toUtf8();
    qInfo("%s", said.constData());
    finger.lift();
    SKIP_IF_ACTIVATION_LOST(scene);
    rest(scene, picker);
    QVERIFY2(picker.dates->shownMonth() == january, said.constData());
    QCOMPARE(picker.x(january), 0.0);
    QCOMPARE(picker.told(), 0);
}

// A stroke of eight moves of 12, one for each step of 16 ms: too short for the next month, but the
// velocity turns it. This says nothing of a stroke of fewer moves.
void tst_DatePickerPages::quickStroke()
{
    // The clock is a real one: a stroke that a busy machine made slower is made again
    for (int attempt = 0; attempt < 20; ++attempt) {
        SteppedScene scene(pickerQml());
        QVERIFY(scene.isValid());
        const Picker picker(scene);
        Finger finger(scene, picker.middle(picker.day(january, 15)));
        finger.go(QPoint(-12, 0), 8);
        QElapsedTimer stands;
        stands.start();
        finger.lift();
        const qint64 stood = stands.elapsed();
        SKIP_IF_ACTIVATION_LOST(scene);
        QVERIFY(picker.x(january) > -150);
        // well inside, since the last step of the scene lies between the move and this clock
        if (stood > Material3::FlickableVelocity::stoppedTime / 4)
            continue;
        rest(scene, picker);
        QCOMPARE(picker.dates->shownMonth(), january + 1);
        QCOMPARE(picker.x(january + 1), 0.0);
        return;
    }
    QFAIL("no stroke was quick enough in 20 attempts");
}

void tst_DatePickerPages::swipeAtTheEnds()
{
    SteppedScene scene(pickerQml("Theme.platform: Theme.Android\n"
                                 "Component.onCompleted: firstDate = new Date(2016, 0, 1)"));
    QVERIFY(scene.isValid());
    const Picker picker(scene);
    Finger finger(scene, picker.middle(picker.day(january, 12)));
    finger.go(QPoint(20, 0), 8);
    QCOMPARE(picker.x(january), 0.0);
    finger.lift();
    rest(scene, picker);
    QCOMPARE(picker.dates->shownMonth(), january);
}

// Sideways it is the picker's, up and down the scroller's around it
void tst_DatePickerPages::swipeUnderAScroller()
{
    SteppedScene scene("Flickable { width: 360; height: 400; contentHeight: 1000\n"
                       + pickerQml() + " }");
    QVERIFY(scene.isValid());
    const Picker picker(scene);
    {
        Finger finger(scene, picker.middle(picker.day(january, 15)));
        finger.go(QPoint(0, -10), 12);
        SKIP_IF_ACTIVATION_LOST(scene);
        QVERIFY(scene.root()->property("contentY").toReal() > 50);
        QCOMPARE(picker.x(january), 0.0);
        finger.lift();
        scene.step(3000);
    }
    scene.root()->setProperty("contentY", 0);
    frame(scene);
    Finger finger(scene, picker.middle(picker.day(january, 15)));
    finger.go(QPoint(-20, 1), 12);
    QCOMPARE(scene.root()->property("contentY").toReal(), 0.0);
    QVERIFY(picker.x(january) < -100);
    finger.lift();
    rest(scene, picker);
    QCOMPARE(picker.dates->shownMonth(), january + 1);
}

// The arrow takes the months from the finger
void tst_DatePickerPages::arrowUnderAFinger()
{
    SteppedScene scene(pickerQml());
    QVERIFY(scene.isValid());
    const Picker picker(scene);
    Finger finger(scene, picker.middle(picker.day(january, 15)));
    finger.go(QPoint(-10, 0), 10);
    SKIP_IF_ACTIVATION_LOST(scene);
    const double before = picker.x(january);
    QVERIFY(before < -20);
    picker.pages->turn(1);
    QCOMPARE(picker.x(january), before);
    scene.step(0);
    scene.step(100);
    const double way = picker.x(january);
    QVERIFY(way < before);
    // the finger has no say any more
    finger.go(QPoint(10, 0), 1);
    QVERIFY(picker.x(january) <= way);
    finger.lift();
    rest(scene, picker);
    QCOMPARE(picker.dates->shownMonth(), january + 1);
    QCOMPARE(picker.x(january + 1), 0.0);
    QCOMPARE(picker.told(), 1);
}

// A finger holds what moves by itself, and it comes to rest when that lifts
void tst_DatePickerPages::fingerOnTheWay()
{
    SteppedScene scene(pickerQml());
    QVERIFY(scene.isValid());
    const Picker picker(scene);
    picker.tap(picker.button("nextButton"));
    scene.step(0);
    scene.step(50);
    const double at = picker.x(january);
    QVERIFY(at < 0 && at > -360);
    Finger finger(scene, QPoint(180, 200));
    scene.step(100);
    SKIP_IF_ACTIVATION_LOST(scene);
    QCOMPARE(picker.x(january), at);
    QVERIFY(picker.pages->isMoving());
    finger.lift();
    rest(scene, picker);
    QVERIFY(picker.x(january) == 0.0 || picker.x(january + 1) == 0.0);
    QCOMPARE(picker.item->property("given").toInt(), 0);
}

// No day hears a press while they move
void tst_DatePickerPages::tapOnTheWay()
{
    SteppedScene scene(pickerQml());
    QVERIFY(scene.isValid());
    const Picker picker(scene);
    picker.tap(picker.button("nextButton"));
    scene.step(0);
    scene.step(180);
    QTest::mouseClick(scene.root()->window(), Qt::LeftButton, {}, QPoint(180, 200));
    QCOMPARE(picker.item->property("given").toInt(), 0);
    rest(scene, picker);
    QTest::mouseClick(scene.root()->window(), Qt::LeftButton, {}, QPoint(180, 200));
    QCOMPARE(picker.item->property("given").toInt(), 1);
}

// The default effects spring: critically damped, 1600 with the standard scheme, so the rest of the
// way is x0 (1 + 40 t) exp(-40 t) from a rest
void tst_DatePickerPages::expressiveRest()
{
    SteppedScene scene(pickerQml("Theme.styleVariant: Theme.Material3Expressive"));
    QVERIFY(scene.isValid());
    const Picker picker(scene);
    Finger finger(scene, picker.middle(picker.day(january, 15)));
    finger.go(QPoint(-10, 0), 8);
    QTest::qWait(4 * int(Material3::FlickableVelocity::stoppedTime));
    finger.lift();
    SKIP_IF_ACTIVATION_LOST(scene);
    scene.step(0);
    const double from = picker.x(january);
    QVERIFY(from < -20);
    scene.step(50);
    const double t = 0.05;
    const double expected = from * (1 + 40 * t) * std::exp(-40 * t);
    QVERIFY2(std::abs(picker.x(january) - expected) < 1.0,
             qPrintable(QStringLiteral("%1, not %2").arg(picker.x(january)).arg(expected)));
    rest(scene, picker);
    QCOMPARE(picker.x(january), 0.0);
}

// The months beside the shown one are made while nothing moves, never more than three at rest
void tst_DatePickerPages::neighbours()
{
    SteppedScene scene(pickerQml());
    QVERIFY(scene.isValid());
    const Picker picker(scene);
    QCOMPARE(picker.pages->monthItemCount(), 1);
    QTRY_COMPARE(picker.pages->monthItemCount(), 3);
    QVERIFY(picker.pages->monthItem(january + 1));
    QVERIFY(!picker.pages->monthItem(january + 1)->isVisible());
    for (int i = 0; i < 6; ++i) {
        picker.pages->turn(1);
        rest(scene, picker);
        QVERIFY(picker.pages->monthItemCount() <= 3);
    }
    QCOMPARE(picker.dates->shownMonth(), january + 6);
}

void tst_DatePickerPages::resized()
{
    SteppedScene scene(pickerQml());
    QVERIFY(scene.isValid());
    const Picker picker(scene);
    picker.pages->turn(3); // in one way, which passes the months between
    rest(scene, picker);
    for (const double width : { 300.0, 411.4, 360.0 }) {
        picker.item->setWidth(width);
        frame(scene);
        QCOMPARE(picker.dates->shownMonth(), january + 3);
        QCOMPARE(picker.x(january + 3), 0.0);
        QCOMPARE(picker.pages->monthItem(january + 3)->width(), width);
    }
    QCOMPARE(picker.told(), 3);
}

// The turn arrives, also when the picker gets another width or range meanwhile
void tst_DatePickerPages::resizedOnTheWay()
{
    SteppedScene scene(pickerQml());
    QVERIFY(scene.isValid());
    const Picker picker(scene);
    picker.tap(picker.button("nextButton"));
    scene.step(0);
    scene.step(30);
    picker.item->setWidth(320);
    frame(scene);
    rest(scene, picker);
    QCOMPARE(picker.dates->shownMonth(), january + 1);
    QCOMPARE(picker.x(january + 1), 0.0);
    QCOMPARE(picker.told(), 1);
}

void tst_DatePickerPages::rangeOnTheWay()
{
    SteppedScene scene(pickerQml());
    QVERIFY(scene.isValid());
    const Picker picker(scene);
    picker.tap(picker.button("nextButton"));
    scene.step(0);
    scene.step(30);
    picker.item->setProperty("firstDate", QDateTime(QDate(2015, 5, 1), QTime(0, 0)));
    frame(scene);
    rest(scene, picker);
    QCOMPARE(picker.dates->shownMonth(), january + 1);
    QCOMPARE(picker.x(january + 1), 0.0);
    QCOMPARE(picker.told(), 1);
}

// The place of a finger is another month then: it loses them, and the shown one stays
void tst_DatePickerPages::widthUnderAFinger()
{
    SteppedScene scene(pickerQml());
    QVERIFY(scene.isValid());
    const Picker picker(scene);
    picker.pages->turn(5);
    rest(scene, picker);
    const int told = picker.told();
    Finger finger(scene, QPoint(250, 200));
    finger.go(QPoint(-10, 0), 8);
    SKIP_IF_ACTIVATION_LOST(scene);
    QVERIFY(picker.x(january + 5) < -20);
    picker.item->setWidth(300);
    finger.go(QPoint(-2, 0), 3);
    QCOMPARE(picker.dates->shownMonth(), january + 5);
    finger.lift();
    rest(scene, picker);
    QCOMPARE(picker.dates->shownMonth(), january + 5);
    QCOMPARE(picker.x(january + 5), 0.0);
    QCOMPARE(picker.told(), told);
}

void tst_DatePickerPages::rangeUnderAFinger()
{
    SteppedScene scene(pickerQml());
    QVERIFY(scene.isValid());
    const Picker picker(scene);
    Finger finger(scene, picker.middle(picker.day(january, 15)));
    finger.go(QPoint(-10, 0), 8);
    SKIP_IF_ACTIVATION_LOST(scene);
    QVERIFY(picker.x(january) < -20);
    picker.item->setProperty("firstDate", QDateTime(QDate(2015, 9, 1), QTime(0, 0)));
    finger.go(QPoint(-2, 0), 3);
    QCOMPARE(picker.dates->shownMonth(), january);
    finger.lift();
    rest(scene, picker);
    QCOMPARE(picker.dates->shownMonth(), january);
    QCOMPARE(picker.x(january), 0.0);
    QCOMPARE(picker.told(), 0);
}

// An event of a wheel, or of a touchpad with a phase, in the middle of the days
static void roll(const SteppedScene &scene, QPoint pixels, Qt::ScrollPhase phase, quint64 time,
                 QPoint angle = {})
{
    static const QPointingDevice pad(QStringLiteral("test touchpad"), 4712,
                                     QInputDevice::DeviceType::TouchPad,
                                     QPointingDevice::PointerType::Finger,
                                     QInputDevice::Capability::Position
                                             | QInputDevice::Capability::PixelScroll,
                                     2, 1);
    QQuickWindow *window = scene.root()->window();
    const QPointF at(180, 200);
    QWheelEvent event(at, window->mapToGlobal(at), pixels, angle.isNull() ? pixels * 2 : angle,
                      Qt::NoButton, Qt::NoModifier, phase, false,
                      phase == Qt::NoScrollPhase ? Qt::MouseEventNotSynthesized
                                                 : Qt::MouseEventSynthesizedBySystem,
                      phase == Qt::NoScrollPhase ? QPointingDevice::primaryPointingDevice() : &pad);
    event.setTimestamp(time);
    event.ignore();
    QCoreApplication::sendEvent(window, &event);
    QCoreApplication::processEvents();
}

static void wheelStep(const SteppedScene &scene, quint64 time, int by = -120)
{
    roll(scene, {}, Qt::NoScrollPhase, time, QPoint(by, 0));
}

// A step of a wheel is no turn: the pages come to rest on a whole one
void tst_DatePickerPages::wheel()
{
    SteppedScene scene(pickerQml());
    QVERIFY(scene.isValid());
    const Picker picker(scene);
    wheelStep(scene, 1000);
    wheelStep(scene, 1010);
    rest(scene, picker);
    QCOMPARE(picker.x(picker.dates->shownMonth()), 0.0);
}

// It takes them on their way, and they come to rest all the same
void tst_DatePickerPages::wheelOnTheWay()
{
    SteppedScene scene(pickerQml());
    QVERIFY(scene.isValid());
    const Picker picker(scene);
    picker.tap(picker.button("nextButton"));
    scene.step(0);
    scene.step(100);
    wheelStep(scene, 1000);
    wheelStep(scene, 1010);
    rest(scene, picker);
    QCOMPARE(picker.x(picker.dates->shownMonth()), 0.0);
    // and a day hears a tap again
    QTest::mouseClick(scene.root()->window(), Qt::LeftButton, {}, QPoint(180, 200));
    QCOMPARE(picker.item->property("given").toInt(), 1);
}

// Back, before they are half of the way: the month that was shown is the nearest one again, and no
// goal of before keeps the days from hearing a tap
void tst_DatePickerPages::wheelBackOnTheWay()
{
    SteppedScene scene(pickerQml());
    QVERIFY(scene.isValid());
    const Picker picker(scene);
    picker.tap(picker.button("nextButton"));
    scene.step(0);
    scene.step(30);
    wheelStep(scene, 1000, 120);
    wheelStep(scene, 1010, 120);
    rest(scene, picker);
    QCOMPARE(picker.dates->shownMonth(), january);
    QCOMPARE(picker.x(january), 0.0);
    QVERIFY(!picker.pages->isMoving());
    QTest::mouseClick(scene.root()->window(), Qt::LeftButton, {}, QPoint(180, 200));
    QCOMPARE(picker.item->property("given").toInt(), 1);
}

// Two fingers go 10 px every 10 ms, which is 1000 px a second
static quint64 pan(const SteppedScene &scene, QPoint by, int steps, quint64 time = 1000)
{
    roll(scene, {}, Qt::ScrollBegin, time);
    for (int i = 0; i < steps; ++i) {
        time += 10;
        roll(scene, by, Qt::ScrollUpdate, time);
    }
    return time;
}

// Short and quick turns the month, short and still does not
void tst_DatePickerPages::touchpad()
{
    SteppedScene scene(pickerQml());
    QVERIFY(scene.isValid());
    const Picker picker(scene);
    quint64 time = pan(scene, QPoint(-10, 0), 8);
    QVERIFY(picker.x(january) < -40);
    roll(scene, {}, Qt::ScrollEnd, time + 10);
    rest(scene, picker);
    QCOMPARE(picker.dates->shownMonth(), january + 1);
    QCOMPARE(picker.x(january + 1), 0.0);
    time = pan(scene, QPoint(-10, 0), 8, time + 1000);
    roll(scene, {}, Qt::ScrollEnd, time + 200);
    rest(scene, picker);
    QCOMPARE(picker.dates->shownMonth(), january + 1);
    QCOMPARE(picker.x(january + 1), 0.0);
}

void tst_DatePickerPages::touchpadGoesOneMonth_data()
{
    QTest::addColumn<bool>("endFirst");
    // the two orders of Qt (gesture/touchpadpan.h)
    QTest::newRow("the momentum in the scroll") << false;
    QTest::newRow("the momentum after its end") << true;
}

// The momentum of the system would go over three months
void tst_DatePickerPages::touchpadGoesOneMonth()
{
    QFETCH(bool, endFirst);
    SteppedScene scene(pickerQml());
    QVERIFY(scene.isValid());
    const Picker picker(scene);
    quint64 time = pan(scene, QPoint(-10, 0), 10);
    if (endFirst) {
        roll(scene, {}, Qt::ScrollEnd, time += 10);
        roll(scene, QPoint(-40, 0), Qt::ScrollBegin, time += 10);
    } else {
        roll(scene, QPoint(-40, 0), Qt::ScrollUpdate, time += 10);
    }
    for (int i = 0; i < 30; ++i) {
        roll(scene, QPoint(-40, 0), Qt::ScrollMomentum, time += 10);
        scene.step(10);
    }
    roll(scene, {}, Qt::ScrollEnd, time += 10);
    rest(scene, picker);
    QCOMPARE(picker.dates->shownMonth(), january + 1);
    QCOMPARE(picker.x(january + 1), 0.0);
    QCOMPARE(picker.told(), 1);
    // the next swipe is its own
    time = pan(scene, QPoint(10, 0), 8, time + 1000);
    roll(scene, {}, Qt::ScrollEnd, time + 10);
    rest(scene, picker);
    QCOMPARE(picker.dates->shownMonth(), january);
}

// Another range takes the pages from the fingers on a touchpad too, and from their momentum
void tst_DatePickerPages::rangeUnderATouchpad()
{
    SteppedScene scene(pickerQml());
    QVERIFY(scene.isValid());
    const Picker picker(scene);
    quint64 time = pan(scene, QPoint(-10, 0), 8);
    QVERIFY(picker.x(january) < -40);
    picker.item->setProperty("firstDate", QDateTime(QDate(2015, 9, 1), QTime(0, 0)));
    frame(scene);
    QCOMPARE(picker.x(january), 0.0);
    for (int i = 0; i < 20; ++i)
        roll(scene, QPoint(-10, 0), Qt::ScrollUpdate, time += 10);
    QCOMPARE(picker.x(january), 0.0);
    for (int i = 0; i < 10; ++i)
        roll(scene, QPoint(-40, 0), Qt::ScrollMomentum, time += 10);
    roll(scene, {}, Qt::ScrollEnd, time += 10);
    rest(scene, picker);
    QCOMPARE(picker.dates->shownMonth(), january);
    QCOMPARE(picker.x(january), 0.0);
    QCOMPARE(picker.told(), 0);
    // the next swipe is its own
    time = pan(scene, QPoint(-10, 0), 8, time + 1000);
    roll(scene, {}, Qt::ScrollEnd, time + 10);
    rest(scene, picker);
    QCOMPARE(picker.dates->shownMonth(), january + 1);
}

// Up and down belongs to the page around, with its momentum
void tst_DatePickerPages::touchpadUpAndDown()
{
    SteppedScene scene("Flickable { width: 360; height: 400; contentHeight: 3000\n"
                       + pickerQml() + " }");
    QVERIFY(scene.isValid());
    const Picker picker(scene);
    quint64 time = pan(scene, QPoint(0, -5), 10);
    const double fingers = scene.root()->property("contentY").toReal();
    QVERIFY(fingers > 20);
    QCOMPARE(picker.x(january), 0.0);
    for (int i = 0; i < 3; ++i)
        roll(scene, QPoint(0, -5), Qt::ScrollMomentum, time += 10);
    QVERIFY(scene.root()->property("contentY").toReal() > fingers);
    roll(scene, {}, Qt::ScrollEnd, time += 10);
    QCOMPARE(picker.dates->shownMonth(), january);
}

// The app shows another month when it hears of one: title and pages have the same
static const char *const resetsOnce = "property bool once: false\n"
                                      "onToldChanged: if (!once) { once = true; reset() }";

void tst_DatePickerPages::resetFromTheHandlerByAnArrow()
{
    SteppedScene scene(pickerQml(resetsOnce));
    QVERIFY(scene.isValid());
    const Picker picker(scene);
    picker.tap(picker.button("nextButton"));
    scene.step(0);
    rest(scene, picker);
    frame(scene);
    QCOMPARE(picker.dates->shownMonth(), january);
    QCOMPARE(picker.x(january), 0.0);
}

void tst_DatePickerPages::resetFromTheHandlerByASwipe()
{
    SteppedScene scene(pickerQml(resetsOnce));
    QVERIFY(scene.isValid());
    const Picker picker(scene);
    Finger finger(scene, picker.middle(picker.day(january, 15)));
    finger.go(QPoint(-20, 0), 12);
    SKIP_IF_ACTIVATION_LOST(scene);
    QCOMPARE(picker.dates->shownMonth(), january);
    QCOMPARE(picker.x(january), 0.0);
    finger.lift();
    rest(scene, picker);
    QCOMPARE(picker.dates->shownMonth(), january);
    QCOMPARE(picker.x(january), 0.0);
    // Nothing drags the Flickable any more, and the next month comes on its way
    QVERIFY(!picker.pages->view()->property("dragging").toBool());
    picker.pages->turn(1);
    scene.step(0);
    scene.step(50);
    QVERIFY(picker.x(january) < 0 && picker.x(january) > -360);
}

static QQuickItem *yearIn(QQuickItem *item, int year)
{
    if (item->inherits("QQuickAbstractButton") && item->property("year").toInt() == year)
        return item;
    const auto children = item->childItems();
    for (QQuickItem *child : children) {
        if (QQuickItem *found = yearIn(child, year))
            return found;
    }
    return nullptr;
}

void tst_DatePickerPages::heldReturn_data()
{
    QTest::addColumn<int>("key");
    QTest::newRow("Return") << int(Qt::Key_Return);
    QTest::newRow("Enter") << int(Qt::Key_Enter);
}

// A key that is held is one tap on a day, on the title and on a year, and its repeats go nowhere
void tst_DatePickerPages::heldReturn()
{
    QFETCH(int, key);
    SteppedScene scene("Item { width: 360; height: 400; property int keys: 0\n"
                       "Keys.onReturnPressed: keys++; Keys.onEnterPressed: keys++\n"
                       + pickerQml() + " }");
    QVERIFY(scene.isValid());
    const Picker picker(scene);
    const auto hold = [&](QQuickItem *on) {
        on->forceActiveFocus(Qt::TabFocusReason);
        QKeyEvent press(QEvent::KeyPress, key, Qt::NoModifier, QStringLiteral("\r"));
        QCoreApplication::sendEvent(scene.root()->window(), &press);
        for (int i = 0; i < 3; ++i) {
            QKeyEvent again(QEvent::KeyPress, key, Qt::NoModifier, QStringLiteral("\r"), true);
            QCoreApplication::sendEvent(scene.root()->window(), &again);
        }
        QKeyEvent release(QEvent::KeyRelease, key, Qt::NoModifier, QStringLiteral("\r"));
        QCoreApplication::sendEvent(scene.root()->window(), &release);
    };
    hold(picker.day(january, 12));
    QCOMPARE(picker.item->property("given").toInt(), 1);
    hold(picker.button("modeButton"));
    QCOMPARE(picker.dates->mode(), int(CalendarDates::Year));
    frame(scene);
    QQuickItem *year = yearIn(picker.button("yearPicker"), 2015);
    QVERIFY(year);
    hold(year);
    // the day is not in the range then: the 12th of January becomes one of November
    QCOMPARE(picker.dates->mode(), int(CalendarDates::Day));
    QCOMPARE(picker.item->property("given").toInt(), 2);
    QCOMPARE(scene.root()->property("keys").toInt(), 0);
}

// Nothing waits for a clock where nobody sees it
void tst_DatePickerPages::hidden()
{
    SteppedScene scene("Item { width: 360; height: 400\n" + pickerQml("visible: false") + " }");
    QVERIFY(scene.isValid());
    const Picker picker(scene);
    QCOMPARE(picker.pages->monthItemCount(), 0);
    picker.pages->turn(1);
    QCOMPARE(picker.dates->shownMonth(), january + 1);
    picker.item->setVisible(true);
    frame(scene);
    QCOMPARE(picker.x(january + 1), 0.0);
    QCOMPARE(picker.pages->monthItemCount(), 1);
}

// Whether the ink of a day shows a press
static bool inkPressed(const QQuickItem *day)
{
    const auto *cell = day->property("background").value<QQuickItem *>();
    const auto *ink = cell->property("ink").value<QQuickItem *>();
    return ink && ink->property("pressLayer").value<QQuickItem *>()->property("pressed").toBool();
}

// That of a finger begins after 100 ms, since the pages may want it (flutter:
// gestures/tap.dart:212, 343-345); that of a mouse and of the keyboard at once
void tst_DatePickerPages::inkOfAPress()
{
    SteppedScene scene(pickerQml());
    QVERIFY(scene.isValid());
    const Picker picker(scene);
    // once with an ink that is made for it, once with one that is there
    for (int i = 0; i < 2; ++i) {
        QQuickItem *day = picker.day(january, 20);
        Finger finger(scene, picker.middle(day));
        QVERIFY(day->property("down").toBool());
        scene.step(0);
        scene.step(90);
        QVERIFY(!inkPressed(day));
        scene.step(20);
        QVERIFY(inkPressed(day));
        finger.lift();
        QVERIFY(!inkPressed(day));
    }
    QQuickItem *day = picker.day(january, 21);
    day->forceActiveFocus(Qt::TabFocusReason);
    QTest::keyPress(scene.root()->window(), Qt::Key_Space);
    QVERIFY(inkPressed(day));
    QTest::keyRelease(scene.root()->window(), Qt::Key_Space);
    QVERIFY(!inkPressed(day));
    day = picker.day(january, 22);
    QTest::mousePress(scene.root()->window(), Qt::LeftButton, {}, picker.middle(day));
    QVERIFY(inkPressed(day));
    QTest::mouseRelease(scene.root()->window(), Qt::LeftButton, {}, picker.middle(day));
    QVERIFY(!inkPressed(day));
}

// One month has no other to go to: nothing competes for the finger, and its ink begins at once
// (flutter: widgets/scroll_physics.dart:218-227). A page around that scrolls does.
void tst_DatePickerPages::inkWhereNothingScrolls()
{
    const QByteArray month = pickerQml("Component.onCompleted: { firstDate = new Date(2016, 0, 2);"
                                       " lastDate = new Date(2016, 0, 27) }");
    for (const int contentHeight : { 0, 400, 1000 }) {
        const QByteArray page = "Flickable { width: 360; height: 400; contentHeight: "
                + QByteArray::number(contentHeight) + "\n" + month + " }";
        SteppedScene scene(contentHeight ? page : month);
        QVERIFY(scene.isValid());
        const Picker picker(scene);
        QQuickItem *day = picker.day(january, 20);
        Finger finger(scene, picker.middle(day));
        QVERIFY(day->property("down").toBool());
        scene.step(0);
        QCOMPARE(inkPressed(day), contentHeight != 1000);
        scene.step(110);
        QVERIFY(inkPressed(day));
        finger.lift();
        QVERIFY(!inkPressed(day));
    }
}

static QColor fillOf(const QQuickItem *day)
{
    return day->property("circleItem").value<QQuickItem *>()->property("color").value<QColor>();
}

void tst_DatePickerPages::colors()
{
    SteppedScene scene(pickerQml());
    QVERIFY(scene.isValid());
    const Picker picker(scene);
    QQuickItem *day = picker.day(january, 20);
    QTest::mouseClick(scene.root()->window(), Qt::LeftButton, {}, picker.middle(day));
    QCOMPARE(fillOf(day).alpha(), 255);
    QCOMPARE(fillOf(picker.day(january, 15)).alpha(), 0);
}

static QColor numberOf(const QQuickItem *day)
{
    return day->property("numberItem").value<QQuickItem *>()->property("color").value<QColor>();
}

static bool isMixed(const QColor &color, const QColor &from, const QColor &to, double share)
{
    const auto close = [share](float now, float a, float b) {
        return std::abs(now - (a + (b - a) * share)) < 0.04;
    };
    return close(color.redF(), from.redF(), to.redF())
            && close(color.greenF(), from.greenF(), to.greenF())
            && close(color.blueF(), from.blueF(), to.blueF());
}

// The circle and the number of a day (DatePicker.kt:959-986, 996-1016)
void tst_DatePickerPages::colorsExpressive()
{
    SteppedScene scene(pickerQml("Theme.styleVariant: Theme.Material3Expressive"));
    QVERIFY(scene.isValid());
    const Picker picker(scene);
    QQuickItem *day = picker.day(january, 20);
    QQuickItem *before = picker.day(january, 15);
    QTest::mouseClick(scene.root()->window(), Qt::LeftButton, {}, picker.middle(day));
    QCOMPARE(fillOf(day).alpha(), 0);
    const QColor plain = numberOf(day);
    const QColor chosen = numberOf(before);
    QVERIFY(std::abs(plain.redF() - chosen.redF()) > 0.5);
    frame(scene);
    scene.step(0);
    scene.step(50);
    const double share = 1 - 3 * std::exp(-2.0);
    QVERIFY2(std::abs(fillOf(day).alphaF() - share) < 0.03,
             qPrintable(QString::number(fillOf(day).alphaF())));
    QVERIFY(std::abs(fillOf(before).alphaF() - 1 + share) < 0.03);
    QVERIFY2(isMixed(numberOf(day), plain, chosen, share), qPrintable(numberOf(day).name()));
    QVERIFY2(isMixed(numberOf(before), chosen, plain, share), qPrintable(numberOf(before).name()));
    scene.step(2000);
    QCOMPARE(numberOf(day), chosen);
    QCOMPARE(fillOf(day).alpha(), 255);
    QCOMPARE(fillOf(before).alpha(), 0);
    // the theme's own change is no way
    const QColor light = fillOf(day);
    QVERIFY(QMetaObject::invokeMethod(picker.item, "darken"));
    frame(scene);
    QVERIFY(fillOf(day) != light);
    QCOMPARE(fillOf(day).alpha(), 255);
    const QColor dark = fillOf(day);
    scene.step(2000);
    QCOMPARE(fillOf(day), dark);
}

// The shape and the text of a year (DatePicker.kt:1026-1045, 1054-1066)
void tst_DatePickerPages::colorsOfAYearExpressive()
{
    SteppedScene scene("YearPicker { width: 328; height: 336; Theme.brightness: Theme.Light\n"
                       "Theme.styleVariant: Theme.Material3Expressive\n"
                       "locale: Qt.locale(\"en_US\")\n"
                       "firstDate: new Date(2010, 0, 1); lastDate: new Date(2030, 11, 31)\n"
                       "currentDate: new Date(2012, 0, 3); selectedDate: new Date(2016, 0, 15) }");
    QVERIFY(scene.isValid());
    frame(scene);
    QQuickItem *before = yearIn(scene.root(), 2016);
    QQuickItem *year = yearIn(scene.root(), 2017);
    QVERIFY(before && year);
    const auto color = [](const QQuickItem *of, const char *part) {
        return of->property(part).value<QQuickItem *>()->property("color").value<QColor>();
    };
    const QColor plain = color(year, "yearItem");
    const QColor chosen = color(before, "yearItem");
    QCOMPARE(color(year, "shapeItem").alpha(), 0);
    scene.root()->setProperty("selectedDate", QDateTime(QDate(2017, 1, 15), QTime(0, 0)));
    frame(scene);
    scene.step(0);
    scene.step(50);
    const double share = 1 - 3 * std::exp(-2.0);
    const double shown = color(year, "shapeItem").alphaF();
    QVERIFY2(std::abs(shown - share) < 0.03, qPrintable(QString::number(shown)));
    QVERIFY(std::abs(color(before, "shapeItem").alphaF() - 1 + share) < 0.03);
    QVERIFY(isMixed(color(year, "yearItem"), plain, chosen, share));
    QVERIFY(isMixed(color(before, "yearItem"), chosen, plain, share));
    scene.step(2000);
    QCOMPARE(color(year, "shapeItem").alpha(), 255);
    QCOMPARE(color(before, "shapeItem").alpha(), 0);
    QCOMPARE(color(year, "yearItem"), chosen);
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_DatePickerPages>(argc, argv);
}

#include "tst_datepickerpages.moc"
