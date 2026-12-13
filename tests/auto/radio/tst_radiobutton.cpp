// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include "color/colormath.h"
#include "color/colorscheme.h"
#include "motion/easings.h"
#include "radio/radiolook.h"

#include <QtCore/QAbstractAnimation>
#include <QtGui/QPointingDevice>
#include <QtQml/QQmlContext>
#include <QtQml/QQmlProperty>
#include <QtTest/QSignalSpy>

#include <cmath>
#include <functional>
#include <memory>
#include <vector>

using Material3::ColorScheme;
using Material3::Cubic;
using Material3::RadioLook;
using Material3::withOpacity;

// The style's RadioButton, and RadioListTile where the two are to do the same: what is drawn at
// moments, on the test's own clock (ink/steppedscene.h), and the two ways to choose. The
// keyboard of a group is in tst_radiochoice.cpp, the layout of the tile in
// listtile/tst_radiolisttile.qml.
//
// RD is radio.dart, RDD generated/radio_defaults_m3.g.dart, TG flutter: widgets/toggleable.dart.
class tst_RadioButton : public QObject
{
    Q_OBJECT

private slots:
    void size_data();
    void size();
    void colors();
    void disabled();
    void ringAndDot();
    void chosenPixels();
    void choosing();
    void reaction();
    void nothingIsMadeBeforeItIsSeen();
    void firstReactionIsAsTheSecond_data();
    void firstReactionIsAsTheSecond();
    void firstInkOfTheTile_data();
    void firstInkOfTheTile();
    void fillOfTheTile();

    void qtChooses_data();
    void qtChooses();
    void modelChooses_data();
    void modelChooses();
    void aScrollChoosesNothing_data();
    void aScrollChoosesNothing();
};

static const Cubic easeIn { 0.42, 0.0, 1.0, 1.0 };
static const Cubic fastOutSlowIn { 0.4, 0.0, 0.2, 1.0 };
static constexpr qreal curveTolerance = 0.003;

// The code away from the corner, where a pointer of the platform may rest
static QByteArray scene(const QByteArray &code, const char *platform = "IOS")
{
    return QByteArray("import QtQuick.Controls\n"
                      "Item { id: root; width: 300; height: 300\n"
                      "Theme.platform: Theme.")
            + platform + "\nTheme.brightness: Theme.Light\n"
            "Rectangle { anchors.fill: parent; color: root.Theme.colorScheme.surface }\n"
            + code + "\n}";
}

static QQuickItem *itemOf(const QObject *object, const char *name)
{
    return object->property(name).value<QQuickItem *>();
}

static RadioLook *lookOf(const QObject *button)
{
    return qobject_cast<RadioLook *>(itemOf(button, "indicator"));
}

static QColor colorOf(const QObject *object)
{
    return object->property("color").value<QColor>();
}

static QColor ringColor(const RadioLook *look)
{
    return QQmlProperty::read(itemOf(look, "ringItem"), QStringLiteral("border.color"))
            .value<QColor>();
}

static QPoint centerOf(const QQuickItem *item)
{
    return item->mapToScene(QPointF(item->width() / 2, item->height() / 2)).toPoint();
}

static QPointingDevice *touchScreen()
{
    static QPointingDevice *touch = QTest::createTouchDevice();
    return touch;
}

static void tap(const QQuickItem *item)
{
    QTest::touchEvent(item->window(), touchScreen()).press(0, centerOf(item), item->window());
    QTest::touchEvent(item->window(), touchScreen()).release(0, centerOf(item), item->window());
}

void tst_RadioButton::size_data()
{
    QTest::addColumn<QByteArray>("platform");
    QTest::addColumn<qreal>("size");
    // RD:713-723 with the density of the theme (RDD:83)
    QTest::newRow("ios") << QByteArray("IOS") << 48.0;
    QTest::newRow("android") << QByteArray("Android") << 48.0;
    QTest::newRow("macos") << QByteArray("MacOS") << 32.0;
    QTest::newRow("linux") << QByteArray("Linux") << 32.0;
}

