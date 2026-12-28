// SPDX-License-Identifier: BSD-3-Clause
#include "steppedscene.h"

#include "ink/inkfeatures.h"
#include "ink/inkonneed.h"

#include <QtGui/QCursor>
#include <QtGui/QPointingDevice>
#include <QtGui/QVector4D>
#include <QtQuick/QQuickWindow>

using Material3::InkFeatures;
using Material3::InkOnNeed;

// The ink that is made with the first need, on a plain button of Qt's templates: it shows, step
// by step, what the ink of a button shows that has had it before.
class tst_InkOnNeed : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void nothingUntilNeeded();
    void first_data();
    void first();
    void secondIsTheSame();
    void disabled();
    void ownBackground();
    void radius();
    void pressOfATapDown_data();
    void pressOfATapDown();
    void controlGoes();
    void goesBeforeTheControl();
};

enum class Need { Hover, Mouse, Finger, ShortTap, HoverAndMouse, Focus, Space };
Q_DECLARE_METATYPE(Need)

static const QByteArray buttonQml =
        "import QtQuick.Templates as T\n"
        "Item { width: 200; height: 120\n"
        "T.Button { id: button; objectName: \"button\"; x: 20; y: 20; width: 120; height: 60;"
        " focusPolicy: Qt.TabFocus; property int taps: 0; onClicked: ++taps } }";

static const QColor overlay(10, 20, 30);
static const QColor pressed(200, 100, 50);

static QQuickItem *backgroundOf(const QQuickItem *button)
{
    return button->property("background").value<QQuickItem *>();
}

// What the two layers of the ink show: the first three are those of hover and focus, the
// others those of the press
static QVariantList shownBy(const QQuickItem *button)
{
    QVariantList values;
    const QQuickItem *ink = backgroundOf(button);
    if (!ink)
        return values;
    for (const char *name : { "stateLayer", "pressLayer" }) {
        const auto *layer = ink->property(name).value<QQuickItem *>();
        const auto *features = layer->findChild<InkFeatures *>();
        values << layer->property("color") << features->highlightOpacity()
               << features->ripple0() << features->ripple1() << features->isDrawn()
               << layer->size();
    }
    return values;
}

void tst_InkOnNeed::initTestCase()
{
    // the first window of the program loses its activation (steppedscene.h)
    SteppedScene scene("Item { width: 100; height: 100 }");
    QVERIFY(scene.isValid());
    QTest::qWait(50);
}

void tst_InkOnNeed::nothingUntilNeeded()
{
    SteppedScene scene(buttonQml);
    QVERIFY(scene.isValid());
    auto *button = scene.find(QStringLiteral("button"));
    InkOnNeed ink;
    ink.setColors(overlay, pressed);
    ink.setControl(button);
    scene.step(100);
    QVERIFY(!backgroundOf(button));
    QVERIFY(!ink.isBegun());
    QVERIFY(button->childItems().isEmpty());
    ink.setHovered(true);
    QVERIFY(ink.isBegun());
    QVERIFY(backgroundOf(button));
    QCOMPARE(backgroundOf(button)->size(), button->size());
}

void tst_InkOnNeed::first_data()
{
    QTest::addColumn<Need>("need");
    QTest::newRow("hover") << Need::Hover;
    QTest::newRow("press of a mouse") << Need::Mouse;
    QTest::newRow("press of a finger") << Need::Finger;
    QTest::newRow("press and release between two frames") << Need::ShortTap;
    QTest::newRow("hover and press between two frames") << Need::HoverAndMouse;
    QTest::newRow("focus") << Need::Focus;
    QTest::newRow("space") << Need::Space;
}

