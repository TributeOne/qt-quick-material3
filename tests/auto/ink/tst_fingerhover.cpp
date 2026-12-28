// SPDX-License-Identifier: BSD-3-Clause
#include "steppedscene.h"

#include <QtQuick/QQuickWindow>
#include <QtGui/QPointingDevice>

#include <algorithm>

// A finger hovers nothing, whatever becomes of its press. Qt Quick takes the last place of
// a finger for that of a mouse, and while the scene changes it hovers in every frame what
// lies there: the rows of a list that scrolls under a finger, also those on which the finger
// never went down.
class tst_FingerHover : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void list_data();
    void list();
    void mouseAfterTheFinger();
    void everyControl_data();
    void everyControl();
    void stylus();

private:
    QPointingDevice *m_touch = nullptr;
};

// A list that Qt's own Flickable moves, and one that a handler moves, which takes the touch
// from the row as the scroller of an app may do it: no item has the touch then
static QByteArray sceneQml(bool flickable)
{
    const QByteArray rows = "Column { id: rows; width: 360\n"
                            "Repeater { model: 12; ListTile { width: 360; title: \"Row\"\n"
                            "onClicked: {} } } }\n";
    if (flickable) {
        return "Item { width: 400; height: 400\n"
               "Flickable { objectName: \"list\"; anchors.fill: parent\n"
               "contentHeight: rows.height\n" + rows + "} }";
    }
    return "Item { width: 400; height: 400\n"
           "Item { objectName: \"list\"; anchors.fill: parent\n"
           "property real contentY: -rows.y\n"
           + rows +
           "DragHandler { target: rows; xAxis.enabled: false\n"
           "grabPermissions: PointerHandler.CanTakeOverFromAnything } } }";
}

static QList<QQuickItem *> sensorsIn(const QQuickItem *item)
{
    QList<QQuickItem *> sensors;
    const QList<QQuickItem *> children = item->childItems();
    for (QQuickItem *child : children) {
        if (QByteArray(child->metaObject()->className()).startsWith("HoverSensor"))
            sensors.append(child);
        // that of a Tooltip is no child of its target
        if (auto *sensor = child->property("sensor").value<QQuickItem *>())
            sensors.append(sensor);
        sensors.append(sensorsIn(child));
    }
    return sensors;
}

// How many of the sensors in the scene are hovered
static int hovered(const SteppedScene &scene)
{
    const QList<QQuickItem *> sensors = sensorsIn(scene.root());
    return int(std::count_if(sensors.begin(), sensors.end(), [](const QQuickItem *sensor) {
        return sensor->property("hovered").toBool();
    }));
}

void tst_FingerHover::initTestCase()
{
    m_touch = QTest::createTouchDevice();
    // the first scene of a program sees the application become active
    SteppedScene scene("Item { width: 100; height: 100 }");
    QVERIFY(scene.isValid());
}

void tst_FingerHover::list_data()
{
    QTest::addColumn<bool>("flickable");
    QTest::newRow("Flickable") << true;
    QTest::newRow("handler") << false;
}

void tst_FingerHover::list()
{
    QFETCH(bool, flickable);
    SteppedScene scene(sceneQml(flickable));
    QVERIFY(scene.isValid());
    QQuickWindow *window = scene.root()->window();
    QQuickItem *list = scene.find(QStringLiteral("list"));
    QVERIFY(list);
    QCOMPARE(sensorsIn(scene.root()).size(), 12);
    // the pointer of the desktop lies somewhere: away from the rows (a move to where it is
    // would be none)
    QTest::mouseMove(window, QPoint(380, 380));
    QTest::mouseMove(window, QPoint(390, 390));
    scene.step(16);
    QCOMPARE(hovered(scene), 0);

    QPoint at(40, 300);
    QTest::touchEvent(window, m_touch).press(0, at, window);
    scene.step(16);
    SKIP_IF_ACTIVATION_LOST(scene);
    QCOMPARE(hovered(scene), 0);
    for (int i = 0; i < 20; ++i) {
        QTest::qWait(10); // Flickable measures the speed in real time
        at += QPoint(0, -8);
        QTest::touchEvent(window, m_touch).move(0, at, window);
        scene.step(16);
        QCOMPARE(hovered(scene), 0);
    }
    QVERIFY(list->property("contentY").toReal() > 80);

    // the finger lies still, and the scene changes under it
    for (int i = 0; i < 20; ++i) {
        scene.root()->setProperty("y", i % 2);
        scene.step(16);
        QCOMPARE(hovered(scene), 0);
    }
    // the rows go on without the finger, another one comes under it
    if (flickable) {
        list->setProperty("contentY", list->property("contentY").toReal() + 60);
        scene.step(16);
        QCOMPARE(hovered(scene), 0);
        scene.step(16);
        QCOMPARE(hovered(scene), 0);
    }

    QTest::touchEvent(window, m_touch).release(0, at, window);
    for (int i = 0; i < 10; ++i) {
        scene.step(16);
        QCOMPARE(hovered(scene), 0);
    }
}