void tst_RadioButton::size()
{
    QFETCH(QByteArray, platform);
    QFETCH(qreal, size);
    SteppedScene stepped(scene("RadioButton { objectName: \"one\"; x: 50; y: 50;"
                               " checked: true }", platform));
    QVERIFY(stepped.isValid());
    QQuickItem *button = stepped.find(QStringLiteral("one"));
    QCOMPARE(button->size(), QSizeF(size, size));
    RadioLook *look = lookOf(button);
    QVERIFY(look);
    QCOMPARE(look->size(), QSizeF(size, size));
    QCOMPARE(look->position(), QPointF());
    // the stroke of 2 around the radius 8 (RD:33, 725-741)
    const QQuickItem *ring = itemOf(look, "ringItem");
    QCOMPARE(ring->size(), QSizeF(18, 18));
    QCOMPARE(ring->position(), QPointF((size - 18) / 2, (size - 18) / 2));
    QCOMPARE(QQmlProperty::read(ring, QStringLiteral("border.width")).toReal(), 2.0);
    // the radius 4.5 (RD:34)
    QCOMPARE(look->dotItem()->size(), QSizeF(9, 9));
    QCOMPARE(look->dotItem()->position(), QPointF((size - 9) / 2, (size - 9) / 2));
    // an item of the size the app gives has it in its middle
    button->setSize({ 100, 60 });
    QCOMPARE(look->position(), QPointF((100 - size) / 2, (60 - size) / 2));
}

void tst_RadioButton::colors()
{
    const ColorScheme colors;
    const auto fill = [&colors](bool checked, bool hovered, bool focused) {
        return RadioLook::fillColor(colors, true, checked, hovered, focused);
    };
    // RDD:18-49
    QCOMPARE(fill(false, false, false), colors.onSurfaceVariant());
    QCOMPARE(fill(false, true, false), colors.onSurface());
    QCOMPARE(fill(false, false, true), colors.onSurface());
    for (const bool lit : { false, true })
        QCOMPARE(fill(true, lit, lit), colors.primary());

    SteppedScene stepped(scene("RadioButton { objectName: \"one\"; x: 50; y: 50 }"));
    QVERIFY(stepped.isValid());
    QQuickItem *button = stepped.find(QStringLiteral("one"));
    RadioLook *look = lookOf(button);
    const ColorScheme light = look->colorScheme();
    QCOMPARE(ringColor(look), light.onSurfaceVariant());
    look->setHovered(true);
    QCOMPARE(ringColor(look), light.onSurface());
    look->setHovered(false);
    // a press is no state of a toggle (TG:297-302)
    look->setPressed(true);
    QCOMPARE(ringColor(look), light.onSurfaceVariant());
    look->setPressed(false);
    button->setProperty("checked", true);
    stepped.step(0);
    stepped.step(200);
    QCOMPARE(ringColor(look), light.primary());
    QCOMPARE(colorOf(look->dotItem()), light.primary());
    // it follows the theme
    QQmlProperty::write(stepped.root(), QStringLiteral("Theme.brightness"), 2,
                        qmlContext(stepped.root()));
    QVERIFY(look->colorScheme().primary() != light.primary());
    QCOMPARE(ringColor(look), look->colorScheme().primary());
    QCOMPARE(colorOf(look->dotItem()), look->colorScheme().primary());
}

