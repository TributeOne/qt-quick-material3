// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include <QtGui/QPointingDevice>
#include <QtGui/QWheelEvent>
#include <QtQuick/QQuickWindow>

// Two fingers on a touchpad, which are events of a wheel with a phase, scroll a menu that is higher
// than its room, as the source's scrollables listen to a touchpad (flutter 3.47.9:
// widgets/scroll_configuration.dart:29-38). A finger, a mouse and its wheel are in
// tst_menumouse.qml; here a wheel turns over an entry that is cut.
class tst_MenuScroll : public QObject
{
    Q_OBJECT

private slots:
    void touchpad_data();
    void touchpad();
    void overACutEntry_data();
    void overACutEntry();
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

// A notch of a mouse's wheel. Its way hangs on the time since the last one and is an animation
// (Qt 6.11.3: qquickflickable.cpp, wheelEvent()): both are the test's here.
static void turn(const SteppedScene &scene, QPointF at, quint64 time)
{
    static const QPointingDevice mouse(QStringLiteral("test mouse"), 4714,
                                       QInputDevice::DeviceType::Mouse,
                                       QPointingDevice::PointerType::Generic,
                                       QInputDevice::Capability::Position
                                               | QInputDevice::Capability::Scroll,
                                       1, 3);
    QQuickWindow *window = scene.root()->window();
    QWheelEvent event(at, window->mapToGlobal(at), {}, QPoint(0, -120), Qt::NoButton,
                      Qt::NoModifier, Qt::NoScrollPhase, false, Qt::MouseEventNotSynthesized,
                      &mouse);
    event.setTimestamp(time);
    event.ignore();
    QCoreApplication::sendEvent(window, &event);
    QCoreApplication::processEvents();
}

void tst_MenuScroll::overACutEntry_data()
{
    QTest::addColumn<bool>("wheel");
    QTest::addColumn<QByteArray>("page");
    QTest::addColumn<QByteArray>("open");
    QTest::addColumn<QByteArray>("menu");
    const QByteArray entries = "Repeater { model: 12; MenuItem { text: \"Entry\" } }";
    for (const bool wheel : { false, true }) {
        const char *by = wheel ? "wheel" : "touchpad";
        QTest::addRow("%s, a long menu", by)
                << wheel << "Menu { id: menu; " + entries + " }\n"
                << QByteArray("menu.popup(root, 16, 16)") << QByteArray("menu");
        QTest::addRow("%s, a long submenu", by)
                << wheel << "Menu { id: menu; Menu { id: sub; title: \"Sub\"; " + entries + " } }\n"
                << QByteArray("menu.popup(root, 16, 16); menu.currentIndex = 0")
                << QByteArray("sub");
    }
}

// The list scrolls as far with the pointer at its lower edge, on an entry that is cut, as with it
// in the middle: the entry that comes to lie under it becomes the current one and is not brought
// into view (tst_menumouse.qml, test_pointingScrollsNothing())
void tst_MenuScroll::overACutEntry()
{
    QFETCH(bool, wheel);
    QFETCH(QByteArray, page);
    QFETCH(QByteArray, open);
    QFETCH(QByteArray, menu);
    QList<qreal> ends;
    for (const bool atTheEdge : { false, true }) {
        SteppedScene scene("import QtQuick.Controls\n"
                           "Item { id: root; width: 400; height: 300\n"
                           "Theme.platform: Theme.IOS\n"
                           "function openIt() { " + open + " }\n"
                           "function list() { return " + menu + ".contentItem }\n"
                           "function current() { return " + menu + ".currentIndex }\n"
                           + page + "}");
        QVERIFY(scene.isValid());
        QVERIFY(QMetaObject::invokeMethod(scene.root(), "openIt"));
        scene.step(0);
        scene.step(0);
        scene.step(1500);
        scene.step(0);
        QVariant answer;
        QVERIFY(QMetaObject::invokeMethod(scene.root(), "list", Q_RETURN_ARG(QVariant, answer)));
        auto *list = answer.value<QQuickItem *>();
        QVERIFY(list);
        const qreal start = list->property("contentY").toReal();
        const QPoint at = list->mapToScene(QPointF(60, atTheEdge ? list->height() - 4
                                                                 : list->height() / 2))
                                  .toPoint();
        QTest::mouseMove(scene.root()->window(), at - QPoint(1, 0));
        QTest::mouseMove(scene.root()->window(), at);
        scene.frame();
        QVERIFY(QMetaObject::invokeMethod(scene.root(), "current", Q_RETURN_ARG(QVariant, answer)));
        QCOMPARE_GE(answer.toInt(), 0);
        quint64 time = 1000;
        if (wheel) {
            turn(scene, at, time);
            for (int i = 0; i < 60; ++i)
                scene.step(16);
            QCOMPARE(list->property("moving").toBool(), false);
        } else {
            roll(scene, at, {}, Qt::ScrollBegin, time);
            for (int i = 0; i < 6; ++i) {
                roll(scene, at, QPoint(0, -10), Qt::ScrollUpdate, time += 16);
                scene.frame();
            }
        }
        ends << list->property("contentY").toReal() - start;
        if (!wheel)
            roll(scene, at, {}, Qt::ScrollEnd, time += 16);
    }
    QCOMPARE_GT(ends.at(0), 20.0);
    QCOMPARE(ends.at(1), ends.at(0));
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_MenuScroll>(argc, argv);
}

#include "tst_menuscroll.moc"
