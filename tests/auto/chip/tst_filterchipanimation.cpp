// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include <QtGui/QColor>
#include <QtGui/QPointingDevice>
#include <QtCore/QPointF>

// The FilterChip at moments after its state changed, on the test's own clock
// (ink/steppedscene.h): the slot of the check mark, which opens and closes and with it the
// chip's width, the check mark's strokes and its fade, the scrim over an avatar, the side the
// Material paints and the opacity of a disabled chip's content.
//
// The source (chip.dart): the selection runs 195 ms (line 44); the check mark's strokes are
// drawn in its last 150 and fade in the first 50 of the way back (lines 45-46, 1048-1052,
// 2113-2148); the avatar's drawer runs 150 ms and closes in the first 100 of the selection's
// 195 as shares of those 150 (lines 47-48, 1057-1061); the content fades over 75 ms (line 49,
// 2089-2101); the Material's side changes over 75 ms (lines 980, 1389); all along
// Curves.fastOutSlowIn. The delete icon's drawer runs 150 ms both ways along the whole curve
// (lines 1053-1056, 1229-1237), and the icon fades in with the curve and out linearly in the
// same 150 ms (lines 1439-1443; flutter 3.47.9: widgets/animated_switcher.dart:118). The
// press of the delete button is shown 100 ms after it began, or with its release (flutter
// 3.47.9: gestures/tap.dart:212, 343-354, gestures/constants.dart:14).
//
// The expected numbers of the curve were computed outside of this project's code
// (tst_chipmotion.cpp). Three moments are also in the reference
// (tools/golden/reference/filter_chip/select.*.ios.light.json): the chip is 12.267 wider 60 ms
// after it was selected, 19.506 after 120 ms, and still 17.667 wider 30 ms after it was
// deselected.
class tst_FilterChipAnimation : public QObject
{
    Q_OBJECT

private slots:
    void selecting_data();
    void selecting();
    void deselecting_data();
    void deselecting();
    void turnedOnTheWay();
    void scrimOverAnAvatar();
    void foregroundSide();
    void disabling_data();
    void disabling();
    void nothingMovesWhenMade();
    void deleteIconComes_data();
    void deleteIconComes();
    void deleteIconGoes_data();
    void deleteIconGoes();
    void deletePress_data();
    void deletePress();
    void deleteQuickTap();
    void deleteBySpace();
    void pressShadow();
};

static QByteArray scene(const QByteArray &properties = {})
{
    return "Item { id: root; width: 240; height: 80\n"
           "Theme.platform: Theme.MacOS; Theme.brightness: Theme.Light\n"
           "readonly property color primary: Theme.colorScheme.primary\n"
           "function select(on) { chip.checked = on }\n"
           "function enable(on) { chip.enabled = on }\n"
           "function letDelete(on) { chip.deletable = on }\n"
           "property int deletions: 0\n"
           "FilterChip { id: chip; objectName: \"chip\"; x: 20; y: 20; text: \"Albums\"\n"
           "onDeleted: root.deletions++\n"
            + properties + " } }";
}

static QQuickItem *part(QQuickItem *item, const char *name)
{
    return item->property(name).value<QQuickItem *>();
}

static void call(const SteppedScene &scene, const char *function, bool on)
{
    QVERIFY(QMetaObject::invokeMethod(scene.root(), function, Q_ARG(QVariant, on)));
}

static QList<QPointF> checkmarkPoints(QQuickItem *chip)
{
    return part(chip, "contentItem")->property("checkmarkPoints").value<QList<QPointF>>();
}

static QColor strokeColor(QQuickItem *chip)
{
    return part(chip, "contentItem")->property("checkmarkStrokeColor").value<QColor>();
}

// Places and sizes come through the items' transforms in single precision
static constexpr qreal computedTolerance = 1e-4;

static bool near(qreal a, qreal b)
{
    return qAbs(a - b) < computedTolerance;
}