// onSurface at 0.38, chosen or not (RDD:21-23, 35-37), without an opacity of its own; a
// disabled button takes no tap and no key
void tst_RadioButton::disabled()
{
    SteppedScene stepped(scene("property bool on: true\n"
                               "Column { x: 50; y: 50; enabled: root.on; spacing: 10\n"
                               "RadioButton { objectName: \"one\"; checked: true }\n"
                               "RadioButton { objectName: \"two\" } }"));
    QVERIFY(stepped.isValid());
    QQuickItem *one = stepped.find(QStringLiteral("one"));
    QQuickItem *two = stepped.find(QStringLiteral("two"));
    stepped.root()->setProperty("on", false);
    const QColor gray = withOpacity(lookOf(one)->colorScheme().onSurface(), 0.38);
    for (const QQuickItem *button : { one, two }) {
        QCOMPARE(ringColor(lookOf(button)), gray);
        QCOMPARE(button->opacity(), 1.0);
    }
    QCOMPARE(colorOf(lookOf(one)->dotItem()), gray);
    stepped.step(16);
    tap(two);
    QVERIFY(!two->property("checked").toBool());
    QVERIFY(!lookOf(two)->reactionItem());
    stepped.root()->setProperty("on", true);
    QCOMPARE(ringColor(lookOf(one)), lookOf(one)->colorScheme().primary());
}

// On the way to on the ring and the dot have the color between, and the dot grows with the
// position (RD:841-852)
void tst_RadioButton::ringAndDot()
{
    SteppedScene stepped(scene("RadioButton { objectName: \"one\"; x: 50; y: 50 }"));
    QVERIFY(stepped.isValid());
    QQuickItem *button = stepped.find(QStringLiteral("one"));
    RadioLook *look = lookOf(button);
    QVERIFY(!look->dotItem());
    button->setProperty("checked", true);
    stepped.step(0);
    for (int time = 50; time <= 200; time += 50) {
        stepped.step(50);
        const double position = easeIn.transform(time / 200.0);
        QVERIFY(qAbs(look->dotPosition() - position) < curveTolerance);
        const QQuickItem *dot = look->dotItem();
        QVERIFY(dot && dot->isVisible());
        const double shown = look->dotPosition();
        QCOMPARE(dot->width(), 9.0 * shown);
        QCOMPARE(dot->x(), 24.0 - 4.5 * shown);
        const QColor color = Material3::mixColors(look->colorScheme().onSurfaceVariant(),
                                                  look->colorScheme().primary(), shown);
        QCOMPARE(colorOf(dot), color);
        QCOMPARE(ringColor(look), color);
    }
    const QQuickItem *dot = look->dotItem();
    button->setProperty("checked", false);
    stepped.step(0);
    stepped.step(199);
    QVERIFY(dot->isVisible());
    stepped.step(1);
    QVERIFY(!dot->isVisible());
    QCOMPARE(look->dotItem(), dot);
}

void tst_RadioButton::chosenPixels()
{
    SteppedScene stepped(scene("RadioButton { objectName: \"one\"; x: 100; y: 100 }\n"
                               "RadioButton { x: 200; y: 100; checked: true }"));
    QVERIFY(stepped.isValid());
    const ColorScheme colors = lookOf(stepped.find(QStringLiteral("one")))->colorScheme();
    const QImage image = stepped.grab();
    const auto at = [&image](int x, int y) {
        return SteppedScene::colorAt(image, x, y).rgb();
    };
    // the ring from 7 to 9 around the middle, the dot up to 4.5
    QCOMPARE(at(124, 124), colors.surface().rgb());
    QCOMPARE(at(124 - 8, 124), colors.onSurfaceVariant().rgb());
    QCOMPARE(at(224, 124), colors.primary().rgb());
    QCOMPARE(at(224 + 3, 124), colors.primary().rgb());
    QCOMPARE(at(224 + 5, 124), colors.surface().rgb());
    QCOMPARE(at(224 - 8, 124), colors.primary().rgb());
    QCOMPARE(at(224 - 11, 124), colors.surface().rgb());
}

