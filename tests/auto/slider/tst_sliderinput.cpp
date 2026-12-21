// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include "textfield/composedtext.h"

#include <QtQuick/QQuickWindow>
#include <QtGui/QAccessible>
#include <QtGui/QFont>
#include <QtGui/QInputMethodEvent>
#include <QtGui/QPointingDevice>
#include <QtGui/QStyleHints>
#include <QtTest/QSignalSpy>
#include <QtCore/QLoggingCategory>

#include <cmath>
#include <utility>

// The Slider under a mouse, a finger, the keyboard and an assistive technology, on the
// test's own clock, and what it costs an app to change its value. What is drawn at a moment
// is tested as numbers in tst_slidermotion.cpp.
//
// Every slider here is 248 wide and begins at x = 100: its thumb goes from 124 to 324, so a
// value of 0 to 100 has 2 pixels for each.
//
// The source: slider.dart:1653-1774 for what happens, and the recognizers of the framework
// for when: gestures/tap.dart:212, 343 (100 ms), gestures/events.dart:2552-2562 (18 pixels
// with a finger), gestures/monodrag.dart:805-808 (the way up to there does not count).
class tst_SliderInput : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();

    void fingerTap();
    void fingerTapCountsWhereItBegan();
    void fingerHeld();
    void fingerHeldThenDragged();
    void fingerDragged();
    void fingerUpOrDown();
    void fingerHeldThenUpOrDown();
    void mouse();
    void dragBeyondTheEnds();
    void rightToLeft_data();
    void rightToLeft();
    void secondFinger();
    void mouseDuringAFinger();
    void keyDuringADrag();

    void listTakesAQuickFinger_data();
    void listTakesAQuickFinger();
    void listTakesAHeldFinger_data();
    void listTakesAHeldFinger();
    void sliderKeepsASidewaysDrag_data();
    void sliderKeepsASidewaysDrag();
    void diagonal_data();
    void diagonal();

    void takenAwayDuringADrag_data();
    void takenAwayDuringADrag();
    void mouseTakenAwayDuringADrag();
    void takenAwayBeforeAnything_data();
    void takenAwayBeforeAnything();
    void destroyedInAHandler_data();
    void destroyedInAHandler();

    void liveIsFalse();
    void valueSetDuringADrag();
    void valueSetBeforeTheDragIsTakenAway();
    void appRefuses_data();
    void appRefuses();
    void positionAgreesAfterTheEnd_data();
    void positionAgreesAfterTheEnd();
    void bindingOfValueStays();
    void appBindsValueWhileNotPressed_data();
    void appBindsValueWhileNotPressed();
    void emptyChild();

    void keys_data();
    void keys();
    void keysAtTheEnd();
    void wheel();
    void assistiveTechnology_data();
    void assistiveTechnology();
    void accessibleName();

    void focus();
    void pressLeavesTheFocus_data();
    void pressLeavesTheFocus();
    void tabReachesIt();
    void composedWord_data();
    void composedWord();
    void composedWordStaysWhenTheListTakesThePress();
    void hover();
    void disabled();
    void settle();
    void valueIndicator();
    void valueIndicatorFollowsThePage();
    void valueIndicatorTextScale_data();
    void valueIndicatorTextScale();
    void valueIndicatorNeedsALabelAndSteps();

    void valueFromOutsideCostsNothing_data();
    void valueFromOutsideCostsNothing();

private:
    QPointingDevice *m_touch = nullptr;
};

static QByteArray inWindow(const QByteArray &qml)
{
    return "import QtQuick.Controls\nimport QtQuick.Layouts\n"
           "Item { id: top; width: 500; height: 300; Theme.platform: Theme.MacOS\n"
           "Theme.brightness: Theme.Light\n" + qml + "\n}";
}

// A slider that writes down what it tells, in the order an app hears it
static QByteArray slider(const QByteArray &more = QByteArray())
{
    return "Slider { id: control; objectName: \"control\"; x: 100; y: 100; width: 248\n"
           "property string log\n"
           "function note(what: string) { control.log += (control.log ? \" \" : \"\") + what }\n"
           + QByteArray(more.contains("to: 0") ? "" : "to: 100\n")
           + "onValueChanged: note(\"value=\" + Math.round(control.value))\n"
           "onMoved: note(control.pressed ? \"moved\" : \"moved-unpressed\")\n"
           "onPressedChanged: note(control.pressed ? \"down\" : \"up\")\n"
           "onChangeEnded: note(\"ended\")\n" + more + "}";
}

static QByteArray inList(const QByteArray &qml, bool flickable)
{
    if (flickable)
        return "Flickable { objectName: \"list\"; anchors.fill: parent; contentHeight: 1000\n"
                + qml + "}";
    // A scroller that takes the grab itself, as a handler does
    return "Item { objectName: \"list\"; anchors.fill: parent; property real contentY: -rows.y\n"
           "Item { id: rows; width: parent.width; height: 1000\n" + qml + "}\n"
           "DragHandler { target: rows; xAxis.enabled: false\n"
           "grabPermissions: PointerHandler.CanTakeOverFromAnything } }";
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
    void move(QPoint by)
    {
        // a Flickable asks the time between the events
        QTest::qWait(10);
        at += by;
        if (device) {
            QTest::touchEvent(window, device).move(0, at, window);
            waitForFrame(window);
        } else {
            QTest::mouseMove(window, at);
        }
    }
    // Qt Quick gives the moves of a touch to the items with the next frame
    static void waitForFrame(QQuickWindow *window)
    {
        QSignalSpy frames(window, &QQuickWindow::afterAnimating);
        window->update();
        (void)frames.wait(1000);
    }
    void release()
    {
        if (device)
            QTest::touchEvent(window, device).release(0, at, window);
        else
            QTest::mouseRelease(window, Qt::LeftButton, Qt::NoModifier, at);
    }

    QQuickWindow *window;
    QPointingDevice *device;
    QPoint at;
};

struct Control
{
    explicit Control(const SteppedScene &scene, const QString &name = QStringLiteral("control"))
        : item(scene.find(name))
    {
    }
    double number(const char *name) const { return item->property(name).toDouble(); }
    double value() const { return number("value"); }
    bool pressed() const { return item->property("pressed").toBool(); }
    QQuickItem *part(const char *name) const { return item->property(name).value<QQuickItem *>(); }
    // The value the thumb is drawn at, from 0 to 100
    double shown() const
    {
        const QQuickItem *thumb = part("thumbItem");
        // half a track height less at each end in a discrete slider
        const double start = number("stepSize") > 0 ? 26.0 : 24.0;
        return (thumb->x() + thumb->width() / 2 - start) / (248.0 - 2 * start) * 100.0;
    }
    QObject *motion() const { return item->property("motion").value<QObject *>(); }
    bool animating() const { return motion()->property("animating").toBool(); }
    bool agrees() const
    {
        const double from = number("from");
        const double position = (value() - from) / (number("to") - from);
        return std::abs(number("position") - position) < 1e-9
                && std::abs(motion()->property("shownPosition").toDouble() - position) < 1e-9;
    }
    // What it told since the last time
    QString told()
    {
        const QString log = item->property("log").toString();
        item->setProperty("log", QString());
        return log;
    }

    QQuickItem *item;
};

static QPoint at(double value) { return { int(124 + 2 * value), 124 }; }