#define COMPARE_NEAR(actual, expected)                                                        \
    QVERIFY2(near((actual), (expected)),                                                      \
             qPrintable(QStringLiteral("%1, expected %2").arg(actual, 0, 'g', 10)             \
                                .arg(expected, 0, 'g', 10)))

// The end of the check mark's stroke at the share t of its way, in its square of 15
// (chip.dart:2134-2148)
static QPointF strokeEnd(qreal t)
{
    const QPointF start(15 * 0.15, 15 * 0.45);
    const QPointF mid(15 * 0.4, 15 * 0.7);
    const QPointF end(15 * 0.85, 15 * 0.25);
    return t < 0.5 ? start + (mid - start) * (t * 2.0) : mid + (end - mid) * ((t - 0.5) * 2.0);
}

void tst_FilterChipAnimation::selecting_data()
{
    QTest::addColumn<int>("milliseconds");
    QTest::addColumn<qreal>("drawer");
    QTest::addColumn<qreal>("check");
    QTest::newRow("0") << 0 << 0.0 << 0.0;
    // the check mark waits for 45 ms
    QTest::newRow("30") << 30 << 0.134864450 << 0.0;
    // select.selecting-0060: 12.267 of the 20
    QTest::newRow("60") << 60 << 0.613373891 << 0.025724158;
    QTest::newRow("90") << 90 << 0.875371233 << 0.366684794;
    // select.selecting-0120: 19.506 of the 20
    QTest::newRow("120") << 120 << 0.975280762 << 0.775580481;
    QTest::newRow("150") << 150 << 1.0 << 0.938200181;
    QTest::newRow("195") << 195 << 1.0 << 1.0;
}

// The chip that is selected: the slot opens, the chip grows by it, and the check mark is drawn
// stroke by stroke in its color
void tst_FilterChipAnimation::selecting()
{
    QFETCH(int, milliseconds);
    QFETCH(qreal, drawer);
    QFETCH(qreal, check);

    SteppedScene scene(::scene());
    QVERIFY(scene.isValid());
    QQuickItem *chip = scene.find(QStringLiteral("chip"));
    QVERIFY(chip);
    const qreal width = chip->width();
    QVERIFY(!part(chip, "checkmarkItem"));
    call(scene, "select", true);
    scene.step(0);
    scene.step(milliseconds);

    COMPARE_NEAR(chip->width(), width + 20.0 * drawer);
    QQuickItem *label = part(chip, "labelItem");
    QVERIFY(label);
    COMPARE_NEAR(label->mapToItem(chip, QPointF()).x(), 17.0 + 20.0 * drawer);
    // drawn from the moment of the change on (chip.dart:1789)
    QQuickItem *checkmark = part(chip, "checkmarkItem");
    QVERIFY(checkmark);
    // its square slides in with the slot's box (chip.dart:2030, 2167-2170)
    COMPARE_NEAR(checkmark->mapToItem(chip, QPointF()).x(), 9.0 - 20.0 + 20.0 * drawer + 2.5);
    QCOMPARE(checkmark->width(), 15.0);

    const QList<QPointF> points = checkmarkPoints(chip);
    if (check == 0.0) {
        QVERIFY(points.isEmpty());
        return;
    }
    QCOMPARE(points.size(), check < 0.5 ? 2 : 3);
    const QPointF end = strokeEnd(check);
    COMPARE_NEAR(points.last().x(), end.x());
    COMPARE_NEAR(points.last().y(), end.y());
    // in the check color, whole
    QCOMPARE(strokeColor(chip).alpha(), 255);
}