// A choice moves two buttons, with one clock
void tst_RadioButton::choosing()
{
    SteppedScene stepped(scene("Column { x: 50; y: 50\n"
                               "RadioButton { objectName: \"one\"; checked: true }\n"
                               "RadioButton { objectName: \"two\" } }"));
    QVERIFY(stepped.isValid());
    RadioLook *one = lookOf(stepped.find(QStringLiteral("one")));
    RadioLook *two = lookOf(stepped.find(QStringLiteral("two")));
    // chosen when it was made: no way to it
    QCOMPARE(one->dotPosition(), 1.0);
    const auto running = [] {
        int count = 0;
        const auto animations = qApp->findChildren<QAbstractAnimation *>();
        for (const QAbstractAnimation *animation : animations)
            count += animation->state() == QAbstractAnimation::Running;
        return count;
    };
    QCOMPARE(running(), 0);
    stepped.find(QStringLiteral("two"))->setProperty("checked", true);
    QCOMPARE(running(), 1);
    stepped.step(0);
    stepped.step(100);
    QVERIFY(one->dotPosition() < 1.0);
    QVERIFY(two->dotPosition() > 0.0);
    stepped.step(100);
    QCOMPARE(one->dotPosition(), 0.0);
    QCOMPARE(two->dotPosition(), 1.0);
    QCOMPARE(running(), 0);
}

// The circle of a press grows to the radius 20 in 100 ms around the middle, below the ring, in
// primary at 0.1, and in onSurface where the button is chosen (RDD:55, 67, TG:620-647)
void tst_RadioButton::reaction()
{
    SteppedScene stepped(scene("RadioButton { objectName: \"one\"; x: 50; y: 50 }", "MacOS"));
    QVERIFY(stepped.isValid());
    QQuickItem *button = stepped.find(QStringLiteral("one"));
    RadioLook *look = lookOf(button);
    QQuickWindow *window = button->window();
    QTest::touchEvent(window, touchScreen()).press(0, centerOf(button), window);
    stepped.step(0);
    stepped.step(50);
    const QQuickItem *circle = look->reactionItem();
    QVERIFY(circle && circle->isVisible());
    const double radius = 20.0 * fastOutSlowIn.transform(0.5);
    QVERIFY(qAbs(circle->width() / 2.0 - radius) < 20.0 * curveTolerance);
    QCOMPARE(circle->x() + circle->width() / 2.0, 16.0);
    stepped.step(50);
    QCOMPARE(circle->size(), QSizeF(40, 40));
    QCOMPARE(circle->property("radius").toReal(), 20.0);
    QCOMPARE(colorOf(circle), withOpacity(look->colorScheme().primary(), 0.1));
    const auto children = look->childItems();
    QVERIFY(children.indexOf(circle) < children.indexOf(itemOf(look, "ringItem")));
    QTest::touchEvent(window, touchScreen()).release(0, centerOf(button), window);
    SKIP_IF_ACTIVATION_LOST(stepped);
    QVERIFY(button->property("checked").toBool());
    stepped.step(0);
    stepped.step(100);
    QVERIFY(!circle->isVisible());
    stepped.step(100);
    QTest::touchEvent(window, touchScreen()).press(0, centerOf(button), window);
    stepped.step(0);
    stepped.step(100);
    QCOMPARE(look->reactionItem(), circle);
    QCOMPARE(colorOf(circle), withOpacity(look->colorScheme().onSurface(), 0.1));
    QTest::touchEvent(window, touchScreen()).release(0, centerOf(button), window);
}

void tst_RadioButton::nothingIsMadeBeforeItIsSeen()
{
    SteppedScene stepped(scene("Column { x: 50; y: 50; RadioButton { objectName: \"one\" }\n"
                               "RadioListTile { objectName: \"two\"; width: 200 } }"));
    QVERIFY(stepped.isValid());
    stepped.step(50);
    for (const char *name : { "one", "two" }) {
        const QQuickItem *button = stepped.find(QString::fromLatin1(name));
        const RadioLook *look = lookOf(button);
        QVERIFY(!look->dotItem());
        QVERIFY(!look->reactionItem());
        // the ring
        QCOMPARE(look->childItems().size(), 1);
        QVERIFY(button->findChildren<QAbstractAnimation *>().isEmpty());
    }
    QVERIFY(itemOf(stepped.find(QStringLiteral("two")), "background")->childItems().isEmpty());
}

enum class First { Hover, Mouse, Finger, ShortTap, Focus, Space };
Q_DECLARE_METATYPE(First)

