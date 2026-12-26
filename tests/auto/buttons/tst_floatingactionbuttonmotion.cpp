// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include "ink/inkfeatures.h"

#include <QtGui/QPointingDevice>
#include <QtGui/QVector4D>
#include <QtQuick/QQuickWindow>

using Material3::InkFeatures;

// What moves in a FloatingActionButton, by the stepped clock: the elevation over the states,
// the ink, which is made with the first of them, and the colors.
class tst_FloatingActionButtonMotion : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void atRest();
    void elevation();
    void disabledWhileHovered();
    void ink();
    void firstPress_data();
    void firstPress();
    void colorChange();
    void expressiveColorChange();
};

static const QByteArray scene = "Rectangle { width: 240; height: 120; Theme.brightness: Theme.Light\n"
                                "FloatingActionButton { objectName: \"button\"; x: 30; y: 30\n"
                                "text: \"Label\"; icon.name: \"add\"\n"
                                "property int taps: 0; onClicked: ++taps } }";

static const QPoint away(2, 2);

static QQuickItem *containerOf(const QQuickItem *button)
{
    return button->property("background").value<QQuickItem *>();
}

static QQuickItem *partOf(const QQuickItem *button, const char *name)
{
    return containerOf(button)->property(name).value<QQuickItem *>();
}

// What the shadow is drawn with
static qreal shownElevation(const QQuickItem *button)
{
    const QQuickItem *shadow = partOf(button, "shadow");
    return shadow ? shadow->property("elevation").toReal() : -1.0;
}

// The layer of hover and focus, and that of the press
static InkFeatures *layerOf(const QQuickItem *button, int index)
{
    const QQuickItem *ink = partOf(button, "ink");
    return ink ? ink->findChildren<InkFeatures *>().value(index) : nullptr;
}

static QPoint pointOn(const QQuickItem *button)
{
    return button->mapToScene({ 14, button->height() / 2 - 4 }).toPoint();
}

static bool near(qreal value, qreal expected, qreal tolerance = 0.003)
{
    if (qAbs(value - expected) <= tolerance)
        return true;
    qWarning() << value << "instead of" << expected;
    return false;
}

void tst_FloatingActionButtonMotion::initTestCase()
{
    // the first window of the program loses its activation (steppedscene.h)
    SteppedScene first("Item { width: 100; height: 100 }");
    QVERIFY(first.isValid());
    QTest::qWait(50);
}

// The shadow is always there; the ink and the outline, which it never has, are not
void tst_FloatingActionButtonMotion::atRest()
{
    SteppedScene stage(scene);
    QVERIFY(stage.isValid());
    const auto *button = stage.find(QStringLiteral("button"));
    // at once, not on its way from 0
    QCOMPARE(shownElevation(button), 6.0);
    QCOMPARE(partOf(button, "shadow")->size(), containerOf(button)->size());
    QCOMPARE(partOf(button, "shadow")->property("topLeftRadius").toReal(), 16.0);
    QCOMPARE(partOf(button, "shadow")->property("bottomRightRadius").toReal(), 16.0);
    stage.step(300);
    QCOMPARE(shownElevation(button), 6.0);
    QVERIFY(!partOf(button, "ink"));
    QVERIFY(!partOf(button, "outline"));
}

