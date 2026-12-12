// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include "tooltip/tooltipmotion.h"

#include <QtQuick/QQuickWindow>
#include <QtGui/QPointingDevice>

using Material3::TooltipMotion;

// The times of the Tooltip on the test's own clock (ink/steppedscene.h): the fade in of
// 150 ms and the fade out of 75 ms on Curves.fastOutSlowIn, the out taking the share of
// the way the in had gone (flutter 3.47.9: widgets/raw_tooltip.dart:26-30, 552-556,
// animation/animation_controller.dart:660-665), the 100 ms a mouse that left keeps it
// (tooltip.dart:430; raw_tooltip.dart:761-769), the long press of 500 ms
// (flutter 3.47.9: gestures/constants.dart:29) after which it stays 1500 ms once the
// finger is lifted (tooltip.dart:429; raw_tooltip.dart:722-727), and the tap of
// triggerMode tap, after which it stays as long (raw_tooltip.dart:696-708).
//
// The expected opacities are those of tst_tooltipmotion.cpp.
class tst_TooltipAnimation : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void hoverFadesIn();
    void hoverLeaves();
    void fadeOutInterruptsFadeIn();
    void longPress();
    void tap();

private:
    QPointingDevice *m_touch = nullptr;
};

static const QByteArray sceneQml =
        "Item { width: 360; height: 240\n"
        "Theme.platform: Theme.MacOS\n"
        "Rectangle { objectName: \"target\"; x: 160; y: 30; width: 40; height: 40\n"
        "color: \"transparent\"\n"
        "Tooltip { objectName: \"tooltip\"; message: \"Settings\" } }\n"
        "}";

static QObject *tooltipOf(const SteppedScene &scene)
{
    return scene.find<QObject>(QStringLiteral("tooltip"));
}

static QPoint centerOf(const SteppedScene &scene)
{
    QQuickItem *target = scene.find(QStringLiteral("target"));
    return target->mapToScene(QPointF(20, 20)).toPoint();
}

static qreal opacityOf(QObject *tooltip)
{
    return tooltip->property("opacity").toReal();
}

static bool visibleOf(QObject *tooltip)
{
    return tooltip->property("visible").toBool();
}

#define COMPARE_OPACITY(tooltip, expected) \
    QVERIFY2(qAbs(opacityOf(tooltip) - (expected)) < 1e-6, \
             qPrintable(QStringLiteral("opacity %1, expected %2") \
                                .arg(opacityOf(tooltip), 0, 'f', 9) \
                                .arg(expected, 0, 'f', 9)))

void tst_TooltipAnimation::initTestCase()
{
    m_touch = QTest::createTouchDevice();
}

// Shown at once with the mouse (waitDuration 0, tooltip.dart:431), fading in over 150 ms
void tst_TooltipAnimation::hoverFadesIn()
{
    SteppedScene scene(sceneQml);
    QVERIFY(scene.isValid());
    QObject *tooltip = tooltipOf(scene);
    QQuickWindow *window = scene.root()->window();
    QTest::mouseMove(window, QPoint(300, 200));
    scene.step(0);
    QVERIFY(!visibleOf(tooltip));
    QTest::mouseMove(window, centerOf(scene));
    scene.step(0);
    QVERIFY(visibleOf(tooltip));
    COMPARE_OPACITY(tooltip, 0.0);
    scene.step(30);
    COMPARE_OPACITY(tooltip, 0.134864450);
    scene.step(45);
    COMPARE_OPACITY(tooltip, 0.775580481);
    scene.step(75);
    COMPARE_OPACITY(tooltip, 1.0);
    QVERIFY(tooltip->property("opened").toBool());
}

// The mouse leaves: 100 ms later the fade out of 75 ms begins
void tst_TooltipAnimation::hoverLeaves()
{
    SteppedScene scene(sceneQml);
    QVERIFY(scene.isValid());
    QObject *tooltip = tooltipOf(scene);
    QQuickWindow *window = scene.root()->window();
    QTest::mouseMove(window, QPoint(300, 200));
    QTest::mouseMove(window, centerOf(scene));
    scene.step(0);
    scene.step(TooltipMotion::fadeInDuration);
    QVERIFY(tooltip->property("opened").toBool());
    QTest::mouseMove(window, QPoint(300, 200));
    scene.step(0);
    scene.step(TooltipMotion::exitDuration - 1);
    COMPARE_OPACITY(tooltip, 1.0);
    scene.step(1);
    scene.step(25);
    COMPARE_OPACITY(tooltip, 0.920695813);
    scene.step(25);
    COMPARE_OPACITY(tooltip, 0.459025264);
    QVERIFY(visibleOf(tooltip));
    scene.step(25);
    QVERIFY(!visibleOf(tooltip));
}