static void addFirsts()
{
    QTest::addColumn<First>("first");
    QTest::newRow("hover") << First::Hover;
    QTest::newRow("press of a mouse") << First::Mouse;
    QTest::newRow("press of a finger") << First::Finger;
    QTest::newRow("short tap") << First::ShortTap;
    QTest::newRow("focus") << First::Focus;
    QTest::newRow("space") << First::Space;
}

// Does it to the button and hands what is seen in every 10 ms to frame
static void perform(SteppedScene &stepped, QQuickItem *button, First first,
                    const std::function<void()> &frame)
{
    QQuickWindow *window = button->window();
    const QPoint at = centerOf(button) - QPoint(5, 3);
    const auto record = [&](int milliseconds) {
        stepped.step(0);
        frame();
        for (int time = 0; time < milliseconds; time += 10) {
            stepped.step(10);
            // a hover comes with a frame
            stepped.grab();
            frame();
        }
    };
    switch (first) {
    case First::Hover:
        QTest::mouseMove(window, at);
        record(80);
        QTest::mouseMove(window, QPoint(290, 290));
        break;
    case First::Mouse:
        QTest::mousePress(window, Qt::LeftButton, {}, at);
        record(150);
        QTest::mouseRelease(window, Qt::LeftButton, {}, at);
        break;
    case First::Finger:
        QTest::touchEvent(window, touchScreen()).press(0, at, window);
        record(150);
        QTest::touchEvent(window, touchScreen()).release(0, at, window);
        break;
    case First::ShortTap:
        QTest::touchEvent(window, touchScreen()).press(0, at, window);
        QTest::touchEvent(window, touchScreen()).release(0, at, window);
        break;
    case First::Focus:
        button->forceActiveFocus(Qt::TabFocusReason);
        record(80);
        button->setFocus(false);
        break;
    case First::Space:
        button->forceActiveFocus(Qt::TabFocusReason);
        QTest::keyPress(window, Qt::Key_Space);
        record(150);
        QTest::keyRelease(window, Qt::Key_Space);
        break;
    }
    record(420);
}

static void away(SteppedScene &stepped)
{
    stepped.root()->window()->requestActivate();
    QVERIFY(QTest::qWaitForWindowActive(stepped.root()->window()));
    QTest::mouseMove(stepped.root()->window(), QPoint(290, 290));
    stepped.grab();
}

void tst_RadioButton::firstReactionIsAsTheSecond_data()
{
    addFirsts();
}

// The reaction that is made with the first press begins with it, as that of a button that has
// had one before
void tst_RadioButton::firstReactionIsAsTheSecond()
{
    QFETCH(First, first);
    QList<QVariantList> frames[2];
    for (const bool before : { false, true }) {
        SteppedScene stepped(scene("RadioButton { objectName: \"one\"; x: 50; y: 50;"
                                   " checkable: false; autoExclusive: false }"));
        QVERIFY(stepped.isValid());
        away(stepped);
        QQuickItem *button = stepped.find(QStringLiteral("one"));
        RadioLook *look = lookOf(button);
        if (before) {
            look->setHovered(true);
            look->setHovered(false);
            stepped.step(0);
            stepped.step(300);
            QVERIFY(look->reactionItem() && !look->reactionItem()->isVisible());
        }
        perform(stepped, button, first, [&] {
            const QQuickItem *circle = look->reactionItem();
            if (circle && circle->isVisible())
                frames[before] << QVariantList { circle->width(), circle->x(), colorOf(circle) };
            else
                frames[before] << QVariantList();
        });
        SKIP_IF_ACTIVATION_LOST(stepped);
    }
    QCOMPARE(frames[0], frames[1]);
    // there is something to see after 20 ms, but of a tap that is over in no time
    QCOMPARE(frames[0].at(2).isEmpty(), first == First::ShortTap);
}