#define NEAR(actual, expected, tolerance)                                                     \
    QVERIFY2(std::abs((actual) - (expected)) <= (tolerance),                                  \
             qPrintable(QStringLiteral("%1, expected %2").arg(actual).arg(expected)))

#define SCENE(qml)                                                                            \
    SteppedScene scene(inWindow(qml));                                                        \
    QVERIFY(scene.isValid());                                                                 \
    Control control(scene);                                                                   \
    QVERIFY(control.item);                                                                    \
    QQuickWindow *window = scene.root()->window();                                            \
    control.told()

#define TOLD(expected) QCOMPARE(control.told(), QStringLiteral(expected))

void tst_SliderInput::initTestCase()
{
    m_touch = QTest::createTouchDevice();
    // the first window makes the application active, which a scene takes for a loss
    SteppedScene scene("Item { width: 10; height: 10 }");
    QVERIFY(scene.isValid());
    (void)QTest::qWaitFor([] {
        return QGuiApplication::applicationState() == Qt::ApplicationActive;
    }, 1000);
}

// Nothing until the release, then all at once, pressed while the value changes
void tst_SliderInput::fingerTap()
{
    SCENE(slider());
    Pointer finger(window, m_touch);
    finger.press(at(60));
    TOLD("down");
    scene.step(0);
    scene.step(99);
    QCOMPARE(control.value(), 0.0);
    QCOMPARE(control.shown(), 0.0);
    QVERIFY(control.pressed());
    finger.release();
    TOLD("value=60 moved up ended");
    QCOMPARE(control.value(), 60.0);
    QCOMPARE(control.shown(), 60.0);
    QVERIFY(control.agrees());
    QVERIFY(!control.item->keepTouchGrab());
    // a short tap shows no circle (slider.dart:1661-1708 in one moment)
    scene.step(0);
    scene.step(20);
    QVERIFY(!control.part("overlayItem") || !control.part("overlayItem")->isVisible());
    scene.step(100);
    QVERIFY(!control.animating());

    // at the same place: an interaction without a change
    finger.press(at(60));
    finger.release();
    TOLD("down up ended");
}

// flutter: gestures/tap.dart:722-726
void tst_SliderInput::fingerTapCountsWhereItBegan()
{
    SCENE(slider());
    Pointer finger(window, m_touch);
    finger.press(at(60));
    finger.move({ 14, 4 });
    QCOMPARE(control.value(), 0.0);
    finger.release();
    QCOMPARE(control.value(), 60.0);
    TOLD("down value=60 moved up ended");
}

void tst_SliderInput::fingerHeld()
{
    SCENE(slider());
    Pointer finger(window, m_touch);
    finger.press(at(60));
    TOLD("down");
    scene.step(0);
    scene.step(99);
    TOLD("");
    scene.step(1);
    TOLD("value=60 moved");
    QVERIFY(control.pressed());
    QCOMPARE(control.shown(), 60.0);
    scene.step(0);
    scene.step(100);
    QCOMPARE(control.part("overlayItem")->width(), 48.0);
    QVERIFY(!control.animating());
    finger.release();
    TOLD("up ended");
    QCOMPARE(control.value(), 60.0);
}

// The drag goes on from the value of the press: what the finger went up to 18 pixels stays
// between it and the thumb
void tst_SliderInput::fingerHeldThenDragged()
{
    SCENE(slider());
    Pointer finger(window, m_touch);
    finger.press(at(40));
    scene.step(0);
    scene.step(100);
    TOLD("down value=40 moved");
    finger.move({ 18, 0 });
    TOLD("");
    QVERIFY(control.item->keepTouchGrab());
    finger.move({ 1, 0 });
    TOLD("");
    QCOMPARE(control.value(), 40.0);
    finger.move({ 20, 0 });
    TOLD("value=50 moved");
    QCOMPARE(control.shown(), 50.0);
    finger.move({ -60, 0 });
    TOLD("value=20 moved");
    finger.release();
    TOLD("up ended");
    QCOMPARE(control.value(), 20.0);
    QVERIFY(control.agrees());
}

// Before the press timeout a drag begins where the finger is by then (DragStartDetails,
// flutter: gestures/monodrag.dart:806-808)
void tst_SliderInput::fingerDragged()
{
    SCENE(slider());
    Pointer finger(window, m_touch);
    finger.press(at(10));
    finger.move({ 18, 0 });
    TOLD("down");
    QCOMPARE(control.shown(), 0.0);
    finger.move({ 2, 0 });
    TOLD("value=20 moved");
    finger.move({ 40, 90 });
    TOLD("value=40 moved");
    QCOMPARE(control.shown(), 40.0);
    finger.release();
    TOLD("up ended");
    QVERIFY(control.agrees());
}

void tst_SliderInput::fingerUpOrDown()
{
    SCENE(slider());
    Pointer finger(window, m_touch);
    finger.press(at(60));
    finger.move({ 0, 19 });
    scene.step(0);
    scene.step(300);
    finger.release();
    TOLD("down up");
    QCOMPARE(control.value(), 0.0);
    QCOMPARE(control.shown(), 0.0);
    QVERIFY(!control.animating());

    // it may still become a drag
    finger.press(at(60));
    finger.move({ 0, 30 });
    finger.move({ 20, 0 });
    finger.release();
    TOLD("down value=70 moved up ended");
}

// Nobody takes it: the interaction lasts until the release
void tst_SliderInput::fingerHeldThenUpOrDown()
{
    SCENE(slider());
    Pointer finger(window, m_touch);
    finger.press(at(60));
    scene.step(0);
    scene.step(100);
    TOLD("down value=60 moved");
    finger.move({ 0, 40 });
    finger.move({ 4, 40 });
    TOLD("");
    QVERIFY(control.pressed());
    scene.step(0);
    scene.step(100);
    QVERIFY(control.part("overlayItem")->isVisible());
    finger.release();
    TOLD("up ended");
    QCOMPARE(control.value(), 60.0);
}

// At the press and with every pixel
void tst_SliderInput::mouse()
{
    SCENE(slider());
    Pointer mouse(window, nullptr);
    mouse.press(at(60));
    SKIP_IF_ACTIVATION_LOST(scene);
    QCOMPARE(control.value(), 60.0);
    QCOMPARE(control.shown(), 60.0);
    TOLD("down value=60 moved");
    mouse.move({ 2, 0 });
    TOLD("value=61 moved");
    mouse.move({ 0, 50 });
    TOLD("");
    mouse.move({ -22, 0 });
    TOLD("value=50 moved");
    mouse.release();
    TOLD("up ended");
    QVERIFY(control.agrees());
    QVERIFY(!control.item->keepMouseGrab());

    QTest::mouseClick(window, Qt::RightButton, Qt::NoModifier, at(20));
    TOLD("");
}

// The source goes on counting beyond the ends (slider.dart:1728-1735): the thumb comes back
// when the finger does
void tst_SliderInput::dragBeyondTheEnds()
{
    SCENE(slider());
    Pointer finger(window, m_touch);
    finger.press(at(80));
    finger.move({ 70, 0 });
    QCOMPARE(control.value(), 100.0);
    finger.move({ 40, 0 });
    finger.move({ -40, 0 });
    QCOMPARE(control.value(), 100.0);
    finger.move({ -50, 0 });
    QCOMPARE(control.value(), 90.0);
    finger.release();
}

