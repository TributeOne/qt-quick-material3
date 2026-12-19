// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"
#include "ink/inkfeatures.h"

#include <QtQml/QQmlIncubationController>
#include <QtQml/QQmlIncubator>
#include <QtGui/QColor>
#include <QtGui/QPointingDevice>
#include <QtGui/QWindow>
#include <QtCore/QScopeGuard>

// The NavigationBar at moments after its choice changed, on the test's own clock
// (ink/steppedscene.h): the indicator, which is scaled in its width and shown while its fade
// is above 0, the icon's and the label's colors, which change at once, and the places of the
// icon and the label with NavigationBar.OnlyShowSelected.
//
// The source (navigation_bar.dart): the selection runs 500 ms (line 329), from where it is
// when the choice changes again (lines 1288-1301); the indicator's width is scaled by 0.4 to 1
// along Curves.easeInOutCubicEmphasized, by 0 while dismissed (lines 863-870), and it is drawn
// while its 100 ms fade is above 0 (lines 887-906); with OnlyShowSelected the icon and the label
// move by the selection along that curve, on the way back along the flipped curve, the curve of
// the direction the way began in (lines 1000-1006, 1125-1160, 1344-1397).
//
// The expected numbers of the curve were computed outside of this project's code
// (tst_navigationmotion.cpp). The scene is a bar of three destinations, 360 x 80, the first
// one chosen: each destination is 120 wide, its indicator's middle at 60 within it, 14 to 46.
class tst_NavigationBarAnimation : public QObject
{
    Q_OBJECT

private slots:
    void selecting_data();
    void selecting();
    void unselecting_data();
    void unselecting();
    void colorsAtOnce();
    void choiceChangedOnTheWay();
    void labelMoves_data();
    void labelMoves();
    void curveKeptOnTheWayBack();
    void nothingMovesWhenMade();
    void nothingMovesWhenIncubatedInSlices();
    void inkOfAFinger();
    void inkOfAQuickTap();
    void inkOfAMouse();
    void inkOfTheKeys_data();
    void inkOfTheKeys();
};

static QByteArray scene(const QByteArray &properties = {})
{
    return "Item { id: root; width: 360; height: 80\n"
           "function choose(index) { bar.currentIndex = index }\n"
           "NavigationBar { id: bar; objectName: \"bar\"; width: 360\n"
           "Theme.platform: Theme.MacOS; Theme.brightness: Theme.Light\n"
            + properties
            + "NavigationDestination { objectName: \"first\"; text: \"Songs\"; "
              "icon.name: \"library_music\" }\n"
              "NavigationDestination { objectName: \"second\"; text: \"Search\"; "
              "icon.name: \"search\" }\n"
              "NavigationDestination { objectName: \"third\"; text: \"Queue\"; "
              "icon.name: \"queue_music\" } } }";
}

static QQuickItem *part(QQuickItem *item, const char *name)
{
    return item->property(name).value<QQuickItem *>();
}

// The indicator as drawn, in the scene; empty while it is not drawn
static QRectF indicatorOf(QQuickItem *destination)
{
    QQuickItem *indicator = part(destination, "indicatorItem");
    if (!indicator || !indicator->isVisible())
        return {};
    return indicator->mapRectToScene(QRectF(0, 0, indicator->width(), indicator->height()));
}

static void choose(const SteppedScene &scene, int index)
{
    QVERIFY(QMetaObject::invokeMethod(scene.root(), "choose", Q_ARG(QVariant, index)));
}

// Places and sizes come through the items' transforms in single precision
static constexpr qreal computedTolerance = 1e-4;

// The opacity a label is drawn with: RenderAnimatedOpacity draws with a whole alpha of 255
// (flutter 3.47.9: rendering/proxy_box.dart:1054, engine/src/flutter/lib/ui/painting.dart:505-507)
static qreal drawnOpacity(qreal value)
{
    return qRound(value * 255.0) / 255.0;
}

static bool near(qreal a, qreal b)
{
    return qAbs(a - b) < computedTolerance;
}

