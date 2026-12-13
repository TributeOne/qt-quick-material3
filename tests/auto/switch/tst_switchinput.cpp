// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include <QtQuick/QQuickWindow>
#include <QtGui/QPointingDevice>
#include <QtGui/QVector4D>
#include <QtTest/QSignalSpy>
#include <QtCore/QHash>

#include <cmath>

// The Switch and the switch of a SwitchListTile under a mouse and a finger, on the test's own
// clock: a tap, a held press, a drag and what takes them away, with the signals Qt's buttons
// have. What is drawn at a moment is tested as numbers in tst_switchmotion.cpp.
//
// The source: a drag begins after 18 pixels with a finger and 1 with a mouse (flutter:
// gestures/events.dart:2552-2562, gestures/constants.dart:65, 103), the way up to there is
// not counted (switch.dart:677), 20 pixels are the whole way (switch.dart:834-858), and the
// position at the release decides (switch.dart:860-874). A tap is lost after 18 pixels in any
// direction (flutter: gestures/recognizer.dart:721-737).
class tst_SwitchInput : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void tap_data();
    void tap();
    void heldPress_data();
    void heldPress();
    void drag_data();
    void drag();
    void dragFromRightToLeft();
    void dragBelowTheStart_data();
    void dragBelowTheStart();
    void dragBesideTheSwitch();
    void checkedKeepsItsBinding();
    void appRefuses();
    void group();
    void valueChangesDuringTheDrag();
    void strayedPress_data();
    void strayedPress();
    void pressBecomesADragLate();
    void listTakesThePress_data();
    void listTakesThePress();
    void switchKeepsAHorizontalDrag_data();
    void switchKeepsAHorizontalDrag();
    void switchKeepsADragAt45Degrees();
    void takenAway_data();
    void takenAway();
    void destroyedDuringTheDrag();
    void secondFinger();
    void mouseDuringAFinger();
    void keys_data();
    void keys();
    void hover_data();
    void hover();
    void focus();
    void nothingMovesAtCreation_data();
    void nothingMovesAtCreation();
    void reusedRows_data();
    void reusedRows();
    void tileRipple_data();
    void tileRipple();

private:
    QPointingDevice *m_touch = nullptr;
};

static QByteArray inWindow(const QByteArray &qml)
{
    return "import QtQuick.Controls\n"
           "Item { id: top; width: 400; height: 300; Theme.platform: Theme.MacOS\n"
           "Theme.brightness: Theme.Light\n" + qml + "\n}";
}

static const char *const switchQml = "Switch { objectName: \"control\"; x: 100; y: 100\n";
static const char *const tileQml =
        "SwitchListTile { objectName: \"control\"; x: 20; y: 100; width: 340; title: \"Title\"\n";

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
    // The pixels after which a drag begins
    int slop() const { return device ? 18 : 1; }

    QQuickWindow *window;
    QPointingDevice *device;
    QPoint at;
};

// The control and what it tells
struct Control
{
    explicit Control(const SteppedScene &scene, const QString &name = QStringLiteral("control"))
        : item(scene.find(name)),
          toggled(item, SIGNAL(toggled())),
          clicked(item, SIGNAL(clicked())),
          released(item, SIGNAL(released())),
          canceled(item, SIGNAL(canceled()))
    {
    }

    QQuickItem *box() const { return item->property("indicator").value<QQuickItem *>(); }
    QQuickItem *thumb() const { return box()->property("thumbItem").value<QQuickItem *>(); }
    QQuickItem *reaction() const
    {
        return box()->property("reactionItem").value<QQuickItem *>();
    }
    bool reacts() const { return reaction() && reaction()->isVisible(); }
    bool checked() const { return item->property("checked").toBool(); }
    bool pressed() const { return item->property("pressed").toBool(); }
    // the way of the thumb from the left end, as a share
    double place() const
    {
        return (thumb()->x() + thumb()->width() / 2 - 20.0) / 20.0;
    }
    QPoint center() const { return box()->mapToScene({ 30, 20 }).toPoint(); }
    // toggled, clicked, released, canceled
    QList<int> told() const
    {
        return { int(toggled.count()), int(clicked.count()), int(released.count()),
                 int(canceled.count()) };
    }
    bool atRest() const
    {
        return !box()->property("motion").value<QObject *>()->property("animating").toBool()
                && !reacts() && place() == (checked() ? 1.0 : 0.0)
                && thumb()->width() == (checked() ? 24.0 : 16.0)
                && !item->keepMouseGrab() && !item->keepTouchGrab() && !pressed();
    }

    QQuickItem *item;
    QSignalSpy toggled;
    QSignalSpy clicked;
    QSignalSpy released;
    QSignalSpy canceled;
};

#define NEAR(actual, expected, tolerance)                                                     \
    QVERIFY2(std::abs((actual) - (expected)) <= (tolerance),                                  \
             qPrintable(QStringLiteral("%1, expected %2").arg(actual).arg(expected)))

#define SCENE(qml)                                                                            \
    SteppedScene scene(inWindow(qml));                                                        \
    QVERIFY(scene.isValid());                                                                 \
    Control control(scene);                                                                   \
    QVERIFY(control.item);                                                                    \
    QVERIFY(control.box())

