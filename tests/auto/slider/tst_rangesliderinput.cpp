// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include <QtQuick/QQuickWindow>
#include <QtGui/QAccessible>
#include <QtGui/QPointingDevice>
#include <QtGui/QStyleHints>
#include <QtTest/QSignalSpy>

#include <cmath>

// The RangeSlider under a mouse, a finger, the keyboard and an assistive technology, on the
// test's own clock. What is drawn at a moment is tested as numbers in
// tst_rangeslidermotion.cpp, what the two sliders have in common in tst_sliderinput.cpp.
//
// Every slider here is 248 wide and begins at x = 100: its thumbs go from 124 to 324, so a
// value of 0 to 100 has 2 pixels for each.
//
// The source: range_slider.dart:1521-1680 for what happens (RS), and the recognizers of the
// framework for when, as in tst_sliderinput.cpp.
class tst_RangeSliderInput : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();

    void mouse();
    void fingerTap();
    void fingerHeldThenDragged();
    void fingerDragged();
    void bothThumbsAtRest_data();
    void bothThumbsAtRest();
    void pressOnBothThumbs();
    void quickDragOntoBoth_data();
    void quickDragOntoBoth();
    void bothThumbsWithAFinger();
    void tapOnBothThumbs();
    void separation();
    void separationAtTheEnds();
    void separationNotAtATap();
    void discrete();
    void discreteThumbsMeet_data();
    void discreteThumbsMeet();
    void releaseWithoutAMove_data();
    void releaseWithoutAMove();
    void rightToLeft();
    void secondFinger();
    void keyDuringADrag();
    void fromAboveTo();

    void listTakesAFinger_data();
    void listTakesAFinger();
    void sliderKeepsASidewaysDrag();
    void sliderKeepsTheMouse_data();
    void sliderKeepsTheMouse();
    void takenAwayDuringADrag_data();
    void takenAwayDuringADrag();
    void positionAgreesAfterTheEnd_data();
    void positionAgreesAfterTheEnd();
    void destroyedInAHandler_data();
    void destroyedInAHandler();

    void liveIsFalse();
    void valueSetDuringADrag();
    void bindingsOfTheValuesStay();

    void keys_data();
    void keys();
    void keysKeepTheThumbsApart();
    void tabReachesBothThumbs();
    void pressTakesTheFocus_data();
    void pressTakesTheFocus();
    void directionLeavesTheFocus_data();
    void directionLeavesTheFocus();
    void focusOfAFingerShowsWithAKey();
    void assistiveTechnology();

    void overlayOfAPress();
    void hoverLeaves();
    void hoverAfterAPress_data();
    void hoverAfterAPress();
    void topThumb();
    void valueIndicators();
    void valueIndicatorsWithoutATap();
    void valueIndicatorsOverlap();
    void valueIndicatorsPushedTogether_data();
    void valueIndicatorsPushedTogether();
    void valueIndicatorsTextScale();
    void valueIndicatorNeedsALabelAndSteps();
    void disabled();
    void settle();

private:
    QPointingDevice *m_touch = nullptr;
};

static QByteArray inWindow(const QByteArray &qml)
{
    return "import QtQuick.Controls\nItem { id: top; width: 500; height: 300\n"
           "Theme.platform: Theme.MacOS\nTheme.brightness: Theme.Light\n" + qml + "\n}";
}

// A slider that writes down what it tells, in the order an app hears it
static QByteArray slider(const QByteArray &more = QByteArray(),
                         const QByteArray &values = "first.value: 20; second.value: 80\n")
{
    return "RangeSlider { id: control; objectName: \"control\"; x: 100; y: 100; width: 248\n"
           "property string log; to: 100\n"
           "function note(what: string) { control.log += (control.log ? \" \" : \"\") + what }\n"
           + values
           + "first.onValueChanged: note(\"first=\" + Math.round(control.first.value))\n"
           "second.onValueChanged: note(\"second=\" + Math.round(control.second.value))\n"
           "first.onMoved: note(control.first.pressed ? \"moved\" : \"moved-unpressed\")\n"
           "second.onMoved: note(control.second.pressed ? \"moved\" : \"moved-unpressed\")\n"
           "first.onPressedChanged: note(control.first.pressed ? \"first-down\" : \"first-up\")\n"
           "second.onPressedChanged: note(control.second.pressed ? \"second-down\" "
           ": \"second-up\")\n"
           "onChangeStarted: note(\"started\")\n"
           "onChangeEnded: note(\"ended\")\n" + more + "}";
}