void tst_SliderInput::rightToLeft_data()
{
    QTest::addColumn<bool>("finger");
    QTest::newRow("mouse") << false;
    QTest::newRow("finger") << true;
}

void tst_SliderInput::rightToLeft()
{
    QFETCH(bool, finger);
    SCENE(slider("LayoutMirroring.enabled: true\n"));
    Pointer pointer(window, finger ? m_touch : nullptr);
    pointer.press({ 324 - 2 * 30, 124 });
    scene.step(0);
    scene.step(100);
    SKIP_IF_ACTIVATION_LOST(scene);
    QCOMPARE(control.value(), 30.0);
    QCOMPARE(control.shown(), 70.0);
    pointer.move({ -19, 0 });
    const double before = control.value();
    pointer.move({ -20, 0 });
    QCOMPARE(control.value(), before + 10.0);
    pointer.release();
    QVERIFY(control.agrees());
}

void tst_SliderInput::secondFinger()
{
    SCENE(slider());
    Pointer finger(window, m_touch);
    finger.press(at(10));
    finger.move({ 20, 0 });
    TOLD("down value=20 moved");
    QTest::touchEvent(window, m_touch).stationary(0).press(1, at(90), window);
    QTest::touchEvent(window, m_touch).stationary(0).move(1, at(70), window);
    Pointer::waitForFrame(window);
    QTest::touchEvent(window, m_touch).stationary(0).release(1, at(70), window);
    TOLD("");
    finger.move({ 20, 0 });
    TOLD("value=30 moved");
    finger.release();
    TOLD("up ended");

    // the first one goes before the second
    finger.press(at(10));
    finger.move({ 20, 0 });
    QTest::touchEvent(window, m_touch).stationary(0).press(1, at(90), window);
    QTest::touchEvent(window, m_touch).release(0, finger.at, window).stationary(1);
    TOLD("down value=20 moved up ended");
    QTest::touchEvent(window, m_touch).move(1, at(70), window);
    Pointer::waitForFrame(window);
    QTest::touchEvent(window, m_touch).release(1, at(70), window);
    TOLD("");
    QCOMPARE(control.value(), 20.0);
}

void tst_SliderInput::mouseDuringAFinger()
{
    SCENE(slider());
    Pointer finger(window, m_touch);
    Pointer mouse(window, nullptr);
    finger.press(at(10));
    finger.move({ 20, 0 });
    TOLD("down value=20 moved");
    mouse.press(at(80));
    mouse.move({ 4, 0 });
    mouse.release();
    TOLD("");
    finger.move({ 2, 0 });
    TOLD("value=21 moved");
    finger.release();
    TOLD("up ended");
}

// The template takes the release of any key for the end of the press
void tst_SliderInput::keyDuringADrag()
{
    SCENE(slider("focus: true\n"));
    QVERIFY(control.item->hasActiveFocus());
    Pointer mouse(window, nullptr);
    mouse.press(at(60));
    SKIP_IF_ACTIVATION_LOST(scene);
    QTest::keyClick(window, Qt::Key_Shift);
    QTest::keyClick(window, Qt::Key_Right);
    TOLD("down value=60 moved");
    QVERIFY(control.pressed());
    mouse.move({ 2, 0 });
    mouse.release();
    TOLD("value=61 moved up ended");
}

static void addLists()
{
    QTest::addColumn<bool>("flickable");
    QTest::newRow("Flickable") << true;
    QTest::newRow("handler") << false;
}

void tst_SliderInput::listTakesAQuickFinger_data() { addLists(); }

// The page's: the value has not changed, and nothing was told but the press
void tst_SliderInput::listTakesAQuickFinger()
{
    QFETCH(bool, flickable);
    SCENE(inList(slider(), flickable));
    QQuickItem *list = scene.find(QStringLiteral("list"));
    Pointer finger(window, m_touch);
    finger.press(at(60));
    scene.step(0);
    scene.step(50);
    for (int i = 0; i < 20; ++i)
        finger.move({ i % 4 == 0 ? 1 : 0, -3 });
    QVERIFY(list->property("contentY").toReal() > 20);
    QVERIFY(!control.pressed());
    scene.step(200);
    for (int i = 0; i < 10; ++i)
        finger.move({ 4, 0 });
    finger.release();
    TOLD("down up");
    QCOMPARE(control.value(), 0.0);
    QVERIFY(!control.animating());
}

void tst_SliderInput::listTakesAHeldFinger_data() { addLists(); }

// onCancel of the drag is _endInteraction (slider.dart:1233): the value stays
void tst_SliderInput::listTakesAHeldFinger()
{
    QFETCH(bool, flickable);
    SCENE(inList(slider(), flickable));
    QQuickItem *list = scene.find(QStringLiteral("list"));
    Pointer finger(window, m_touch);
    finger.press(at(60));
    scene.step(0);
    scene.step(100);
    TOLD("down value=60 moved");
    for (int i = 0; i < 20; ++i)
        finger.move({ 0, -3 });
    QVERIFY(list->property("contentY").toReal() > 20);
    TOLD("up ended");
    finger.release();
    scene.step(0);
    scene.step(200);
    TOLD("");
    QCOMPARE(control.value(), 60.0);
    QCOMPARE(control.shown(), 60.0);
    QVERIFY(control.agrees());
    QVERIFY(!control.animating());
}

void tst_SliderInput::sliderKeepsASidewaysDrag_data()
{
    QTest::addColumn<bool>("flickable");
    QTest::addColumn<QPoint>("step");
    for (bool flickable : { true, false }) {
        const char *list = flickable ? "Flickable" : "handler";
        QTest::addRow("%s, level", list) << flickable << QPoint(2, 0);
        QTest::addRow("%s, slanted", list) << flickable << QPoint(3, 2);
    }
    // each recognizer has its 18 pixels with the same event, and the slider's hears of it
    // first (see diagonal())
    QTest::newRow("Flickable, 45 degrees") << true << QPoint(3, 3);
}

void tst_SliderInput::sliderKeepsASidewaysDrag()
{
    QFETCH(bool, flickable);
    QFETCH(QPoint, step);
    SCENE(inList(slider(), flickable));
    QQuickItem *list = scene.find(QStringLiteral("list"));
    Pointer finger(window, m_touch);
    finger.press(at(10));
    for (int i = 0; i < 20; ++i)
        finger.move(step);
    QCOMPARE(control.value(), 10.0 + 10.0 * step.x());
    // down now: the finger is the slider's
    for (int i = 0; i < 10; ++i)
        finger.move({ 0, -5 });
    QCOMPARE(list->property("contentY").toReal(), 0.0);
    QVERIFY(control.pressed());
    finger.release();
    QVERIFY(control.told().endsWith(QLatin1String("moved up ended")));
}

void tst_SliderInput::diagonal_data()
{
    QTest::addColumn<QPoint>("way");
    QTest::newRow("mostly sideways") << QPoint(40, 24);
    QTest::newRow("45 degrees") << QPoint(40, 40);
    QTest::newRow("mostly down") << QPoint(40, 60);
}