static QVariantList shownBy(const QQuickItem *tile)
{
    QVariantList values;
    const QQuickItem *surface = itemOf(tile, "background");
    const auto features = surface->findChildren<QObject *>();
    for (const QObject *object : features) {
        if (!object->inherits("Material3::InkFeatures"))
            continue;
        for (const char *name : { "highlightOpacity", "ripple0", "ripple1" })
            values << object->property(name);
    }
    return values;
}

void tst_RadioButton::firstInkOfTheTile_data()
{
    addFirsts();
}

void tst_RadioButton::firstInkOfTheTile()
{
    QFETCH(First, first);
    QList<QVariantList> frames[2];
    for (const bool before : { false, true }) {
        SteppedScene stepped(scene("RadioListTile { objectName: \"one\"; y: 50; width: 300;"
                                   " title: \"One\"; checkable: false; autoExclusive: false }"));
        QVERIFY(stepped.isValid());
        away(stepped);
        QQuickItem *tile = stepped.find(QStringLiteral("one"));
        if (before) {
            tile->forceActiveFocus(Qt::TabFocusReason);
            QVERIFY(!shownBy(tile).isEmpty());
            tile->setFocus(false);
            stepped.step(0);
            stepped.step(600);
            stepped.step(0);
        }
        QCOMPARE(shownBy(tile).isEmpty(), !before);
        perform(stepped, tile, first, [&] { frames[before] << shownBy(tile); });
        SKIP_IF_ACTIVATION_LOST(stepped);
        // it fills the tile, below its content
        const QQuickItem *ink = itemOf(tile, "background")->childItems().value(0);
        QVERIFY(ink);
        QCOMPARE(ink->size(), tile->size());
    }
    QCOMPARE(frames[0].size(), frames[1].size());
    QCOMPARE(frames[0].constLast().size(), 6);
    for (qsizetype i = 0; i < frames[0].size(); ++i)
        QVERIFY2(frames[0].at(i) == frames[1].at(i), qPrintable(QString::number(i)));
    const QVariantList early = frames[0].at(3);
    const bool press = first != First::Hover && first != First::Focus;
    QVERIFY(press ? early.at(4).value<QVector4D>().w() > 0 : early.at(0).toReal() > 0);
}

void tst_RadioButton::fillOfTheTile()
{
    SteppedScene stepped(scene("RadioListTile { objectName: \"one\"; y: 50; width: 300;"
                               " title: \"One\"; tileColor: \"#112233\";"
                               " selectedTileColor: \"#8000ff00\" }"));
    QVERIFY(stepped.isValid());
    QQuickItem *tile = stepped.find(QStringLiteral("one"));
    const auto at = [&stepped](int y) { return SteppedScene::colorAt(stepped.grab(), 290, y); };
    QCOMPARE(at(50), QColor("#112233"));
    QCOMPARE(at(50 + 55), QColor("#112233"));
    QCOMPARE(at(50 + 56), lookOf(tile)->colorScheme().surface());
    tile->setProperty("selected", true);
    QCOMPARE(itemOf(tile, "background")->property("color").value<QColor>(),
             QColor("#8000ff00"));
    QVERIFY(at(60).green() > 240 && at(60).red() < 135);
    tile->setProperty("selectedTileColor", QColor(0, 0, 0, 0));
    QCOMPARE(at(60), lookOf(tile)->colorScheme().surface());
}

static void addTypes()
{
    QTest::addColumn<QByteArray>("type");
    QTest::newRow("RadioButton") << QByteArray("RadioButton");
    QTest::newRow("RadioListTile") << QByteArray("RadioListTile");
}

void tst_RadioButton::qtChooses_data()
{
    addTypes();
}

