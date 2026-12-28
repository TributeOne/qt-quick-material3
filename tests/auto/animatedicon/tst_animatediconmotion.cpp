// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include "motion/easings.h"
#include "shape/shapes.h"

#include <QtQuick/QQuickWindow>

#include <cmath>

using Material3::Easings;
using Material3::Shapes;

// An AnimatedIcon on its way, in stepped time (ink/steppedscene.h): driven by a Behavior as an
// app does it, and in an IconButton, whose color it follows at every moment.
class tst_AnimatedIconMotion : public QObject
{
    Q_OBJECT

private slots:
    void turnsRoundOnTheWay();
    void playAndPause();
    void madePlaying();
    void followsTheButtonsColor();
};

// The button of docs/components.md
static QByteArray playButton(bool playing)
{
    return QByteArray("Item { width: 200; height: 120; Theme.styleVariant: "
                      "Theme.Material3Expressive\n"
                      "IconButton { id: button; objectName: \"button\"; x: 20; y: 20\n"
                      "property bool playing: ")
            + (playing ? "true" : "false")
            + "\nvariant: IconButton.Filled; sizeVariant: ButtonSizeVariant.Medium\n"
              "shapeVariant: playing ? ButtonShapeVariant.Square : ButtonShapeVariant.Round\n"
              "text: playing ? \"Pause\" : \"Play\"; onClicked: playing = !playing\n"
              "animatedIcon: AnimatedIcon { icon: AnimatedIcons.PlayPause\n"
              "progress: button.playing ? 1 : 0\n"
              "Behavior on progress { NumberAnimation { duration: Durations.short4\n"
              "easing.type: Easing.BezierSpline; easing.bezierCurve: Easings.legacy } } } } }";
}

static QQuickItem *itemOf(const QQuickItem *item, const char *name)
{
    return item->property(name).value<QQuickItem *>();
}

static double progressOf(const QQuickItem *icon)
{
    return icon->property("progress").toDouble();
}

void tst_AnimatedIconMotion::turnsRoundOnTheWay()
{
    SteppedScene stage("AnimatedIcon { icon: AnimatedIcons.PlayPause\n"
                       "property bool playing: false\n"
                       "progress: playing ? 1 : 0\n"
                       "Behavior on progress { NumberAnimation { duration: 200 } } }");
    QVERIFY(stage.isValid());
    QQuickItem *icon = stage.root();
    icon->setProperty("playing", true);
    QCOMPARE(progressOf(icon), 0.0);
    stage.step(0);
    stage.step(100);
    QCOMPARE(progressOf(icon), 0.5);
    // from where it is, over the whole time of the animation
    icon->setProperty("playing", false);
    QCOMPARE(progressOf(icon), 0.5);
    stage.step(0);
    stage.step(100);
    QCOMPARE(progressOf(icon), 0.25);
    stage.step(100);
    QCOMPARE(progressOf(icon), 0.0);
}

// The icon and the shape go the same way at the same time, and arrive together
void tst_AnimatedIconMotion::playAndPause()
{
    SteppedScene stage(playButton(false));
    QVERIFY(stage.isValid());
    QQuickItem *button = stage.find(QStringLiteral("button"));
    const QQuickItem *icon = itemOf(button, "animatedIcon");
    const QQuickItem *container = itemOf(button, "background");
    QCOMPARE(progressOf(icon), 0.0);
    for (const bool playing : { true, false }) {
        QVERIFY(QMetaObject::invokeMethod(button, "click"));
        QCOMPARE(button->property("playing").toBool(), playing);
        QCOMPARE(button->property("text").toString(),
                 playing ? QStringLiteral("Pause") : QStringLiteral("Play"));
        stage.step(0);
        for (const int time : { 50, 100, 150 }) {
            stage.step(50);
            const double way = Easings::legacy.transform(time / 200.0);
            const double share = playing ? way : 1.0 - way;
            // Qt's curve and the original's differ in the last of what an animation shows
            QVERIFY2(std::abs(progressOf(icon) - share) < 0.002,
                     qPrintable(QStringLiteral("%1 at %2").arg(progressOf(icon)).arg(time)));
            // from the stadium of 28 to the corners of 16
            QVERIFY(std::abs(container->property("radius").toDouble() - (28 - 12 * share)) < 0.01);
        }
        stage.step(50);
        QCOMPARE(progressOf(icon), playing ? 1.0 : 0.0);
        QCOMPARE(container->property("radius").toDouble(), playing ? 16.0 : Shapes::full);
    }
}

// Made while it plays, it shows the pause at once, and nothing moves
void tst_AnimatedIconMotion::madePlaying()
{
    QQmlEngine engine;
    QQmlComponent component(&engine);
    component.setData("import QtQuick\nimport Material3\n" + playButton(true), QUrl());
    const std::unique_ptr<QObject> root(component.create());
    QVERIFY2(root, qPrintable(component.errorString()));
    const auto *button = root->findChild<QQuickItem *>(QStringLiteral("button"));
    const QQuickItem *icon = itemOf(button, "animatedIcon");
    const QQuickItem *container = itemOf(button, "background");
    for (const int time : { 0, 16, 100, 200 }) {
        QCoreApplication::processEvents();
        steppedAnimationDriver()->advanceBy(time);
        QCOMPARE(progressOf(icon), 1.0);
        QCOMPARE(container->property("radius").toDouble(), 16.0);
    }
}

// The button's named icon fades to the disabled color over 200 ms (ButtonContent.qml), and the
// animated one is in the color of that at every moment
void tst_AnimatedIconMotion::followsTheButtonsColor()
{
    SteppedScene stage("Item { width: 200; height: 120\n"
                       "IconButton { objectName: \"button\"; variant: IconButton.Filled\n"
                       "animatedIcon: AnimatedIcon { icon: AnimatedIcons.PlayPause; progress: 0 }"
                       " } }");
    QVERIFY(stage.isValid());
    QQuickItem *button = stage.find(QStringLiteral("button"));
    const QQuickItem *icon = itemOf(button, "animatedIcon");
    const QQuickItem *square = itemOf(button, "iconItem");
    stage.step(300);
    const QColor enabled = button->property("color").value<QColor>();
    const QColor disabled = button->property("disabledColor").value<QColor>();
    QCOMPARE(icon->property("color").value<QColor>(), enabled);
    button->setProperty("enabled", false);
    stage.step(0);
    for (int time = 0; time < 200; time += 50) {
        const QColor color = icon->property("color").value<QColor>();
        QCOMPARE(color, square->property("color").value<QColor>());
        QVERIFY(color != disabled);
        // linear, from the opaque color to 38 %
        QVERIFY(std::abs(color.alphaF() - (1.0 - (1.0 - 0.38) * time / 200.0)) < 0.01);
        stage.step(50);
    }
    QCOMPARE(icon->property("color").value<QColor>(), disabled);
}

int main(int argc, char *argv[])
{
    // the values are numbers: no window on the desktop
    qputenv("QT_QPA_PLATFORM", "offscreen");
    return steppedSceneMain<tst_AnimatedIconMotion>(argc, argv);
}

#include "tst_animatediconmotion.moc"