// One move beyond the distance of both. In the source the one that accepts first wins the
// arena at once (flutter: gestures/arena.dart:212-235), and the recognizer of the inner
// widget hears of the event first (gestures/pointer_router.dart; gestures/binding.dart): the
// slider, whatever the angle.
void tst_SliderInput::diagonal()
{
    QFETCH(QPoint, way);
    SCENE(inList(slider(), true));
    QQuickItem *list = scene.find(QStringLiteral("list"));
    Pointer finger(window, m_touch);
    finger.press(at(10));
    finger.move(way);
    TOLD("down value=30 moved");
    for (int i = 0; i < 10; ++i)
        finger.move({ 2, 6 });
    QCOMPARE(list->property("contentY").toReal(), 0.0);
    QCOMPARE(control.value(), 40.0);
    finger.release();
}

static void takeAway(const QString &how, QQuickWindow *window, QPointingDevice *touch,
                     QQuickItem *item)
{
    if (how == QLatin1String("canceled touch")) {
        QTouchEvent cancel(QEvent::TouchCancel, touch);
        QCoreApplication::sendEvent(window, &cancel);
    } else if (how == QLatin1String("grab lost")) {
        item->ungrabTouchPoints();
    } else if (how == QLatin1String("disabled")) {
        item->setEnabled(false);
    } else if (how == QLatin1String("hidden")) {
        item->setVisible(false);
    } else if (how == QLatin1String("parent hidden")) {
        item->parentItem()->setVisible(false);
    } else if (how == QLatin1String("window deactivated")) {
        // as when another window or application comes to the front
        QEvent deactivate(QEvent::WindowDeactivate);
        QCoreApplication::sendEvent(window, &deactivate);
    }
}

void tst_SliderInput::takenAwayDuringADrag_data()
{
    QTest::addColumn<QString>("how");
    QTest::addColumn<bool>("live");
    for (const char *how :
         { "canceled touch", "grab lost", "disabled", "hidden", "parent hidden",
           "window deactivated" }) {
        for (bool live : { true, false })
            QTest::addRow("%s, %s", how, live ? "live" : "not live")
                    << QString::fromLatin1(how) << live;
    }
}

// The value the user saw last counts, and it is told once
void tst_SliderInput::takenAwayDuringADrag()
{
    QFETCH(QString, how);
    QFETCH(bool, live);
    SCENE(slider(live ? "" : "live: false\n"));
    Pointer finger(window, m_touch);
    finger.press(at(10));
    finger.move({ 20, 0 });
    finger.move({ 20, 0 });
    QCOMPARE(control.shown(), 30.0);
    control.told();
    takeAway(how, window, m_touch, control.item);
    QCOMPARE(control.told(),
             live ? QStringLiteral("up ended") : QStringLiteral("up value=30 ended"));
    QCOMPARE(control.value(), 30.0);
    QVERIFY(control.agrees());
    QVERIFY(!control.item->keepTouchGrab());
    finger.move({ 20, 0 });
    finger.release();
    TOLD("");
    scene.step(0);
    scene.step(100);
    QVERIFY(!control.animating());

    control.item->setEnabled(true);
    control.item->setVisible(true);
    control.item->parentItem()->setVisible(true);
    finger.press(at(50));
    finger.release();
    QCOMPARE(control.value(), 50.0);
    QVERIFY(control.told().endsWith(QLatin1String("up ended")));
}

void tst_SliderInput::mouseTakenAwayDuringADrag()
{
    for (const char *how : { "disabled", "hidden", "window deactivated" }) {
        SCENE(slider());
        Pointer mouse(window, nullptr);
        mouse.press(at(10));
        SKIP_IF_ACTIVATION_LOST(scene);
        mouse.move({ 20, 0 });
        TOLD("down value=10 moved value=20 moved");
        takeAway(QString::fromLatin1(how), window, m_touch, control.item);
        TOLD("up ended");
        mouse.move({ 20, 0 });
        mouse.release();
        TOLD("");
        QCOMPARE(control.value(), 20.0);
        QVERIFY(control.agrees());
    }
}

void tst_SliderInput::takenAwayBeforeAnything_data()
{
    QTest::addColumn<QString>("how");
    for (const char *how :
         { "canceled touch", "grab lost", "disabled", "hidden", "parent hidden",
           "window deactivated" })
        QTest::newRow(how) << QString::fromLatin1(how);
}

void tst_SliderInput::takenAwayBeforeAnything()
{
    QFETCH(QString, how);
    SCENE(slider());
    Pointer finger(window, m_touch);
    finger.press(at(60));
    scene.step(0);
    scene.step(50);
    takeAway(how, window, m_touch, control.item);
    scene.step(200);
    finger.release();
    TOLD("down up");
    QCOMPARE(control.value(), 0.0);
}

void tst_SliderInput::destroyedInAHandler_data()
{
    QTest::addColumn<QByteArray>("handler");
    for (const char *handler : { "onMoved", "onValueChanged", "onPressedChanged", "onChangeEnded" })
        QTest::newRow(handler) << QByteArray(handler);
}

// An app takes the slider away at its first word
void tst_SliderInput::destroyedInAHandler()
{
    QFETCH(QByteArray, handler);
    for (bool finger : { false, true }) {
        SteppedScene scene(inWindow("Loader { id: loader; objectName: \"loader\"\n"
                                    "anchors.fill: parent\n"
                                    "sourceComponent: Item { Slider { objectName: \"control\"\n"
                                    "x: 100; y: 100; width: 248; to: 100\n"
                                    + handler + ": loader.active = false } } }"));
        QVERIFY(scene.isValid());
        Pointer pointer(scene.root()->window(), finger ? m_touch : nullptr);
        pointer.press(at(10));
        pointer.move({ 20, 0 });
        pointer.move({ 20, 0 });
        pointer.release();
        for (int i = 0; i < 5; ++i)
            scene.step(16);
        QVERIFY(!scene.find(QStringLiteral("control")));
    }
}

void tst_SliderInput::liveIsFalse()
{
    SCENE(slider("live: false\n"));
    Pointer finger(window, m_touch);
    finger.press(at(10));
    finger.move({ 20, 0 });
    TOLD("down moved");
    QCOMPARE(control.shown(), 20.0);
    QCOMPARE(control.value(), 0.0);
    finger.move({ 20, 0 });
    TOLD("moved");
    finger.release();
    TOLD("value=30 up ended");
    QVERIFY(control.agrees());
}

// As a player does with its place in the song
void tst_SliderInput::valueSetDuringADrag()
{
    SCENE(slider());
    Pointer finger(window, m_touch);
    finger.press(at(10));
    finger.move({ 20, 0 });
    QCOMPARE(control.value(), 20.0);
    control.item->setProperty("value", 70);
    QCOMPARE(control.shown(), 20.0);
    finger.move({ 2, 0 });
    QCOMPARE(control.value(), 21.0);
    QCOMPARE(control.shown(), 21.0);
    control.item->setProperty("value", 70);
    control.told();
    // a release at the same place still is the user's
    finger.release();
    TOLD("value=21 moved up ended");
    QCOMPARE(control.shown(), 21.0);
    QVERIFY(control.agrees());
}

// moved() never comes when the control is not pressed
void tst_SliderInput::valueSetBeforeTheDragIsTakenAway()
{
    SCENE(slider());
    Pointer finger(window, m_touch);
    finger.press(at(10));
    finger.move({ 20, 0 });
    control.item->setProperty("value", 70);
    control.told();
    control.item->ungrabTouchPoints();
    TOLD("up value=20 ended");
    QCOMPARE(control.shown(), 20.0);
    QVERIFY(control.agrees());
}