void tst_NavigationBarAnimation::selecting_data()
{
    QTest::addColumn<int>("milliseconds");
    QTest::addColumn<bool>("shown");
    QTest::addColumn<qreal>("scale");
    // the fade begins at 0: nothing is drawn in the moment of the change
    QTest::newRow("0") << 0 << false << 0.4;
    QTest::newRow("20") << 20 << true << 0.407774195;
    QTest::newRow("50") << 50 << true << 0.456230292;
    QTest::newRow("100") << 100 << true << 0.780584951;
    QTest::newRow("250") << 250 << true << 0.970502396;
    QTest::newRow("500") << 500 << true << 1.0;
}

// The destination that is chosen: its indicator grows in its width from its middle
void tst_NavigationBarAnimation::selecting()
{
    QFETCH(int, milliseconds);
    QFETCH(bool, shown);
    QFETCH(qreal, scale);

    SteppedScene scene(::scene());
    QVERIFY(scene.isValid());
    QQuickItem *second = scene.find(QStringLiteral("second"));
    QVERIFY(second);
    QVERIFY(indicatorOf(second).isEmpty());
    choose(scene, 1);
    scene.step(0);
    scene.step(milliseconds);
    const QRectF indicator = indicatorOf(second);
    QCOMPARE(!indicator.isEmpty(), shown);
    if (!shown)
        return;
    QVERIFY2(near(indicator.width(), 64.0 * scale),
             qPrintable(QString::number(indicator.width(), 'g', 10)));
    QVERIFY2(near(indicator.center().x(), 180.0),
             qPrintable(QString::number(indicator.center().x())));
    QCOMPARE(indicator.top(), 14.0);
    QCOMPARE(indicator.height(), 32.0);
}

void tst_NavigationBarAnimation::unselecting_data()
{
    QTest::addColumn<int>("milliseconds");
    QTest::addColumn<bool>("shown");
    QTest::addColumn<qreal>("scale");
    QTest::newRow("0") << 0 << true << 1.0;
    // 1 - t of the way back
    QTest::newRow("50") << 50 << true << 0.999299247;
    QTest::newRow("99") << 99 << true << 0.996876568 /* not compared exactly, see below */;
    // the fade has ended
    QTest::newRow("100") << 100 << false << 0.0;
    QTest::newRow("250") << 250 << false << 0.0;
    QTest::newRow("500") << 500 << false << 0.0;
}

// The destination that was chosen: its indicator stays whole for the 100 ms of its fade,
// with the scale on its way back, and is gone after them
void tst_NavigationBarAnimation::unselecting()
{
    QFETCH(int, milliseconds);
    QFETCH(bool, shown);
    QFETCH(qreal, scale);

    SteppedScene scene(::scene());
    QVERIFY(scene.isValid());
    QQuickItem *first = scene.find(QStringLiteral("first"));
    QVERIFY(first);
    QCOMPARE(indicatorOf(first), QRectF(28, 14, 64, 32));
    choose(scene, 2);
    scene.step(0);
    scene.step(milliseconds);
    const QRectF indicator = indicatorOf(first);
    QCOMPARE(!indicator.isEmpty(), shown);
    if (!shown)
        return;
    if (milliseconds == 99) {
        // between the values at 0.8 and 0.9 of the way
        QVERIFY(indicator.width() > 64.0 * 0.996876568 && indicator.width() < 64.0 * 0.999299247);
        return;
    }
    QVERIFY2(near(indicator.width(), 64.0 * scale),
             qPrintable(QString::number(indicator.width(), 'g', 10)));
    QVERIFY(near(indicator.center().x(), 60.0));
}

// The icon and the label have the colors of the direction at once (navigation_bar.dart:
// 494-499, 519-523), and the destination's checked state and its icon go with them
void tst_NavigationBarAnimation::colorsAtOnce()
{
    SteppedScene scene(::scene());
    QVERIFY(scene.isValid());
    QQuickItem *first = scene.find(QStringLiteral("first"));
    QQuickItem *second = scene.find(QStringLiteral("second"));
    QObject *bar = scene.find<QObject>(QStringLiteral("bar"));
    QVERIFY(first && second && bar);
    const auto colorOf = [](QQuickItem *destination, const char *name) {
        return part(destination, name)->property("color").value<QColor>();
    };
    const QColor selectedIcon = colorOf(first, "iconItem");
    const QColor selectedLabel = colorOf(first, "labelItem");
    const QColor otherIcon = colorOf(second, "iconItem");
    QVERIFY(selectedIcon != otherIcon);
    choose(scene, 1);
    scene.step(0);
    QCOMPARE(colorOf(second, "iconItem"), selectedIcon);
    QCOMPARE(colorOf(second, "labelItem"), selectedLabel);
    QCOMPARE(colorOf(first, "iconItem"), otherIcon);
}

