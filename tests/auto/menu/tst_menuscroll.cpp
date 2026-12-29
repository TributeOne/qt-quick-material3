// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include <QtGui/QPointingDevice>
#include <QtGui/QWheelEvent>
#include <QtQuick/QQuickWindow>

// Two fingers on a touchpad, which are events of a wheel with a phase, scroll a menu that is higher
// than its room, as the source's scrollables listen to a touchpad (flutter 3.47.9:
// widgets/scroll_configuration.dart:29-38). A finger, a mouse and its wheel are in
// tst_menumouse.qml.
class tst_MenuScroll : public QObject
{
    Q_OBJECT

private slots:
    void touchpad_data();
    void touchpad();
};

static void roll(const SteppedScene &scene, QPointF at, QPoint pixels, Qt::ScrollPhase phase,
                 quint64 time)
{
    static const QPointingDevice pad(QStringLiteral("test touchpad"), 4713,
                                     QInputDevice::DeviceType::TouchPad,
                                     QPointingDevice::PointerType::Finger,
                                     QInputDevice::Capability::Position
                                             | QInputDevice::Capability::PixelScroll,
                                     2, 1);
    QQuickWindow *window = scene.root()->window();
    QWheelEvent event(at, window->mapToGlobal(at), pixels, pixels * 2, Qt::NoButton,
                      Qt::NoModifier, phase, false, Qt::MouseEventSynthesizedBySystem, &pad);
    event.setTimestamp(time);
    event.ignore();
    QCoreApplication::sendEvent(window, &event);
    QCoreApplication::processEvents();
}

void tst_MenuScroll::touchpad_data()
{
    // What is on the page, how it opens, the list that scrolls, and the way of the fingers
    QTest::addColumn<QByteArray>("page");
    QTest::addColumn<QByteArray>("open");
    QTest::addColumn<QByteArray>("list");
    QTest::addColumn<QByteArray>("property");
    QTest::addColumn<QPoint>("way");
    const QByteArray entries = "Repeater { model: 12; MenuItem { text: \"Entry\" } }";
    QTest::newRow("a long menu")
            << "Menu { id: menu; " + entries + " }\n"
            << QByteArray("menu.popup(root, 16, 16)") << QByteArray("menu.contentItem")
            << QByteArray("contentY") << QPoint(0, -10);
    QTest::newRow("a long submenu")
            << "Menu { id: menu; Menu { id: sub; title: \"Sub\"; " + entries + " } }\n"
            << QByteArray("menu.popup(root, 16, 16); menu.currentIndex = 0")
            << QByteArray("sub.contentItem") << QByteArray("contentY") << QPoint(0, -10);
    if (QGuiApplication::platformName() == QLatin1String("cocoa"))
        return; // Qt shows the bar in the bar of the system
    QTest::newRow("a bar without room")
            << QByteArray("MenuBar { id: bar; width: 120\n"
                          "Menu { title: \"File\"; MenuItem { text: \"New\" } }\n"
                          "Menu { title: \"View\"; MenuItem { text: \"Zoom\" } }\n"
                          "Menu { title: \"Help\"; MenuItem { text: \"About\" } } }\n")
            << QByteArray() << QByteArray("bar.contentItem") << QByteArray("contentX")
            << QPoint(-10, 0);
}

void tst_MenuScroll::touchpad()
{
    QFETCH(QByteArray, page);
    QFETCH(QByteArray, open);
    QFETCH(QByteArray, list);
    QFETCH(QByteArray, property);
    QFETCH(QPoint, way);
    SteppedScene scene("import QtQuick.Controls\n"
                       "Item { id: root; width: 400; height: 300\n"
                       "Theme.platform: Theme.IOS\n"
                       "function openIt() { " + open + " }\n"
                       "function list() { return " + list + " }\n"
                       + page + "}");
    QVERIFY(scene.isValid());
    QVERIFY(QMetaObject::invokeMethod(scene.root(), "openIt"));
    scene.step(0);
    scene.step(0);
    scene.step(1500);
    scene.step(0);
    QVariant answer;
    QVERIFY(QMetaObject::invokeMethod(scene.root(), "list", Q_RETURN_ARG(QVariant, answer)));
    const auto *view = answer.value<QQuickItem *>();
    QVERIFY(view);
    const qreal start = view->property(property).toReal();
    const QPointF at = view->mapToScene(view->boundingRect().center());
    quint64 time = 1000;
    roll(scene, at, {}, Qt::ScrollBegin, time);
    for (int i = 0; i < 6; ++i)
        roll(scene, at, way, Qt::ScrollUpdate, time += 16);
    QVERIFY(view->property(property).toReal() > start + 20);
    roll(scene, at, {}, Qt::ScrollEnd, time += 16);
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_MenuScroll>(argc, argv);
}

#include "tst_menuscroll.moc"