static void addSteps()
{
    QTest::addColumn<QByteArray>("more");
    QTest::newRow("continuous") << QByteArray();
    QTest::newRow("discrete") << QByteArray("stepSize: 10\n");
}

void tst_SliderInput::appRefuses_data() { addSteps(); }

void tst_SliderInput::appRefuses()
{
    QFETCH(QByteArray, more);
    SCENE(slider(more + "Connections { target: control\n"
                        "function onMoved() { control.value = 50 } }\nvalue: 50\n"));
    Pointer finger(window, m_touch);
    finger.press(at(10));
    finger.move({ 20, 0 });
    scene.step(0);
    scene.step(75);
    QCOMPARE(control.value(), 50.0);
    QCOMPARE(control.shown(), 20.0);
    finger.release();
    scene.step(0);
    scene.step(75);
    QCOMPARE(control.value(), 50.0);
    QCOMPARE(control.shown(), 50.0);
    QVERIFY(control.agrees());
}

void tst_SliderInput::positionAgreesAfterTheEnd_data()
{
    QTest::addColumn<QByteArray>("mode");
    QTest::addColumn<bool>("live");
    QTest::addColumn<bool>("taken");
    for (const char *mode : { "NoSnap", "SnapAlways", "SnapOnRelease" }) {
        for (bool live : { true, false }) {
            for (bool taken : { true, false })
                QTest::addRow("%s, %s, %s", mode, live ? "live" : "not live",
                              taken ? "taken away" : "let go")
                        << QByteArray(mode) << live << taken;
        }
    }
}

// The template leaves its position beside the value in some of these
void tst_SliderInput::positionAgreesAfterTheEnd()
{
    QFETCH(QByteArray, mode);
    QFETCH(bool, live);
    QFETCH(bool, taken);
    SCENE(slider("stepSize: 25; snapMode: Slider." + mode + "; live: "
                 + (live ? "true" : "false") + "\n"));
    Pointer finger(window, m_touch);
    for (double to : { 30.0, 34.0, 4.0 }) {
        finger.press(at(to) - QPoint(20, 0));
        finger.move({ 20, 0 });
        const bool free = mode != "SnapAlways";
        scene.step(0);
        scene.step(75);
        if (free)
            NEAR(control.shown(), to, 1.01);
        if (taken)
            control.item->ungrabTouchPoints();
        else
            finger.release();
        QCOMPARE(control.value(), std::round(to / 25.0) * 25.0);
        scene.step(0);
        scene.step(75);
        QVERIFY(control.agrees());
        if (taken)
            finger.release();
    }
}

void tst_SliderInput::bindingOfValueStays()
{
    SCENE("property real model: 5\n" + slider("value: top.model\n"));
    Pointer finger(window, m_touch);
    finger.press(at(60));
    finger.release();
    QCOMPARE(control.value(), 60.0);
    control.item->forceActiveFocus();
    QTest::keyClick(window, Qt::Key_Right);
    QCOMPARE(control.value(), 70.0);
    finger.press(at(10));
    finger.move({ 20, 0 });
    control.item->ungrabTouchPoints();
    scene.root()->setProperty("model", 33);
    QCOMPARE(control.value(), 33.0);
    QCOMPARE(control.shown(), 33.0);
}

void tst_SliderInput::appBindsValueWhileNotPressed_data()
{
    QTest::addColumn<QByteArray>("more");
    QTest::addColumn<QByteArray>("accepts");
    QTest::addColumn<bool>("finger");
    for (bool finger : { false, true }) {
        const char *pointer = finger ? "finger" : "mouse";
        for (bool discrete : { false, true }) {
            const QByteArray more = discrete ? "stepSize: 10\n" : "";
            const char *kind = discrete ? "discrete" : "continuous";
            QTest::addRow("%s, %s, at moved", kind, pointer)
                    << more << QByteArray("onMoved() { top.model = control.value }") << finger;
            QTest::addRow("%s, %s, at the end of pressed", kind, pointer)
                    << more
                    << QByteArray("onPressedChanged() { if (!control.pressed)\n"
                                  "top.model = control.last }")
                    << finger;
            QTest::addRow("%s, %s, at changeEnded", kind, pointer)
                    << more << QByteArray("onChangeEnded() { top.model = control.last }")
                    << finger;
        }
    }
}

// The app's own value is bound while the slider is not pressed, so at the end of a press it
// writes once more, the old value too for a moment. The thumb does not go there and back.
void tst_SliderInput::appBindsValueWhileNotPressed()
{
    QFETCH(QByteArray, more);
    QFETCH(QByteArray, accepts);
    QFETCH(bool, finger);
    SCENE("property real model: 5\n"
          + slider(more + "property real last\n"
                   "Connections { target: control\n"
                   "function onMoved() { control.last = control.value } }\n"
                   "Connections { target: control\nfunction " + accepts + " }\n"
                   "Binding on value { value: top.model; when: !control.pressed\n"
                   "restoreMode: Binding.RestoreNone }\n"));
    Pointer pointer(window, finger ? m_touch : nullptr);
    pointer.press(at(40));
    SKIP_IF_ACTIVATION_LOST(scene);
    pointer.move({ 20, 0 });
    pointer.move({ 20, 0 });
    scene.step(0);
    scene.step(100);
    const double last = control.value();
    QCOMPARE(last, 60.0);
    QSignalSpy places(control.motion(), SIGNAL(placeChanged()));
    pointer.release();
    QCOMPARE(control.value(), last);
    QCOMPARE(scene.root()->property("model").toDouble(), last);
    // an app that accepts only in changeEnded() has written its old value before: the thumb
    // is held until the app has heard that too
    QCOMPARE(places.count(), 0);
    scene.step(0);
    scene.step(30);
    QCOMPARE(control.shown(), 60.0);
    QVERIFY(control.agrees());
    scene.root()->setProperty("model", 80);
    QCOMPARE(control.value(), 80.0);
}

// The mark an app puts into a control for its own scroller
void tst_SliderInput::emptyChild()
{
    SCENE(slider("Item { objectName: \"mark\" }\n"));
    QCOMPARE(control.number("implicitWidth"), 192.0);
    QCOMPARE(control.number("implicitHeight"), 48.0);
    QCOMPARE(control.item->height(), 48.0);
    QTest::mouseMove(window, at(0));
    scene.step(0);
    scene.step(100);
    QCOMPARE(control.part("overlayItem")->width(), 48.0);
    for (bool finger : { false, true }) {
        Pointer pointer(window, finger ? m_touch : nullptr);
        pointer.press(at(60));
        pointer.release();
        TOLD("down value=60 moved up ended");
        pointer.press(at(10));
        pointer.move({ 20, 0 });
        pointer.release();
        QCOMPARE(control.value(), 20.0);
        control.told();
    }
}