void tst_FilterChipAnimation::deselecting_data()
{
    QTest::addColumn<int>("milliseconds");
    QTest::addColumn<qreal>("drawer");
    QTest::addColumn<qreal>("fade");
    QTest::newRow("0") << 0 << 1.0 << 1.0;
    QTest::newRow("20") << 20 << 0.955740944 << 0.875371233;
    // select.deselecting-0030: 17.667 of the 20
    QTest::newRow("30") << 30 << 0.883330181 << 0.613373891;
    QTest::newRow("60") << 60 << 0.169636369 << 0.0;
    // closed after 77 of its 150 ms
    QTest::newRow("100") << 100 << 0.0 << 0.0;
    QTest::newRow("194") << 194 << 0.0 << 0.0;
}

// The chip that is deselected: the whole check mark fades in 50 ms, the slot closes
void tst_FilterChipAnimation::deselecting()
{
    QFETCH(int, milliseconds);
    QFETCH(qreal, drawer);
    QFETCH(qreal, fade);

    SteppedScene scene(::scene("checked: true\n"));
    QVERIFY(scene.isValid());
    QQuickItem *chip = scene.find(QStringLiteral("chip"));
    QVERIFY(chip);
    const qreal width = chip->width() - 20.0;
    QCOMPARE(strokeColor(chip).alpha(), 255);
    // the check color of a chip that is not selected, at once
    // (generated/filter_chip_defaults_m3.g.dart:69-73)
    const QColor color = scene.root()->property("primary").value<QColor>();
    QCOMPARE(color.alpha(), 255);
    call(scene, "select", false);
    scene.step(0);
    scene.step(milliseconds);

    COMPARE_NEAR(chip->width(), width + 20.0 * drawer);
    // drawn until the selection is dismissed, whole (chip.dart:1789, 2123-2125)
    QVERIFY(part(chip, "checkmarkItem"));
    QCOMPARE(checkmarkPoints(chip).size(), 3);
    // Color.lerp from transparent black: every channel by the fade
    const QColor stroke = strokeColor(chip);
    COMPARE_NEAR(stroke.alphaF(), fade);
    COMPARE_NEAR(stroke.redF(), color.redF() * fade);
    COMPARE_NEAR(stroke.blueF(), color.blueF() * fade);

    scene.step(195 - milliseconds);
    QVERIFY(!part(chip, "checkmarkItem"));
    COMPARE_NEAR(chip->width(), width);
}

// A selection that turns on its way goes back from where it is, and the slot's width keeps the
// curve of the direction in which it began until it rests (chip.dart:1210-1228; flutter
// 3.47.9: animation/animations.dart:424-435)
void tst_FilterChipAnimation::turnedOnTheWay()
{
    SteppedScene scene(::scene());
    QVERIFY(scene.isValid());
    QQuickItem *chip = scene.find(QStringLiteral("chip"));
    QVERIFY(chip);
    const qreal width = chip->width();
    call(scene, "select", true);
    scene.step(0);
    scene.step(60);
    COMPARE_NEAR(chip->width(), width + 20.0 * 0.613373891);
    call(scene, "select", false);
    scene.step(0);
    // the drawer from 0.4 back to 0.3 and 0.2, along the whole curve
    scene.step(15);
    COMPARE_NEAR(chip->width(), width + 20.0 * 0.366684794);
    scene.step(15);
    COMPARE_NEAR(chip->width(), width + 20.0 * 0.134864450);
    // the selection runs back: the whole check mark, by the curve of the way there, which
    // has nothing before 45 ms
    QCOMPARE(checkmarkPoints(chip).size(), 3);
    QCOMPARE(strokeColor(chip).alpha(), 0);
    scene.step(30);
    COMPARE_NEAR(chip->width(), width);
    QVERIFY(!part(chip, "checkmarkItem"));

    // and the other way: back for 60 ms, then forward for 30, by the curves of the way back
    call(scene, "select", true);
    scene.step(0);
    scene.step(195);
    call(scene, "select", false);
    scene.step(0);
    scene.step(60);
    COMPARE_NEAR(chip->width(), width + 20.0 * 0.169636369);
    call(scene, "select", true);
    scene.step(0);
    scene.step(30);
    COMPARE_NEAR(chip->width(), width + 20.0 * 0.883330181);
    // the selection runs forward again: the strokes up to the value of the way back's curve
    const QList<QPointF> points = checkmarkPoints(chip);
    QCOMPARE(points.size(), 3);
    COMPARE_NEAR(points.last().x(), strokeEnd(0.613373891).x());
    QCOMPARE(strokeColor(chip).alpha(), 255);
}