// 6, hovered 8, pressed 6 also under the mouse, focused 6 (generated/fab_defaults_m3.g.dart:13-16,
// button.dart:332-348), each over 200 ms with fastOutSlowIn (material.dart:544-545), which is
// at 0.7756 after half of the time
void tst_FloatingActionButtonMotion::elevation()
{
    SteppedScene stage(scene);
    QVERIFY(stage.isValid());
    auto *button = stage.find(QStringLiteral("button"));
    QQuickWindow *window = button->window();
    window->requestActivate();
    QVERIFY(QTest::qWaitForWindowActive(window));
    QTest::mouseMove(window, away);
    stage.step(0);

    QTest::mouseMove(window, pointOn(button));
    stage.step(0);
    stage.step(100);
    QVERIFY(near(shownElevation(button), 6 + 2 * 0.7756, 0.005));
    stage.step(150);
    QCOMPARE(shownElevation(button), 8.0);

    QTest::mousePress(window, Qt::LeftButton, {}, pointOn(button));
    stage.step(0);
    stage.step(100);
    SKIP_IF_ACTIVATION_LOST(stage);
    QVERIFY(near(shownElevation(button), 8 - 2 * 0.7756, 0.005));
    stage.step(150);
    SKIP_IF_ACTIVATION_LOST(stage);
    QCOMPARE(shownElevation(button), 6.0);
    QTest::mouseRelease(window, Qt::LeftButton, {}, pointOn(button));
    stage.step(0);
    stage.step(250);
    QCOMPARE(shownElevation(button), 8.0);

    QTest::mouseMove(window, away);
    stage.step(0);
    stage.step(250);
    QCOMPARE(shownElevation(button), 6.0);

    button->forceActiveFocus(Qt::TabFocusReason);
    stage.step(0);
    stage.step(250);
    QCOMPARE(shownElevation(button), 6.0);
    // a hover counts before the focus
    QTest::mouseMove(window, pointOn(button));
    stage.step(0);
    stage.step(250);
    QCOMPARE(shownElevation(button), 8.0);
}

// disabledElevation is the elevation at rest (floating_action_button.dart:647-651)
void tst_FloatingActionButtonMotion::disabledWhileHovered()
{
    SteppedScene stage(scene);
    QVERIFY(stage.isValid());
    auto *button = stage.find(QStringLiteral("button"));
    QTest::mouseMove(button->window(), away);
    stage.step(0);
    QTest::mouseMove(button->window(), pointOn(button));
    stage.step(0);
    stage.step(250);
    QCOMPARE(shownElevation(button), 8.0);
    QVERIFY(layerOf(button, 0));
    const QColor fill = containerOf(button)->property("color").value<QColor>();
    button->setEnabled(false);
    stage.step(0);
    stage.step(100);
    const qreal onTheWay = shownElevation(button);
    QVERIFY(onTheWay > 6 && onTheWay < 8);
    stage.step(150);
    QCOMPARE(shownElevation(button), 6.0);
    QVERIFY(!layerOf(button, 0)->isDrawn());
    QCOMPARE(containerOf(button)->property("color").value<QColor>(), fill);
}

// Hovered 0.08 and focused 0.1 in 50 ms, both together lie over each other; pressed the theme's
// highlight at 0x66 of 0xff in 200 ms and a ripple at 0.1 in 75 ms (StateLayer.qml)
void tst_FloatingActionButtonMotion::ink()
{
    SteppedScene stage(scene);
    QVERIFY(stage.isValid());
    auto *button = stage.find(QStringLiteral("button"));
    QQuickWindow *window = button->window();
    window->requestActivate();
    QVERIFY(QTest::qWaitForWindowActive(window));
    QTest::mouseMove(window, away);
    stage.step(0);

    QTest::mouseMove(window, pointOn(button));
    stage.step(0);
    stage.step(100);
    QVERIFY(layerOf(button, 0) && layerOf(button, 1));
    QVERIFY(near(layerOf(button, 0)->highlightOpacity(), 0.08));
    QVERIFY(!layerOf(button, 1)->isDrawn());
    button->forceActiveFocus(Qt::TabFocusReason);
    stage.step(0);
    stage.step(100);
    QVERIFY(near(layerOf(button, 0)->highlightOpacity(), 1 - 0.92 * 0.9));

    QTest::mousePress(window, Qt::LeftButton, {}, pointOn(button));
    stage.step(0);
    stage.step(100);
    SKIP_IF_ACTIVATION_LOST(stage);
    const InkFeatures *press = layerOf(button, 1);
    QVERIFY(near(press->highlightOpacity(), 0.2));
    QVERIFY(near(press->ripple0().w(), 0.1));
    stage.step(150);
    SKIP_IF_ACTIVATION_LOST(stage);
    QVERIFY(near(press->highlightOpacity(), 0.4));
    // the two colors of the press
    const QObject *layer = press->parent();
    QCOMPARE(layer->property("color").value<QColor>(), QColor(0xbc, 0xbc, 0xbc, 0x66));
    const QColor ripple = layer->property("rippleColor").value<QColor>();
    QCOMPARE(QColor(ripple.rgb()),
             containerOf(button)->property("overlayColor").value<QColor>());
    QVERIFY(near(ripple.alphaF(), 0.1));
    QCOMPARE(layer->property("topLeftRadius").toReal(), 16.0);
    QTest::mouseRelease(window, Qt::LeftButton, {}, pointOn(button));
    QCOMPARE(button->property("taps").toInt(), 1);
}