// A mouse that moves hovers again
void tst_FingerHover::mouseAfterTheFinger()
{
    SteppedScene scene(sceneQml(true));
    QVERIFY(scene.isValid());
    QQuickWindow *window = scene.root()->window();
    QTest::mouseMove(window, QPoint(40, 30));
    scene.step(16);
    QCOMPARE(hovered(scene), 1);

    QTest::touchEvent(window, m_touch).press(0, QPoint(200, 200), window);
    scene.step(16);
    QCOMPARE(hovered(scene), 0);
    QTest::touchEvent(window, m_touch).release(0, QPoint(200, 200), window);
    scene.step(16);
    QCOMPARE(hovered(scene), 0);

    QTest::mouseMove(window, QPoint(44, 34));
    scene.step(16);
    QCOMPARE(hovered(scene), 1);
}

void tst_FingerHover::everyControl_data()
{
    QTest::addColumn<QByteArray>("qml");
    const auto add = [](const char *name, const QByteArray &qml) { QTest::newRow(name) << qml; };
    add("TextButton", "TextButton { text: \"Text\"; onClicked: {} }");
    add("FilledButton", "FilledButton { text: \"Text\"; onClicked: {} }");
    add("OutlinedButton", "OutlinedButton { text: \"Text\"; onClicked: {} }");
    add("ElevatedButton", "ElevatedButton { text: \"Text\"; onClicked: {} }");
    add("IconButton", "IconButton { icon.name: \"add\"; onClicked: {} }");
    add("IconButton with a tooltip",
        "IconButton { icon.name: \"add\"; tooltip: \"Add\"; onClicked: {} }");
    add("PopupMenuButton", "PopupMenuButton { MenuItem { text: \"Entry\" } }");
    add("SegmentedButton", "SegmentedButton { selected: [0]; ButtonSegment { label: \"Day\" }\n"
                           "ButtonSegment { label: \"Week\" } }");
    add("ActionChip", "ActionChip { text: \"Text\"; onClicked: {} }");
    add("ChoiceChip", "ChoiceChip { text: \"Text\" }");
    add("InputChip", "InputChip { text: \"Text\"; onClicked: {} }");
    add("CheckBox", "CheckBox { }");
    add("TextField", "TextField { width: 200 }");
    add("ListTile", "ListTile { width: 300; title: \"Row\"; onClicked: {} }");
    add("SwitchListTile", "SwitchListTile { width: 300; title: \"Row\" }");
    add("CheckboxListTile", "CheckboxListTile { width: 300; title: \"Row\" }");
    add("ItemDelegate", "ItemDelegate { width: 300; text: \"Row\" }");
    add("MenuItem", "MenuItem { width: 200; text: \"Entry\" }");
    add("Tooltip on a disabled button",
        "OutlinedButton { text: \"Text\"; enabled: false\n"
        "property Item sensor: tip.watchers.hoverSensor\n"
        "Tooltip { id: tip; message: \"Why\" } }");
}