// The scrim over an avatar has the check mark's value as its share of #60191919
// (chip.dart:51, 2084-2087, 2156-2157); the chip with an avatar does not grow
void tst_FilterChipAnimation::scrimOverAnAvatar()
{
    SteppedScene scene(::scene("avatar: Icon { name: \"album\" }\n"));
    QVERIFY(scene.isValid());
    QQuickItem *chip = scene.find(QStringLiteral("chip"));
    QVERIFY(chip);
    QQuickItem *content = part(chip, "contentItem");
    const qreal width = chip->width();
    QVERIFY(!part(content, "scrimItem"));
    call(scene, "select", true);
    scene.step(0);
    scene.step(120);
    COMPARE_NEAR(chip->width(), width);
    QQuickItem *scrim = part(content, "scrimItem");
    QVERIFY(scrim);
    const QColor color = scrim->property("color").value<QColor>();
    COMPARE_NEAR(color.alphaF(), 0.775580481 * 0x60 / 255.0);
    COMPARE_NEAR(color.redF(), 0.775580481 * 0x19 / 255.0);
    scene.step(75);
    QCOMPARE(part(content, "scrimItem")->property("color").value<QColor>(),
             QColor(0x19, 0x19, 0x19, 0x60));
}

// The side the Material paints goes over 75 ms, while the side below it and the fill change
// at once (chip.dart:980, 1385-1417; material.dart:544)
void tst_FilterChipAnimation::foregroundSide()
{
    SteppedScene scene(::scene());
    QVERIFY(scene.isValid());
    QQuickItem *chip = scene.find(QStringLiteral("chip"));
    QVERIFY(chip);
    QQuickItem *container = part(chip, "background");
    QVERIFY(container);
    const QColor side = container->property("sideColor").value<QColor>();
    QCOMPARE(side.alpha(), 255);
    QCOMPARE(container->property("animatedSideColor").value<QColor>(), side);
    QVERIFY(part(container, "foregroundSideItem")->isVisible());

    call(scene, "select", true);
    QCOMPARE(container->property("sideColor").value<QColor>().alpha(), 0);
    QVERIFY(container->property("fillColor").value<QColor>().alpha() == 255);
    scene.step(0);
    scene.step(30);
    // fastOutSlowIn at 0.4 of the way
    const QColor moving = container->property("animatedSideColor").value<QColor>();
    QVERIFY2(qAbs(moving.alphaF() - (1.0 - 0.613373891)) < 0.01,
             qPrintable(QString::number(moving.alphaF())));
    QVERIFY(part(container, "foregroundSideItem")->isVisible());
    scene.step(45);
    QCOMPARE(container->property("animatedSideColor").value<QColor>().alpha(), 0);
    QVERIFY(!part(container, "foregroundSideItem")->isVisible());
}

void tst_FilterChipAnimation::disabling_data()
{
    QTest::addColumn<int>("milliseconds");
    QTest::addColumn<qreal>("opacity");
    QTest::newRow("0") << 0 << 1.0;
    QTest::newRow("15") << 15 << 0.984683766;
    QTest::newRow("30") << 30 << 0.922779038;
    QTest::newRow("45") << 45 << 0.760443430;
    QTest::newRow("75") << 75 << 97.0 / 255.0;
}

