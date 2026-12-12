// SPDX-License-Identifier: BSD-3-Clause
#include "steppedscene.h"

#include <QtQuick/QQuickWindow>
#include <QtGui/QPointingDevice>
#include <QtCore/QRegularExpression>

// A HoverSensor and the item it watches, destroyed in either order while a pointer is on
// the item. The sensor's parent item is not its owner here (as in a Tooltip, which holds
// its sensor in a property): its HoverHandler becomes a child of the item it watches, and
// either may go first. There to be run with the address sanitizer too.
class tst_HoverSensorLifetime : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void parentGoesFirst_data();
    void parentGoesFirst();
    void sensorGoesFirst_data();
    void sensorGoesFirst();
    void parentChanges();
    void menuGoesWhileOpen();

private:
    QPointingDevice *m_touch = nullptr;
};

static const QByteArray sceneQml =
        "Item { id: scene; width: 360; height: 240\n"
        // assigned, not bound: a binding would give the sensor no item when first goes
        "property Item watched; Component.onCompleted: watched = first\n"
        "Item { id: first; objectName: \"first\"; x: 20; y: 20; width: 80; height: 40 }\n"
        "Item { id: second; objectName: \"second\"; x: 20; y: 120; width: 80; height: 40 }\n"
        "QtObject { objectName: \"owner\"\n"
        "property HoverSensor sensor: HoverSensor { parent: scene.watched } }\n"
        "}";

static void addWays()
{
    QTest::addColumn<bool>("finger");
    QTest::addColumn<bool>("atOnce");
    QTest::newRow("mouse, at once") << false << true;
    QTest::newRow("mouse, later") << false << false;
    QTest::newRow("finger, at once") << true << true;
    QTest::newRow("finger, later") << true << false;
}

static QQuickItem *sensorOf(const SteppedScene &scene)
{
    QObject *owner = scene.find<QObject>(QStringLiteral("owner"));
    return owner ? owner->property("sensor").value<QQuickItem *>() : nullptr;
}

static void enter(SteppedScene &scene, QPointingDevice *touch, bool finger)
{
    QQuickWindow *window = scene.root()->window();
    if (finger) {
        QTest::touchEvent(window, touch).press(0, QPoint(60, 40), window);
    } else {
        QTest::mouseMove(window, QPoint(350, 235));
        QTest::mouseMove(window, QPoint(60, 40));
    }
    scene.step(16);
}

static void leave(SteppedScene &scene, QPointingDevice *touch, bool finger)
{
    QQuickWindow *window = scene.root()->window();
    if (finger) {
        QTest::touchEvent(window, touch).move(0, QPoint(64, 44), window);
        scene.step(16);
        QTest::touchEvent(window, touch).release(0, QPoint(64, 44), window);
    } else {
        QTest::mouseMove(window, QPoint(64, 44));
        scene.step(16);
        QTest::mouseMove(window, QPoint(350, 235));
    }
    scene.step(16);
}

static void destroy(SteppedScene &scene, QObject *object, bool atOnce)
{
    if (atOnce)
        delete object;
    else
        object->deleteLater();
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    scene.step(0);
}

void tst_HoverSensorLifetime::initTestCase()
{
    m_touch = QTest::createTouchDevice();
}

void tst_HoverSensorLifetime::parentGoesFirst_data()
{
    addWays();
}

void tst_HoverSensorLifetime::parentGoesFirst()
{
    QFETCH(bool, finger);
    QFETCH(bool, atOnce);
    SteppedScene scene(sceneQml);
    QVERIFY(scene.isValid());
    QPointer<QQuickItem> sensor = sensorOf(scene);
    QVERIFY(sensor);
    enter(scene, m_touch, finger);
    if (!finger)
        QVERIFY(sensor->property("hovered").toBool());
    QPointer<QQuickItem> first = scene.find(QStringLiteral("first"));
    destroy(scene, first, atOnce);
    QVERIFY(!first);
    // its owner keeps it, and it watches nothing
    QVERIFY(sensor);
    QVERIFY(!sensor->property("hovered").toBool());
    leave(scene, m_touch, finger);
    destroy(scene, scene.find<QObject>(QStringLiteral("owner")), atOnce);
    QVERIFY(!sensor);
    leave(scene, m_touch, false);
}

void tst_HoverSensorLifetime::sensorGoesFirst_data()
{
    addWays();
}

void tst_HoverSensorLifetime::sensorGoesFirst()
{
    QFETCH(bool, finger);
    QFETCH(bool, atOnce);
    SteppedScene scene(sceneQml);
    QVERIFY(scene.isValid());
    QPointer<QQuickItem> sensor = sensorOf(scene);
    QVERIFY(sensor);
    enter(scene, m_touch, finger);
    destroy(scene, scene.find<QObject>(QStringLiteral("owner")), atOnce);
    QVERIFY(!sensor);
    // the item that was watched goes on getting the pointer
    leave(scene, m_touch, finger);
    enter(scene, m_touch, false);
    QPointer<QQuickItem> first = scene.find(QStringLiteral("first"));
    destroy(scene, first, atOnce);
    QVERIFY(!first);
    leave(scene, m_touch, false);
}

// The sensor goes to another item while a mouse is on the first one, which then goes
void tst_HoverSensorLifetime::parentChanges()
{
    SteppedScene scene(sceneQml);
    QVERIFY(scene.isValid());
    QQuickItem *sensor = sensorOf(scene);
    QVERIFY(sensor);
    enter(scene, m_touch, false);
    QQuickItem *second = scene.find(QStringLiteral("second"));
    QVERIFY(scene.root()->setProperty("watched", QVariant::fromValue(second)));
    scene.step(16);
    QCOMPARE(sensor->parentItem(), second);
    destroy(scene, scene.find(QStringLiteral("first")), true);
    QTest::mouseMove(scene.root()->window(), QPoint(60, 140));
    scene.step(16);
    QVERIFY(sensor->property("hovered").toBool());
    QTest::mouseMove(scene.root()->window(), QPoint(350, 235));
    scene.step(16);
    QVERIFY(!sensor->property("hovered").toBool());
}

// Pages with an open menu follow each other in one engine. An entry's sensor loses its
// parent and its watchers on the way, and it is not evaluated without them: the engine
// tells such an error when it creates the next page.
void tst_HoverSensorLifetime::menuGoesWhileOpen()
{
    QTest::failOnWarning(QRegularExpression(QStringLiteral("TypeError")));
    SteppedScene scene("import QtQuick.Controls\n"
                       "Item { id: scene; width: 360; height: 400\n"
                       "property Item page\n"
                       "function next() {\n"
                       "if (page) page.destroy()\n"
                       "page = pageComponent.createObject(scene) }\n"
                       "Component { id: pageComponent\n"
                       "Item { width: 360; height: 400\n"
                       "Component.onCompleted: button.showButtonMenu()\n"
                       "PopupMenuButton { id: button; x: 16; y: 200\n"
                       "Repeater { model: 12; MenuItem { text: \"Entry\" } } } } } }");
    QVERIFY(scene.isValid());
    for (int i = 0; i < 8; ++i) {
        QVERIFY(QMetaObject::invokeMethod(scene.root(), "next"));
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
        scene.step(0);
        scene.step(100);
        QVERIFY(scene.root()->property("page").value<QQuickItem *>());
    }
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_HoverSensorLifetime>(argc, argv);
}

#include "tst_hoversensorlifetime.moc"