void tst_SwitchInput::initTestCase()
{
    m_touch = QTest::createTouchDevice();
    // the first window makes the application active, which a scene takes for a loss
    SteppedScene scene("Item { width: 10; height: 10 }");
    QVERIFY(scene.isValid());
    (void)QTest::qWaitFor([] {
        return QGuiApplication::applicationState() == Qt::ApplicationActive;
    }, 1000);
}

static void addControlsAndPointers()
{
    QTest::addColumn<QByteArray>("qml");
    QTest::addColumn<bool>("finger");
    for (bool finger : { false, true }) {
        const char *pointer = finger ? "finger" : "mouse";
        QTest::addRow("Switch, %s", pointer) << QByteArray(switchQml) << finger;
        QTest::addRow("SwitchListTile, %s", pointer) << QByteArray(tileQml) << finger;
    }
}

void tst_SwitchInput::tap_data() { addControlsAndPointers(); }

// A short tap: one toggle, the way of 300 ms, no grown thumb and, but for that of a mouse that
// hovers, no reaction
void tst_SwitchInput::tap()
{
    QFETCH(QByteArray, qml);
    QFETCH(bool, finger);
    SCENE(qml + "}");
    Pointer pointer(scene.root()->window(), finger ? m_touch : nullptr);
    for (bool on : { true, false }) {
        const int round = on ? 1 : 2;
        pointer.press(control.center());
        QVERIFY(control.pressed());
        scene.step(0);
        scene.step(60);
        SKIP_IF_ACTIVATION_LOST(scene);
        QCOMPARE(control.thumb()->height(), on ? 16.0 : 24.0);
        pointer.release();
        QCOMPARE(control.told(), (QList<int> { round, round, round, 0 }));
        QCOMPARE(control.checked(), on);
        QVERIFY(!control.pressed());
        scene.step(0);
        QCOMPARE(control.place(), on ? 0.0 : 1.0);
        scene.step(33);
        // 34 by 22 after 11 of 100 of the time
        NEAR(control.thumb()->width(), 34.0, 0.1);
        NEAR(control.thumb()->height(), 22.0, 0.1);
        scene.step(157);
        // 190 ms: the farthest beyond the end
        NEAR(control.place(), on ? 1.087 : -0.087, 0.004);
        if (finger)
            QVERIFY(!control.reacts());
        scene.step(110);
        QCOMPARE(control.place(), on ? 1.0 : 0.0);
        QCOMPARE(control.thumb()->width(), on ? 24.0 : 16.0);
    }
}

void tst_SwitchInput::heldPress_data() { addControlsAndPointers(); }

void tst_SwitchInput::heldPress()
{
    QFETCH(QByteArray, qml);
    QFETCH(bool, finger);
    SCENE(qml + "}");
    Pointer pointer(scene.root()->window(), finger ? m_touch : nullptr);
    pointer.press(control.center());
    scene.step(0);
    scene.step(100);
    SKIP_IF_ACTIVATION_LOST(scene);
    QCOMPARE(control.thumb()->width(), 16.0);
    scene.step(50);
    // fastOutSlowIn at the half: 0.7756
    NEAR(control.thumb()->width(), 16.0 + 12.0 * 0.7756, 0.1);
    QVERIFY(control.reacts());
    if (finger)
        NEAR(control.reaction()->width(), 40.0 * 0.7756, 0.3);
    scene.step(50);
    QCOMPARE(control.thumb()->width(), 28.0);
    QCOMPARE(control.reaction()->width(), 40.0);
    // around the thumb, below it
    QCOMPARE(control.reaction()->x() + 20.0, control.thumb()->x() + 14.0);
    QCOMPARE(control.reaction()->y() + 20.0, 20.0);
    QVERIFY(control.reaction()->z() < control.thumb()->z());
    pointer.release();
    QCOMPARE(control.told(), (QList<int> { 1, 1, 1, 0 }));
    scene.step(0);
    QCOMPARE(control.thumb()->width(), 28.0);
    scene.step(300);
    QCOMPARE(control.thumb()->width(), 24.0);
    if (finger)
        QVERIFY(control.atRest());
}

void tst_SwitchInput::drag_data() { addControlsAndPointers(); }