static const char *const together = "first.value: 50; second.value: 50\n";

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
    explicit Control(const SteppedScene &scene)
        : item(scene.find(QStringLiteral("control")))
    {
    }
    QObject *node(const char *name) const { return item->property(name).value<QObject *>(); }
    double value(const char *name) const { return node(name)->property("value").toDouble(); }
    double first() const { return value("first"); }
    double second() const { return value("second"); }
    QQuickItem *part(const char *name) const { return item->property(name).value<QQuickItem *>(); }
    QQuickItem *track(const char *name) const
    {
        return part("trackItem")->property(name).value<QQuickItem *>();
    }
    // The value a thumb is drawn at, from 0 to 100, from right to left as far from the other end
    // (RS:1716-1722)
    double shown(const char *thumb) const
    {
        const QQuickItem *handle = part(thumb);
        const double start = item->property("stepSize").toDouble() > 0 ? 26.0 : 24.0;
        const double way = (handle->x() + handle->width() / 2 - start) / (248.0 - 2 * start);
        return (item->property("mirrored").toBool() ? 1.0 - way : way) * 100.0;
    }
    QObject *motion() const { return item->property("motion").value<QObject *>(); }
    bool animating() const { return motion()->property("animating").toBool(); }
    bool agrees() const
    {
        return std::abs(shown("firstThumbItem") - first()) < 1e-6
                && std::abs(shown("secondThumbItem") - second()) < 1e-6
                && std::abs(node("first")->property("position").toDouble() * 100 - first()) < 1e-6
                && std::abs(node("second")->property("position").toDouble() * 100 - second())
                < 1e-6;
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

static QAccessibleInterface *accessible(QObject *object)
{
    return QAccessible::queryAccessibleInterface(object);
}

void tst_RangeSliderInput::initTestCase()
{
    m_touch = QTest::createTouchDevice();
    // the first window makes the application active, which a scene takes for a loss
    SteppedScene scene("Item { width: 10; height: 10 }");
    QVERIFY(scene.isValid());
    (void)QTest::qWaitFor([] {
        return QGuiApplication::applicationState() == Qt::ApplicationActive;
    }, 1000);
}

// The nearer thumb, at once, and the start before the value (RS:1521-1571)
void tst_RangeSliderInput::mouse()
{
    SCENE(slider());
    Pointer mouse(window, nullptr);
    mouse.press(at(30));
    SKIP_IF_ACTIVATION_LOST(scene);
    TOLD("first-down started first=30 moved");
    mouse.move({ 20, 0 });
    TOLD("first=40 moved");
    mouse.release();
    TOLD("first-up ended");
    QVERIFY(control.agrees());
    QVERIFY(!control.item->keepMouseGrab());

    mouse.press(at(70));
    TOLD("second-down started second=70 moved");
    mouse.release();
    TOLD("second-up ended");
    // at its place: an interaction without a change
    mouse.press(at(70));
    mouse.release();
    TOLD("second-down started second-up ended");
    QCOMPARE(control.first(), 40.0);
    // another button is none
    QTest::mouseClick(window, Qt::RightButton, Qt::NoModifier, at(10));
    TOLD("");
}

void tst_RangeSliderInput::fingerTap()
{
    SCENE(slider());
    Pointer finger(window, m_touch);
    finger.press(at(60));
    TOLD("second-down");
    scene.step(0);
    scene.step(99);
    TOLD("");
    finger.release();
    TOLD("started second=60 moved second-up ended");
    QVERIFY(control.agrees());
    QVERIFY(!control.item->keepTouchGrab());
}

// Unlike a Slider's, the thumb goes to the finger itself with the first move of the drag
// (RS:1578, 1604)
void tst_RangeSliderInput::fingerHeldThenDragged()
{
    SCENE(slider());
    Pointer finger(window, m_touch);
    finger.press(at(30));
    scene.step(0);
    scene.step(100);
    TOLD("first-down started first=30 moved");
    finger.move({ 18, 0 });
    TOLD("");
    finger.move({ 2, 0 }); // the drag begins: DragStartBehavior.start
    TOLD("");
    finger.move({ 2, 0 });
    TOLD("first=41 moved");
    finger.release();
    TOLD("first-up ended");
}

void tst_RangeSliderInput::fingerDragged()
{
    SCENE(slider());
    Pointer finger(window, m_touch);
    finger.press(at(20));
    finger.move({ 16, 0 });
    TOLD("first-down");
    finger.move({ 4, 0 });
    TOLD("started first=30 moved");
    finger.move({ -10, 0 });
    TOLD("first=25 moved");
    finger.release();
    TOLD("first-up ended");
    QVERIFY(control.agrees());
}

void tst_RangeSliderInput::bothThumbsAtRest_data()
{
    QTest::addColumn<bool>("right");
    QTest::addColumn<bool>("mirrored");
    for (bool right : { false, true }) {
        for (bool mirrored : { false, true })
            QTest::addRow("%s%s", right ? "right" : "left", mirrored ? ", mirrored" : "")
                    << right << mirrored;
    }
}

// The direction decides (RS:717-754, 1580-1605), and the thumbs come no closer than 8 pixels
void tst_RangeSliderInput::bothThumbsAtRest()
{
    QFETCH(bool, right);
    QFETCH(bool, mirrored);
    SCENE(slider(mirrored ? "LayoutMirroring.enabled: true\n" : "", together));
    Pointer mouse(window, nullptr);
    mouse.press(at(50));
    SKIP_IF_ACTIVATION_LOST(scene);
    TOLD("");
    QVERIFY(!control.node("first")->property("pressed").toBool());
    // up and down says nothing
    mouse.move({ 0, 6 });
    TOLD("");
    mouse.move({ right ? 2 : -2, 0 });
    if (right != mirrored)
        TOLD("second-down started second=54 moved");
    else
        TOLD("first-down started first=46 moved");
    mouse.move({ right ? 18 : -18, 0 });
    NEAR(right != mirrored ? control.second() - 60.0 : control.first() - 40.0, 0.0, 1e-9);
    mouse.release();
    QVERIFY(control.told().endsWith(QLatin1String("-up ended")));
    QVERIFY(control.agrees());
}

void tst_RangeSliderInput::pressOnBothThumbs()
{
    SCENE(slider("", together));
    Pointer mouse(window, nullptr);
    mouse.press(at(50));
    SKIP_IF_ACTIVATION_LOST(scene);
    mouse.release();
    TOLD("");
    QVERIFY(!control.item->keepMouseGrab());
    scene.step(0);
    scene.step(200);
    QVERIFY(!control.animating());
}

void tst_RangeSliderInput::quickDragOntoBoth_data()
{
    QTest::addColumn<bool>("goesOn");
    QTest::newRow("released there") << false;
    QTest::newRow("goes on") << true;
}

// The finger was on the first thumb alone when it came down, and is near to both when the drag
// begins: none is chosen (RS:1641-1643), and the direction of the next move decides
void tst_RangeSliderInput::quickDragOntoBoth()
{
    QFETCH(bool, goesOn);
    SCENE(slider("", "first.value: 45; second.value: 55\n"));
    Pointer finger(window, m_touch);
    finger.press(at(38));
    TOLD("first-down");
    finger.move({ 16, 0 });
    finger.move({ 8, 0 });
    TOLD("");
    if (goesOn) {
        finger.move({ 2, 0 });
        TOLD("second-down first-up started second=51 moved");
    }
    finger.release();
    if (goesOn)
        TOLD("second-up ended");
    else
        TOLD("first-up");
    QCOMPARE(control.first(), 45.0);
    QCOMPARE(control.second(), goesOn ? 51.0 : 55.0);
    QVERIFY(control.agrees());
    QVERIFY(!control.item->keepTouchGrab());
    scene.step(0);
    scene.step(200);
    QVERIFY(!control.animating());
    finger.press(at(10));
    finger.release();
    TOLD("first-down started first=10 moved first-up ended");
}

// The finger has gone 18 pixels before its direction is asked, and is still near to both
void tst_RangeSliderInput::bothThumbsWithAFinger()
{
    SCENE(slider("", together));
    Pointer finger(window, m_touch);
    finger.press(at(50));
    scene.step(0);
    scene.step(200);
    TOLD("");
    QVERIFY(!control.animating());
    finger.move({ -19, 0 });
    TOLD("");
    finger.move({ -1, 0 });
    TOLD("first-down started first=40 moved");
    finger.release();
    TOLD("first-up ended");
}

// A tap on both is nothing, and the next press is one again
void tst_RangeSliderInput::tapOnBothThumbs()
{
    SCENE(slider("", together));
    Pointer finger(window, m_touch);
    finger.press(at(50));
    finger.release();
    TOLD("");
    QVERIFY(!control.animating());
    finger.press(at(10));
    finger.release();
    TOLD("first-down started first=10 moved first-up ended");
}

// minThumbSeparation (RS:1150-1151, 1606-1615, 2345): 8 pixels are 4
void tst_RangeSliderInput::separation()
{
    SCENE(slider());
    Pointer mouse(window, nullptr);
    mouse.press(at(20));
    SKIP_IF_ACTIVATION_LOST(scene);
    mouse.move({ 150, 0 });
    NEAR(control.first(), 76.0, 1e-9);
    QCOMPARE(control.second(), 80.0);
    QVERIFY(control.agrees());
    mouse.release();
    NEAR(control.first(), 76.0, 1e-9);
}

// There is no room for it: the first one stays at the start of the range (RS:1509-1515, 1616)
void tst_RangeSliderInput::separationAtTheEnds()
{
    SCENE(slider("", "first.value: 0; second.value: 2\n"));
    Pointer mouse(window, nullptr);
    mouse.press(at(2));
    SKIP_IF_ACTIVATION_LOST(scene);
    mouse.move({ -3, 0 });
    QCOMPARE(control.first(), 0.0);
    QCOMPARE(control.second(), 2.0);
    mouse.release();
    QVERIFY(control.agrees());
}

// RS:1552: a tap asks no distance
void tst_RangeSliderInput::separationNotAtATap()
{
    SCENE(slider("", "first.value: 40; second.value: 60\n"));
    Pointer mouse(window, nullptr);
    mouse.press(at(49));
    SKIP_IF_ACTIVATION_LOST(scene);
    mouse.release();
    QCOMPARE(control.first(), 49.0);
    mouse.press(at(72));
    mouse.release();
    QCOMPARE(control.second(), 72.0);
    mouse.press(at(61)); // 12 from both
    mouse.release();
    QCOMPARE(control.second(), 61.0);
}

// With steps the thumbs may meet, and the first takes 75 ms to each (RS:1155-1184)
void tst_RangeSliderInput::discrete()
{
    SCENE(slider("stepSize: 20\n"));
    Pointer mouse(window, nullptr);
    mouse.press(at(20));
    SKIP_IF_ACTIVATION_LOST(scene);
    TOLD("first-down started");
    mouse.move({ 38, 0 });
    TOLD("first=40 moved");
    NEAR(control.shown("firstThumbItem"), 20.0, 1e-6);
    scene.step(0);
    scene.step(75);
    NEAR(control.shown("firstThumbItem"), 40.0, 1e-6);
    mouse.move({ 130, 0 });
    TOLD("first=80 moved");
    mouse.release();
    TOLD("first-up ended");
    scene.step(75);
    QVERIFY(control.agrees());
}

void tst_RangeSliderInput::discreteThumbsMeet_data()
{
    QTest::addColumn<bool>("isFirst");
    QTest::newRow("first") << true;
    QTest::newRow("second") << false;
}

// Steps of 2 pixels: no distance is kept (RS:1150-1151), and a pointer that has gone on beyond
// the other thumb takes this one no further, not even while it is held
void tst_RangeSliderInput::discreteThumbsMeet()
{
    QFETCH(bool, isFirst);
    SCENE(slider("stepSize: 1\n"));
    Pointer mouse(window, nullptr);
    mouse.press(at(isFirst ? 20 : 80));
    SKIP_IF_ACTIVATION_LOST(scene);
    mouse.move({ isFirst ? 150 : -150, 0 });
    const double other = isFirst ? 80.0 : 20.0;
    for (bool released : { false, true }) {
        if (released)
            mouse.release();
        scene.step(0);
        scene.step(75);
        NEAR(control.shown(isFirst ? "firstThumbItem" : "secondThumbItem"), other, 1e-6);
        QCOMPARE(control.first(), other);
        QCOMPARE(control.second(), other);
    }
}

void tst_RangeSliderInput::releaseWithoutAMove_data() { pressTakesTheFocus_data(); }

// The end of a gesture has no place of its own (RS:1624-1651), also when the other thumb has
// come closer than a drag may
void tst_RangeSliderInput::releaseWithoutAMove()
{
    QFETCH(bool, finger);
    SCENE(slider());
    Pointer pointer(window, finger ? m_touch : nullptr);
    pointer.press(at(20));
    SKIP_IF_ACTIVATION_LOST(scene);
    pointer.move({ 20, 0 });
    pointer.move({ 20, 0 });
    QCOMPARE(control.first(), 40.0);
    control.node("second")->setProperty("value", 42.0);
    pointer.release();
    QCOMPARE(control.first(), 40.0);
    QCOMPARE(control.second(), 42.0);
    QVERIFY(control.agrees());
}

void tst_RangeSliderInput::rightToLeft()
{
    SCENE(slider("LayoutMirroring.enabled: true\n"));
    // 20 is where 80 was
    Pointer mouse(window, nullptr);
    mouse.press(at(90));
    SKIP_IF_ACTIVATION_LOST(scene);
    TOLD("first-down started first=10 moved");
    mouse.move({ -150, 0 });
    NEAR(control.first(), 76.0, 1e-9);
    mouse.release();
    QCOMPARE(control.part("secondThumbItem")->x() + 10, 24.0 + 40.0);
}

// One interaction at a time (RS:1522-1524): Qt's own slider moves a thumb with each finger
void tst_RangeSliderInput::secondFinger()
{
    SCENE(slider());
    Pointer finger(window, m_touch);
    finger.press(at(10));
    finger.move({ 20, 0 });
    control.told();
    QTest::touchEvent(window, m_touch).stationary(0).press(1, at(90), window);
    QTest::touchEvent(window, m_touch).stationary(0).move(1, at(70), window);
    Pointer::waitForFrame(window);
    QTest::touchEvent(window, m_touch).stationary(0).release(1, at(70), window);
    TOLD("");
    finger.move({ 20, 0 });
    TOLD("first=30 moved");
    finger.release();
    TOLD("first-up ended");
}

void tst_RangeSliderInput::keyDuringADrag()
{
    SCENE(slider());
    Pointer mouse(window, nullptr);
    mouse.press(at(30));
    SKIP_IF_ACTIVATION_LOST(scene);
    control.told();
    QTest::keyClick(window, Qt::Key_Right);
    TOLD("");
    mouse.move({ 20, 0 });
    mouse.release();
    TOLD("first=40 moved first-up ended");
}

// The range runs the other way, as that of Qt's RangeSlider; the source asserts min <= max
void tst_RangeSliderInput::fromAboveTo()
{
    SCENE(slider("", "first.value: 80; second.value: 20\n").replace("to: 100", "from: 100; to: 0"));
    QCOMPARE(control.first(), 80.0);
    QCOMPARE(control.second(), 20.0);
    QCOMPARE(control.part("firstThumbItem")->x() + 10, 24.0 + 40.0);
    QCOMPARE(control.part("secondThumbItem")->x() + 10, 24.0 + 160.0);
    Pointer mouse(window, nullptr);
    mouse.press(at(30));
    SKIP_IF_ACTIVATION_LOST(scene);
    TOLD("first-down started first=70 moved");
    mouse.move({ 150, 0 });
    NEAR(control.first(), 24.0, 1e-9);
    mouse.release();
    TOLD("first=24 moved first-up ended");
    QTest::keyClick(window, Qt::Key_Left);
    NEAR(control.first(), 29.0, 1e-9);
    control.part("secondThumbItem")->forceActiveFocus();
    QTest::keyClick(window, Qt::Key_Right);
    NEAR(control.second(), 15.0, 1e-9);
    TOLD("first=29 moved-unpressed second=15 moved-unpressed");
}

void tst_RangeSliderInput::listTakesAFinger_data()
{
    QTest::addColumn<bool>("flickable");
    QTest::addColumn<bool>("both");
    for (bool flickable : { true, false }) {
        for (bool both : { false, true })
            QTest::addRow("%s, %s", flickable ? "Flickable" : "DragHandler",
                          both ? "no thumb chosen" : "one thumb")
                    << flickable << both;
    }
}

// The list gets it, no value changes, and the next press works: a press that chose no thumb
// is not pressed in the template, which says nothing of its end
void tst_RangeSliderInput::listTakesAFinger()
{
    QFETCH(bool, flickable);
    QFETCH(bool, both);
    const QByteArray inside = both ? slider("", together) : slider();
    const QByteArray list = flickable
            ? "Flickable { objectName: \"list\"; anchors.fill: parent; contentHeight: 1000\n"
                    + inside + "}"
            : "Item { objectName: \"list\"; anchors.fill: parent; property real contentY: -rows.y\n"
              "Item { id: rows; width: parent.width; height: 1000\n" + inside + "}\n"
              "DragHandler { target: rows; xAxis.enabled: false\n"
              "grabPermissions: PointerHandler.CanTakeOverFromAnything } }";
    SCENE(list);
    QQuickItem *scrolled = scene.find(QStringLiteral("list"));
    Pointer finger(window, m_touch);
    finger.press(at(50));
    for (int i = 0; i < 20; ++i)
        finger.move({ 0, -3 });
    QVERIFY(scrolled->property("contentY").toReal() > 20);
    finger.release();
    if (both)
        TOLD("");
    else
        TOLD("second-down second-up");
    // until the list rests
    for (int i = 0; i < 40; ++i)
        scene.step(100);
    TOLD("");
    QVERIFY(control.agrees());
    QVERIFY(!control.animating());

    const QPointF place = control.item->mapToScene({ 24.0 + 2 * 10, 24.0 });
    finger.press(place.toPoint());
    finger.release();
    TOLD("first-down started first=10 moved first-up ended");
}

void tst_RangeSliderInput::sliderKeepsASidewaysDrag()
{
    SCENE("Flickable { objectName: \"list\"; anchors.fill: parent; contentHeight: 1000\n"
          + slider("", together) + "}");
    Pointer finger(window, m_touch);
    finger.press(at(50));
    for (int i = 0; i < 6; ++i)
        finger.move({ 5, 1 });
    for (int i = 0; i < 20; ++i)
        finger.move({ 0, -3 });
    QCOMPARE(scene.find(QStringLiteral("list"))->property("contentY").toReal(), 0.0);
    QCOMPARE(control.second(), 65.0);
    finger.release();
    QVERIFY(control.told().endsWith(QLatin1String("second-up ended")));
}

void tst_RangeSliderInput::sliderKeepsTheMouse_data()
{
    QTest::addColumn<bool>("both");
    QTest::newRow("one thumb") << false;
    QTest::newRow("no thumb chosen") << true;
}

// A list around it takes no drag of a mouse, as with Qt's RangeSlider
void tst_RangeSliderInput::sliderKeepsTheMouse()
{
    QFETCH(bool, both);
    SCENE("Flickable { objectName: \"list\"; anchors.fill: parent; contentHeight: 1000\n"
          "acceptedButtons: Qt.LeftButton\n"
          + (both ? slider("", together) : slider()) + "}");
    Pointer mouse(window, nullptr);
    mouse.press(at(50));
    SKIP_IF_ACTIVATION_LOST(scene);
    for (int i = 0; i < 20; ++i)
        mouse.move({ 0, -3 });
    mouse.move({ 10, 0 });
    QCOMPARE(control.second(), 55.0);
    QCOMPARE(scene.find(QStringLiteral("list"))->property("contentY").toReal(), 0.0);
    mouse.release();
    QVERIFY(control.told().endsWith(QLatin1String("second-up ended")));
    QVERIFY(!control.item->keepMouseGrab());
}

void tst_RangeSliderInput::takenAwayDuringADrag_data()
{
    QTest::addColumn<bool>("live");
    QTest::addColumn<bool>("canceled");
    for (bool live : { true, false }) {
        for (bool canceled : { true, false })
            QTest::addRow("%s, %s", live ? "live" : "not live",
                          canceled ? "canceled touch" : "disabled")
                    << live << canceled;
    }
}

// onCancel (RS:1062, 1649-1651): the value the user saw last counts
void tst_RangeSliderInput::takenAwayDuringADrag()
{
    QFETCH(bool, live);
    QFETCH(bool, canceled);
    SCENE(slider(live ? "" : "live: false\n"));
    Pointer finger(window, m_touch);
    finger.press(at(70));
    finger.move({ -20, 0 });
    finger.move({ -10, 0 });
    NEAR(control.shown("secondThumbItem"), 55.0, 1e-6);
    control.told();
    if (canceled) {
        QTouchEvent cancel(QEvent::TouchCancel, m_touch);
        QCoreApplication::sendEvent(window, &cancel);
    } else {
        control.item->setEnabled(false);
    }
    QCOMPARE(control.told(), live ? QStringLiteral("second-up ended")
                                  : QStringLiteral("second-up second=55 ended"));
    QCOMPARE(control.second(), 55.0);
    QVERIFY(control.agrees());
    finger.release();
    TOLD("");
    control.item->setEnabled(true);
    finger.press(at(10));
    finger.release();
    TOLD("first-down started first=10 moved first-up ended");
}

void tst_RangeSliderInput::positionAgreesAfterTheEnd_data()
{
    QTest::addColumn<QByteArray>("mode");
    QTest::addColumn<bool>("live");
    QTest::addColumn<bool>("inverted");
    for (const char *mode : { "NoSnap", "SnapAlways", "SnapOnRelease" }) {
        for (bool live : { true, false }) {
            for (bool inverted : { false, true })
                QTest::addRow("%s, %s, %s", mode, live ? "live" : "not live",
                              inverted ? "from above to" : "from below to")
                        << QByteArray(mode) << live << inverted;
        }
    }
}

// The template leaves its position beside the value in some of these: that of a drag that was
// taken away and is worth no new value
void tst_RangeSliderInput::positionAgreesAfterTheEnd()
{
    QFETCH(QByteArray, mode);
    QFETCH(bool, live);
    QFETCH(bool, inverted);
    const QByteArray more = "stepSize: 25; snapMode: RangeSlider." + mode
            + "; live: " + (live ? "true" : "false") + "\n";
    SCENE(slider(more, inverted ? "first.value: 75; second.value: 25\n"
                                : "first.value: 25; second.value: 75\n")
                  .replace("to: 100", inverted ? "from: 100; to: 0" : "to: 100"));
    // a thumb's place on the way, whatever the direction
    const auto drawn = [&control, inverted](const char *thumb) {
        return inverted ? 100.0 - control.shown(thumb) : control.shown(thumb);
    };
    Pointer finger(window, m_touch);
    for (bool isFirst : { true, false }) {
        const char *thumb = isFirst ? "firstThumbItem" : "secondThumbItem";
        finger.press(at(isFirst ? 10 : 90));
        finger.move({ isFirst ? 20 : -20, 0 });
        finger.move({ isFirst ? 20 : -20, 0 });
        scene.step(0);
        scene.step(75);
        const double reached = inverted == isFirst ? 70.0 : 30.0;
        if (mode != "SnapAlways")
            NEAR(drawn(thumb), reached, 1.01);
        control.item->ungrabTouchPoints();
        scene.step(0);
        scene.step(75);
        const double value = isFirst ? control.first() : control.second();
        // drawn at the nearest step (RS:1159), whatever Qt's snapMode leaves as the value
        NEAR(drawn(thumb), std::round(value / 25) * 25, 1e-6);
        NEAR(control.node(isFirst ? "first" : "second")->property("position").toDouble() * 100,
             inverted ? 100.0 - value : value, 1e-6);
        // the template snaps a live value with SnapAlways only (Qt 6.11.3:
        // QQuickRangeSliderPrivate::handleMove()), and the one that was told last counts
        NEAR(value, live && mode != "SnapAlways" ? reached : std::round(reached / 25) * 25, 1.01);
        finger.release();
    }
}

void tst_RangeSliderInput::destroyedInAHandler_data()
{
    QTest::addColumn<QByteArray>("handler");
    for (const char *handler : { "first.onMoved", "first.onValueChanged", "first.onPressedChanged",
                                 "onChangeStarted", "onChangeEnded" })
        QTest::newRow(handler) << QByteArray(handler);
}

void tst_RangeSliderInput::destroyedInAHandler()
{
    QFETCH(QByteArray, handler);
    for (bool finger : { false, true }) {
        SteppedScene scene(inWindow("Loader { id: loader; objectName: \"loader\"\n"
                                    "anchors.fill: parent\n"
                                    "sourceComponent: Item {\n"
                                    "RangeSlider { objectName: \"control\"\n"
                                    "x: 100; y: 100; width: 248; to: 100\n"
                                    "first.value: 20; second.value: 80\n"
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

void tst_RangeSliderInput::liveIsFalse()
{
    SCENE(slider("live: false\n"));
    Pointer mouse(window, nullptr);
    mouse.press(at(30));
    SKIP_IF_ACTIVATION_LOST(scene);
    TOLD("first-down started moved");
    QCOMPARE(control.first(), 20.0);
    mouse.move({ 20, 0 });
    TOLD("moved");
    NEAR(control.shown("firstThumbItem"), 40.0, 1e-6);
    mouse.release();
    TOLD("first=40 first-up ended");
    QVERIFY(control.agrees());
}

// The thumb stays with the pointer, the other one goes where the app says
void tst_RangeSliderInput::valueSetDuringADrag()
{
    SCENE(slider());
    Pointer mouse(window, nullptr);
    mouse.press(at(30));
    SKIP_IF_ACTIVATION_LOST(scene);
    control.node("first")->setProperty("value", 5.0);
    control.node("second")->setProperty("value", 90.0);
    NEAR(control.shown("firstThumbItem"), 30.0, 1e-6);
    NEAR(control.shown("secondThumbItem"), 90.0, 1e-6);
    mouse.move({ 10, 0 });
    QCOMPARE(control.first(), 35.0);
    mouse.release();
    QVERIFY(control.agrees());
}

void tst_RangeSliderInput::bindingsOfTheValuesStay()
{
    SCENE("property real low: 20\nproperty real high: 80\n"
          + slider("", "first.value: top.low; second.value: top.high\n"));
    Pointer mouse(window, nullptr);
    mouse.press(at(30));
    SKIP_IF_ACTIVATION_LOST(scene);
    mouse.release();
    QCOMPARE(control.first(), 30.0);
    scene.root()->setProperty("low", 10);
    QCOMPARE(control.first(), 10.0);
    scene.root()->setProperty("high", 60);
    QCOMPARE(control.second(), 60.0);
    QVERIFY(control.agrees());
}

void tst_RangeSliderInput::keys_data()
{
    QTest::addColumn<QByteArray>("more");
    QTest::addColumn<bool>("isFirst");
    QTest::addColumn<int>("key");
    QTest::addColumn<double>("expected");
    const QByteArray none;
    // 0.05 everywhere but on iOS (RS:1382-1395), also on macOS, unlike a Slider
    QTest::newRow("first right") << none << true << int(Qt::Key_Right) << 25.0;
    QTest::newRow("first left") << none << true << int(Qt::Key_Left) << 15.0;
    QTest::newRow("first up") << none << true << int(Qt::Key_Up) << 25.0;
    QTest::newRow("first down") << none << true << int(Qt::Key_Down) << 15.0;
    QTest::newRow("second right") << none << false << int(Qt::Key_Right) << 85.0;
    QTest::newRow("second left") << none << false << int(Qt::Key_Left) << 75.0;
    QTest::newRow("second down") << none << false << int(Qt::Key_Down) << 75.0;
    QTest::newRow("ios") << QByteArray("Theme.platform: Theme.IOS\n") << true
                         << int(Qt::Key_Right) << 30.0;
    QTest::newRow("discrete") << QByteArray("stepSize: 20\n") << false << int(Qt::Key_Left)
                              << 60.0;
    const QByteArray mirrored("LayoutMirroring.enabled: true\n");
    QTest::newRow("mirrored right") << mirrored << true << int(Qt::Key_Right) << 15.0;
    QTest::newRow("mirrored left") << mirrored << false << int(Qt::Key_Left) << 85.0;
    QTest::newRow("mirrored up") << mirrored << false << int(Qt::Key_Up) << 85.0;
}

// The change is all that is told (RS:2159-2181), and never pressed
void tst_RangeSliderInput::keys()
{
    QFETCH(QByteArray, more);
    QFETCH(bool, isFirst);
    QFETCH(int, key);
    QFETCH(double, expected);
    SCENE(slider(more));
    control.part(isFirst ? "firstThumbItem" : "secondThumbItem")->forceActiveFocus();
    QTest::keyPress(window, Qt::Key(key));
    NEAR(isFirst ? control.first() : control.second(), expected, 1e-9);
    QCOMPARE(isFirst ? control.second() : control.first(), isFirst ? 80.0 : 20.0);
    QCOMPARE(control.told(), QStringLiteral("%1=%2 moved-unpressed")
                                     .arg(isFirst ? QStringLiteral("first")
                                                  : QStringLiteral("second"))
                                     .arg(std::round(expected)));
    QTest::keyRelease(window, Qt::Key(key));
    TOLD("");
    scene.step(0);
    scene.step(75);
    QVERIFY(control.agrees());
}

void tst_RangeSliderInput::keysKeepTheThumbsApart()
{
    SCENE(slider("", "first.value: 72; second.value: 80\n"));
    control.part("firstThumbItem")->forceActiveFocus();
    QTest::keyClick(window, Qt::Key_Right);
    TOLD("");
    control.part("secondThumbItem")->forceActiveFocus();
    QTest::keyClick(window, Qt::Key_Left);
    TOLD("");
    QCOMPARE(control.first(), 72.0);
    QCOMPARE(control.second(), 80.0);
}

void tst_RangeSliderInput::tabReachesBothThumbs()
{
    SCENE("CheckBox { objectName: \"before\" }\n" + slider()
          + "CheckBox { objectName: \"after\"; y: 200 }\n");
    // macOS without full keyboard access lets Tab reach text fields and lists only
    QStyleHints *hints = QGuiApplication::styleHints();
    const Qt::TabFocusBehavior before = hints->tabFocusBehavior();
    const auto restore = qScopeGuard([hints, before] { hints->setTabFocusBehavior(before); });
    hints->setTabFocusBehavior(Qt::TabFocusAllControls);

    QQuickItem *first = control.part("firstThumbItem");
    QQuickItem *second = control.part("secondThumbItem");
    scene.find(QStringLiteral("before"))->forceActiveFocus();
    QTest::keyClick(window, Qt::Key_Tab);
    QVERIFY(first->hasActiveFocus());
    // the whole circle at once (RS:1798-1813), and no value indicator
    QVERIFY(control.track("focusItem"));
    QCOMPARE(control.track("focusItem")->width(), 48.0);
    QVERIFY(control.track("focusItem")->isVisible());
    QCOMPARE(control.track("focusItem")->x() + 24, first->x() + 10);
    QTest::keyClick(window, Qt::Key_Tab);
    QVERIFY(second->hasActiveFocus());
    QCOMPARE(control.track("focusItem")->x() + 24, second->x() + 10);
    QTest::keyClick(window, Qt::Key_Tab);
    QVERIFY(scene.find(QStringLiteral("after"))->hasActiveFocus());
    QVERIFY(!control.track("focusItem")->isVisible());
    // and back
    QTest::keyClick(window, Qt::Key_Backtab, Qt::ShiftModifier);
    QVERIFY(second->hasActiveFocus());
    QTest::keyClick(window, Qt::Key_Backtab, Qt::ShiftModifier);
    QVERIFY(first->hasActiveFocus());
    QTest::keyClick(window, Qt::Key_Backtab, Qt::ShiftModifier);
    QVERIFY(scene.find(QStringLiteral("before"))->hasActiveFocus());
    TOLD("");
}

void tst_RangeSliderInput::pressTakesTheFocus_data()
{
    QTest::addColumn<bool>("finger");
    QTest::newRow("mouse") << false;
    QTest::newRow("finger") << true;
}

// RS:1537-1543. It shows after a mouse, not after a finger (flutter:
// widgets/focus_manager.dart, FocusHighlightMode)
void tst_RangeSliderInput::pressTakesTheFocus()
{
    QFETCH(bool, finger);
    SCENE("TextField { objectName: \"field\"; width: 200; releaseFocusOnPressOutside: false }\n"
          + slider());
    scene.find(QStringLiteral("field"))->forceActiveFocus();
    Pointer pointer(window, finger ? m_touch : nullptr);
    pointer.press(at(90));
    SKIP_IF_ACTIVATION_LOST(scene);
    pointer.release();
    QVERIFY(control.part("secondThumbItem")->hasActiveFocus());
    pointer.press(at(10));
    pointer.release();
    QVERIFY(control.part("firstThumbItem")->hasActiveFocus());
    QCOMPARE(control.track("focusItem") && control.track("focusItem")->isVisible(), !finger);
}

void tst_RangeSliderInput::directionLeavesTheFocus_data() { pressTakesTheFocus_data(); }

// A drag of which the direction chose the thumb asks for no focus (RS:1580-1605)
void tst_RangeSliderInput::directionLeavesTheFocus()
{
    QFETCH(bool, finger);
    SCENE("TextField { objectName: \"field\"; width: 200; releaseFocusOnPressOutside: false }\n"
          + slider("", together));
    scene.find(QStringLiteral("field"))->forceActiveFocus();
    Pointer pointer(window, finger ? m_touch : nullptr);
    pointer.press(at(50));
    SKIP_IF_ACTIVATION_LOST(scene);
    for (int way : { 19, 1, 5 })
        pointer.move({ way, 0 });
    pointer.release();
    NEAR(control.second(), 62.5, 1e-9);
    QVERIFY(scene.find(QStringLiteral("field"))->hasActiveFocus());
}

void tst_RangeSliderInput::focusOfAFingerShowsWithAKey()
{
    SCENE(slider());
    Pointer finger(window, m_touch);
    finger.press(at(10));
    finger.release();
    QVERIFY(!control.track("focusItem"));
    QTest::keyClick(window, Qt::Key_Right);
    QVERIFY(control.track("focusItem"));
    QVERIFY(control.track("focusItem")->isVisible());
    finger.press(at(10));
    QVERIFY(!control.track("focusItem")->isVisible());
    finger.release();
}

// Two sliders in a group (RS:2055-2155)
void tst_RangeSliderInput::assistiveTechnology()
{
    SCENE(slider("Accessible.name: \"Year\"\n"));
    QAccessibleInterface *group = accessible(control.item);
    QVERIFY(group);
    QCOMPARE(group->role(), QAccessible::Grouping);
    QCOMPARE(group->text(QAccessible::Name), QStringLiteral("Year"));
    QCOMPARE(group->childCount(), 2);
    QCOMPARE(group->child(0), accessible(control.part("firstThumbItem")));
    QCOMPARE(group->child(1), accessible(control.part("secondThumbItem")));

    QAccessibleInterface *first = group->child(0);
    QAccessibleInterface *second = group->child(1);
    for (QAccessibleInterface *thumb : { first, second }) {
        QCOMPARE(thumb->role(), QAccessible::Slider);
        QCOMPARE(thumb->text(QAccessible::Name), QStringLiteral("Year"));
        QVERIFY(thumb->state().focusable);
        QVERIFY(thumb->valueInterface());
        QCOMPARE(thumb->valueInterface()->minimumValue().toDouble(), 0.0);
        QCOMPARE(thumb->valueInterface()->maximumValue().toDouble(), 100.0);
        QVERIFY(thumb->actionInterface());
    }
    QCOMPARE(first->valueInterface()->currentValue().toDouble(), 20.0);
    QCOMPARE(second->valueInterface()->currentValue().toDouble(), 80.0);
    first->actionInterface()->doAction(QAccessibleActionInterface::increaseAction());
    TOLD("first=25 moved-unpressed");
    second->actionInterface()->doAction(QAccessibleActionInterface::decreaseAction());
    TOLD("second=75 moved-unpressed");
    QCOMPARE(second->valueInterface()->currentValue().toDouble(), 75.0);
    first->valueInterface()->setCurrentValue(40);
    QCOMPARE(control.first(), 40.0);
    // and the value it reads goes on to be that of the slider
    control.node("first")->setProperty("value", 30.0);
    QCOMPARE(first->valueInterface()->currentValue().toDouble(), 30.0);
}

// The circle of the thumb that is dragged, 100 ms, and its elevation; it shrinks at the end
void tst_RangeSliderInput::overlayOfAPress()
{
    SCENE(slider());
    Pointer finger(window, m_touch);
    finger.press(at(30));
    scene.step(0);
    scene.step(100);
    scene.step(50);
    QQuickItem *overlay = control.track("firstOverlayItem");
    QVERIFY(overlay);
    QVERIFY(overlay->width() > 0 && overlay->width() < 48);
    scene.step(50);
    QCOMPARE(overlay->width(), 48.0);
    QCOMPARE(overlay->x() + 24, control.part("firstThumbItem")->x() + 10);
    QCOMPARE(control.part("firstThumbItem")->property("elevation").toDouble(), 6.0);
    QCOMPARE(control.part("secondThumbItem")->property("elevation").toDouble(), 1.0);
    QVERIFY(!control.track("secondOverlayItem"));
    finger.release();
    scene.step(50);
    QVERIFY(overlay->isVisible());
    QVERIFY(overlay->width() < 48);
    scene.step(50);
    QVERIFY(!overlay->isVisible());
    QCOMPARE(control.part("firstThumbItem")->property("elevation").toDouble(), 1.0);
    QVERIFY(!control.animating());
}

// With a mouse of the window: the circle shrinks where it was when the mouse leaves
void tst_RangeSliderInput::hoverLeaves()
{
    SCENE(slider());
    QTest::mouseMove(window, at(50));
    scene.step(0);
    scene.step(100);
    QVERIFY(!control.track("firstOverlayItem"));
    QTest::mouseMove(window, at(22));
    scene.step(0);
    scene.step(100);
    QQuickItem *overlay = control.track("firstOverlayItem");
    QVERIFY(overlay);
    QCOMPARE(overlay->width(), 48.0);
    QTest::mouseMove(window, { 300, 280 });
    scene.step(0);
    scene.step(50);
    QVERIFY(overlay->isVisible());
    QVERIFY(overlay->width() < 48);
    scene.step(50);
    QVERIFY(!overlay->isVisible());
    QVERIFY(!control.animating());
}

void tst_RangeSliderInput::hoverAfterAPress_data()
{
    QTest::addColumn<bool>("both");
    QTest::newRow("one thumb") << false;
    QTest::newRow("no thumb chosen") << true;
}

// The circle comes back when the mouse was away, not with its next pixel (RS:1303-1367,
// 1624-1639)
void tst_RangeSliderInput::hoverAfterAPress()
{
    QFETCH(bool, both);
    SCENE(slider("", both ? QByteArray(together) : "first.value: 20; second.value: 80\n"));
    const int place = both ? 50 : 20;
    QTest::mouseMove(window, at(place));
    scene.step(0);
    scene.step(100);
    QQuickItem *overlay = control.track("firstOverlayItem");
    QVERIFY(overlay);
    QCOMPARE(overlay->width(), 48.0);
    QTest::mousePress(window, Qt::LeftButton, Qt::NoModifier, at(place));
    SKIP_IF_ACTIVATION_LOST(scene);
    QTest::mouseRelease(window, Qt::LeftButton, Qt::NoModifier, at(place));
    scene.step(0);
    scene.step(100);
    QVERIFY(!overlay->isVisible());
    QTest::mouseMove(window, at(place) + QPoint(1, 0));
    scene.step(0);
    scene.step(100);
    QVERIFY(!overlay->isVisible());
    QTest::mouseMove(window, { 300, 280 });
    QTest::mouseMove(window, at(place) + QPoint(1, 0));
    scene.step(0);
    scene.step(100);
    QVERIFY(overlay->isVisible());
    QCOMPARE(overlay->width(), 48.0);
}

// The one that was changed last, with a ring where it lies over the other one (RS:1899-1903,
// 2034-2036)
void tst_RangeSliderInput::topThumb()
{
    SCENE(slider("", "first.value: 48; second.value: 52\n"));
    QQuickItem *first = control.part("firstThumbItem");
    QQuickItem *second = control.part("secondThumbItem");
    QVERIFY(second->z() > first->z());
    QVERIFY(second->property("ringed").toBool());
    QVERIFY(!first->property("ringed").toBool());
    Pointer mouse(window, nullptr);
    mouse.press(at(30));
    SKIP_IF_ACTIVATION_LOST(scene);
    QVERIFY(first->z() > second->z());
    QVERIFY(!first->property("ringed").toBool());
    mouse.move({ 26, 0 }); // 43, 18 pixels from the other
    QVERIFY(first->property("ringed").toBool());
    QVERIFY(!second->property("ringed").toBool());
    mouse.move({ -4, 0 }); // 22 pixels: not under it any more
    QVERIFY(!first->property("ringed").toBool());
    mouse.release();
}

static const char *const labels =
        "stepSize: 10; startLabel: \"S\" + control.first.value\n"
        "endLabel: \"E\" + control.second.value\n";

// _RectangularSliderValueIndicatorPathPainter (slider_value_indicator_shape.dart:371-497)
void tst_RangeSliderInput::valueIndicators()
{
    SCENE(slider(labels));
    QVERIFY(!control.part("valueIndicatorsItem"));
    Pointer finger(window, m_touch);
    finger.press(at(20));
    scene.step(0);
    scene.step(100);
    scene.step(100);
    QQuickItem *both = control.part("valueIndicatorsItem");
    QVERIFY(both);
    auto *first = both->property("firstItem").value<QQuickItem *>();
    auto *second = both->property("secondItem").value<QQuickItem *>();
    for (const QQuickItem *indicator : { first, second }) {
        QVERIFY(indicator->isVisible());
        QCOMPARE(indicator->scale(), 1.0);
        const auto *box = indicator->property("boxItem").value<QQuickItem *>();
        const auto *label = indicator->property("labelItem").value<QQuickItem *>();
        const bool isFirst = indicator == first;
        QCOMPARE(label->property("text").toString(),
                 isFirst ? QStringLiteral("S20") : QStringLiteral("E80"));
        const QPointF tip = indicator->mapToScene({ 0, 0 });
        NEAR(tip.x(), 126.0 + (isFirst ? 0.2 : 0.8) * 196.0, 1e-6);
        NEAR(tip.y(), 110.0, 1e-6);
        // bodyLarge is 24 high
        QCOMPARE(box->height(), 40.0);
        NEAR(box->width(), std::max(16.0, label->width()) + 32.0, 1e-6);
        NEAR(box->y(), -48.0, 1e-6);
        NEAR(label->y() + label->height() / 2, -28.0, 1e-6);
        QVERIFY(!indicator->property("ringed").toBool());
    }
    QVERIFY(first->z() > second->z());
    finger.release();
    // half a second in all, and 100 ms to go
    scene.step(300);
    QVERIFY(first->isVisible());
    scene.step(200);
    QVERIFY(!first->isVisible());
    QVERIFY(!second->isVisible());
    QVERIFY(!control.animating());
}

// Without the half second where the direction chose the thumb (RS:1596-1601)
void tst_RangeSliderInput::valueIndicatorsWithoutATap()
{
    SCENE(slider(labels, together));
    Pointer mouse(window, nullptr);
    mouse.press(at(50));
    SKIP_IF_ACTIVATION_LOST(scene);
    mouse.move({ 5, 0 });
    scene.step(0);
    scene.step(100);
    const QQuickItem *both = control.part("valueIndicatorsItem");
    QVERIFY(both);
    QVERIFY(both->property("secondItem").value<QQuickItem *>()->isVisible());
    mouse.release();
    scene.step(100);
    QVERIFY(!both->property("secondItem").value<QQuickItem *>()->isVisible());
}

// RS:1959-2024
void tst_RangeSliderInput::valueIndicatorsOverlap()
{
    SCENE(slider(labels, "first.value: 40; second.value: 50\n"));
    Pointer finger(window, m_touch);
    finger.press(at(60));
    scene.step(0);
    scene.step(100);
    scene.step(100);
    QQuickItem *both = control.part("valueIndicatorsItem");
    QVERIFY(both);
    auto *first = both->property("firstItem").value<QQuickItem *>();
    auto *second = both->property("secondItem").value<QQuickItem *>();
    QVERIFY(first->property("fullWidth").toDouble() > 40.0);
    QVERIFY(second->property("ringed").toBool());
    QVERIFY(!first->property("ringed").toBool());
    QVERIFY(second->z() > first->z());
    finger.release();
}

void tst_RangeSliderInput::valueIndicatorsPushedTogether_data()
{
    QTest::addColumn<bool>("mirrored");
    QTest::addColumn<int>("second");
    QTest::addColumn<bool>("ringed");
    for (bool mirrored : { false, true }) {
        const char *const way = mirrored ? "mirrored" : "left to right";
        QTest::addRow("%s, near", way) << mirrored << 66 << true;
        QTest::addRow("%s, far", way) << mirrored << 90 << false;
    }
}

// The edge of the window moves the box of the first thumb towards the other one: they lie on
// each other where the thumbs are farther apart than the halves of the boxes (RS:1960-2005)
void tst_RangeSliderInput::valueIndicatorsPushedTogether()
{
    QFETCH(bool, mirrored);
    QFETCH(int, second);
    QFETCH(bool, ringed);
    const QByteArray label = "\"" + QByteArray(8, 'n') + "\"";
    SCENE(slider("stepSize: 2; startLabel: " + label + "; endLabel: " + label
                         + (mirrored ? "; LayoutMirroring.enabled: true\n" : "\n"),
                 "first.value: 0; second.value: " + QByteArray::number(second) + "\n")
                  .replace("x: 100;", mirrored ? "x: 252;" : "x: 0;"));
    Pointer finger(window, m_touch);
    const QQuickItem *handle = control.part("secondThumbItem");
    finger.press(handle->mapToScene({ 10, 10 }).toPoint());
    scene.step(0);
    scene.step(100);
    scene.step(100);
    QCOMPARE(control.second(), double(second));
    const QQuickItem *both = control.part("valueIndicatorsItem");
    QVERIFY(both);
    auto *firstBox = both->property("firstItem").value<QQuickItem *>();
    auto *secondBox = both->property("secondItem").value<QQuickItem *>();
    const double width = firstBox->property("fullWidth").toDouble();
    const double apart = second / 100.0 * 196.0;
    QVERIFY(width < apart);
    QVERIFY((firstBox->property("shift").toDouble() > 0.0) != mirrored);
    QVERIFY(std::abs(firstBox->property("shift").toDouble()) > 8.0);
    QCOMPARE(secondBox->property("shift").toDouble(), 0.0);
    QCOMPARE(secondBox->property("ringed").toBool(), ringed);
    // as the boxes lie in the window
    const auto rect = [](const QQuickItem *indicator) {
        const auto *box = indicator->property("boxItem").value<QQuickItem *>();
        return box->mapRectToScene(box->boundingRect());
    };
    QCOMPARE(rect(firstBox).intersects(rect(secondBox)), ringed);
    finger.release();
}

// The scale of the app without the Slider's limit of 1.3 (RS:856-859, 874), for the text, the
// least width and the height
void tst_RangeSliderInput::valueIndicatorsTextScale()
{
    SCENE(slider("stepSize: 10; startLabel: \"i\"; endLabel: \"i\"; Theme.textScale: 2\n"));
    Pointer finger(window, m_touch);
    finger.press(at(20));
    scene.step(0);
    scene.step(100);
    scene.step(100);
    const QQuickItem *both = control.part("valueIndicatorsItem");
    QVERIFY(both);
    const auto *first = both->property("firstItem").value<QQuickItem *>();
    const auto *box = first->property("boxItem").value<QQuickItem *>();
    const auto *label = first->property("labelItem").value<QQuickItem *>();
    QCOMPARE(label->property("font").value<QFont>().pixelSize(), 32);
    QVERIFY(label->width() < 32.0);
    QCOMPARE(box->width(), 64.0);
    QCOMPARE(box->height(), 64.0);
    finger.release();
}

void tst_RangeSliderInput::valueIndicatorNeedsALabelAndSteps()
{
    for (const char *more : { "stepSize: 10\n", "startLabel: \"a\"; endLabel: \"b\"\n" }) {
        SCENE(slider(more));
        Pointer finger(window, m_touch);
        finger.press(at(20));
        scene.step(0);
        scene.step(100);
        scene.step(100);
        const QQuickItem *both = control.part("valueIndicatorsItem");
        QVERIFY(!both || !both->property("firstItem").value<QQuickItem *>()->isVisible());
        finger.release();
    }
}

void tst_RangeSliderInput::disabled()
{
    SCENE(slider("enabled: false\n"));
    Pointer mouse(window, nullptr);
    mouse.press(at(30));
    mouse.move({ 20, 0 });
    mouse.release();
    Pointer finger(window, m_touch);
    finger.press(at(30));
    finger.release();
    TOLD("");
    QCOMPARE(control.first(), 20.0);
    const QObject *motion = control.motion();
    QCOMPARE(control.part("firstThumbItem")->property("color"), motion->property("thumbColor"));
}

void tst_RangeSliderInput::settle()
{
    SCENE(slider("stepSize: 20\n"));
    control.node("first")->setProperty("value", 60.0);
    scene.step(0);
    QVERIFY(control.animating());
    QVERIFY(QMetaObject::invokeMethod(control.item, "settle"));
    QVERIFY(!control.animating());
    QVERIFY(control.agrees());

    // no thumb of the new row has been chosen: the second one is above, and no circle is left
    Pointer finger(window, m_touch);
    finger.press(at(60));
    finger.release();
    QVERIFY(control.motion()->property("firstOnTop").toBool());
    QVERIFY(QMetaObject::invokeMethod(control.item, "settle"));
    QVERIFY(!control.motion()->property("firstOnTop").toBool());
    QVERIFY(!control.motion()->property("firstOverlayShown").toBool());
    QVERIFY(!control.animating());
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_RangeSliderInput>(argc, argv);
}
#include "tst_rangesliderinput.moc"