// autoExclusive: a tap checks the button, unchecks the other and tells it with toggled(); one
// on the chosen button changes nothing
void tst_RadioButton::qtChooses()
{
    QFETCH(QByteArray, type);
    SteppedScene stepped(scene("Column { x: 10; y: 50\n"
                               + type + " { objectName: \"one\"; checked: true }\n"
                               + type + " { objectName: \"two\" } }"));
    QVERIFY(stepped.isValid());
    QQuickItem *one = stepped.find(QStringLiteral("one"));
    QQuickItem *two = stepped.find(QStringLiteral("two"));
    QSignalSpy toggled(two, SIGNAL(toggled()));
    QSignalSpy clicked(two, SIGNAL(clicked()));
    stepped.step(16);
    for (int round = 0; round < 2; ++round) {
        QTest::mouseClick(two->window(), Qt::LeftButton, {}, centerOf(two));
        SKIP_IF_ACTIVATION_LOST(stepped);
        QVERIFY(two->property("checked").toBool());
        QVERIFY(!one->property("checked").toBool());
        QCOMPARE(toggled.size(), 1);
        QCOMPARE(clicked.size(), round + 1);
    }
    tap(one);
    QVERIFY(one->property("checked").toBool());
    QCOMPARE(toggled.size(), 1);
    // a mouse and a finger take no focus
    QVERIFY(!one->hasActiveFocus() && !two->hasActiveFocus());
}

void tst_RadioButton::modelChooses_data()
{
    QTest::addColumn<QByteArray>("type");
    QTest::addColumn<QByteArray>("group");
    for (const char *type : { "RadioButton", "RadioListTile" }) {
        QTest::addRow("%s", type) << QByteArray(type) << QByteArray();
        QTest::addRow("%s, in a ButtonGroup", type)
                << QByteArray(type) << QByteArray("ButtonGroup.group: buttons");
        QTest::addRow("%s, in a ButtonGroup that is not exclusive", type)
                << QByteArray(type) << QByteArray("ButtonGroup.group: free");
        QTest::addRow("%s, in the list of a ButtonGroup", type)
                << QByteArray(type) << QByteArray("Component.onCompleted: buttons.addButton(this)");
    }
}