// The content of a chip that is disabled fades to 0x61 of 0xff over 75 ms, and back when it
// is enabled again (chip.dart:41, 49, 1200-1209, 2089-2101)
void tst_FilterChipAnimation::disabling()
{
    QFETCH(int, milliseconds);
    QFETCH(qreal, opacity);

    SteppedScene scene(::scene("checked: true\n"));
    QVERIFY(scene.isValid());
    QQuickItem *chip = scene.find(QStringLiteral("chip"));
    QVERIFY(chip);
    QQuickItem *label = part(chip, "labelItem");
    QQuickItem *checkmark = part(chip, "checkmarkItem");
    QVERIFY(label && checkmark);
    QCOMPARE(label->opacity(), 1.0);
    call(scene, "enable", false);
    scene.step(0);
    scene.step(milliseconds);
    COMPARE_NEAR(label->opacity(), opacity);
    // the check mark through the layer of its slot, in which its Loader lies
    QVERIFY(checkmark->parentItem() && checkmark->parentItem()->parentItem());
    QCOMPARE(checkmark->parentItem()->opacity(), 1.0);
    COMPARE_NEAR(checkmark->parentItem()->parentItem()->opacity(), opacity);

    // enabled again from the disabled chip at rest: the same way mirrored in time
    scene.step(75 - milliseconds);
    COMPARE_NEAR(label->opacity(), 97.0 / 255.0);
    call(scene, "enable", true);
    scene.step(0);
    scene.step(75 - milliseconds);
    COMPARE_NEAR(label->opacity(), opacity);
}

// A chip that is made selected and disabled is so at once (chip.dart:1017, 1024, 1036)
void tst_FilterChipAnimation::nothingMovesWhenMade()
{
    SteppedScene scene(::scene("checked: true; enabled: false\n"));
    QVERIFY(scene.isValid());
    QQuickItem *chip = scene.find(QStringLiteral("chip"));
    QVERIFY(chip);
    QQuickItem *content = part(chip, "contentItem");
    QVERIFY(content);
    QVERIFY(!content->property("moving").toBool());
    const qreal width = chip->width();
    QVERIFY(part(chip, "checkmarkItem"));
    QCOMPARE(checkmarkPoints(chip).size(), 3);
    COMPARE_NEAR(part(chip, "labelItem")->opacity(), 97.0 / 255.0);
    scene.step(0);
    scene.step(100);
    QCOMPARE(chip->width(), width);
    COMPARE_NEAR(part(chip, "labelItem")->mapToItem(chip, QPointF()).x(), 37.0);
}

void tst_FilterChipAnimation::deleteIconComes_data()
{
    QTest::addColumn<int>("milliseconds");
    QTest::addColumn<qreal>("drawer");
    QTest::newRow("0") << 0 << 0.0;
    QTest::newRow("15") << 15 << 0.025724158;
    QTest::newRow("60") << 60 << 0.613373891;
    QTest::newRow("120") << 120 << 0.975280762;
    QTest::newRow("150") << 150 << 1.0;
}

// A chip that becomes one that can be deleted: the slot of the delete icon opens, the chip
// grows by it, the slot's whole box slides in from the end (chip.dart:1879-1882, 2047-2049),
// and the icon fades in along the same curve
void tst_FilterChipAnimation::deleteIconComes()
{
    QFETCH(int, milliseconds);
    QFETCH(qreal, drawer);

    SteppedScene scene(::scene());
    QVERIFY(scene.isValid());
    QQuickItem *chip = scene.find(QStringLiteral("chip"));
    QVERIFY(chip);
    const qreal width = chip->width();
    QVERIFY(!part(chip, "deleteIconItem"));
    QVERIFY(!part(chip, "deleteButtonItem"));
    call(scene, "letDelete", true);
    scene.step(0);
    scene.step(milliseconds);

    COMPARE_NEAR(chip->width(), width + 20.0 * drawer);
    QQuickItem *label = part(chip, "labelItem");
    COMPARE_NEAR(label->mapToItem(chip, QPointF()).x(), 17.0);
    // painted from the moment of the change on (chip.dart:1790)
    QQuickItem *icon = part(chip, "deleteIconItem");
    QVERIFY(icon);
    QCOMPARE(icon->width(), 18.0);
    COMPARE_NEAR(icon->opacity(), drawer);
    // the slot begins where the label's box ends less what is still closed of it; in the
    // first moment the layout has no slot yet (chiplayout.cpp), and the icon is not seen
    const qreal labelEnd = 17.0 + label->width() + 8.0;
    if (drawer > 0.0) {
        COMPARE_NEAR(icon->mapToItem(chip, QPointF()).x(),
                     labelEnd - 20.0 * (1.0 - drawer) + 1.0);
    }
    // the button is there at once, at the end of the chip as it is
    QQuickItem *button = part(chip, "deleteButtonItem");
    QVERIFY(button);
    COMPARE_NEAR(button->mapToItem(chip, QPointF()).x() + button->width(), chip->width() - 1.0);
}