void tst_InkOnNeed::first()
{
    QFETCH(Need, need);
    static QPointingDevice *touch = QTest::createTouchDevice();
    QList<QVariantList> frames[2];
    for (const bool before : { false, true }) {
        // a window that opens below the pointer is hovered
        QCursor::setPos(790, 790);
        SteppedScene scene(buttonQml);
        QVERIFY(scene.isValid());
        QQuickWindow *window = scene.root()->window();
        window->requestActivate();
        QVERIFY(QTest::qWaitForWindowActive(window));
        auto *button = scene.find(QStringLiteral("button"));
        InkOnNeed ink;
        ink.setColors(overlay, pressed);
        ink.setControl(button);
        if (before) {
            // made, and at rest again
            ink.setHovered(true);
            ink.setHovered(false);
            scene.step(0);
            scene.step(300);
            scene.step(0);
            QVERIFY(!shownBy(button).at(4).toBool());
        }
        QCOMPARE(backgroundOf(button) != nullptr, before);

        const QPoint at(45, 33);
        const auto record = [&](int milliseconds) {
            frames[before] << shownBy(button);
            scene.step(0);
            for (int time = 0; time < milliseconds; time += 10) {
                scene.step(10);
                frames[before] << shownBy(button);
            }
        };
        switch (need) {
        case Need::Hover:
            ink.setHovered(true);
            record(80);
            ink.setHovered(false);
            break;
        case Need::HoverAndMouse:
            ink.setHovered(true);
            QTest::mousePress(window, Qt::LeftButton, {}, at);
            record(150);
            QTest::mouseRelease(window, Qt::LeftButton, {}, at);
            break;
        case Need::Mouse:
            QTest::mousePress(window, Qt::LeftButton, {}, at);
            record(150);
            QTest::mouseRelease(window, Qt::LeftButton, {}, at);
            break;
        case Need::Finger:
            QTest::touchEvent(window, touch).press(0, at, window);
            record(150);
            QTest::touchEvent(window, touch).release(0, at, window);
            break;
        case Need::ShortTap:
            QTest::touchEvent(window, touch).press(0, at, window);
            QTest::touchEvent(window, touch).release(0, at, window);
            break;
        case Need::Focus:
            button->forceActiveFocus(Qt::TabFocusReason);
            record(80);
            button->setFocus(false);
            break;
        case Need::Space:
            button->forceActiveFocus(Qt::TabFocusReason);
            QTest::keyPress(window, Qt::Key_Space);
            record(150);
            QTest::keyRelease(window, Qt::Key_Space);
            break;
        }
        record(420);
        SKIP_IF_ACTIVATION_LOST(scene);
        const bool taps = need != Need::Hover && need != Need::Focus;
        QCOMPARE(button->property("taps").toInt(), taps ? 1 : 0);

        // the colors, and that there was something to see, at the place of the press
        const QVariantList early = frames[before].at(3);
        QCOMPARE(early.at(0).value<QColor>(), overlay);
        QCOMPARE(early.at(6).value<QColor>(), pressed);
        if (taps) {
            const auto ripple = early.at(8).value<QVector4D>();
            QVERIFY(ripple.w() > 0);
            if (need != Need::Space) {
                // on the way from the press to the middle
                QVERIFY(ripple.x() >= 25 && ripple.x() < 60);
                QVERIFY(ripple.y() >= 13 && ripple.y() < 30);
            }
        } else {
            QVERIFY(early.at(1).toReal() > 0);
        }
    }
    QCOMPARE(frames[0].size(), frames[1].size());
    for (qsizetype frame = 0; frame < frames[0].size(); ++frame) {
        QCOMPARE(frames[0].at(frame).size(), frames[1].at(frame).size());
        for (qsizetype value = 0; value < frames[0].at(frame).size(); ++value) {
            QVERIFY2(frames[0].at(frame).at(value) == frames[1].at(frame).at(value),
                     qPrintable(QStringLiteral("frame %1, value %2").arg(frame).arg(value)));
        }
    }
}

// One ink for all needs
void tst_InkOnNeed::secondIsTheSame()
{
    SteppedScene scene(buttonQml);
    QVERIFY(scene.isValid());
    auto *button = scene.find(QStringLiteral("button"));
    InkOnNeed ink;
    ink.setControl(button);
    ink.setHovered(true);
    const QQuickItem *made = backgroundOf(button);
    ink.setHovered(false);
    button->forceActiveFocus(Qt::TabFocusReason);
    QTest::mouseClick(scene.root()->window(), Qt::LeftButton, {}, QPoint(45, 33));
    QCOMPARE(backgroundOf(button), made);
    // and it follows the colors
    ink.setColors(pressed, overlay);
    QCOMPARE(shownBy(button).at(0).value<QColor>(), pressed);
    QCOMPARE(shownBy(button).at(6).value<QColor>(), overlay);
}

void tst_InkOnNeed::disabled()
{
    SteppedScene scene(buttonQml);
    QVERIFY(scene.isValid());
    auto *button = scene.find(QStringLiteral("button"));
    InkOnNeed ink;
    ink.setControl(button);
    button->setEnabled(false);
    QTest::mouseClick(scene.root()->window(), Qt::LeftButton, {}, QPoint(45, 33));
    button->forceActiveFocus(Qt::TabFocusReason);
    QVERIFY(!backgroundOf(button));
    button->setEnabled(true);
    QTest::mousePress(scene.root()->window(), Qt::LeftButton, {}, QPoint(45, 33));
    QVERIFY(backgroundOf(button));
    QTest::mouseRelease(scene.root()->window(), Qt::LeftButton, {}, QPoint(45, 33));
}

void tst_InkOnNeed::ownBackground()
{
    SteppedScene scene(buttonQml);
    QVERIFY(scene.isValid());
    auto *button = scene.find(QStringLiteral("button"));
    auto *own = new QQuickItem(button);
    button->setProperty("background", QVariant::fromValue(own));
    InkOnNeed ink;
    ink.setControl(button);
    ink.setHovered(true);
    QCOMPARE(backgroundOf(button), own);
    QVERIFY(!ink.isBegun());
}