void tst_FloatingActionButtonMotion::firstPress_data()
{
    QTest::addColumn<QByteArray>("by");
    for (const char *by : { "mouse", "finger", "short tap", "space" })
        QTest::newRow(by) << QByteArray(by);
}

// The ink is made with the first need: it shows then what it shows every later time
void tst_FloatingActionButtonMotion::firstPress()
{
    QFETCH(QByteArray, by);
    static QPointingDevice *touch = QTest::createTouchDevice();
    QList<QVariantList> frames[2];
    for (const bool second : { false, true }) {
        SteppedScene stage(scene);
        QVERIFY(stage.isValid());
        auto *button = stage.find(QStringLiteral("button"));
        QQuickWindow *window = button->window();
        window->requestActivate();
        QVERIFY(QTest::qWaitForWindowActive(window));
        QTest::mouseMove(window, away);
        stage.step(0);
        if (second) {
            QTest::mouseMove(window, pointOn(button));
            stage.step(0);
            stage.step(300);
            QTest::mouseMove(window, away);
            stage.step(0);
            stage.step(500);
            stage.step(0);
        }
        QCOMPARE(partOf(button, "ink") != nullptr, second);

        const auto record = [&](int milliseconds) {
            for (int time = 0; time <= milliseconds; time += 10) {
                stage.step(time ? 10 : 0);
                QVariantList values { shownElevation(button) };
                for (int i = 0; i < 2; ++i) {
                    const InkFeatures *layer = layerOf(button, i);
                    if (layer && layer->isDrawn())
                        values << layer->highlightOpacity() << layer->ripple0();
                    else
                        values << 0 << 0;
                }
                frames[second] << values;
            }
        };
        const QPoint at = pointOn(button);
        if (by == "mouse") {
            QTest::mouseMove(window, at);
            QTest::mousePress(window, Qt::LeftButton, {}, at);
            record(150);
            QTest::mouseRelease(window, Qt::LeftButton, {}, at);
        } else if (by == "space") {
            button->forceActiveFocus(Qt::TabFocusReason);
            QTest::keyPress(window, Qt::Key_Space);
            record(150);
            QTest::keyRelease(window, Qt::Key_Space);
        } else {
            QTest::touchEvent(window, touch).press(0, at, window);
            if (by == "finger")
                record(150);
            QTest::touchEvent(window, touch).release(0, at, window);
        }
        record(450);
        SKIP_IF_ACTIVATION_LOST(stage);
        QCOMPARE(button->property("taps").toInt(), 1);
        // there was a ripple to see
        QVERIFY(frames[second].at(4).at(4).value<QVector4D>().w() > 0);
    }
    QCOMPARE(frames[0].size(), frames[1].size());
    for (qsizetype frame = 0; frame < frames[0].size(); ++frame)
        QVERIFY2(frames[0].at(frame) == frames[1].at(frame), qPrintable(QString::number(frame)));
}

