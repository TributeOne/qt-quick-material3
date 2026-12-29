// SPDX-License-Identifier: BSD-3-Clause
#include "steppedscene.h"

#include "ink/pointerwatch.h"

#include <QtQuick/QQuickWindow>
#include <QtTest/QSignalSpy>
#include <QtGui/QPointingDevice>
#include <QtGui/QTabletEvent>

using Material3::PointerWatch;
using System = QOperatingSystemVersion;

// What PointerWatch says after each kind of input: whether the last pointer was a finger, which a
// mouse ends, and whether a focus is to be shown, which a key brings back and a mouse does not
// (flutter: widgets/focus_manager.dart:2191-2238, 2373-2395)
class tst_PointerWatch : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void atFirst_data();
    void atFirst();
    void mouseBeforeAnythingElse_data();
    void mouseBeforeAnythingElse();
    void finger();
    void mouseAfterAFinger();
    void stylus_data();
    void stylus();
    void keys_data();
    void keys();
    void backKey();
    void shortcut();

private:
    void tap(SteppedScene &scene);

    QPointingDevice *m_touch = nullptr;
};

static const QByteArray sceneQml = "Item { id: root; width: 200; height: 200\n"
                                   "property bool hovered: sensor.hovered\n"
                                   "property int shortcuts: 0\n"
                                   "HoverSensor { id: sensor }\n"
                                   "Shortcut { sequence: \"F5\"; onActivated: ++root.shortcuts } }";

// Counts the keys that come to the window as pressed
class KeyCounter : public QObject
{
public:
    bool eventFilter(QObject *, QEvent *event) override
    {
        presses += event->type() == QEvent::KeyPress;
        return false;
    }

    int presses = 0;
};

static void moveMouse(SteppedScene &scene, const QPoint &to)
{
    QTest::mouseMove(scene.root()->window(), to - QPoint(1, 0));
    QTest::mouseMove(scene.root()->window(), to);
    scene.step(16);
}

static bool hovered(const SteppedScene &scene)
{
    return scene.root()->property("hovered").toBool();
}

void tst_PointerWatch::tap(SteppedScene &scene)
{
    QQuickWindow *window = scene.root()->window();
    QTest::touchEvent(window, m_touch).press(0, QPoint(50, 50), window);
    QTest::touchEvent(window, m_touch).release(0, QPoint(50, 50), window);
    scene.step(16);
}

void tst_PointerWatch::initTestCase()
{
    m_touch = QTest::createTouchDevice();
    // the first scene of a program sees the application become active
    SteppedScene scene("Item { width: 100; height: 100 }");
    QVERIFY(scene.isValid());
}

void tst_PointerWatch::atFirst_data()
{
    QTest::addColumn<System::OSType>("system");
    QTest::addColumn<bool>("shows");
    QTest::newRow("Android") << System::Android << false;
    QTest::newRow("iOS") << System::IOS << false;
    QTest::newRow("macOS") << System::MacOS << true;
    QTest::newRow("Windows") << System::Windows << true;
    // Qt has no value of its own for Linux
    QTest::newRow("Linux") << System::Unknown << true;
}

void tst_PointerWatch::atFirst()
{
    QFETCH(System::OSType, system);
    QFETCH(bool, shows);
    QCOMPARE(PointerWatch::showsFocusAtFirst(system), shows);
    QCOMPARE(PointerWatch(system).showsFocus(), shows);
    QCOMPARE(PointerWatch(system).isFinger(), false);
    if (system == System::currentType())
        QCOMPARE(PointerWatch().showsFocus(), shows);
}

void tst_PointerWatch::mouseBeforeAnythingElse_data()
{
    QTest::addColumn<System::OSType>("system");
    QTest::newRow("Android") << System::Android;
    QTest::newRow("iOS") << System::IOS;
    QTest::newRow("macOS") << System::MacOS;
}

void tst_PointerWatch::mouseBeforeAnythingElse()
{
    QFETCH(System::OSType, system);
    SteppedScene scene(sceneQml);
    QVERIFY(scene.isValid());
    PointerWatch watch(system);
    moveMouse(scene, { 100, 100 });
    QCOMPARE(watch.showsFocus(), true);
    // only until a finger comes
    tap(scene);
    QCOMPARE(watch.showsFocus(), false);
    moveMouse(scene, { 120, 120 });
    QCOMPARE(watch.showsFocus(), false);
}

void tst_PointerWatch::finger()
{
    SteppedScene scene(sceneQml);
    QVERIFY(scene.isValid());
    QQuickWindow *window = scene.root()->window();
    PointerWatch watch(System::MacOS);
    QSignalSpy changes(&watch, &PointerWatch::showsFocusChanged);
    QTest::touchEvent(window, m_touch).press(0, QPoint(50, 50), window);
    QCOMPARE(watch.isFinger(), true);
    QCOMPARE(watch.showsFocus(), false);
    // a finger that goes up counts too
    QTest::keyPress(window, Qt::Key_Shift);
    QCOMPARE(watch.showsFocus(), true);
    QTest::touchEvent(window, m_touch).release(0, QPoint(50, 50), window);
    QCOMPARE(watch.isFinger(), true);
    QCOMPARE(watch.showsFocus(), false);
    QCOMPARE(changes.count(), 3);
    QTest::keyRelease(window, Qt::Key_Shift);
}