// Without a radius the layers have no corners, as before there was one
void tst_InkOnNeed::radius()
{
    SteppedScene scene(buttonQml);
    QVERIFY(scene.isValid());
    auto *button = scene.find(QStringLiteral("button"));
    InkOnNeed ink;
    ink.setControl(button);
    ink.setHovered(true);
    const auto radii = [button] {
        QList<qreal> values;
        for (const char *name : { "stateLayer", "pressLayer" }) {
            auto *layer = backgroundOf(button)->property(name).value<QQuickItem *>();
            values << layer->property("radius").toReal();
        }
        return values;
    };
    QCOMPARE(radii(), (QList<qreal> { 0, 0 }));
    ink.setRadius(12);
    QCOMPARE(radii(), (QList<qreal> { 12, 12 }));
}

void tst_InkOnNeed::pressOfATapDown_data()
{
    QTest::addColumn<bool>("late");
    QTest::addColumn<bool>("leaves");
    QTest::newRow("the control's, a tap") << false << false;
    QTest::newRow("the control's, the finger leaves") << false << true;
    QTest::newRow("a TapDown's, a tap") << true << false;
    QTest::newRow("a TapDown's, the finger leaves") << true << true;
}

// With a TapDown the ink shows its press, a finger's after 100 ms (TapDown.qml), without one the
// control's at once. A tap leaves the ripple 225 ms before it fades, a press that is given up takes
// it away in 75 (tst_shorttap.cpp).
void tst_InkOnNeed::pressOfATapDown()
{
    QFETCH(bool, late);
    QFETCH(bool, leaves);
    static QPointingDevice *touch = QTest::createTouchDevice();
    SteppedScene scene("import QtQuick.Templates as T\nimport Material3\n"
                       "Item { width: 200; height: 120\n"
                       "readonly property TapDown tapDown: TapDown { control: button }\n"
                       "T.Button { id: button; objectName: \"button\"; x: 20; y: 20; width: 120;"
                       " height: 60 } }");
    QVERIFY(scene.isValid());
    QQuickWindow *window = scene.root()->window();
    auto *button = scene.find(QStringLiteral("button"));
    InkOnNeed ink;
    ink.setColors(overlay, pressed);
    ink.setControl(button);
    if (late)
        ink.setTapDown(scene.root()->property("tapDown").value<QObject *>());

    const QPoint at(45, 33);
    const auto ripple = [button] {
        const QVariantList shown = shownBy(button);
        return shown.isEmpty() ? 0.0F : shown.at(8).value<QVector4D>().w();
    };
    QTest::touchEvent(window, touch).press(0, at, window);
    scene.step(0);
    scene.step(80);
    QCOMPARE(ripple() > 0, !late);
    scene.step(20);
    scene.step(80);
    QVERIFY(ripple() > 0);
    if (leaves) {
        for (int x = at.x(); x <= 185; x += 20) {
            QTest::touchEvent(window, touch).move(0, QPoint(x, at.y()), window);
            scene.step(0);
        }
        QTest::touchEvent(window, touch).move(0, QPoint(185, at.y()), window);
        scene.step(0);
        QVERIFY(!button->property("down").toBool());
    } else {
        QTest::touchEvent(window, touch).release(0, at, window);
        scene.step(0);
    }
    SKIP_IF_ACTIVATION_LOST(scene);
    scene.step(80);
    QCOMPARE(ripple() > 0, !leaves);
    QTest::touchEvent(window, touch).release(0, QPoint(185, at.y()), window);
}

// The ink is the control's and goes with it
void tst_InkOnNeed::controlGoes()
{
    SteppedScene scene(buttonQml);
    QVERIFY(scene.isValid());
    QPointer<QQuickItem> button = scene.find(QStringLiteral("button"));
    InkOnNeed ink;
    ink.setControl(button);
    ink.setHovered(true);
    const QPointer<QQuickItem> made = backgroundOf(button);
    QVERIFY(made);
    delete button.data();
    QVERIFY(!made);
    QVERIFY(!ink.control());
    ink.setHovered(false);
    ink.setHovered(true);
}

// Nothing is left that asks it for its colors
void tst_InkOnNeed::goesBeforeTheControl()
{
    SteppedScene scene(buttonQml);
    QVERIFY(scene.isValid());
    auto *button = scene.find(QStringLiteral("button"));
    {
        InkOnNeed ink;
        ink.setControl(button);
        ink.setHovered(true);
        QVERIFY(backgroundOf(button));
    }
    QVERIFY(!backgroundOf(button));
    scene.step(50);
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_InkOnNeed>(argc, argv);
}

#include "tst_inkonneed.moc"