// The thumb follows from where the drag began, and its place at the release decides, whatever
// Qt's own rule (the pointer over the indicator) would say
void tst_SwitchInput::drag()
{
    QFETCH(QByteArray, qml);
    QFETCH(bool, finger);
    SCENE(qml + "}");
    Pointer pointer(scene.root()->window(), finger ? m_touch : nullptr);

    // from off, at the left end of the box: Qt's position stays below a half
    pointer.press(control.box()->mapToScene({ 1, 20 }).toPoint());
    pointer.move({ pointer.slop(), 0 });
    SKIP_IF_ACTIVATION_LOST(scene);
    QCOMPARE(control.place(), 0.0);
    QVERIFY(!control.item->keepMouseGrab());
    pointer.move({ 1, 0 });
    QCOMPARE(control.place(), 0.0);
    QVERIFY(finger ? control.item->keepTouchGrab() : control.item->keepMouseGrab());
    scene.step(0);
    scene.step(100);
    QCOMPARE(control.thumb()->width(), 28.0);
    QVERIFY(control.reacts());
    pointer.move({ 5, 0 });
    QCOMPARE(control.place(), 0.25);
    QVERIFY(control.pressed());
    pointer.move({ 5, 0 });
    QCOMPARE(control.place(), 0.5);
    QVERIFY(!control.checked());
    pointer.release();
    QCOMPARE(control.told(), (QList<int> { 1, 1, 1, 0 }));
    QVERIFY(control.checked());
    scene.step(0);
    QCOMPARE(control.place(), 0.5);
    // the share of 300 ms that is left, without a curve
    scene.step(75);
    QCOMPARE(control.place(), 0.75);
    scene.step(75);
    QCOMPARE(control.place(), 1.0);

    // not far enough back: nothing changes and nothing is told but the end of the press
    pointer.press(control.center());
    pointer.move({ -pointer.slop() - 1, 0 });
    pointer.move({ -10, 0 });
    QCOMPARE(control.place(), 0.5);
    pointer.release();
    QCOMPARE(control.told(), (QList<int> { 1, 1, 1, 1 }));
    QVERIFY(control.checked());
    QVERIFY(!control.pressed());
    QVERIFY(!control.item->keepMouseGrab() && !control.item->keepTouchGrab());
    QVERIFY(!scene.root()->window()->mouseGrabberItem());
    scene.step(0);
    scene.step(300);
    QCOMPARE(control.place(), 1.0);

    // and off; out of the control the drag goes on
    pointer.press(control.center());
    pointer.move({ -pointer.slop() - 1, 0 });
    pointer.move({ -11, 60 });
    pointer.move({ 0, 60 });
    NEAR(control.place(), 0.45, 1e-9);
    pointer.release();
    QCOMPARE(control.told(), (QList<int> { 2, 2, 2, 1 }));
    QVERIFY(!control.checked());
    scene.step(0);
    scene.step(300);
    QCOMPARE(control.place(), 0.0);

    // nothing is left of it for a tap
    pointer.press(control.center());
    pointer.release();
    QCOMPARE(control.told(), (QList<int> { 3, 3, 3, 1 }));
    QVERIFY(control.checked());
}

// switch.dart:852-857: the way counts the other way round
void tst_SwitchInput::dragFromRightToLeft()
{
    SCENE(QByteArray(switchQml)
          + "LayoutMirroring.enabled: true; LayoutMirroring.childrenInherit: true }");
    QVERIFY(control.item->property("mirrored").toBool());
    Pointer pointer(scene.root()->window(), m_touch);
    QCOMPARE(control.place(), 1.0);
    pointer.press(control.center());
    pointer.move({ -19, 0 });
    pointer.move({ -12, 0 });
    SKIP_IF_ACTIVATION_LOST(scene);
    NEAR(control.place(), 0.4, 1e-9);
    pointer.release();
    QVERIFY(control.checked());
    QCOMPARE(control.told(), (QList<int> { 1, 1, 1, 0 }));
    scene.step(0);
    scene.step(300);
    QCOMPARE(control.place(), 0.0);
}

void tst_SwitchInput::dragBelowTheStart_data() { addControlsAndPointers(); }

// Up to the pixels a drag needs it is a tap
void tst_SwitchInput::dragBelowTheStart()
{
    QFETCH(QByteArray, qml);
    QFETCH(bool, finger);
    SCENE(qml + "}");
    Pointer pointer(scene.root()->window(), finger ? m_touch : nullptr);
    pointer.press(control.center());
    for (int i = 0; i < pointer.slop(); ++i)
        pointer.move({ 1, 0 });
    SKIP_IF_ACTIVATION_LOST(scene);
    pointer.release();
    QCOMPARE(control.told(), (QList<int> { 1, 1, 1, 0 }));
    QVERIFY(control.checked());
}

// The tile beside its switch has no drag
void tst_SwitchInput::dragBesideTheSwitch()
{
    for (bool finger : { false, true }) {
        SCENE(QByteArray(tileQml) + "}");
        Pointer pointer(scene.root()->window(), finger ? m_touch : nullptr);
        pointer.press(control.item->mapToScene({ 40, 20 }).toPoint());
        for (int i = 0; i < 12; ++i)
            pointer.move({ 24, 0 });
        SKIP_IF_ACTIVATION_LOST(scene);
        QCOMPARE(control.place(), 0.0);
        pointer.release();
        QCOMPARE(control.told(), (QList<int> { 0, 0, 0, 1 }));
        QVERIFY(control.atRest() || !finger);
    }
}

void tst_SwitchInput::checkedKeepsItsBinding()
{
    SCENE(QByteArray("Item { objectName: \"model\"; property bool on: false\nid: model }\n")
          + switchQml + "checked: model.on }");
    QObject *model = scene.find<QObject>(QStringLiteral("model"));
    Pointer pointer(scene.root()->window(), m_touch);
    pointer.press(control.center());
    pointer.move({ 19, 0 });
    pointer.move({ 20, 0 });
    pointer.release();
    SKIP_IF_ACTIVATION_LOST(scene);
    QVERIFY(control.checked());
    model->setProperty("on", true);
    model->setProperty("on", false);
    QVERIFY(!control.checked());
    QCOMPARE(control.told(), (QList<int> { 1, 1, 1, 0 }));
}

// An app that takes the value back: the thumb goes back from where it was let go
// (switch.dart:866-870)
void tst_SwitchInput::appRefuses()
{
    SCENE(QByteArray(switchQml) + "onToggled: checked = false }");
    Pointer pointer(scene.root()->window(), m_touch);
    pointer.press(control.center());
    pointer.move({ 19, 0 });
    pointer.move({ 15, 0 });
    pointer.release();
    SKIP_IF_ACTIVATION_LOST(scene);
    QCOMPARE(control.told(), (QList<int> { 1, 1, 1, 0 }));
    QVERIFY(!control.checked());
    scene.step(0);
    QCOMPARE(control.place(), 0.75);
    scene.step(75);
    QCOMPARE(control.place(), 0.5);
    scene.step(150);
    QVERIFY(control.atRest());
}