// Every control that shows the hover: a mouse hovers it, a finger does not, neither while it
// lies there, nor when its press is taken, nor after it, and a mouse that moves does again
void tst_FingerHover::everyControl()
{
    QFETCH(QByteArray, qml);
    SteppedScene scene("import QtQuick.Controls\n"
                       "Item { width: 400; height: 300\n"
                       "Item { id: page; width: 400; height: 300\n"
                       "Item { objectName: \"place\"; x: 20; y: 100; "
                       "width: childrenRect.width; height: childrenRect.height\n"
                       + qml + "}\n"
                       "DragHandler { target: page; xAxis.enabled: false\n"
                       "grabPermissions: PointerHandler.CanTakeOverFromAnything } } }");
    QVERIFY(scene.isValid());
    QQuickWindow *window = scene.root()->window();
    const QQuickItem *place = scene.find(QStringLiteral("place"));
    QVERIFY(place);
    const QPoint away(390, 290);
    const QPoint on = place->mapToScene({ 20, place->height() / 2 }).toPoint();

    QTest::mouseMove(window, away + QPoint(-4, -4));
    QTest::mouseMove(window, away);
    scene.step(16);
    QCOMPARE(hovered(scene), 0);
    QTest::mouseMove(window, on);
    scene.step(16);
    const int byMouse = hovered(scene);
    QVERIFY(byMouse > 0);
    QTest::mousePress(window, Qt::LeftButton, {}, on);
    scene.step(16);
    SKIP_IF_ACTIVATION_LOST(scene);
    QCOMPARE(hovered(scene), byMouse);
    QTest::mouseMove(window, away);
    QTest::mouseRelease(window, Qt::LeftButton, {}, away);
    // Qt Quick hovers again with the first move after a release that something had taken
    QTest::mouseMove(window, away + QPoint(-2, 0));
    scene.step(16);
    QCOMPARE(hovered(scene), 0);

    const QPoint under = place->mapToScene({ 20, place->height() / 2 }).toPoint();
    QPoint at = under;
    QTest::touchEvent(window, m_touch).press(0, at, window);
    scene.step(16);
    QCOMPARE(hovered(scene), 0);
    for (int i = 0; i < 12; ++i) {
        at += QPoint(0, 4);
        QTest::touchEvent(window, m_touch).move(0, at, window);
        scene.step(16);
        QCOMPARE(hovered(scene), 0);
    }
    for (int i = 0; i < 6; ++i) {
        scene.root()->setProperty("opacity", i % 2 ? 1.0 : 0.9);
        scene.step(16);
        QCOMPARE(hovered(scene), 0);
    }
    QTest::touchEvent(window, m_touch).release(0, at, window);
    for (int i = 0; i < 6; ++i) {
        scene.root()->setProperty("opacity", i % 2 ? 1.0 : 0.9);
        scene.step(16);
        QCOMPARE(hovered(scene), 0);
    }

    QTest::mouseMove(window, away + QPoint(-4, 0));
    scene.step(16);
    QCOMPARE(hovered(scene), 0);
    QTest::mouseMove(window, place->mapToScene({ 20, place->height() / 2 }).toPoint());
    scene.step(16);
    QCOMPARE(hovered(scene), byMouse);
}

// A stylus does not hover (a known limit of HoverSensor), also where a finger was before
void tst_FingerHover::stylus()
{
    SteppedScene scene(sceneQml(true));
    QVERIFY(scene.isValid());
    QQuickWindow *window = scene.root()->window();
    QTest::mouseMove(window, QPoint(380, 380));
    QTest::mouseMove(window, QPoint(390, 390));
    scene.step(16);
    const QPointingDevice pen(QStringLiteral("test stylus"), 77, QInputDevice::DeviceType::Stylus,
                              QPointingDevice::PointerType::Pen,
                              QInputDevice::Capability::Position
                                      | QInputDevice::Capability::Hover,
                              1, 2);
    const auto send = [&](QEvent::Type type, QPointF at, Qt::MouseButton button,
                          Qt::MouseButtons buttons) {
        QTabletEvent event(type, &pen, at, window->mapToGlobal(at), buttons ? 0.5 : 0, 0, 0, 0,
                           0, 0, {}, button, buttons);
        QCoreApplication::sendEvent(window, &event);
        scene.step(16);
    };
    for (const bool finger : { false, true }) {
        if (finger) {
            QTest::touchEvent(window, m_touch).press(0, QPoint(40, 200), window);
            QTest::touchEvent(window, m_touch).release(0, QPoint(40, 200), window);
            scene.step(16);
        }
        send(QEvent::TabletMove, { 40, 40 }, Qt::NoButton, Qt::NoButton);
        QCOMPARE(hovered(scene), 0);
        send(QEvent::TabletPress, { 40, 40 }, Qt::LeftButton, Qt::LeftButton);
        QCOMPARE(hovered(scene), 0);
        send(QEvent::TabletRelease, { 40, 40 }, Qt::LeftButton, Qt::NoButton);
        QCOMPARE(hovered(scene), 0);
    }
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_FingerHover>(argc, argv);
}

#include "tst_fingerhover.moc"