// The choice goes back after 200 ms: the second destination's selection runs back from 0.4
// in 200 ms, its fade from 1 in 100 ms; the first one's runs forward from 0.6 in 200 ms
// (navigation_bar.dart:1288-1301)
void tst_NavigationBarAnimation::choiceChangedOnTheWay()
{
    SteppedScene scene(::scene());
    QVERIFY(scene.isValid());
    QQuickItem *first = scene.find(QStringLiteral("first"));
    QQuickItem *second = scene.find(QStringLiteral("second"));
    QVERIFY(first && second);
    choose(scene, 1);
    scene.step(0);
    scene.step(200);
    // the first: 0.6 on its way back, its fade over
    QVERIFY(indicatorOf(first).isEmpty());
    choose(scene, 0);
    scene.step(0);
    // the first's fade begins at 0, the second's at 1
    QVERIFY(indicatorOf(first).isEmpty());
    QRectF indicator = indicatorOf(second);
    QVERIFY2(near(indicator.width(), 64.0 * 0.947357024),
             qPrintable(QString::number(indicator.width())));
    scene.step(100);
    // the second: at 0.2, its fade over; the first: at 0.8
    QVERIFY(indicatorOf(second).isEmpty());
    indicator = indicatorOf(first);
    QVERIFY2(near(indicator.width(), 64.0 * 0.996876568),
             qPrintable(QString::number(indicator.width())));
    scene.step(100);
    QCOMPARE(indicatorOf(first), QRectF(28, 14, 64, 32));
    QVERIFY(indicatorOf(second).isEmpty());
}

void tst_NavigationBarAnimation::labelMoves_data()
{
    QTest::addColumn<int>("milliseconds");
    QTest::addColumn<qreal>("selectedValue");
    QTest::addColumn<qreal>("otherValue");
    // the chosen one along the curve, the other one along the flipped curve of 1 - t
    QTest::newRow("0") << 0 << 0.0 << 1.0;
    QTest::newRow("100") << 100 << 0.634308252 << 0.365691748;
    QTest::newRow("250") << 250 << 0.950837326 << 0.049162674;
    QTest::newRow("500") << 500 << 1.0 << 0.0;
}

// OnlyShowSelected: the icon box is 40 - (16 + 10 v) from the top, the label below it, at the
// opacity v in whole 255ths (navigation_bar.dart:963, 1132-1158); the label with its padding is
// 20 high
void tst_NavigationBarAnimation::labelMoves()
{
    QFETCH(int, milliseconds);
    QFETCH(qreal, selectedValue);
    QFETCH(qreal, otherValue);

    SteppedScene scene(::scene("labelBehavior: NavigationBar.OnlyShowSelected\n"));
    QVERIFY(scene.isValid());
    QQuickItem *first = scene.find(QStringLiteral("first"));
    QQuickItem *second = scene.find(QStringLiteral("second"));
    QVERIFY(first && second);
    choose(scene, 1);
    scene.step(0);
    scene.step(milliseconds);
    const auto check = [](QQuickItem *destination, qreal value) {
        const qreal iconBoxY = 40.0 - (16.0 + 10.0 * value);
        QQuickItem *icon = part(destination, "iconItem");
        QQuickItem *label = part(destination, "labelItem");
        const qreal iconY = icon->mapToItem(destination, QPointF(0, 0)).y();
        const qreal labelY = label->mapToItem(destination, QPointF(0, 0)).y();
        QVERIFY2(near(iconY, iconBoxY + 4.0), qPrintable(QString::number(iconY, 'g', 10)));
        QVERIFY2(near(labelY, iconBoxY + 32.0 + 4.0), qPrintable(QString::number(labelY, 'g', 10)));
        QVERIFY2(near(label->opacity(), drawnOpacity(value)),
                 qPrintable(QString::number(label->opacity(), 'g', 10)));
    };
    check(second, selectedValue);
    check(first, otherValue);
}