// The checked button of a group stays checked, whatever the user does (Qt's own rule): the
// value does not change, and the thumb goes back
void tst_SwitchInput::group()
{
    SCENE("ButtonGroup { id: buttons }\n" + QByteArray(switchQml)
          + "checked: true; ButtonGroup.group: buttons }");
    Pointer pointer(scene.root()->window(), m_touch);
    pointer.press(control.center());
    pointer.move({ -19, 0 });
    pointer.move({ -15, 0 });
    NEAR(control.place(), 0.25, 1e-9);
    pointer.release();
    SKIP_IF_ACTIVATION_LOST(scene);
    QCOMPARE(control.toggled.count(), 0);
    QVERIFY(control.checked());
    scene.step(0);
    scene.step(75);
    NEAR(control.place(), 0.5, 1e-9);
    scene.step(150);
    QVERIFY(control.atRest());
}

void tst_SwitchInput::valueChangesDuringTheDrag()
{
    SCENE(QByteArray(switchQml) + "}");
    Pointer pointer(scene.root()->window(), m_touch);
    pointer.press(control.center());
    pointer.move({ 19, 0 });
    pointer.move({ 5, 0 });
    SKIP_IF_ACTIVATION_LOST(scene);
    control.item->setProperty("checked", true);
    scene.step(0);
    scene.step(75);
    QCOMPARE(control.place(), 0.5);
    // the next move takes the thumb again
    pointer.move({ 5, 0 });
    QCOMPARE(control.place(), 0.75);
    pointer.release();
    QCOMPARE(control.told(), (QList<int> { 0, 0, 0, 1 }));
    scene.step(0);
    scene.step(300);
    QVERIFY(control.atRest());
    QVERIFY(control.checked());
}

void tst_SwitchInput::strayedPress_data() { addControlsAndPointers(); }

// Up or down by more than 18 pixels: no tap. Qt's pressed stays true until the release.
void tst_SwitchInput::strayedPress()
{
    QFETCH(QByteArray, qml);
    QFETCH(bool, finger);
    SCENE(qml + "}");
    Pointer pointer(scene.root()->window(), finger ? m_touch : nullptr);
    pointer.press(control.center());
    scene.step(0);
    scene.step(200);
    SKIP_IF_ACTIVATION_LOST(scene);
    QCOMPARE(control.thumb()->width(), 28.0);
    pointer.move({ 0, 18 });
    scene.step(50);
    QCOMPARE(control.thumb()->width(), 28.0);
    pointer.move({ 0, 1 });
    scene.step(0);
    scene.step(100);
    QCOMPARE(control.thumb()->width(), 16.0);
    QVERIFY(control.pressed());
    // coming back does not make it one again
    pointer.move({ 0, -19 });
    pointer.release();
    QVERIFY(!control.pressed());
    QCOMPARE(control.told(), (QList<int> { 0, 0, 0, 1 }));
    QVERIFY(!control.checked());
    pointer.press(control.center());
    pointer.release();
    QCOMPARE(control.told(), (QList<int> { 1, 1, 1, 1 }));
}

// Too far down for a tap, the press can still be dragged: in the source the drag goes on
// waiting when the tap has given up
void tst_SwitchInput::pressBecomesADragLate()
{
    SCENE(QByteArray(switchQml) + "}");
    Pointer pointer(scene.root()->window(), m_touch);
    pointer.press(control.center());
    pointer.move({ 5, 25 });
    pointer.move({ 14, 0 });
    pointer.move({ 10, 0 });
    SKIP_IF_ACTIVATION_LOST(scene);
    QCOMPARE(control.place(), 0.5);
    QVERIFY(control.pressed());
    pointer.release();
    QCOMPARE(control.told(), (QList<int> { 1, 1, 1, 0 }));
    QVERIFY(control.checked());
}

// A list that Qt's Flickable moves, and one that a handler moves that takes the touch from
// the control, as the scroller of an app may do it
static QByteArray inList(const QByteArray &qml, bool flickable)
{
    if (flickable) {
        return "Flickable { objectName: \"list\"; anchors.fill: parent; contentHeight: 1000\n"
                + qml + "}";
    }
    return "Item { objectName: \"list\"; width: 400; height: 300\n"
           "property real contentY: -rows.y\n"
           "Item { id: rows; width: 400; height: 1000\n" + qml + "}\n"
           "DragHandler { target: rows; xAxis.enabled: false\n"
           "grabPermissions: PointerHandler.CanTakeOverFromAnything } }";
}

void tst_SwitchInput::listTakesThePress_data()
{
    QTest::addColumn<QByteArray>("qml");
    QTest::addColumn<bool>("flickable");
    QTest::newRow("Switch, Flickable") << QByteArray(switchQml) << true;
    QTest::newRow("Switch, handler") << QByteArray(switchQml) << false;
    QTest::newRow("SwitchListTile, Flickable") << QByteArray(tileQml) << true;
    QTest::newRow("SwitchListTile, handler") << QByteArray(tileQml) << false;
}