void tst_FilterChipAnimation::deleteIconGoes_data()
{
    QTest::addColumn<int>("milliseconds");
    QTest::addColumn<qreal>("drawer");
    QTest::addColumn<qreal>("opacity");
    QTest::newRow("0") << 0 << 1.0 << 1.0;
    QTest::newRow("30") << 30 << 0.975280762 << 0.8;
    QTest::newRow("75") << 75 << 0.775580481 << 0.5;
    QTest::newRow("90") << 90 << 0.613373891 << 0.4;
    QTest::newRow("135") << 135 << 0.025724158 << 0.1;
}

// And back: the slot closes along the whole curve, the icon fades linearly, and both are gone
// after 150 ms
void tst_FilterChipAnimation::deleteIconGoes()
{
    QFETCH(int, milliseconds);
    QFETCH(qreal, drawer);
    QFETCH(qreal, opacity);

    SteppedScene scene(::scene("deletable: true\n"));
    QVERIFY(scene.isValid());
    QQuickItem *chip = scene.find(QStringLiteral("chip"));
    QVERIFY(chip);
    QVERIFY(!part(chip, "contentItem")->property("moving").toBool());
    const qreal width = chip->width() - 20.0;
    QQuickItem *icon = part(chip, "deleteIconItem");
    QVERIFY(icon);
    QCOMPARE(icon->opacity(), 1.0);
    call(scene, "letDelete", false);
    scene.step(0);
    scene.step(milliseconds);

    COMPARE_NEAR(chip->width(), width + 20.0 * drawer);
    QCOMPARE(part(chip, "deleteIconItem"), icon);
    COMPARE_NEAR(icon->opacity(), opacity);
    QVERIFY(!part(chip, "deleteButtonItem"));

    scene.step(150 - milliseconds);
    QVERIFY(!part(chip, "deleteIconItem"));
    COMPARE_NEAR(chip->width(), width);
}

static QPointingDevice *touchDevice()
{
    static QPointingDevice *device = QTest::createTouchDevice();
    return device;
}

// The middle of the delete icon in the window
static QPoint deleteIconMiddle(QQuickItem *chip)
{
    QQuickItem *icon = part(chip, "deleteIconItem");
    return icon ? icon->mapToScene(QPointF(9.0, 9.0)).toPoint() : QPoint();
}

void tst_FilterChipAnimation::deletePress_data()
{
    QTest::addColumn<bool>("finger");
    QTest::newRow("finger") << true;
    QTest::newRow("mouse") << false;
}