// A way that turns keeps the curve it began with until it rests (navigation_bar.dart:
// 1367-1397): the second destination goes forward for 200 ms to 0.4, then back for 100 ms to
// 0.2, still along the forward curve
void tst_NavigationBarAnimation::curveKeptOnTheWayBack()
{
    SteppedScene scene(::scene("labelBehavior: NavigationBar.OnlyShowSelected\n"));
    QVERIFY(scene.isValid());
    QQuickItem *second = scene.find(QStringLiteral("second"));
    QVERIFY(second);
    choose(scene, 1);
    scene.step(0);
    scene.step(200);
    QQuickItem *label = part(second, "labelItem");
    QVERIFY2(near(label->opacity(), drawnOpacity(0.912261707)),
             qPrintable(QString::number(label->opacity())));
    choose(scene, 0);
    scene.step(0);
    scene.step(100);
    QVERIFY2(near(label->opacity(), drawnOpacity(0.634308252)),
             qPrintable(QString::number(label->opacity())));
    scene.step(100);
    QCOMPARE(label->opacity(), 0.0);
    // at rest: the next way begins with the curve of its own direction
    choose(scene, 1);
    scene.step(0);
    scene.step(100);
    QVERIFY(near(label->opacity(), drawnOpacity(0.634308252)));
}

// A bar that is made with a choice shows it at once (navigation_bar.dart:1280-1286)
void tst_NavigationBarAnimation::nothingMovesWhenMade()
{
    SteppedScene scene(::scene("currentIndex: 2\nlabelBehavior: NavigationBar.OnlyShowSelected\n"));
    QVERIFY(scene.isValid());
    QQuickItem *first = scene.find(QStringLiteral("first"));
    QQuickItem *third = scene.find(QStringLiteral("third"));
    QVERIFY(first && third);
    QCOMPARE(indicatorOf(third), QRectF(268, 14, 64, 32));
    QVERIFY(indicatorOf(first).isEmpty());
    QCOMPARE(part(third, "labelItem")->opacity(), 1.0);
    QCOMPARE(part(first, "labelItem")->opacity(), 0.0);
    scene.step(16);
    QCOMPARE(indicatorOf(third), QRectF(268, 14, 64, 32));
    QVERIFY(indicatorOf(first).isEmpty());
}

// The same for a bar that is made asynchronously, as a Loader with asynchronous: true makes
// its item over several frames (navigation_bar.dart:1280-1286 holds however the widget is
// built). The incubation controller here makes one object, or completes one, per call, with
// a turn of the event loop between two calls: the destinations are complete turns before the
// bar is. tst_navigationbar.qml has the Loader itself.
class OneStepIncubation : public QQmlIncubationController
{
public:
    void step() { incubateFor(0); }
};

void tst_NavigationBarAnimation::nothingMovesWhenIncubatedInSlices()
{
    SteppedScene scene("Item { width: 360; height: 80 }");
    QVERIFY(scene.isValid());
    QQmlEngine *engine = qmlEngine(scene.root());
    QQmlIncubationController *windowController = engine->incubationController();
    OneStepIncubation controller;
    engine->setIncubationController(&controller);
    const auto restore = qScopeGuard([&] { engine->setIncubationController(windowController); });
    QQmlComponent component(engine);
    component.setData("import QtQuick\nimport Material3\n"
                              + ::scene("currentIndex: 2\n"
                                        "labelBehavior: NavigationBar.OnlyShowSelected\n"),
                      QUrl());
    QVERIFY2(component.isReady(), qPrintable(component.errorString()));
    QQmlIncubator incubator(QQmlIncubator::Asynchronous);
    component.create(incubator);
    int turns = 0;
    for (; turns < 10000 && incubator.isLoading(); ++turns) {
        controller.step();
        scene.step(0);
    }
    QVERIFY2(incubator.isReady(), qPrintable(QString::number(turns)));
    std::unique_ptr<QQuickItem> root(qobject_cast<QQuickItem *>(incubator.object()));
    QVERIFY(root);
    root->setParentItem(scene.root());
    QQuickItem *first = root->findChild<QQuickItem *>(QStringLiteral("first"));
    QQuickItem *third = root->findChild<QQuickItem *>(QStringLiteral("third"));
    QVERIFY(first && third);
    scene.step(0);
    QCOMPARE(indicatorOf(third), QRectF(268, 14, 64, 32));
    QVERIFY(indicatorOf(first).isEmpty());
    QCOMPARE(part(third, "labelItem")->opacity(), 1.0);
    scene.step(100);
    QCOMPARE(indicatorOf(third), QRectF(268, 14, 64, 32));
}