void tst_SwitchInput::listTakesThePress()
{
    QFETCH(QByteArray, qml);
    QFETCH(bool, flickable);
    SCENE(inList(qml + "}", flickable));
    QQuickItem *list = scene.find(QStringLiteral("list"));
    Pointer pointer(scene.root()->window(), m_touch);
    pointer.press(control.center());
    scene.step(0);
    scene.step(200);
    SKIP_IF_ACTIVATION_LOST(scene);
    QCOMPARE(control.thumb()->width(), 28.0);
    for (int i = 0; i < 20; ++i)
        pointer.move({ i % 4 == 0 ? 1 : 0, -3 });
    QVERIFY(list->property("contentY").toReal() > 20);
    QVERIFY(!control.pressed());
    QCOMPARE(control.told(), (QList<int> { 0, 0, 0, 1 }));
    scene.step(0);
    scene.step(100);
    QVERIFY(control.atRest());
    // sideways now: the finger is the list's
    for (int i = 0; i < 10; ++i)
        pointer.move({ 4, 0 });
    QCOMPARE(control.place(), 0.0);
    pointer.release();
    scene.step(0);
    QCOMPARE(control.told(), (QList<int> { 0, 0, 0, 1 }));
    QVERIFY(!control.checked());
}

void tst_SwitchInput::switchKeepsAHorizontalDrag_data()
{
    QTest::addColumn<QByteArray>("qml");
    QTest::addColumn<bool>("finger");
    QTest::addColumn<int>("slant");
    for (bool finger : { false, true }) {
        const char *pointer = finger ? "finger" : "mouse";
        QTest::addRow("Switch, %s", pointer) << QByteArray(switchQml) << finger << 0;
        QTest::addRow("SwitchListTile, %s", pointer) << QByteArray(tileQml) << finger << 0;
    }
    // one down for two sideways: 10 pixels down, where a Flickable begins, come before the
    // 18 sideways of a drag only with the first few to spare
    QTest::newRow("Switch, finger, slanted") << QByteArray(switchQml) << true << 1;
    QTest::newRow("SwitchListTile, finger, slanted") << QByteArray(tileQml) << true << 1;
}

void tst_SwitchInput::switchKeepsAHorizontalDrag()
{
    QFETCH(QByteArray, qml);
    QFETCH(bool, finger);
    QFETCH(int, slant);
    SCENE(inList(qml + "}", true));
    QQuickItem *list = scene.find(QStringLiteral("list"));
    Pointer pointer(scene.root()->window(), finger ? m_touch : nullptr);
    pointer.press(control.center());
    for (int i = 0; i < 20; ++i)
        pointer.move({ slant ? 3 : 2, slant * 2 });
    SKIP_IF_ACTIVATION_LOST(scene);
    QCOMPARE(control.place(), 1.0);
    // down now: the finger is the switch's
    for (int i = 0; i < 10; ++i)
        pointer.move({ 0, -5 });
    QCOMPARE(list->property("contentY").toReal(), 0.0);
    QVERIFY(!list->property("dragging").toBool());
    pointer.release();
    QCOMPARE(control.told(), (QList<int> { 1, 1, 1, 0 }));
    QVERIFY(control.checked());
}

// The two recognizers have their 18 pixels with the same event (flutter:
// gestures/monodrag.dart:697-710). The first that accepts wins (gestures/arena.dart:233-240),
// and that of the switch hears of the event before that of the list around it.
void tst_SwitchInput::switchKeepsADragAt45Degrees()
{
    SCENE(inList(QByteArray(switchQml) + "}", true));
    QQuickItem *list = scene.find(QStringLiteral("list"));
    Pointer pointer(scene.root()->window(), m_touch);
    pointer.press(control.center());
    for (int i = 0; i < 14; ++i)
        pointer.move({ 3, 3 });
    SKIP_IF_ACTIVATION_LOST(scene);
    QCOMPARE(list->property("contentY").toReal(), 0.0);
    QVERIFY(control.pressed());
    QCOMPARE(control.place(), 1.0);
    pointer.release();
    QCOMPARE(control.told(), (QList<int> { 1, 1, 1, 0 }));
}

void tst_SwitchInput::takenAway_data()
{
    QTest::addColumn<QByteArray>("qml");
    QTest::addColumn<QString>("how");
    for (const char *how : { "canceled touch", "grab lost", "disabled", "hidden" }) {
        QTest::addRow("Switch, %s", how) << QByteArray(switchQml) << QString::fromLatin1(how);
        QTest::addRow("SwitchListTile, %s", how) << QByteArray(tileQml)
                                                 << QString::fromLatin1(how);
    }
}

