// SPDX-License-Identifier: BSD-3-Clause
#include "steppedscene.h"

#include <QtGui/QPointingDevice>
#include <QtQuick/QQuickWindow>

// TapDown alone, beside a button of Qt's templates: nothing else in the scene knows of the pointer,
// so what it needs for that it has to bring itself.
class tst_TapDown : public QObject
{
    Q_OBJECT

private slots:
    void firstPress_data();
    void firstPress();
    void madeUnderTheFinger();
};

static const QByteArray sceneQml =
        "import QtQuick.Templates as T\nimport Material3\n"
        "Item { width: 200; height: 120\n"
        "readonly property TapDown tapDown: TapDown { control: button }\n"
        "property Component another: Component { TapDown { control: button } }\n"
        "property TapDown late\n"
        "function makeLate() { late = another.createObject(this) }\n"
        "T.Button { id: button; objectName: \"button\"; x: 20; y: 20; width: 120; height: 60 } }";

static bool isDown(const SteppedScene &scene, const char *name = "tapDown")
{
    return scene.root()->property(name).value<QObject *>()->property("down").toBool();
}

static QPointingDevice *touchDevice()
{
    static QPointingDevice *device = QTest::createTouchDevice();
    return device;
}

void tst_TapDown::firstPress_data()
{
    QTest::addColumn<bool>("finger");
    QTest::newRow("a finger's") << true;
    QTest::newRow("a mouse's") << false;
}

// The first press of all: a finger's comes 100 ms late, a mouse's at once
void tst_TapDown::firstPress()
{
    QFETCH(bool, finger);
    SteppedScene scene(sceneQml);
    QVERIFY(scene.isValid());
    QQuickWindow *window = scene.root()->window();
    const QPoint at(45, 33);
    if (finger)
        QTest::touchEvent(window, touchDevice()).press(0, at, window);
    else
        QTest::mousePress(window, Qt::LeftButton, {}, at);
    scene.step(0);
    scene.step(80);
    QVERIFY(scene.find(QStringLiteral("button"))->property("down").toBool());
    QCOMPARE(isDown(scene), !finger);
    scene.step(20);
    QVERIFY(isDown(scene));
    if (finger)
        QTest::touchEvent(window, touchDevice()).release(0, at, window);
    else
        QTest::mouseRelease(window, Qt::LeftButton, {}, at);
    QVERIFY(!isDown(scene));
}

// One that is made while a finger is down, for an item that comes into view then, takes the next
// press of that finger for a finger's
void tst_TapDown::madeUnderTheFinger()
{
    SteppedScene scene(sceneQml);
    QVERIFY(scene.isValid());
    QQuickWindow *window = scene.root()->window();
    const QPoint beside(180, 100);
    const QPoint at(45, 33);
    QTest::touchEvent(window, touchDevice()).press(0, beside, window);
    QMetaObject::invokeMethod(scene.root(), "makeLate");
    QTest::touchEvent(window, touchDevice()).stationary(0).press(1, at, window);
    scene.step(0);
    scene.step(80);
    QVERIFY(scene.find(QStringLiteral("button"))->property("down").toBool());
    QVERIFY(!isDown(scene, "late"));
    scene.step(20);
    QVERIFY(isDown(scene, "late"));
    QTest::touchEvent(window, touchDevice()).release(0, beside, window).release(1, at, window);
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_TapDown>(argc, argv);
}

#include "tst_tapdown.moc"