// The ink of a destination's press: its press layer, and whether that draws (a ripple on its
// way). The layer is a ShaderEffect, which the software renderer leaves out, so what is
// checked is whether it is shown.
static QQuickItem *pressLayerOf(QQuickItem *destination)
{
    return destination->findChild<QQuickItem *>(QStringLiteral("pressLayer"));
}

static bool inkDrawn(QQuickItem *destination)
{
    const QList<QQuickItem *> items = pressLayerOf(destination)->findChildren<QQuickItem *>();
    for (QQuickItem *item : items) {
        if (qstrcmp(item->metaObject()->className(), "QQuickShaderEffect") == 0
            || item->inherits("QQuickShaderEffect"))
            return item->isVisible();
    }
    return false;
}

static QPointingDevice *touchDevice()
{
    static QPointingDevice *device = QTest::createTouchDevice();
    return device;
}

// A finger: the destination's tap competes with the long press of its tooltip, so its tap
// down, and with it the splash, comes at the recognizer's deadline, kPressTimeout, 100 ms
// (navigation_bar.dart:619-627; ink_well.dart:1212-1214, 1249-1271; flutter 3.47.9:
// widgets/raw_tooltip.dart:632-650, gestures/tap.dart:212, gestures/constants.dart:14)
void tst_NavigationBarAnimation::inkOfAFinger()
{
    SteppedScene scene(::scene());
    QVERIFY(scene.isValid());
    QQuickItem *third = scene.find(QStringLiteral("third"));
    QVERIFY(third && pressLayerOf(third));
    QWindow *window = scene.root()->window();
    const QPoint at(300, 40);
    QTest::touchEvent(window, touchDevice()).press(0, at, window);
    scene.step(0);
    SKIP_IF_ACTIVATION_LOST(scene);
    QVERIFY(third->property("pressed").toBool());
    QVERIFY(!pressLayerOf(third)->property("pressed").toBool());
    QVERIFY(!inkDrawn(third));
    scene.step(99);
    QVERIFY(!pressLayerOf(third)->property("pressed").toBool());
    QVERIFY(!inkDrawn(third));
    scene.step(1);
    QVERIFY(pressLayerOf(third)->property("pressed").toBool());
    scene.step(50);
    QVERIFY(inkDrawn(third));
    QTest::touchEvent(window, touchDevice()).release(0, at, window);
    scene.step(0);
    QVERIFY(!pressLayerOf(third)->property("pressed").toBool());
    QVERIFY(inkDrawn(third));
    QCOMPARE(scene.find<QObject>(QStringLiteral("bar"))->property("currentIndex").toInt(), 2);
}

// A finger lifted before the deadline: the tap down and the tap come together with the lift
// (flutter 3.47.9: gestures/tap.dart, _checkDown and _checkUp when the arena is swept), and
// the splash begins and is confirmed then
void tst_NavigationBarAnimation::inkOfAQuickTap()
{
    SteppedScene scene(::scene());
    QVERIFY(scene.isValid());
    QQuickItem *third = scene.find(QStringLiteral("third"));
    QVERIFY(third && pressLayerOf(third));
    QWindow *window = scene.root()->window();
    const QPoint at(300, 40);
    QTest::touchEvent(window, touchDevice()).press(0, at, window);
    scene.step(0);
    scene.step(50);
    SKIP_IF_ACTIVATION_LOST(scene);
    QVERIFY(!inkDrawn(third));
    QTest::touchEvent(window, touchDevice()).release(0, at, window);
    scene.step(0);
    scene.step(16);
    QVERIFY(inkDrawn(third));
    // the deadline that was due does not start another press
    scene.step(100);
    QVERIFY(!pressLayerOf(third)->property("pressed").toBool());
}