// The app's model chooses: the binding of checked stays alive over every change, and the dot is
// where the model is, never on two buttons and never lost, at every moment of the way
void tst_RadioButton::modelChooses()
{
    QFETCH(QByteArray, type);
    QFETCH(QByteArray, group);
    SteppedScene stepped(scene("property int model: 0; property int asked: -1\n"
                               "ButtonGroup { id: buttons }\n"
                               "ButtonGroup { id: free; exclusive: false }\n"
                               "Column { x: 10; y: 50; Repeater { model: 3\n" + type
                               + " { required property int index; objectName: \"button\" + index\n"
                               "checkable: false; autoExclusive: false\n"
                               "checked: root.model === index; onClicked: root.asked = index\n"
                               + group + " } } }"));
    QVERIFY(stepped.isValid());
    QQuickItem *root = stepped.root();
    QList<QQuickItem *> buttons;
    std::vector<std::unique_ptr<QSignalSpy>> toggles;
    for (int i = 0; i < 3; ++i) {
        // the items of a Repeater are no QObject children of the scene
        const auto items = root->childItems();
        for (QQuickItem *column : items) {
            const auto children = column->childItems();
            for (QQuickItem *child : children) {
                if (child->objectName() == QStringLiteral("button%1").arg(i))
                    buttons << child;
            }
        }
    }
    QCOMPARE(buttons.size(), 3);
    for (QQuickItem *button : std::as_const(buttons))
        toggles.push_back(std::make_unique<QSignalSpy>(button, SIGNAL(toggled())));
    stepped.step(16);

    const auto chosen = [&buttons] {
        QList<int> checked;
        for (int i = 0; i < 3; ++i) {
            if (buttons.at(i)->property("checked").toBool())
                checked << i;
        }
        return checked;
    };
    // where a dot stands when all is at rest, and who is on
    const auto dots = [&buttons] {
        QList<int> shown;
        for (int i = 0; i < 3; ++i) {
            const RadioLook *look = lookOf(buttons.at(i));
            if (look->dotItem() && look->dotItem()->isVisible())
                shown << i;
        }
        return shown;
    };
    const auto rest = [&stepped] {
        stepped.step(0);
        stepped.step(200);
        stepped.step(0);
    };
    const auto model = [&](int value) {
        root->setProperty("model", value);
        const QList<int> expected = value < 0 ? QList<int>() : QList<int> { value };
        QCOMPARE(chosen(), expected);
        rest();
        QCOMPARE(chosen(), expected);
        QCOMPARE(dots(), expected);
    };

    QCOMPARE(dots(), QList<int> { 0 });
    // a tap asks and changes nothing
    tap(buttons.at(1));
    SKIP_IF_ACTIVATION_LOST(stepped);
    QCOMPARE(root->property("asked").toInt(), 1);
    QCOMPARE(chosen(), QList<int> { 0 });
    // with the reaction of a press, or the ripple
    if (type == "RadioButton") {
        QTest::mousePress(root->window(), Qt::LeftButton, {}, centerOf(buttons.at(1)));
        stepped.step(0);
        stepped.step(50);
        QVERIFY(lookOf(buttons.at(1))->reactionItem()->isVisible());
        QTest::mouseRelease(root->window(), Qt::LeftButton, {}, centerOf(buttons.at(1)));
    }
    rest();
    QCOMPARE(chosen(), QList<int> { 0 });
    QCOMPARE(dots(), QList<int> { 0 });
    // the answer comes late
    stepped.step(500);
    model(1);
    if (QTest::currentTestFailed())
        return;
    // the next is refused, by a tap and by a key
    tap(buttons.at(2));
    buttons.at(2)->forceActiveFocus(Qt::TabFocusReason);
    QTest::keyClick(root->window(), Qt::Key_Space);
    QTest::keyClick(root->window(), Qt::Key_Return);
    QCOMPARE(root->property("asked").toInt(), 2);
    rest();
    QCOMPARE(chosen(), QList<int> { 1 });
    QCOMPARE(dots(), QList<int> { 1 });
    // a tap on the chosen one asks too and takes nothing away
    tap(buttons.at(1));
    QCOMPARE(root->property("asked").toInt(), 1);
    QCOMPARE(chosen(), QList<int> { 1 });
    // none, the same again, none, the first, the last
    for (const int value : { -1, 1, -1, 0, 2, 0, -1, 2 }) {
        model(value);
        if (QTest::currentTestFailed())
            return;
    }
    // a way that turns: one is chosen before the last choice has arrived
    root->setProperty("model", 0);
    stepped.step(0);
    stepped.step(60);
    QCOMPARE(chosen(), QList<int> { 0 });
    model(1);
    for (const auto &spy : toggles)
        QCOMPARE(spy->size(), 0);
}

void tst_RadioButton::aScrollChoosesNothing_data()
{
    addTypes();
}

void tst_RadioButton::aScrollChoosesNothing()
{
    QFETCH(QByteArray, type);
    SteppedScene stepped(scene("property int taps: 0\n"
                               "Flickable { objectName: \"view\"; width: 300; height: 200;"
                               " contentHeight: 1000\n" + type
                               + " { objectName: \"one\"; y: 100; onClicked: ++root.taps } }"));
    QVERIFY(stepped.isValid());
    QQuickItem *button = stepped.find(QStringLiteral("one"));
    QQuickWindow *window = button->window();
    QPoint at = centerOf(button);
    QTest::touchEvent(window, touchScreen()).press(0, at, window);
    QVERIFY(button->property("pressed").toBool());
    for (int i = 0; i < 30 && button->property("pressed").toBool(); ++i) {
        // a Flickable asks the time between the events
        QTest::qWait(10);
        at.ry() -= 3;
        QTest::touchEvent(window, touchScreen()).move(0, at, window);
    }
    QVERIFY(stepped.find(QStringLiteral("view"))->property("dragging").toBool());
    QTest::touchEvent(window, touchScreen()).release(0, at, window);
    QVERIFY(!button->property("checked").toBool());
    QCOMPARE(stepped.root()->property("taps").toInt(), 0);
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_RadioButton>(argc, argv);
}

#include "tst_radiobutton.moc"