void tst_PointerWatch::mouseAfterAFinger()
{
    SteppedScene scene(sceneQml);
    QVERIFY(scene.isValid());
    QQuickWindow *window = scene.root()->window();
    PointerWatch watch(System::MacOS);
    moveMouse(scene, { 100, 100 });
    QCOMPARE(hovered(scene), true);
    tap(scene);
    QCOMPARE(watch.isFinger(), true);
    QCOMPARE(hovered(scene), false);
    QCOMPARE(watch.showsFocus(), false);

    // the mouse is over things again, and the focus is still not shown
    moveMouse(scene, { 120, 120 });
    QTest::mouseClick(window, Qt::LeftButton, {}, { 120, 120 });
    QCOMPARE(watch.isFinger(), false);
    QCOMPARE(hovered(scene), true);
    QCOMPARE(watch.showsFocus(), false);
}

void tst_PointerWatch::stylus_data()
{
    QTest::addColumn<QEvent::Type>("type");
    QTest::newRow("hovers") << QEvent::TabletMove;
    QTest::newRow("comes down") << QEvent::TabletPress;
    QTest::newRow("goes up") << QEvent::TabletRelease;
}

void tst_PointerWatch::stylus()
{
    QFETCH(QEvent::Type, type);
    SteppedScene scene(sceneQml);
    QVERIFY(scene.isValid());
    QQuickWindow *window = scene.root()->window();
    const QPointingDevice pen(QStringLiteral("test stylus"), 77, QInputDevice::DeviceType::Stylus,
                              QPointingDevice::PointerType::Pen,
                              QInputDevice::Capability::Position
                                      | QInputDevice::Capability::Hover,
                              1, 2);
    const bool press = type == QEvent::TabletPress;
    const auto send = [&] {
        const QPointF at(50, 50);
        QTabletEvent event(type, &pen, at, window->mapToGlobal(at), press ? 0.5 : 0, 0, 0, 0, 0, 0,
                           {}, type == QEvent::TabletMove ? Qt::NoButton : Qt::LeftButton,
                           press ? Qt::LeftButton : Qt::NoButton);
        QCoreApplication::sendEvent(window, &event);
        scene.step(16);
    };
    for (const bool finger : { false, true }) {
        PointerWatch watch(System::MacOS);
        if (finger)
            tap(scene);
        QTest::keyClick(window, Qt::Key_Shift);
        QCOMPARE(watch.showsFocus(), true);
        send();
        QCOMPARE(watch.showsFocus(), false);
        // a stylus says nothing about a finger
        QCOMPARE(watch.isFinger(), finger);
    }
}

void tst_PointerWatch::keys_data()
{
    QTest::addColumn<System::OSType>("system");
    QTest::newRow("Android") << System::Android;
    QTest::newRow("macOS") << System::MacOS;
}

void tst_PointerWatch::keys()
{
    QFETCH(System::OSType, system);
    SteppedScene scene(sceneQml);
    QVERIFY(scene.isValid());
    QQuickWindow *window = scene.root()->window();
    PointerWatch watch(system);
    QTest::keyPress(window, Qt::Key_Shift);
    QCOMPARE(watch.showsFocus(), true);
    // a finger taps while the key is held, and the key goes up
    tap(scene);
    QCOMPARE(watch.showsFocus(), false);
    QTest::keyRelease(window, Qt::Key_Shift);
    QCOMPARE(watch.showsFocus(), true);
    // a key says nothing about a finger, and a mouse no longer matters
    QCOMPARE(watch.isFinger(), true);
    QCOMPARE(hovered(scene), false);
    moveMouse(scene, { 120, 120 });
    QCOMPARE(watch.showsFocus(), true);
}

// Android sends it for the back button of the system, below a finger
void tst_PointerWatch::backKey()
{
    SteppedScene scene(sceneQml);
    QVERIFY(scene.isValid());
    QQuickWindow *window = scene.root()->window();
    PointerWatch watch(System::Android);
    QTest::keyClick(window, Qt::Key_Back);
    QCOMPARE(watch.showsFocus(), false);
    // it has not decided either: a mouse still does
    moveMouse(scene, { 100, 100 });
    QCOMPARE(watch.showsFocus(), true);
    tap(scene);
    QTest::keyPress(window, Qt::Key_Back);
    QCOMPARE(watch.showsFocus(), false);
    QTest::keyRelease(window, Qt::Key_Back);
    QCOMPARE(watch.showsFocus(), false);
}

// A key that a shortcut takes does not come to the window as pressed. The key is held here, since
// letting it go would switch the focus on by itself.
void tst_PointerWatch::shortcut()
{
    SteppedScene scene(sceneQml);
    QVERIFY(scene.isValid());
    QQuickWindow *window = scene.root()->window();
    window->requestActivate();
    QVERIFY(QTest::qWaitForWindowActive(window));
    PointerWatch watch(System::MacOS);
    tap(scene);
    QCOMPARE(watch.showsFocus(), false);

    KeyCounter counter;
    window->installEventFilter(&counter);
    QTest::keyPress(window, Qt::Key_F5);
    QCOMPARE(scene.root()->property("shortcuts").toInt(), 1);
    QCOMPARE(counter.presses, 0);
    QCOMPARE(watch.showsFocus(), true);
    QTest::keyRelease(window, Qt::Key_F5);
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_PointerWatch>(argc, argv);
}

#include "tst_pointerwatch.moc"