void tst_SliderInput::keys_data()
{
    QTest::addColumn<QByteArray>("more");
    QTest::addColumn<int>("key");
    QTest::addColumn<double>("expected");
    QTest::newRow("right") << QByteArray() << int(Qt::Key_Right) << 60.0;
    QTest::newRow("left") << QByteArray() << int(Qt::Key_Left) << 40.0;
    QTest::newRow("up") << QByteArray() << int(Qt::Key_Up) << 60.0;
    QTest::newRow("down") << QByteArray() << int(Qt::Key_Down) << 40.0;
    const QByteArray mirrored("LayoutMirroring.enabled: true\n");
    QTest::newRow("mirrored, right") << mirrored << int(Qt::Key_Right) << 40.0;
    QTest::newRow("mirrored, left") << mirrored << int(Qt::Key_Left) << 60.0;
    QTest::newRow("mirrored, up") << mirrored << int(Qt::Key_Up) << 60.0;
    const QByteArray android("Theme.platform: Theme.Android\n");
    QTest::newRow("android, right") << android << int(Qt::Key_Right) << 55.0;
    const QByteArray discrete("stepSize: 25\n");
    QTest::newRow("discrete, up") << discrete << int(Qt::Key_Up) << 75.0;
    const QByteArray backwards("from: 100; to: 0\n");
    QTest::newRow("from the larger value, right") << backwards << int(Qt::Key_Right) << 40.0;
}

// slider.dart:684-690, 780-793, 1544-1557, 2059-2106
void tst_SliderInput::keys()
{
    QFETCH(QByteArray, more);
    QFETCH(int, key);
    QFETCH(double, expected);
    SCENE(slider(more + "value: 50; focus: true\n"));
    QVERIFY(control.item->hasActiveFocus());
    QTest::keyPress(window, Qt::Key(key));
    QCOMPARE(control.value(), expected);
    QCOMPARE(control.told(),
             QStringLiteral("value=%1 moved-unpressed ended").arg(std::round(expected)));
    QTest::keyRelease(window, Qt::Key(key));
    TOLD("");
    QVERIFY(control.agrees() || control.animating());
}

void tst_SliderInput::keysAtTheEnd()
{
    SCENE(slider("value: 100; focus: true\n"));
    QTest::keyClick(window, Qt::Key_Right);
    // nothing to change, and still an end (slider.dart:2072-2084, 752-760)
    TOLD("ended");
    control.item->setEnabled(false);
    QTest::keyClick(window, Qt::Key_Left);
    TOLD("");
}

// Qt's, when an app wants it; the source's slider has none
void tst_SliderInput::wheel()
{
    for (bool wanted : { false, true }) {
        SCENE(slider(wanted ? "wheelEnabled: true; stepSize: 10\n" : "stepSize: 10\n"));
        QWheelEvent event(at(0), window->mapToGlobal(at(0)), QPoint(), QPoint(0, 120),
                          Qt::NoButton, Qt::NoModifier, Qt::NoScrollPhase, false);
        QCoreApplication::sendEvent(window, &event);
        QCOMPARE(control.told(), wanted ? QStringLiteral("value=10 moved-unpressed ended")
                                        : QString());
    }
}

void tst_SliderInput::assistiveTechnology_data()
{
    QTest::addColumn<QByteArray>("more");
    QTest::addColumn<double>("step");
    QTest::newRow("continuous") << QByteArray() << 10.0;
    QTest::newRow("android") << QByteArray("Theme.platform: Theme.Android\n") << 5.0;
    QTest::newRow("discrete") << QByteArray("stepSize: 25\n") << 25.0;
}

void tst_SliderInput::assistiveTechnology()
{
    QFETCH(QByteArray, more);
    QFETCH(double, step);
    SCENE(slider(more + "value: 50\n"));
    QAccessibleInterface *iface = QAccessible::queryAccessibleInterface(control.item);
    QVERIFY(iface);
    QCOMPARE(iface->role(), QAccessible::Slider);
    QVERIFY(iface->valueInterface());
    QCOMPARE(iface->valueInterface()->currentValue().toDouble(), 50.0);
    QCOMPARE(iface->valueInterface()->minimumValue().toDouble(), 0.0);
    QCOMPARE(iface->valueInterface()->maximumValue().toDouble(), 100.0);
    QAccessibleActionInterface *action = iface->actionInterface();
    QVERIFY(action);
    action->doAction(QAccessibleActionInterface::increaseAction());
    QCOMPARE(control.told(),
             QStringLiteral("value=%1 moved-unpressed ended").arg(std::round(50 + step)));
    action->doAction(QAccessibleActionInterface::decreaseAction());
    action->doAction(QAccessibleActionInterface::decreaseAction());
    QCOMPARE(control.value(), 50.0 - step);
}

// The label is the name until the app gives one (slider.dart:2025-2027)
void tst_SliderInput::accessibleName()
{
    for (bool named : { false, true }) {
        SCENE(slider(named ? "label: \"57\"; Accessible.name: \"Volume\"\n" : "label: \"57\"\n"));
        QAccessibleInterface *iface = QAccessible::queryAccessibleInterface(control.item);
        QVERIFY(iface);
        QCOMPARE(iface->text(QAccessible::Name), named ? QStringLiteral("Volume")
                                                       : QStringLiteral("57"));
    }
}

// Of the keyboard only
void tst_SliderInput::focus()
{
    SCENE(slider("stepSize: 10; label: \"x\"\n"));
    control.item->forceActiveFocus(Qt::MouseFocusReason);
    scene.step(0);
    scene.step(100);
    QVERIFY(!control.part("overlayItem"));
    QVERIFY(!control.part("valueIndicatorItem"));
    scene.root()->forceActiveFocus();
    control.item->forceActiveFocus(Qt::TabFocusReason);
    scene.step(0);
    scene.step(100);
    QVERIFY(control.part("overlayItem")->isVisible());
    QCOMPARE(control.part("overlayItem")->width(), 48.0);
    QVERIFY(control.part("valueIndicatorItem")->isVisible());
    scene.root()->forceActiveFocus();
    scene.step(0);
    scene.step(100);
    QVERIFY(!control.part("overlayItem")->isVisible());
    QVERIFY(!control.part("valueIndicatorItem")->isVisible());
    QVERIFY(!control.animating());
}

static void addPointers()
{
    QTest::addColumn<bool>("finger");
    QTest::newRow("mouse") << false;
    QTest::newRow("finger") << true;
}

static const char *const fieldQml =
        "TextField { id: field; objectName: \"field\"; x: 100; width: 200; labelText: \"Name\"; releaseFocusOnPressOutside: false\n"
        "text: \"one \" }\n";

void tst_SliderInput::pressLeavesTheFocus_data() { addPointers(); }

// The source's slider asks for the focus for assistive technology only (slider.dart:996,
// 2067). Which platforms' template would take it: tests/auto/controls/tst_focus.cpp.
void tst_SliderInput::pressLeavesTheFocus()
{
    QFETCH(bool, finger);
    SCENE(fieldQml + slider());
    QQuickItem *field = scene.find(QStringLiteral("field"));
    field->forceActiveFocus();
    QVERIFY(field->hasActiveFocus());
    QCOMPARE(control.item->property("focusPolicy").toInt(), int(Qt::TabFocus));
    Pointer pointer(window, finger ? m_touch : nullptr);
    pointer.press(at(10));
    SKIP_IF_ACTIVATION_LOST(scene);
    QVERIFY(field->hasActiveFocus());
    pointer.move({ 20, 0 });
    pointer.move({ 20, 0 });
    pointer.release();
    QCOMPARE(control.value(), 30.0);
    QVERIFY(field->hasActiveFocus());
}