// A mouse: the tooltip's long press is for fingers only (raw_tooltip.dart:633-641), so the
// tap down comes with the press
void tst_NavigationBarAnimation::inkOfAMouse()
{
    SteppedScene scene(::scene());
    QVERIFY(scene.isValid());
    QQuickItem *third = scene.find(QStringLiteral("third"));
    QVERIFY(third && pressLayerOf(third));
    QWindow *window = scene.root()->window();
    QTest::mousePress(window, Qt::LeftButton, Qt::NoModifier, QPoint(300, 40));
    scene.step(0);
    SKIP_IF_ACTIVATION_LOST(scene);
    QVERIFY(pressLayerOf(third)->property("pressed").toBool());
    scene.step(16);
    QVERIFY(inkDrawn(third));
    QTest::mouseRelease(window, Qt::LeftButton, Qt::NoModifier, QPoint(300, 40));
    scene.step(0);
    QVERIFY(!pressLayerOf(third)->property("pressed").toBool());
}

static Material3::InkFeatures *pressInkOf(QQuickItem *destination)
{
    return pressLayerOf(destination)->findChild<Material3::InkFeatures *>();
}

void tst_NavigationBarAnimation::inkOfTheKeys_data()
{
    QTest::addColumn<int>("key");
    QTest::addColumn<bool>("finger");
    QTest::newRow("Return") << int(Qt::Key_Return) << false;
    QTest::newRow("Enter") << int(Qt::Key_Enter) << false;
    QTest::newRow("Space") << int(Qt::Key_Space) << false;
    QTest::newRow("Return after a finger") << int(Qt::Key_Return) << true;
    QTest::newRow("Space after a finger") << int(Qt::Key_Space) << true;
}

// The keys that activate a destination, ActivateIntent (flutter 3.47.9:
// widgets/app.dart:1265-1267, 1346-1348): its InkResponse starts a splash from the middle of
// its box, the whole destination (ink_well.dart:921-926, 1253-1259), and confirms it. A
// pointer pressed elsewhere before does not move where it begins, and a finger before does
// not make it wait for the deadline of a finger's tap.
void tst_NavigationBarAnimation::inkOfTheKeys()
{
    QFETCH(int, key);
    QFETCH(bool, finger);
    SteppedScene scene(::scene());
    QVERIFY(scene.isValid());
    QQuickItem *third = scene.find(QStringLiteral("third"));
    QVERIFY(third && pressInkOf(third));
    QWindow *window = scene.root()->window();
    if (finger) {
        QTest::touchEvent(window, touchDevice()).press(0, QPoint(245, 5), window);
        scene.step(0);
        QTest::touchEvent(window, touchDevice()).release(0, QPoint(245, 5), window);
    } else {
        QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier, QPoint(245, 5));
    }
    scene.step(1000);
    SKIP_IF_ACTIVATION_LOST(scene);
    QVERIFY(!inkDrawn(third));
    third->forceActiveFocus(Qt::TabFocusReason);
    QVERIFY(third->hasActiveFocus());
    QTest::keyPress(window, Qt::Key(key));
    // the middle of the destination (60, 40) in the icon box at (28, 14)
    QCOMPARE(pressInkOf(third)->ripple0().toVector2D(), QVector2D(32, 26));
    scene.step(16);
    QVERIFY(inkDrawn(third));
    QTest::keyRelease(window, Qt::Key(key));
    scene.step(16);
    QVERIFY(inkDrawn(third));
    QCOMPARE(scene.find<QObject>(QStringLiteral("bar"))->property("currentIndex").toInt(), 2);
    // confirmed: it has faded 225 + 225 + 150 ms after the activation (ink_ripple.dart:19-26)
    scene.step(600);
    QVERIFY(!inkDrawn(third));
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_NavigationBarAnimation>(argc, argv);
}

#include "tst_navigationbaranimation.moc"