// In the middle of a drag the press goes: the thumb goes back, nothing is told but that, and
// the next press begins anew
void tst_SwitchInput::takenAway()
{
    QFETCH(QByteArray, qml);
    QFETCH(QString, how);
    SCENE(qml + "}");
    QQuickWindow *window = scene.root()->window();
    Pointer pointer(window, m_touch);
    pointer.press(control.center());
    pointer.move({ 19, 0 });
    pointer.move({ 15, 0 });
    scene.step(0);
    scene.step(100);
    SKIP_IF_ACTIVATION_LOST(scene);
    QCOMPARE(control.place(), 0.75);

    if (how == QLatin1String("canceled touch")) {
        QTouchEvent cancel(QEvent::TouchCancel, m_touch);
        QCoreApplication::sendEvent(window, &cancel);
    } else if (how == QLatin1String("grab lost")) {
        control.item->ungrabTouchPoints();
    } else if (how == QLatin1String("disabled")) {
        control.item->setEnabled(false);
    } else {
        control.item->setVisible(false);
    }
    QVERIFY(!control.pressed());
    QVERIFY(!control.item->keepTouchGrab());
    QCOMPARE(control.told(), (QList<int> { 0, 0, 0, 1 }));
    // what still comes of the finger
    pointer.move({ 5, 0 });
    pointer.release();
    scene.step(0);
    QCOMPARE(control.place(), 0.75);
    if (how == QLatin1String("disabled"))
        QVERIFY(!control.reacts());
    scene.step(225);
    control.item->setEnabled(true);
    control.item->setVisible(true);
    QVERIFY(control.atRest());
    QVERIFY(!control.checked());
    QCOMPARE(control.told(), (QList<int> { 0, 0, 0, 1 }));

    pointer.press(control.center());
    QVERIFY(control.pressed());
    pointer.move({ 19, 0 });
    pointer.move({ 10, 0 });
    QCOMPARE(control.place(), 0.5);
    pointer.release();
    QCOMPARE(control.told(), (QList<int> { 1, 1, 1, 1 }));
    QVERIFY(control.checked());
}

void tst_SwitchInput::destroyedDuringTheDrag()
{
    for (bool atToggled : { false, true }) {
        SteppedScene scene(inWindow("Loader { id: loader; objectName: \"loader\"\n"
                                    "anchors.fill: parent\n"
                                    "sourceComponent: Item { " + QByteArray(switchQml)
                                    + (atToggled ? "onToggled: destroyLater.restart()\n" : "")
                                    + "} } }\nTimer { id: destroyLater; interval: 1\n"
                                      "onTriggered: loader.active = false }"));
        QVERIFY(scene.isValid());
        QQuickItem *loader = scene.find(QStringLiteral("loader"));
        Pointer pointer(scene.root()->window(), m_touch);
        {
            Control control(scene);
            pointer.press(control.center());
        }
        pointer.move({ 19, 0 });
        pointer.move({ 15, 0 });
        if (!atToggled)
            loader->setProperty("active", false);
        pointer.move({ 5, 0 });
        pointer.release();
        for (int i = 0; i < 10; ++i)
            scene.step(16);
        QVERIFY(!scene.find(QStringLiteral("control")));
    }
}

// The finger that came first has the switch
void tst_SwitchInput::secondFinger()
{
    SCENE(QByteArray(switchQml) + "}");
    QQuickWindow *window = scene.root()->window();
    const QPoint first = control.center();
    const QPoint second = first + QPoint(10, 5);
    QTest::touchEvent(window, m_touch).press(0, first, window);
    QTest::touchEvent(window, m_touch).stationary(0).press(1, second, window);
    QTest::touchEvent(window, m_touch).stationary(0).move(1, second + QPoint(30, 0), window);
    Pointer::waitForFrame(window);
    SKIP_IF_ACTIVATION_LOST(scene);
    QCOMPARE(control.place(), 0.0);
    QTest::touchEvent(window, m_touch).move(0, first + QPoint(19, 0), window).stationary(1);
    Pointer::waitForFrame(window);
    QTest::touchEvent(window, m_touch)
            .move(0, first + QPoint(31, 0), window)
            .move(1, second, window);
    Pointer::waitForFrame(window);
    NEAR(control.place(), 0.6, 1e-9);
    QTest::touchEvent(window, m_touch).stationary(0).release(1, second, window);
    QVERIFY(control.pressed());
    QCOMPARE(control.told(), (QList<int> { 0, 0, 0, 0 }));
    QTest::touchEvent(window, m_touch).release(0, first + QPoint(31, 0), window);
    QCOMPARE(control.told(), (QList<int> { 1, 1, 1, 0 }));
    QVERIFY(control.checked());
    scene.step(0);
    scene.step(300);
    QVERIFY(control.atRest());
}

// A press of the mouse while a finger is on the switch changes nothing
void tst_SwitchInput::mouseDuringAFinger()
{
    SCENE(QByteArray(switchQml) + "}");
    QQuickWindow *window = scene.root()->window();
    Pointer finger(window, m_touch);
    Pointer mouse(window, nullptr);
    finger.press(control.center());
    finger.move({ 19, 0 });
    finger.move({ 5, 0 });
    mouse.press(control.center());
    mouse.move({ 8, 0 });
    mouse.release();
    SKIP_IF_ACTIVATION_LOST(scene);
    QCOMPARE(control.place(), 0.25);
    QCOMPARE(control.told(), (QList<int> { 0, 0, 0, 0 }));
    finger.move({ 10, 0 });
    QCOMPARE(control.place(), 0.75);
    finger.release();
    QCOMPARE(control.told(), (QList<int> { 1, 1, 1, 0 }));
}

void tst_SwitchInput::keys_data()
{
    QTest::addColumn<QByteArray>("qml");
    QTest::addColumn<int>("key");
    for (int key : { int(Qt::Key_Space), int(Qt::Key_Return) }) {
        const char *name = key == Qt::Key_Space ? "Space" : "Return";
        QTest::addRow("Switch, %s", name) << QByteArray(switchQml) << key;
        QTest::addRow("SwitchListTile, %s", name) << QByteArray(tileQml) << key;
    }
}