void tst_SliderInput::tabReachesIt()
{
    SCENE(fieldQml + slider());
    // macOS without full keyboard access lets Tab reach text fields and lists only
    QStyleHints *hints = QGuiApplication::styleHints();
    const Qt::TabFocusBehavior before = hints->tabFocusBehavior();
    const auto restore = qScopeGuard([hints, before] { hints->setTabFocusBehavior(before); });
    hints->setTabFocusBehavior(Qt::TabFocusAllControls);
    scene.find(QStringLiteral("field"))->forceActiveFocus();
    QTest::keyClick(window, Qt::Key_Tab);
    QVERIFY(control.item->hasActiveFocus());
    QVERIFY(control.item->property("visualFocus").toBool());
    QTest::keyClick(window, Qt::Key_Right);
    TOLD("value=10 moved-unpressed ended");
}

// Stands in for the platform, as in tests/auto/controls/tst_composedtext.cpp
static QString composedText;
static int commits = 0;

static void compose(const QString &word)
{
    composedText = word;
    QInputMethodEvent event(word, {});
    QCoreApplication::sendEvent(QGuiApplication::focusObject(), &event);
}

static void commitComposed()
{
    ++commits;
    QInputMethodEvent event;
    event.setCommitString(composedText);
    composedText.clear();
    QCoreApplication::sendEvent(QGuiApplication::focusObject(), &event);
}

// A slider that writes down the field's text with the end of a change
static QByteArray sliderWithField()
{
    return fieldQml + slider("property string read\n"
                             "Connections { target: control\n"
                             "function onChangeEnded() { control.read = field.text } }\n");
}

void tst_SliderInput::composedWord_data()
{
    QTest::addColumn<QString>("how");
    for (const char *how : { "tap", "drag", "mouse", "drag taken away", "assistive technology" })
        QTest::newRow(how) << QString::fromLatin1(how);
}

// A word that is still being composed in a text field, which keeps the focus, is in its text
// by then
void tst_SliderInput::composedWord()
{
    QFETCH(QString, how);
    SCENE(sliderWithField());
    const auto platform = std::exchange(Material3::ComposedText::commitOnPlatform, commitComposed);
    const auto restore = qScopeGuard(
            [platform] { Material3::ComposedText::commitOnPlatform = platform; });
    QQuickItem *field = scene.find(QStringLiteral("field"));
    field->forceActiveFocus();
    field->setProperty("cursorPosition", 4);
    compose(QStringLiteral("two"));
    QCOMPARE(field->property("text").toString(), QStringLiteral("one "));
    commits = 0;

    if (how == QLatin1String("assistive technology")) {
        QAccessibleInterface *iface = QAccessible::queryAccessibleInterface(control.item);
        QVERIFY(iface);
        iface->actionInterface()->doAction(QAccessibleActionInterface::increaseAction());
    } else {
        Pointer pointer(window, how == QLatin1String("mouse") ? nullptr : m_touch);
        pointer.press(at(20));
        if (how != QLatin1String("tap"))
            pointer.move({ 20, 0 });
        if (how == QLatin1String("drag taken away"))
            control.item->ungrabTouchPoints();
        pointer.release();
    }
    QCOMPARE(control.item->property("read").toString(), QStringLiteral("one two"));
    QCOMPARE(commits, 1);
}

void tst_SliderInput::composedWordStaysWhenTheListTakesThePress()
{
    SCENE(inList(sliderWithField(), true));
    const auto platform = std::exchange(Material3::ComposedText::commitOnPlatform, commitComposed);
    const auto restore = qScopeGuard(
            [platform] { Material3::ComposedText::commitOnPlatform = platform; });
    QQuickItem *field = scene.find(QStringLiteral("field"));
    field->forceActiveFocus();
    field->setProperty("cursorPosition", 4);
    compose(QStringLiteral("two"));
    commits = 0;
    Pointer finger(window, m_touch);
    finger.press(at(20));
    for (int i = 0; i < 20; ++i)
        finger.move({ 0, -3 });
    QVERIFY(!control.pressed());
    finger.release();
    QCOMPARE(commits, 0);
    QCOMPARE(field->property("preeditText").toString(), QStringLiteral("two"));
}

// Over the thumb, and after a press there only when the mouse was away
// (slider.dart:1487-1497, 1694-1703)
void tst_SliderInput::hover()
{
    SCENE(slider());
    QTest::mouseMove(window, at(50));
    scene.step(0);
    scene.step(100);
    QVERIFY(!control.part("overlayItem"));
    QTest::mouseMove(window, at(5));
    scene.step(0);
    scene.step(100);
    QCOMPARE(control.part("overlayItem")->width(), 48.0);
    QTest::mousePress(window, Qt::LeftButton, Qt::NoModifier, at(50));
    SKIP_IF_ACTIVATION_LOST(scene);
    QTest::mouseRelease(window, Qt::LeftButton, Qt::NoModifier, at(50));
    scene.step(0);
    scene.step(100);
    QVERIFY(!control.part("overlayItem")->isVisible());
    QTest::mouseMove(window, at(51));
    scene.step(0);
    scene.step(100);
    QVERIFY(!control.part("overlayItem")->isVisible());
    QTest::mouseMove(window, at(90));
    QTest::mouseMove(window, at(51));
    scene.step(0);
    scene.step(100);
    QVERIFY(control.part("overlayItem")->isVisible());
}

void tst_SliderInput::disabled()
{
    SCENE(slider("value: 30; enabled: false\n"));
    QTest::mouseMove(window, at(30));
    for (bool finger : { false, true }) {
        Pointer pointer(window, finger ? m_touch : nullptr);
        pointer.press(at(60));
        pointer.move({ 30, 0 });
        pointer.release();
    }
    scene.step(0);
    scene.step(100);
    TOLD("");
    QCOMPARE(control.value(), 30.0);
    QVERIFY(!control.part("overlayItem"));
}

void tst_SliderInput::settle()
{
    SCENE(slider("stepSize: 25; label: \"x\"\n"));
    control.item->setProperty("value", 75);
    QVERIFY(QMetaObject::invokeMethod(control.item, "settle"));
    QVERIFY(control.agrees());
    QVERIFY(!control.animating());
}

// Made when it is first shown, in the window's overlay, its tip 16 above the thumb's center
// (slider_parts.dart:844-980)
void tst_SliderInput::valueIndicator()
{
    SCENE(slider("stepSize: 10; label: \"W\" + Math.round(control.value)\n"));
    QVERIFY(!control.part("valueIndicatorItem"));
    Pointer finger(window, m_touch);
    finger.press(at(40));
    scene.step(0);
    scene.step(100);
    QQuickItem *indicator = control.part("valueIndicatorItem");
    QVERIFY(indicator);
    scene.step(100);
    QVERIFY(indicator->isVisible());
    QVERIFY(indicator->parentItem() != control.item);
    QCOMPARE(indicator->scale(), 1.0);
    const QPointF tip = indicator->mapToScene({ 0, 0 });
    // the way of a discrete slider is 196 long and begins at 26
    NEAR(tip.x(), 126.0 + 0.4 * 196.0, 1e-6);
    NEAR(tip.y(), 108.0, 1e-6);
    auto *box = indicator->property("boxItem").value<QQuickItem *>();
    auto *label = indicator->property("labelItem").value<QQuickItem *>();
    QCOMPARE(label->property("text").toString(), QStringLiteral("W40"));
    QCOMPARE(box->height(), 28.0);
    NEAR(box->width(), std::max(20.0, label->width()) + 8.0, 1e-6);
    NEAR(box->y(), -34.0, 1e-6);
    NEAR(label->y() + label->height() / 2, -20.0, 1e-6);
    finger.release();
    // half a second in all, and 100 ms to go
    scene.step(300);
    QVERIFY(indicator->isVisible());
    scene.step(200);
    QVERIFY(!indicator->isVisible());
    QCOMPARE(indicator->parentItem(), control.item);
    QCOMPARE(label->property("text").toString(), QString());
    QVERIFY(!control.animating());

    // near the edge the box stays 8 inside
    control.item->setX(-20);
    finger.press({ 6, 124 });
    scene.step(0);
    scene.step(100);
    scene.step(100);
    QVERIFY(box->mapToScene({ 0, 0 }).x() >= 8.0 - 1e-6);
    finger.release();
}

