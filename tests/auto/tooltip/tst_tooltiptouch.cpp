// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include <QtTest/QTest>

// What a tooltip watches for a finger, in a list: no more than its target, also while the
// target is disabled and the touch is watched in an ancestor. A scroller that lets a drag
// begin at once where nothing else could take the press asks for the pointer handlers under
// the finger, and a handler over the rest of the list would take that from all of it.
class tst_TooltipTouch : public QObject
{
    Q_OBJECT

private slots:
    void watchesTheTargetOnly_data();
    void watchesTheTargetOnly();
    void inAWindowThatIsNotAtTheOrigin();
};

static const QByteArray listQml =
        "import QtQuick.Controls\n"
        "Item { id: scene; width: 360; height: 240\n"
        "Flickable { objectName: \"list\"; anchors.fill: parent; contentHeight: 1000\n"
        "Item { objectName: \"holder\"; x: 20; y: 30; width: 300; height: 600\n"
        "Item { objectName: \"target\"; x: 40; y: 50; width: 80; height: 40\n"
        "Tooltip { objectName: \"tip\"; message: \"Settings\" } } } } }";

// Whether an enabled pointer handler that takes touches is offered a press at a point of the
// scene: those of a visible and enabled item whose rectangle, with the handler's margin, has
// the point
static bool isWatched(const SteppedScene &scene, QPointF scenePosition)
{
    QList<QQuickItem *> items{ scene.root() };
    for (qsizetype i = 0; i < items.size(); ++i)
        items += items.at(i)->childItems();
    for (QQuickItem *item : std::as_const(items)) {
        if (!item->isVisible() || !item->isEnabled())
            continue;
        for (QObject *object : item->children()) {
            if (!object->inherits("QQuickPointHandler") || !object->property("enabled").toBool())
                continue;
            const qreal margin = object->property("margin").toReal();
            if (QRectF(QPointF(), item->size())
                        .adjusted(-margin, -margin, margin, margin)
                        .contains(item->mapFromScene(scenePosition)))
                return true;
        }
    }
    return false;
}

void tst_TooltipTouch::watchesTheTargetOnly_data()
{
    QTest::addColumn<QString>("disabled");
    QTest::newRow("enabled") << QString();
    QTest::newRow("disabled") << QStringLiteral("target");
    QTest::newRow("in a disabled item") << QStringLiteral("holder");
}

void tst_TooltipTouch::watchesTheTargetOnly()
{
    QFETCH(QString, disabled);
    SteppedScene scene(listQml);
    QVERIFY(scene.isValid());
    if (!disabled.isEmpty())
        scene.find(disabled)->setEnabled(false);

    // the target is at (60, 80), 80 x 40
    QVERIFY(isWatched(scene, { 100, 100 }));
    QVERIFY(isWatched(scene, { 61, 81 }));
    QVERIFY(isWatched(scene, { 139, 119 }));
    QVERIFY(!isWatched(scene, { 58, 100 }));
    QVERIFY(!isWatched(scene, { 142, 100 }));
    QVERIFY(!isWatched(scene, { 100, 78 }));
    QVERIFY(!isWatched(scene, { 100, 122 }));
    QVERIFY(!isWatched(scene, { 250, 200 }));

    // it follows the target, and what the target is in
    scene.find(QStringLiteral("target"))->setX(140);
    scene.find(QStringLiteral("holder"))->setY(90);
    QVERIFY(!isWatched(scene, { 100, 100 }));
    QVERIFY(isWatched(scene, { 200, 160 }));
    scene.find<QObject>(QStringLiteral("list"))->setProperty("contentY", 60);
    QVERIFY(isWatched(scene, { 200, 100 }));
    QVERIFY(!isWatched(scene, { 200, 160 }));

    // a hidden target and a tooltip without a message watch nothing
    scene.find(QStringLiteral("target"))->setVisible(false);
    QVERIFY(!isWatched(scene, { 200, 100 }));
    scene.find(QStringLiteral("target"))->setVisible(true);
    QVERIFY(isWatched(scene, { 200, 100 }));
    scene.find<QObject>(QStringLiteral("tip"))->setProperty("message", QString());
    QVERIFY(!isWatched(scene, { 200, 100 }));
}

// A finger on the target leaves the tooltip open, also where the window is not in the corner of the
// screen: before the window has handled a touch, its scenePosition() is the place on the screen
void tst_TooltipTouch::inAWindowThatIsNotAtTheOrigin()
{
    SteppedScene scene(listQml);
    QVERIFY(scene.isValid());
    QQuickWindow *window = scene.root()->window();
    window->setPosition(window->position() + QPoint(150, 130));
    auto *tip = scene.find<QObject>(QStringLiteral("tip"));
    QVERIFY(QMetaObject::invokeMethod(tip, "open"));
    scene.step(0);
    scene.step(300);
    QVERIFY(tip->property("opened").toBool());
    QPointingDevice *finger = QTest::createTouchDevice();
    QTest::touchEvent(window, finger).press(0, QPoint(100, 100), window);
    scene.step(0);
    scene.step(100);
    QVERIFY(tip->property("opened").toBool());
    QTest::touchEvent(window, finger).release(0, QPoint(100, 100), window);
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_TooltipTouch>(argc, argv);
}

#include "tst_tooltiptouch.moc"