// A key toggles with the same way, without the growth and the reaction of a press (the
// source's ActivateIntent, flutter: widgets/toggleable.dart:117)
void tst_SwitchInput::keys()
{
    QFETCH(QByteArray, qml);
    QFETCH(int, key);
    SCENE(qml + "}");
    QQuickWindow *window = scene.root()->window();
    control.item->forceActiveFocus(Qt::OtherFocusReason);
    QTRY_VERIFY(control.item->hasActiveFocus());
    QTest::keyPress(window, Qt::Key(key));
    scene.step(0);
    scene.step(250);
    QCOMPARE(control.thumb()->height(), key == Qt::Key_Space ? 16.0 : 24.0);
    QTest::keyRelease(window, Qt::Key(key));
    QCOMPARE(control.told(), (QList<int> { 1, 1, 1, 0 }));
    QVERIFY(control.checked());
    if (key == Qt::Key_Space) {
        scene.step(0);
        scene.step(190);
        NEAR(control.place(), 1.087, 0.004);
    }
    scene.step(300);
    QCOMPARE(control.place(), 1.0);
}

void tst_SwitchInput::hover_data()
{
    QTest::addColumn<QByteArray>("qml");
    QTest::newRow("Switch") << QByteArray(switchQml);
    QTest::newRow("SwitchListTile") << QByteArray(tileQml);
}

// The circle of a mouse over the switch; that of a tile not when it is beside it, and never of
// a finger
void tst_SwitchInput::hover()
{
    QFETCH(QByteArray, qml);
    SCENE(qml + "}");
    QQuickWindow *window = scene.root()->window();
    QTest::mouseMove(window, QPoint(390, 290));
    QTest::mouseMove(window, control.item->mapToScene({ -5, 20 }).toPoint());
    scene.step(16);
    QVERIFY(!control.reacts());
    if (qml.startsWith("SwitchListTile")) {
        QTest::mouseMove(window, control.item->mapToScene({ 40, 20 }).toPoint());
        scene.step(16);
        QVERIFY(!control.reacts());
    }
    QTest::mouseMove(window, control.center());
    scene.step(0);
    scene.step(25);
    QVERIFY(control.reacts());
    QCOMPARE(control.reaction()->width(), 40.0);
    scene.step(25);
    QCOMPARE(control.reaction()->property("color").value<QColor>().alpha(), 20);
    QCOMPARE(control.thumb()->width(), 16.0);

    Pointer finger(window, m_touch);
    finger.press(control.center());
    scene.step(0);
    scene.step(50);
    QVERIFY(!control.reacts());
    finger.release();
    for (int i = 0; i < 25; ++i) {
        scene.step(16);
        QVERIFY(!control.reacts());
    }
}

void tst_SwitchInput::focus()
{
    SCENE(QByteArray(switchQml) + "}");
    control.item->forceActiveFocus(Qt::TabFocusReason);
    QTRY_VERIFY(control.item->property("visualFocus").toBool());
    scene.step(0);
    scene.step(50);
    QVERIFY(control.reacts());
    QCOMPARE(control.reaction()->width(), 40.0);
    QCOMPARE(control.reaction()->property("color").value<QColor>().alpha(), 26);

    // the focus of a tile is the tile's (ExcludeFocus, switch_list_tile.dart:613)
    SteppedScene other(inWindow(QByteArray(tileQml) + "}"));
    QVERIFY(other.isValid());
    Control tile(other);
    tile.item->forceActiveFocus(Qt::TabFocusReason);
    QTRY_VERIFY(tile.item->property("visualFocus").toBool());
    other.step(0);
    other.step(50);
    QVERIFY(!tile.reacts());
}

void tst_SwitchInput::nothingMovesAtCreation_data()
{
    QTest::addColumn<QByteArray>("qml");
    for (const auto &[name, qml] : { std::pair("Switch", switchQml),
                                     std::pair("SwitchListTile", tileQml) }) {
        QTest::addRow("%s, set", name) << qml + QByteArray("checked: true }");
        QTest::addRow("%s, bound to what is made later", name)
                << qml + QByteArray("checked: late.on }\n"
                                    "Item { id: late; property bool on: false\n"
                                    "Component.onCompleted: on = true }");
        QTest::addRow("%s, Component.onCompleted", name)
                << qml + QByteArray("Component.onCompleted: checked = true }");
        QTest::addRow("%s, Loader", name)
                << "Loader { anchors.fill: parent; sourceComponent: Item { "
                   + QByteArray(qml) + "checked: true } } }";
    }
}

void tst_SwitchInput::nothingMovesAtCreation()
{
    QFETCH(QByteArray, qml);
    SCENE(qml);
    QVERIFY(control.checked());
    QVERIFY(control.atRest());
    // later it does
    control.item->setProperty("checked", false);
    scene.step(0);
    scene.step(60);
    QVERIFY(!control.atRest());
}

void tst_SwitchInput::reusedRows_data()
{
    QTest::addColumn<QByteArray>("row");
    QTest::newRow("SwitchListTile")
            << QByteArray("SwitchListTile { objectName: \"row\"; width: 400; height: 50\n"
                          "required property int index; checked: index % 2 === 1 }");
    QTest::newRow("Switch in a delegate")
            << QByteArray("Item { width: 400; height: 50; required property int index\n"
                          "ListView.onReused: inner.settle()\n"
                          "Switch { id: inner; objectName: \"row\"; x: 100\n"
                          "checked: parent.index % 2 === 1 } }");
}