// A press on the delete button: its tap competes with the tap of the chip around it, so the
// tap down, and with it the highlight and the splash, comes at the recognizer's deadline,
// 100 ms, for a finger and for a mouse (chip.dart:1291-1297, 1392-1401; ink_well.dart:
// 1205-1214). The chip shows no press.
void tst_FilterChipAnimation::deletePress()
{
    QFETCH(bool, finger);

    SteppedScene scene(::scene("deletable: true\n"));
    QVERIFY(scene.isValid());
    QQuickItem *chip = scene.find(QStringLiteral("chip"));
    QVERIFY(chip);
    QQuickItem *button = part(chip, "deleteButtonItem");
    QQuickItem *container = part(chip, "background");
    QVERIFY(button && container);
    QWindow *window = scene.root()->window();
    const QPoint at = deleteIconMiddle(chip);
    if (finger)
        QTest::touchEvent(window, touchDevice()).press(0, at, window);
    else
        QTest::mousePress(window, Qt::LeftButton, Qt::NoModifier, at);
    scene.step(0);
    SKIP_IF_ACTIVATION_LOST(scene);
    QVERIFY(button->property("pressed").toBool());
    QVERIFY(!chip->property("pressed").toBool());
    QVERIFY(!button->property("inkDown").toBool());
    scene.step(99);
    QVERIFY(!button->property("inkDown").toBool());
    scene.step(1);
    SKIP_IF_ACTIVATION_LOST(scene);
    QVERIFY(button->property("inkDown").toBool());
    QQuickItem *ink = part(container, "deleteInk");
    QVERIFY(ink);
    QVERIFY(ink->property("splashLayer").value<QQuickItem *>()->property("pressed").toBool());
    QVERIFY(ink->property("pressLayer").value<QQuickItem *>()->property("pressed").toBool());
    // the chip's own ink shows nothing of it
    if (QQuickItem *chipInk = part(container, "ink")) {
        QVERIFY(!chipInk->property("pressLayer").value<QQuickItem *>()->property("pressed")
                         .toBool());
    }
    scene.step(50);
    if (finger)
        QTest::touchEvent(window, touchDevice()).release(0, at, window);
    else
        QTest::mouseRelease(window, Qt::LeftButton, Qt::NoModifier, at);
    scene.step(0);
    QVERIFY(!button->property("inkDown").toBool());
    QCOMPARE(scene.root()->property("deletions").toInt(), 1);
    QVERIFY(!chip->property("checked").toBool());
}

// A pointer lifted before the deadline: the tap down and the tap come together with the lift
// (flutter 3.47.9: gestures/tap.dart:348-354), so the ink is made and the splash begins then
void tst_FilterChipAnimation::deleteQuickTap()
{
    SteppedScene scene(::scene("deletable: true\n"));
    QVERIFY(scene.isValid());
    QQuickItem *chip = scene.find(QStringLiteral("chip"));
    QVERIFY(chip);
    QQuickItem *button = part(chip, "deleteButtonItem");
    QQuickItem *container = part(chip, "background");
    QVERIFY(button && container);
    QWindow *window = scene.root()->window();
    const QPoint at = deleteIconMiddle(chip);
    QTest::touchEvent(window, touchDevice()).press(0, at, window);
    scene.step(0);
    scene.step(50);
    SKIP_IF_ACTIVATION_LOST(scene);
    QVERIFY(!button->property("inkDown").toBool());
    QVERIFY(!part(container, "deleteInk"));
    QTest::touchEvent(window, touchDevice()).release(0, at, window);
    scene.step(0);
    QCOMPARE(scene.root()->property("deletions").toInt(), 1);
    QVERIFY(part(container, "deleteInk"));
    QVERIFY(!button->property("inkDown").toBool());
    // the deadline that was due does not start another press
    scene.step(100);
    QVERIFY(!button->property("inkDown").toBool());
}