// A press anywhere dismisses it while it fades in: the fade out runs back from where the
// fade in was, in its share of 75 ms
void tst_TooltipAnimation::fadeOutInterruptsFadeIn()
{
    SteppedScene scene(sceneQml);
    QVERIFY(scene.isValid());
    QObject *tooltip = tooltipOf(scene);
    QQuickWindow *window = scene.root()->window();
    QTest::mouseMove(window, QPoint(300, 200));
    QTest::mouseMove(window, centerOf(scene));
    scene.step(0);
    scene.step(TooltipMotion::fadeInDuration / 3);
    COMPARE_OPACITY(tooltip, 0.459025264);
    QTest::mousePress(window, Qt::LeftButton, {}, QPoint(300, 200));
    scene.step(0);
    COMPARE_OPACITY(tooltip, 0.459025264);
    scene.step(20);
    QVERIFY(visibleOf(tooltip));
    QVERIFY(opacityOf(tooltip) < 0.459025264);
    scene.step(10);
    QVERIFY(!visibleOf(tooltip));
    QTest::mouseRelease(window, Qt::LeftButton, {}, QPoint(300, 200));
}

// A finger held 500 ms shows it; lifted, it stays 1500 ms and fades out
void tst_TooltipAnimation::longPress()
{
    SteppedScene scene(sceneQml);
    QVERIFY(scene.isValid());
    QObject *tooltip = tooltipOf(scene);
    QQuickWindow *window = scene.root()->window();
    const QPoint center = centerOf(scene);
    QTest::touchEvent(window, m_touch).press(0, center, window);
    scene.step(0);
    scene.step(TooltipMotion::longPressTimeout - 1);
    SKIP_IF_ACTIVATION_LOST(scene);
    QVERIFY(!visibleOf(tooltip));
    scene.step(1);
    scene.step(0);
    QVERIFY(visibleOf(tooltip));
    scene.step(TooltipMotion::fadeInDuration);
    QVERIFY(tooltip->property("opened").toBool());
    // held longer, it stays
    scene.step(3000);
    QVERIFY(tooltip->property("opened").toBool());
    QTest::touchEvent(window, m_touch).release(0, center, window);
    scene.step(0);
    scene.step(TooltipMotion::showDuration - 1);
    SKIP_IF_ACTIVATION_LOST(scene);
    COMPARE_OPACITY(tooltip, 1.0);
    scene.step(1);
    scene.step(25);
    COMPARE_OPACITY(tooltip, 0.920695813);
    scene.step(50);
    QVERIFY(!visibleOf(tooltip));
}

// triggerMode tap: shown by the tap, hidden 1500 ms after it
void tst_TooltipAnimation::tap()
{
    SteppedScene scene(sceneQml);
    QVERIFY(scene.isValid());
    QObject *tooltip = tooltipOf(scene);
    QVERIFY(tooltip->setProperty("triggerMode", 2)); // Tooltip.Tap
    QQuickWindow *window = scene.root()->window();
    const QPoint center = centerOf(scene);
    QTest::touchEvent(window, m_touch).press(0, center, window);
    scene.step(0);
    scene.step(100);
    QVERIFY(!visibleOf(tooltip));
    QTest::touchEvent(window, m_touch).release(0, center, window);
    scene.step(0);
    SKIP_IF_ACTIVATION_LOST(scene);
    QVERIFY(visibleOf(tooltip));
    scene.step(TooltipMotion::showDuration - 1);
    COMPARE_OPACITY(tooltip, 1.0);
    scene.step(1);
    scene.step(TooltipMotion::fadeOutDuration);
    QVERIFY(!visibleOf(tooltip));
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_TooltipAnimation>(argc, argv);
}

#include "tst_tooltipanimation.moc"