static QList<QQuickItem *> rowsIn(const QQuickItem *item)
{
    QList<QQuickItem *> rows;
    const QList<QQuickItem *> children = item->childItems();
    for (QQuickItem *child : children) {
        if (child->objectName() == QLatin1String("row"))
            rows.append(child);
        else
            rows.append(rowsIn(child));
    }
    return rows;
}

// A row that a list uses again shows its new value at once
void tst_SwitchInput::reusedRows()
{
    QFETCH(QByteArray, row);
    SteppedScene scene(inWindow("ListView { objectName: \"list\"; anchors.fill: parent\n"
                                "reuseItems: true; cacheBuffer: 0; model: 100\n"
                                "delegate: " + row + " }"));
    QVERIFY(scene.isValid());
    QQuickItem *list = scene.find(QStringLiteral("list"));
    // a mouse over a switch would fade its circle in
    QTest::mouseMove(scene.root()->window(), QPoint(200, 150));
    QTest::mouseMove(scene.root()->window(), QPoint(200, 160));
    int changed = 0;
    QHash<QObject *, bool> before;
    // an odd number of rows, so that a row gets the other value
    for (int at = 0; at < 40; ++at) {
        list->setProperty("contentY", at * 50);
        scene.step(0);
        const QList<QQuickItem *> rows = rowsIn(list);
        QVERIFY(!rows.isEmpty());
        for (QQuickItem *item : rows) {
            const bool checked = item->property("checked").toBool();
            if (before.contains(item) && before.value(item) != checked)
                ++changed;
            before.insert(item, checked);
            const QObject *motion = item->property("indicator").value<QQuickItem *>()
                                            ->property("motion").value<QObject *>();
            QVERIFY(!motion->property("animating").toBool());
            QCOMPARE(motion->property("position").toReal(), checked ? 1.0 : 0.0);
        }
    }
    QVERIFY2(changed > 0, "no row was used for another value");
}

// The strongest ripple of the tile's container and the press highlight
static void collect(const QQuickItem *item, qreal *ripple, QPointF *center)
{
    for (const QObject *object : item->children()) {
        if (!object->inherits("Material3::InkFeatures"))
            continue;
        const auto value = object->property("ripple0").value<QVector4D>();
        if (value.w() > *ripple) {
            *ripple = value.w();
            *center = QPointF(value.x(), value.y());
        }
    }
    const QList<QQuickItem *> children = item->childItems();
    for (const QQuickItem *child : children)
        collect(child, ripple, center);
}

void tst_SwitchInput::tileRipple_data()
{
    QTest::addColumn<bool>("onSwitch");
    QTest::newRow("beside the switch") << false;
    QTest::newRow("on the switch") << true;
}

// Beside the switch the tile's ripple begins with the press, where it happened, and runs out
// after the release. A press on the switch shows on the tile from the press timeout on, when
// the source's InkWell hears of it too, and is canceled at the release, when the switch gets
// the tap (flutter: gestures/tap.dart:343-354, gestures/arena.dart:251-263).
void tst_SwitchInput::tileRipple()
{
    QFETCH(bool, onSwitch);
    SCENE(QByteArray(tileQml) + "}");
    const auto ripple = [&control](QPointF *center = nullptr) {
        qreal alpha = 0;
        QPointF at;
        collect(control.item, &alpha, &at);
        if (center)
            *center = at;
        return alpha;
    };
    Pointer pointer(scene.root()->window(), m_touch);
    const QPoint at = onSwitch ? control.center()
                               : control.item->mapToScene({ 40, 20 }).toPoint();
    const QPointF local = control.item->mapFromScene(at);
    pointer.press(at);
    QCOMPARE(control.item->property("down").toBool(), true);
    QCOMPARE(control.item->property("pressX").toReal(), local.x());
    QCOMPARE(control.item->property("pressY").toReal(), local.y());
    scene.step(0);
    scene.step(75);
    SKIP_IF_ACTIVATION_LOST(scene);
    QPointF center;
    if (onSwitch) {
        QCOMPARE(ripple(), 0.0);
    } else {
        QVERIFY(ripple(&center) > 0.3);
        QVERIFY(std::abs(center.x() - local.x()) < 20);
        QVERIFY(!control.reacts());
        QCOMPARE(control.thumb()->width(), 16.0);
    }
    scene.step(25);
    scene.step(0);
    scene.step(75);
    const qreal full = ripple();
    QVERIFY(full > 0.3);
    pointer.release();
    QVERIFY(control.checked());
    QCOMPARE(control.told(), (QList<int> { 1, 1, 1, 0 }));
    scene.step(0);
    scene.step(75);
    QCOMPARE(ripple(), onSwitch ? 0.0 : full);
    scene.step(300);
    QCOMPARE(ripple(), 0.0);

    // a tap of less than the timeout on the switch shows nothing on the tile
    if (onSwitch) {
        pointer.press(at);
        scene.step(0);
        scene.step(50);
        pointer.release();
        for (int i = 0; i < 10; ++i) {
            scene.step(16);
            QCOMPARE(ripple(), 0.0);
        }
    }
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_SwitchInput>(argc, argv);
}

#include "tst_switchinput.moc"
