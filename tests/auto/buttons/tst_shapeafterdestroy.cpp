// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include "theme/theme.h"

#include <cmath>

// What moved the shape of a container and was destroyed writes nothing more: the container
// destroys its ButtonShapeMotion where the level changes (ButtonContainer.followShape()) and
// where the corners are its own again (retakeShape()), and shows the shape of the level at
// once. Qt deletes the object only when its deferred deletion is delivered; until then it is
// still moved by the motion clock, and its way went on over the shape just shown. The stepped
// scene (ink/steppedscene.h) lets the clock tick without delivering deferred deletions, which
// is that moment exactly.
class tst_ShapeAfterDestroy : public QObject
{
    Q_OBJECT

private slots:
    void levelChangedOnTheWay();
    void shapeRetakenOnTheWay();
};

// A square filled button of Material 3 Expressive: corners of 12, and of 8 while pressed
struct Square
{
    Square()
        : scene("Item { id: scene; width: 300; height: 120\n"
                "property int level: Theme.Material3Expressive\n"
                "Theme.styleVariant: scene.level\n"
                "FilledButton { objectName: \"button\"; x: 20; y: 20; text: \"Save\"\n"
                "shapeVariant: ButtonShapeVariant.Square } }")
        , button(scene.find(QStringLiteral("button")))
        , container(button ? button->property("background").value<QQuickItem *>() : nullptr)
    {
        scene.step(0);
        scene.step(16);
    }
    double radius() const { return container->property("radius").toDouble(); }
    double shape() const { return container->property("shape").toDouble(); }
    // Pressed until the shape is there, then let go and a few milliseconds on the way back
    void pressAndLetGo()
    {
        button->setProperty("down", true);
        scene.step(0);
        scene.step(400);
        button->setProperty("down", false);
        scene.step(0);
        scene.step(5);
    }

    SteppedScene scene;
    QQuickItem *button;
    QQuickItem *container;
};

void tst_ShapeAfterDestroy::levelChangedOnTheWay()
{
    Square s;
    QVERIFY(s.button && s.container);
    QCOMPARE(s.radius(), 12.0);
    s.pressAndLetGo();
    QVERIFY(s.radius() > 8.0 && s.radius() < 12.0);
    QVERIFY(s.scene.root()->setProperty("level", int(Material3::Theme::Material3)));
    const double full = s.shape();
    QVERIFY(full > 12.0);
    QCOMPARE(s.radius(), full);
    // the clock ticks before the destroyed motion is deleted
    for (int step : { 8, 8, 16, 33 }) {
        s.scene.step(step);
        QCOMPARE(s.radius(), full);
    }
    QTest::qWait(1);
    s.scene.step(16);
    QCOMPARE(s.radius(), full);
    // and back: the shape of the level at once, and what follows moves again
    QVERIFY(s.scene.root()->setProperty("level", int(Material3::Theme::Material3Expressive)));
    QCOMPARE(s.radius(), 12.0);
    s.scene.step(16);
    QCOMPARE(s.radius(), 12.0);
    s.button->setProperty("down", true);
    s.scene.step(0);
    s.scene.step(16);
    QVERIFY(s.radius() < 12.0);
}

// What a connected MaterialButtonGroup calls when it lets a container go
void tst_ShapeAfterDestroy::shapeRetakenOnTheWay()
{
    Square s;
    QVERIFY(s.button && s.container);
    s.pressAndLetGo();
    QVERIFY(s.radius() > 8.0 && s.radius() < 12.0);
    QVERIFY(QMetaObject::invokeMethod(s.container, "retakeShape"));
    QCOMPARE(s.radius(), 12.0);
    for (int step : { 8, 8, 16, 33 }) {
        s.scene.step(step);
        QCOMPARE(s.radius(), 12.0);
    }
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_ShapeAfterDestroy>(argc, argv);
}

#include "tst_shapeafterdestroy.moc"