// Space presses the delete button at once (ink_well.dart:921-926)
void tst_FilterChipAnimation::deleteBySpace()
{
    SteppedScene scene(::scene("deletable: true\n"));
    QVERIFY(scene.isValid());
    QQuickItem *chip = scene.find(QStringLiteral("chip"));
    QVERIFY(chip);
    QQuickItem *button = part(chip, "deleteButtonItem");
    QVERIFY(button);
    QWindow *window = scene.root()->window();
    button->forceActiveFocus(Qt::TabFocusReason);
    scene.step(0);
    SKIP_IF_ACTIVATION_LOST(scene);
    QVERIFY(button->hasActiveFocus());
    QTest::keyPress(window, Qt::Key_Space);
    scene.step(0);
    QVERIFY(button->property("inkDown").toBool());
    QTest::keyRelease(window, Qt::Key_Space);
    scene.step(0);
    QVERIFY(!button->property("inkDown").toBool());
    QCOMPARE(scene.root()->property("deletions").toInt(), 1);
    QVERIFY(!chip->property("checked").toBool());
}

// The shadow of a selected chip under a press: the Material's elevation goes to
// pressElevation, 1, with the tap down and back to 0 with the tap, over 75 ms along
// fastOutSlowIn, and with the tap that deselects the chip the shadow color goes to
// transparent in the same 75 ms (chip.dart:980, 1003-1004, 1080-1111, 1386-1389;
// material.dart:544-545, 877-887, 905, 913)
void tst_FilterChipAnimation::pressShadow()
{
    SteppedScene scene(::scene("checked: true\n"));
    QVERIFY(scene.isValid());
    QQuickItem *chip = scene.find(QStringLiteral("chip"));
    QVERIFY(chip);
    QQuickItem *container = part(chip, "background");
    QVERIFY(container);
    QCOMPARE(container->property("animatedElevation").toReal(), 0.0);
    QVERIFY(!part(container, "shadow"));
    const QColor color = container->property("shadowColor").value<QColor>();
    QCOMPARE(color.alpha(), 255);

    QWindow *window = scene.root()->window();
    const QPoint at = chip->mapToScene(QPointF(30, chip->height() / 2)).toPoint();
    QTest::touchEvent(window, touchDevice()).press(0, at, window);
    scene.step(0);
    SKIP_IF_ACTIVATION_LOST(scene);
    QVERIFY(chip->property("pressed").toBool());
    QQuickItem *shadow = part(container, "shadow");
    QVERIFY(shadow);
    QCOMPARE(container->property("animatedElevation").toReal(), 0.0);
    scene.step(30);
    // fastOutSlowIn at 0.4 of the way, as near as Qt's spline has it
    const qreal rising = container->property("animatedElevation").toReal();
    QVERIFY2(qAbs(rising - 0.613373891) < 0.001, qPrintable(QString::number(rising, 'g', 10)));
    QCOMPARE(shadow->property("elevation").toReal(), rising);
    QCOMPARE(shadow->property("color").value<QColor>(), color);
    scene.step(45);
    SKIP_IF_ACTIVATION_LOST(scene);
    QCOMPARE(container->property("animatedElevation").toReal(), 1.0);
    scene.step(75);
    QCOMPARE(shadow->property("elevation").toReal(), 1.0);

    QTest::touchEvent(window, touchDevice()).release(0, at, window);
    scene.step(0);
    QVERIFY(!chip->property("checked").toBool());
    QCOMPARE(container->property("shadowColor").value<QColor>().alpha(), 0);
    scene.step(30);
    const qreal falling = container->property("animatedElevation").toReal();
    QVERIFY2(qAbs(falling - (1.0 - 0.613373891)) < 0.001,
             qPrintable(QString::number(falling, 'g', 10)));
    const QColor moving = shadow->property("color").value<QColor>();
    QVERIFY2(qAbs(moving.alphaF() - (1.0 - 0.613373891)) < 0.01,
             qPrintable(QString::number(moving.alphaF())));
    scene.step(45);
    QCOMPARE(container->property("animatedElevation").toReal(), 0.0);
    QCOMPARE(shadow->property("color").value<QColor>().alpha(), 0);
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_FilterChipAnimation>(argc, argv);
}

#include "tst_filterchipanimation.moc"