// A page that scrolls under the indicator, here by the app
void tst_SliderInput::valueIndicatorFollowsThePage()
{
    SCENE(inList(slider("stepSize: 10; label: \"x\"\n"), true));
    control.item->forceActiveFocus(Qt::TabFocusReason);
    scene.step(0);
    scene.step(100);
    QQuickItem *indicator = control.part("valueIndicatorItem");
    NEAR(indicator->mapToScene({ 0, 0 }).y(), 108.0, 1e-6);
    scene.find(QStringLiteral("list"))->setProperty("contentY", 40);
    Pointer::waitForFrame(window);
    NEAR(indicator->mapToScene({ 0, 0 }).y(), 68.0, 1e-6);
}

// The text of the indicator at a text scale of at most 1.3 (slider.dart:1010-1017, the branch
// of Material 3); the box follows the text (slider_parts.dart:899-902)
void tst_SliderInput::valueIndicatorTextScale_data()
{
    QTest::addColumn<QByteArray>("scale");
    QTest::addColumn<int>("pixelSize");
    QTest::addColumn<double>("lineHeight");
    // labelMedium 12, its line 16: 12 * 1.3 = 15.6, its line rounded to 21
    QTest::newRow("2, clamped") << QByteArray("2") << 16 << 21.0;
    QTest::newRow("1.2") << QByteArray("1.2") << 14 << 19.0;
    QTest::newRow("1") << QByteArray("1") << 12 << 16.0;
}

void tst_SliderInput::valueIndicatorTextScale()
{
    QFETCH(QByteArray, scale);
    QFETCH(int, pixelSize);
    QFETCH(double, lineHeight);
    SCENE(slider("stepSize: 10; label: \"W\" + Math.round(control.value)\n"
                 "Theme.platform: Theme.Android; Theme.textScale: " + scale + "\n"));
    control.item->forceActiveFocus(Qt::TabFocusReason);
    scene.step(0);
    scene.step(100);
    QQuickItem *indicator = control.part("valueIndicatorItem");
    QVERIFY(indicator);
    auto *box = indicator->property("boxItem").value<QQuickItem *>();
    auto *label = indicator->property("labelItem").value<QQuickItem *>();
    QCOMPARE(label->property("font").value<QFont>().pixelSize(), pixelSize);
    QCOMPARE(label->property("lineHeight").toDouble(), lineHeight);
    QCOMPARE(box->height(), 28.0);
    NEAR(box->width(), std::max(20.0, label->width()) + 8.0, 1e-6);
}

void tst_SliderInput::valueIndicatorNeedsALabelAndSteps()
{
    for (const char *more : { "label: \"x\"\n", "stepSize: 10\n" }) {
        SCENE(slider(more));
        Pointer finger(window, m_touch);
        finger.press(at(40));
        scene.step(0);
        scene.step(200);
        QQuickItem *indicator = control.part("valueIndicatorItem");
        QVERIFY(!indicator || !indicator->isVisible());
        finger.release();
    }
}

static int objectsBelow(QObject *object)
{
    const auto *item = qobject_cast<QQuickItem *>(object);
    int count = int(object->findChildren<QObject *>().size());
    if (item) {
        const auto children = item->childItems();
        for (QQuickItem *child : children)
            count += 1 + objectsBelow(child);
    }
    return count;
}

static int layoutMessages = 0;
static QtMessageHandler previousHandler = nullptr;

static void countLayoutMessages(QtMsgType type, const QMessageLogContext &context,
                                const QString &text)
{
    if (qstrcmp(context.category, "qt.quick.layouts") == 0)
        ++layoutMessages;
    else
        previousHandler(type, context, text);
}

void tst_SliderInput::valueFromOutsideCostsNothing_data()
{
    QTest::addColumn<QByteArray>("more");
    QTest::newRow("continuous") << QByteArray("secondaryTrackValue: top.model + 10\n");
    QTest::newRow("discrete") << QByteArray("stepSize: 1; label: Math.round(control.value)\n");
}

// A player's place, several times a second: the thumb and the track move, and no object is
// made, no size that a layout asks for changes and no layout is done again. The layout's own
// log tells the last (QT_LOGGING_RULES qt.quick.layouts).
void tst_SliderInput::valueFromOutsideCostsNothing()
{
    QFETCH(QByteArray, more);
    SCENE("property real model: 5\n"
          "ColumnLayout { anchors.fill: parent\n"
          "Text { text: \"a\" }\n"
          + slider("value: top.model; Layout.fillWidth: true\n" + more)
          + "Item { objectName: \"other\"; implicitHeight: 10 } }");
    scene.step(0);
    Pointer::waitForFrame(window);

    QLoggingCategory::setFilterRules(QStringLiteral("qt.quick.layouts.debug=true"));
    previousHandler = qInstallMessageHandler(countLayoutMessages);
    const auto quiet = qScopeGuard([] {
        qInstallMessageHandler(previousHandler);
        QLoggingCategory::setFilterRules(QString());
    });

    // the counter hears a layout
    layoutMessages = 0;
    scene.find(QStringLiteral("other"))->setImplicitHeight(20);
    Pointer::waitForFrame(window);
    QVERIFY(layoutMessages > 0);
    Pointer::waitForFrame(window);

    layoutMessages = 0;
    const int objects = objectsBelow(scene.root());
    QSignalSpy widths(control.item, SIGNAL(implicitWidthChanged()));
    QSignalSpy heights(control.item, SIGNAL(implicitHeightChanged()));
    QSignalSpy colors(control.motion(), SIGNAL(colorsChanged()));
    QSignalSpy overlays(control.motion(), SIGNAL(overlayChanged()));
    const double before = control.shown();
    for (int i = 1; i <= 40; ++i) {
        scene.root()->setProperty("model", 5 + i);
        scene.step(20);
        Pointer::waitForFrame(window);
    }
    scene.step(75);
    QVERIFY(control.shown() > before + 30);
    QCOMPARE(layoutMessages, 0);
    QCOMPARE(objectsBelow(scene.root()), objects);
    QCOMPARE(widths.count() + heights.count() + colors.count() + overlays.count(), 0);
    QVERIFY(!control.part("valueIndicatorItem"));
    QVERIFY(!control.animating());
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_SliderInput>(argc, argv);
}
#include "tst_sliderinput.moc"