// A new foregroundColor: the icon has it at once, the label over 200 ms, linearly
// (button.dart:383, 410-411, material.dart:471-473). The fill changes at once.
void tst_FloatingActionButtonMotion::colorChange()
{
    SteppedScene stage(scene);
    QVERIFY(stage.isValid());
    auto *button = stage.find(QStringLiteral("button"));
    button->setProperty("foregroundColor", QColor(Qt::black));
    stage.step(0);
    stage.step(300);
    button->setProperty("foregroundColor", QColor(Qt::white));
    button->setProperty("backgroundColor", QColor(Qt::red));
    const auto colorOf = [button](const char *part) {
        return button->property(part).value<QQuickItem *>()->property("color").value<QColor>();
    };
    QCOMPARE(colorOf("iconItem"), QColor(Qt::white));
    QCOMPARE(colorOf("background"), QColor(Qt::red));
    stage.step(0);
    stage.step(100);
    QVERIFY(near(colorOf("labelItem").redF(), 0.5, 0.01));
    QCOMPARE(colorOf("iconItem"), QColor(Qt::white));
    stage.step(150);
    QCOMPARE(colorOf("labelItem"), QColor(Qt::white));
}

// With Theme.Material3Expressive the icon's color goes to a new foregroundColor over 200 ms,
// linearly, as the label's does: the source's ButtonStyleButton puts the icon theme into an
// AnimatedTheme of that duration (button_style_button.dart:578-582, constants.dart:39),
// where the button of Material 3 has an IconTheme that is not animated
// (button.dart:410-411; colorChange() above). The state layer has the new color at once.
void tst_FloatingActionButtonMotion::expressiveColorChange()
{
    QByteArray expressive = scene;
    expressive.replace("Theme.brightness: Theme.Light",
                       "Theme.brightness: Theme.Light; property bool expressive: true\n"
                       "Theme.styleVariant: expressive ? Theme.Material3Expressive"
                       " : Theme.Material3");
    SteppedScene stage(expressive);
    QVERIFY(stage.isValid());
    auto *button = stage.find(QStringLiteral("button"));
    QCOMPARE(button->property("rightPadding").toReal(), 16.0);
    button->setProperty("foregroundColor", QColor(Qt::black));
    stage.step(0);
    stage.step(300);
    const auto colorOf = [button](const char *part) {
        return button->property(part).value<QQuickItem *>()->property("color").value<QColor>();
    };
    QCOMPARE(colorOf("iconItem"), QColor(Qt::black));
    button->setProperty("foregroundColor", QColor(Qt::white));
    QCOMPARE(containerOf(button)->property("overlayColor").value<QColor>(), QColor(Qt::white));
    stage.step(0);
    stage.step(50);
    QVERIFY(near(colorOf("iconItem").redF(), 0.25, 0.01));
    QVERIFY(near(colorOf("labelItem").redF(), 0.25, 0.01));
    stage.step(50);
    QVERIFY(near(colorOf("iconItem").redF(), 0.5, 0.01));
    QVERIFY(near(colorOf("labelItem").redF(), 0.5, 0.01));
    stage.step(50);
    QVERIFY(near(colorOf("iconItem").redF(), 0.75, 0.01));
    stage.step(100);
    QCOMPARE(colorOf("iconItem"), QColor(Qt::white));
    QCOMPARE(colorOf("labelItem"), QColor(Qt::white));

    // back with Material 3: at once again
    QVERIFY(stage.root()->setProperty("expressive", false));
    QCOMPARE(button->property("rightPadding").toReal(), 20.0);
    button->setProperty("foregroundColor", QColor(Qt::black));
    QCOMPARE(colorOf("iconItem"), QColor(Qt::black));
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_FloatingActionButtonMotion>(argc, argv);
}

#include "tst_floatingactionbuttonmotion.moc"
