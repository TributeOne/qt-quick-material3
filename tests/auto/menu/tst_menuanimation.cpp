// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include "menu/menumotion.h"

#include <QtQuick/QQuickWindow>
#include <QtGui/QAccessible>

using Material3::MenuMotion;

// The style's Menu at moments of its opening and closing, on the test's own clock
// (ink/steppedscene.h): the surface, which is the menu's background, against what the
// reference measures of the original (tools/golden/reference/popup_menu/
// menu.open-0050.macos.light.json and its siblings, tools/golden/SCENES.md "popup_menu"),
// the opacities against the source's rules, and what a pointer does while the menu
// closes. Also here: entries inserted while the menu opens, which needs a window that is
// shown, and what assistive technology is told, which is asked in C++.
//
// The scene is the reference's: 240 x 240, an anchor in the place of the button at
// (16, 16), a menu of three entries opened over it. The scene's window is a QQuickView; a
// popup of the style opens in the overlay of any window of Qt Quick.
class tst_MenuAnimation : public QObject
{
    Q_OBJECT

private slots:
    void opensInTheWindowOfTheScene();
    void opening_data();
    void opening();
    void entriesFadeAsInTheSource_data();
    void entriesFadeAsInTheSource();
    void labelTakesTheThemeAtOnce();
    void labelColorChangesWithEnabledIn200Ms();
    void surfaceFadesAsOnePicture();
    void closing_data();
    void closing();
    void closingWhileOpening();
    void growsFromTheRight();
    void longMenuGrowsFromItsAnchor_data();
    void longMenuGrowsFromItsAnchor();
    void longMenuClosesTowardsItsAnchor();
    void hiddenEntriesAreNotCounted();
    void closingMenuLetsThePointerThrough_data();
    void closingMenuLetsThePointerThrough();
    void entriesInsertedWhileOpening_data();
    void entriesInsertedWhileOpening();
    void rolesForAssistiveTechnology();
    void popupMenuButtonForAssistiveTechnology();
};

static const QByteArray menuScene =
        "import QtQuick.Controls\n"
        "Item { id: root; width: 240; height: 240\n"
        "property int triggered: 0\n"
        "property int below: 0\n"
        "property bool hideSecond: false\n"
        "function openMenu() { menu.popup(anchor, 0, 0) }\n"
        "function openMenuAt(item) { menu.popup(anchor, 0, 0, item) }\n"
        "function closeMenu() { menu.close() }\n"
        "function insertFront() { menu.insertItem(0, entry.createObject(null, { text: \"New\" })) }\n"
        "Component { id: entry; MenuItem { } }\n"
        "MouseArea { anchors.fill: parent; onPressed: ++root.below }\n"
        "Item { id: anchor; objectName: \"anchor\"; x: 16; y: 16; width: 40; height: 40 }\n"
        "Menu { id: menu; objectName: \"menu\"\n"
        "property bool insertWhenShown: false\n"
        "onAboutToShow: if (insertWhenShown) root.insertFront(\"About to show\")\n"
        // the window of a QQuickView has no theme of its own to follow
        "Theme.brightness: Theme.Light; Theme.platform: Theme.MacOS\n"
        "MenuItem { objectName: \"item0\"; text: \"Item 1\"; onTriggered: ++root.triggered }\n"
        "MenuItem { objectName: \"item1\"; text: \"Item 2\"; onTriggered: ++root.triggered\n"
        "visible: !root.hideSecond; height: root.hideSecond ? 0 : implicitHeight }\n"
        "MenuItem { objectName: \"item2\"; text: \"Item 3\"; enabled: false }\n"
        "} }";

static QObject *menuOf(const SteppedScene &scene)
{
    return scene.find<QObject>(QStringLiteral("menu"));
}

static QQuickItem *backgroundOf(QObject *menu)
{
    return menu->property("background").value<QQuickItem *>();
}

// The rectangle of an item in the scene
static QRectF sceneRect(const QQuickItem *item)
{
    return item->mapRectToScene(QRectF(0, 0, item->width(), item->height()));
}

// Lets what a frame does happen now: the list of the entries lays itself out when a frame
// is prepared, and the menu's height follows from it
static void frame(SteppedScene &scene)
{
    scene.step(0);
    scene.grab();
    scene.step(0);
}

static void call(const SteppedScene &scene, const char *function)
{
    QVERIFY(QMetaObject::invokeMethod(scene.root(), function));
}

#define COMPARE_RECT(actual, left, top, wide, high) \
    do { \
        const QRectF box = (actual); \
        QCOMPARE(box.x(), qreal(left)); \
        QCOMPARE(box.y(), qreal(top)); \
        QCOMPARE(box.width(), qreal(wide)); \
        QCOMPARE(box.height(), qreal(high)); \
    } while (false)

void tst_MenuAnimation::opensInTheWindowOfTheScene()
{
    SteppedScene scene(menuScene);
    QVERIFY(scene.isValid());
    QObject *menu = menuOf(scene);
    QVERIFY(menu);
    QCOMPARE(menu->property("visible").toBool(), false);
    call(scene, "openMenu");
    scene.step(0);
    QCOMPARE(menu->property("visible").toBool(), true);
    QCOMPARE(menu->property("opened").toBool(), false);
    // nothing of it yet
    QCOMPARE(menu->property("opacity").toDouble(), 0.0);
    scene.step(MenuMotion::duration);
    QCOMPARE(menu->property("opened").toBool(), true);
    QQuickItem *background = backgroundOf(menu);
    QVERIFY(background);
    QCOMPARE(background->window(), scene.root()->window());
    COMPARE_RECT(sceneRect(background), 16, 16, 112, 160);
}

void tst_MenuAnimation::opening_data()
{
    QTest::addColumn<int>("milliseconds");
    QTest::addColumn<qreal>("width");
    QTest::addColumn<qreal>("height");
    QTest::addColumn<qreal>("opacity");
    QTest::addColumn<qreal>("entry0");
    QTest::addColumn<qreal>("entry1");
    QTest::addColumn<qreal>("entry2");

    // width and height: the part container of menu.open-0050, -0100, -0150 and -0250
    // (.macos.light.json; the same on ios and in dark), at 16, 16 in all of them. The
    // opacity of the surface is the one SCENES.md has; those of the entries follow from
    // popup_menu.dart:719-725 with unit = 1 / 4.5.
    QTest::newRow("50") << 50 << 84.0 << 40.0 << 0.5 << 0.0 << 0.0 << 0.0;
    QTest::newRow("100") << 100 << 112.0 << 80.0 << 1.0 << 1.0 / 3.0 << 0.0 << 0.0;
    QTest::newRow("150") << 150 << 112.0 << 120.0 << 1.0 << 5.0 / 6.0 << 1.0 / 6.0 << 0.0;
    QTest::newRow("250") << 250 << 112.0 << 160.0 << 1.0 << 1.0 << 1.0 << 0.5;
    QTest::newRow("300") << 300 << 112.0 << 160.0 << 1.0 << 1.0 << 1.0 << 1.0;
}

void tst_MenuAnimation::opening()
{
    QFETCH(int, milliseconds);
    QFETCH(qreal, width);
    QFETCH(qreal, height);
    QFETCH(qreal, opacity);
    QFETCH(qreal, entry0);
    QFETCH(qreal, entry1);
    QFETCH(qreal, entry2);

    SteppedScene scene(menuScene);
    QVERIFY(scene.isValid());
    QObject *menu = menuOf(scene);
    call(scene, "openMenu");
    scene.step(0);
    scene.step(milliseconds);

    COMPARE_RECT(sceneRect(backgroundOf(menu)), 16, 16, width, height);
    QCOMPARE(menu->property("opacity").toDouble(), opacity);
    QCOMPARE(scene.find(QStringLiteral("item0"))->opacity(), entry0);
    QCOMPARE(scene.find(QStringLiteral("item1"))->opacity(), entry1);
    QCOMPARE(scene.find(QStringLiteral("item2"))->opacity(), entry2);
    QCOMPARE(menu->property("opened").toBool(), milliseconds == MenuMotion::duration);
    // the entries are where they end up from the beginning
    COMPARE_RECT(sceneRect(scene.find(QStringLiteral("item0"))), 16, 24, 112, 48);
    COMPARE_RECT(sceneRect(scene.find(QStringLiteral("item2"))), 16, 120, 112, 48);
    // the menu has its full width from the beginning; its height is the surface's of the
    // moment, as the source lays the menu out at its size of the moment
    // (popup_menu.dart:809-813, 867-925), while the list keeps the full height
    QCOMPARE(menu->property("width").toDouble(), 112.0);
    QCOMPARE(menu->property("height").toDouble(), height);
    QCOMPARE(menu->property("implicitHeight").toDouble(), 160.0);
    QCOMPARE(menu->property("contentItem").value<QQuickItem *>()->height(), 160.0);
}

// The opacity the glyphs of each entry's label are drawn with: the product of the
// opacities of the label and of every item above it up to the window, so that nothing
// fades them twice
static qreal effectiveOpacity(const QQuickItem *item)
{
    qreal opacity = 1.0;
    for (; item; item = item->parentItem())
        opacity *= item->opacity();
    return opacity;
}

void tst_MenuAnimation::entriesFadeAsInTheSource_data()
{
    QTest::addColumn<int>("milliseconds");
    QTest::addColumn<qreal>("entry0");
    QTest::addColumn<qreal>("entry1");
    QTest::addColumn<qreal>("entry2");

    // On the route's time t = ms / 300 (linear, popup_menu.dart:998), with
    // unit = 1 / 4.5 (popup_menu.dart:719-721): entry i is
    // Interval((i + 1) * unit, (i + 2.5) * unit) of t (popup_menu.dart:722-725, 763), inside
    // the surface's Interval(0, 1/3) of t (popup_menu.dart:768, 795-797), which is 0.5 at
    // 50 ms and 1 from 100 ms. Their product is what the glyphs get.
    QTest::newRow("50") << 50 << 0.0 << 0.0 << 0.0;
    QTest::newRow("100") << 100 << 1.0 / 3.0 << 0.0 << 0.0;
    QTest::newRow("150") << 150 << 5.0 / 6.0 << 1.0 / 6.0 << 0.0;
    QTest::newRow("200") << 200 << 1.0 << 2.0 / 3.0 << 0.0;
    QTest::newRow("250") << 250 << 1.0 << 1.0 << 0.5;
    QTest::newRow("300") << 300 << 1.0 << 1.0 << 1.0;
}

void tst_MenuAnimation::entriesFadeAsInTheSource()
{
    QFETCH(int, milliseconds);
    QFETCH(qreal, entry0);
    QFETCH(qreal, entry1);
    QFETCH(qreal, entry2);

    SteppedScene scene(menuScene);
    QVERIFY(scene.isValid());
    call(scene, "openMenu");
    scene.step(0);
    scene.step(milliseconds);
    frame(scene);

    const qreal expected[] = { entry0, entry1, entry2 };
    for (int i = 0; i < 3; ++i) {
        const QQuickItem *entry = scene.find(QStringLiteral("item%1").arg(i));
        const QQuickItem *label = entry->property("labelItem").value<QQuickItem *>();
        QVERIFY(label);
        const qreal actual = effectiveOpacity(label);
        QVERIFY2(qAbs(actual - expected[i]) < 1e-9,
                 qPrintable(QStringLiteral("entry %1: %2, expected %3")
                                    .arg(i)
                                    .arg(actual, 0, 'f', 6)
                                    .arg(expected[i], 0, 'f', 6)));
    }
}

// A change of the theme reaches the label of an entry at once. The entries of a menu have
// the theme of the menu's parent item before the menu opens too (docs/decisions/0017);
// the test changes the menu's own theme just before opening it. The source's entry is
// built with its theme, so the color of its text never runs from one theme to the other:
// the label has the theme's color from the first frame. Seen in the comparison of
// menu.open-0150 light, where the texts were fainter than the opacities say while their
// color still ran.
void tst_MenuAnimation::labelTakesTheThemeAtOnce()
{
    SteppedScene scene("import QtQuick.Controls\n"
                       "Item { id: root; width: 240; height: 240\n"
                       "function openLight() { menu.Theme.brightness = Theme.Light; menu.popup(anchor, 0, 0) }\n"
                       "Item { id: anchor; x: 16; y: 16; width: 40; height: 40 }\n"
                       "Menu { id: menu; objectName: \"menu\"\n"
                       "Theme.brightness: Theme.Dark; Theme.platform: Theme.MacOS\n"
                       "MenuItem { objectName: \"item0\"; text: \"Item 1\" }\n"
                       "MenuItem { objectName: \"item1\"; text: \"Item 2\"; enabled: false }\n"
                       "} }");
    QVERIFY(scene.isValid());
    // the labels are made at the first opening, here in the dark theme
    QObject *menu = scene.find<QObject>(QStringLiteral("menu"));
    QVERIFY(menu);
    QMetaObject::invokeMethod(menu, "open");
    scene.step(0);
    scene.step(MenuMotion::duration);
    QMetaObject::invokeMethod(menu, "close");
    scene.step(0);
    scene.step(400);
    const QQuickItem *label0 =
            scene.find(QStringLiteral("item0"))->property("labelItem").value<QQuickItem *>();
    const QQuickItem *label1 =
            scene.find(QStringLiteral("item1"))->property("labelItem").value<QQuickItem *>();
    QVERIFY(label0 && label1);
    // onSurface of the dark baseline scheme
    QCOMPARE(label0->property("color").value<QColor>(), QColor(0xe6, 0xe0, 0xe9));

    call(scene, "openLight");
    scene.step(0);
    scene.step(16);
    // onSurface of the light baseline scheme, and at 0.38 for the disabled entry
    // (popup_menu_defaults_m3.g.dart:23-26)
    QCOMPARE(label0->property("color").value<QColor>(), QColor(0x1d, 0x1b, 0x20));
    const QColor disabled = label1->property("color").value<QColor>();
    QCOMPARE(disabled.rgb() & 0xffffff, QColor(0x1d, 0x1b, 0x20).rgb() & 0xffffff);
    QVERIFY2(qAbs(disabled.alphaF() - 0.38) < 0.003, qPrintable(QString::number(disabled.alphaF())));
}

// A change of enabled runs the color over kThemeChangeDuration, linearly
// (AnimatedDefaultTextStyle, popup_menu.dart:441-443; constants.dart:39)
void tst_MenuAnimation::labelColorChangesWithEnabledIn200Ms()
{
    SteppedScene scene(menuScene);
    QVERIFY(scene.isValid());
    call(scene, "openMenu");
    scene.step(0);
    scene.step(MenuMotion::duration);
    QQuickItem *entry = scene.find(QStringLiteral("item0"));
    const QQuickItem *label = entry->property("labelItem").value<QQuickItem *>();
    QCOMPARE(label->property("color").value<QColor>().alphaF(), 1.0);
    entry->setEnabled(false);
    scene.step(0);
    scene.step(100);
    QVERIFY2(qAbs(label->property("color").value<QColor>().alphaF() - 0.69) < 0.003,
             qPrintable(QString::number(label->property("color").value<QColor>().alphaF())));
    scene.step(100);
    QVERIFY2(qAbs(label->property("color").value<QColor>().alphaF() - 0.38) < 0.003,
             qPrintable(QString::number(label->property("color").value<QColor>().alphaF())));
    QCOMPARE(label->property("color").value<QColor>().rgb() & 0xffffff,
             QColor(0x1d, 0x1b, 0x20).rgb() & 0xffffff);
}

// At 50 ms the surface is half there: its pixels are the half-way mix of its color,
// #f3edf7, and the white below it, as in menu.open-0050.macos.light.png. The shadow, which
// is also drawn under the surface, must not show through it.
void tst_MenuAnimation::surfaceFadesAsOnePicture()
{
    SteppedScene scene(menuScene);
    QVERIFY(scene.isValid());
    call(scene, "openMenu");
    scene.step(0);
    scene.step(50);
    const QImage image = scene.grab();
    // in the middle and close to each edge: the picture of the surface is not squeezed
    // (a layer whose sourceRect is larger than its item is drawn into the item's bounds)
    const QPointF points[] = { { 16 + 42, 16 + 20 }, { 16 + 1.5, 16 + 20 },
                               { 16 + 82.5, 16 + 20 }, { 16 + 42, 16 + 1.5 },
                               { 16 + 42, 16 + 38.5 } };
    for (const QPointF &point : points) {
        const QColor inside = SteppedScene::colorAt(image, point.x(), point.y());
        const QString what = QStringLiteral("%1 at %2, %3")
                                     .arg(inside.name())
                                     .arg(point.x())
                                     .arg(point.y());
        QVERIFY2(qAbs(inside.red() - (0xf3 + 255) / 2.0) <= 1.0, qPrintable(what));
        QVERIFY2(qAbs(inside.green() - (0xed + 255) / 2.0) <= 1.0, qPrintable(what));
        QVERIFY2(qAbs(inside.blue() - (0xf7 + 255) / 2.0) <= 1.0, qPrintable(what));
    }
    // the surface ends at 84 x 40: beyond it there is its shadow at most, no surface
    const QColor farRight = SteppedScene::colorAt(image, 16 + 105, 16 + 20);
    QCOMPARE(farRight, QColor(Qt::white));
    const QColor farBelow = SteppedScene::colorAt(image, 16 + 42, 16 + 100);
    QCOMPARE(farBelow, QColor(Qt::white));
    // the shadow below the surface's lower edge darkens the white a little; a shader
    // draws it, so tst_menushadow.cpp checks that in a real window
}

void tst_MenuAnimation::closing_data()
{
    QTest::addColumn<int>("milliseconds"); // since close()
    QTest::addColumn<qreal>("width");
    QTest::addColumn<qreal>("height");
    QTest::addColumn<qreal>("opacity");
    QTest::addColumn<qreal>("entry2");

    // 100 ms of nothing, then the opening backwards in 200 ms (popup_menu.dart:999-1000):
    // the moment m shows the opening at 300 - (m - 100) * 1.5 ms. No reference captures
    // the closing; the numbers are the rule's.
    QTest::newRow("0") << 0 << 112.0 << 160.0 << 1.0 << 1.0;
    QTest::newRow("60") << 60 << 112.0 << 160.0 << 1.0 << 1.0;
    QTest::newRow("100") << 100 << 112.0 << 160.0 << 1.0 << 1.0;
    QTest::newRow("150") << 150 << 112.0 << 160.0 << 1.0 << 0.25;
    QTest::newRow("200") << 200 << 112.0 << 120.0 << 1.0 << 0.0;
    QTest::newRow("250") << 250 << 112.0 << 60.0 << 0.75 << 0.0;
    QTest::newRow("280") << 280 << 50.4 << 24.0 << 0.3 << 0.0;
}

void tst_MenuAnimation::closing()
{
    QFETCH(int, milliseconds);
    QFETCH(qreal, width);
    QFETCH(qreal, height);
    QFETCH(qreal, opacity);
    QFETCH(qreal, entry2);

    SteppedScene scene(menuScene);
    QVERIFY(scene.isValid());
    QObject *menu = menuOf(scene);
    call(scene, "openMenu");
    scene.step(0);
    scene.step(MenuMotion::duration);
    QCOMPARE(menu->property("opened").toBool(), true);

    call(scene, "closeMenu");
    scene.step(0);
    scene.step(milliseconds);
    QCOMPARE(menu->property("visible").toBool(), true);
    COMPARE_RECT(sceneRect(backgroundOf(menu)), 16, 16, width, height);
    QCOMPARE(menu->property("opacity").toDouble(), opacity);
    QCOMPARE(scene.find(QStringLiteral("item2"))->opacity(), entry2);

    // gone after 300 ms in all
    scene.step(MenuMotion::duration - milliseconds);
    QCOMPARE(menu->property("visible").toBool(), false);
}

// Closed 150 ms into the opening: the progress is at 0.5 and runs back in 150 ms
// (flutter 3.47.9: animation/animation_controller.dart:661-666). The source's
// CurvedAnimation keeps the direction it began with until the animation ends (flutter
// 3.47.9: animation/animations.dart:429-435), so the curve of the opening, linear, goes on
// (popup_menu.dart:996-1001): the menu shrinks back from where it is, without the pause
// and without a jump. The expected numbers are the source's rules for three entries
// (popup_menu.dart:719-725, 768-770), with the time equal to the progress.
void tst_MenuAnimation::closingWhileOpening()
{
    // popup_menu.dart:719-725, 768-770 for three entries; Interval with Curves.linear
    const auto interval = [](qreal t, qreal begin, qreal end) {
        return qBound(0.0, (t - begin) / (end - begin), 1.0);
    };
    const qreal unit = 1.0 / (3 + 1.5);
    const auto near = [](qreal actual, qreal expected) {
        return qAbs(actual - expected) < 1e-9;
    };

    SteppedScene scene(menuScene);
    QVERIFY(scene.isValid());
    QObject *menu = menuOf(scene);
    call(scene, "openMenu");
    scene.step(0);
    scene.step(150);
    COMPARE_RECT(sceneRect(backgroundOf(menu)), 16, 16, 112, 120);

    call(scene, "closeMenu");
    scene.step(0);
    QCOMPARE(menu->property("openProgress").toDouble(), 0.5);

    // Every 15 ms of the 150: the surface and the entries are where the opening was at
    // the same progress
    for (int milliseconds = 0; milliseconds < 150; milliseconds += 15) {
        if (milliseconds > 0)
            scene.step(15);
        const qreal time = 0.5 - milliseconds / 300.0;
        const QString what = QStringLiteral("%1 ms after close()").arg(milliseconds);
        QVERIFY2(menu->property("visible").toBool(), qPrintable(what));
        QVERIFY2(near(menu->property("openProgress").toDouble(), time), qPrintable(what));
        const QRectF surface = sceneRect(backgroundOf(menu));
        QVERIFY2(near(surface.x(), 16) && near(surface.y(), 16), qPrintable(what));
        QVERIFY2(near(surface.width(), 112 * interval(time, 0, unit)),
                 qPrintable(QStringLiteral("%1: width %2").arg(what).arg(surface.width())));
        QVERIFY2(near(surface.height(), 160 * interval(time, 0, unit * 3)),
                 qPrintable(QStringLiteral("%1: height %2").arg(what).arg(surface.height())));
        QVERIFY2(near(menu->property("opacity").toDouble(), interval(time, 0, 1.0 / 3)),
                 qPrintable(what));
        for (int i = 0; i < 3; ++i) {
            const qreal opacity = scene.find(QStringLiteral("item%1").arg(i))->opacity();
            const qreal expected = interval(time, (i + 1) * unit, (i + 2.5) * unit);
            QVERIFY2(near(opacity, expected),
                     qPrintable(QStringLiteral("%1: entry %2 opacity %3, expected %4")
                                        .arg(what)
                                        .arg(i)
                                        .arg(opacity)
                                        .arg(expected)));
        }
    }

    scene.step(15);
    QCOMPARE(menu->property("visible").toBool(), false);
}

// The upper right corner stays where it is (popup_menu.dart:875-877, 809-813)
void tst_MenuAnimation::growsFromTheRight()
{
    SteppedScene scene(menuScene);
    QVERIFY(scene.isValid());
    QObject *menu = menuOf(scene);
    QVERIFY(menu->setProperty("growsFromRight", true));
    call(scene, "openMenu");
    scene.step(0);
    scene.step(50);
    COMPARE_RECT(sceneRect(backgroundOf(menu)), 16 + 112 - 84, 16, 84, 40);
    scene.step(50);
    COMPARE_RECT(sceneRect(backgroundOf(menu)), 16, 16, 112, 80);
}

// A menu higher than the room below the place it is opened at. The source lays the menu
// out at its size of the moment in every frame (Align with heightFactor,
// popup_menu.dart:809-813, inside a CustomSingleChildLayout, flutter 3.47.9:
// rendering/shifted_box.dart:1513-1524) and moves it up only as far as that size needs
// to stay 8 above the bottom of the window (popup_menu.dart:867-925). So the menu
// begins at the place it was opened at, grows downwards, and is pushed up once its
// growing height no longer fits below.
//
// The scene: a window of 240 x 400, an anchor of 40 x 40 at (16, 200), and the menu opened
// at the anchor's bottom, (16, 240). Six entries make a menu of 6 * 48 + 16 = 304; twelve
// make one of 592, which is as high as fits, 400 - 16 = 384, and scrolls
// (popup_menu.dart:859-864). With n entries the height grows over [0, n / (n + 1.5)] of
// the time (popup_menu.dart:719-721, 770).
static const QByteArray longMenuScene =
        "import QtQuick.Controls\n"
        "Item { id: root; width: 240; height: 400\n"
        "property int entries: 6\n"
        "function openMenu() { menu.popup(anchor, 0, 40) }\n"
        "function closeMenu() { menu.close() }\n"
        "Item { id: anchor; x: 16; y: 200; width: 40; height: 40 }\n"
        "Menu { id: menu; objectName: \"menu\"\n"
        "Theme.brightness: Theme.Light; Theme.platform: Theme.MacOS\n"
        "Repeater { model: root.entries\n"
        "MenuItem { required property int index\n"
        "text: \"Entry \" + (index + 1) } }\n"
        "} }";

// Where the source has the surface at a time of the opening: its height the share
// heightFactor of the full height, its top where the menu was opened unless that height
// reaches lower than 8 above the bottom of the window of 400 (popup_menu.dart:920-922)
static qreal sourceTop(qreal height)
{
    return qMin(240.0, 400.0 - 8.0 - height);
}

void tst_MenuAnimation::longMenuGrowsFromItsAnchor_data()
{
    QTest::addColumn<int>("entries");
    QTest::addColumn<int>("milliseconds");
    QTest::addColumn<qreal>("height");

    // six entries: unit = 1 / 7.5, the height grows over [0, 0.8]; the menu is pushed up
    // from 240 once it is higher than 392 - 240 = 152
    QTest::newRow("6, 50") << 6 << 50 << 304 * (50.0 / 300) / 0.8;
    QTest::newRow("6, 100") << 6 << 100 << 304 * (100.0 / 300) / 0.8;
    QTest::newRow("6, 150") << 6 << 150 << 304 * (150.0 / 300) / 0.8;
    QTest::newRow("6, 200") << 6 << 200 << 304 * (200.0 / 300) / 0.8;
    QTest::newRow("6, 300") << 6 << 300 << 304.0;
    // twelve entries: unit = 1 / 13.5, the height grows over [0, 12 / 13.5] to 384
    QTest::newRow("12, 100") << 12 << 100 << 384 * (100.0 / 300) / (12 / 13.5);
    QTest::newRow("12, 150") << 12 << 150 << 384 * (150.0 / 300) / (12 / 13.5);
    QTest::newRow("12, 250") << 12 << 250 << 384 * (250.0 / 300) / (12 / 13.5);
    QTest::newRow("12, 300") << 12 << 300 << 384.0;
}

void tst_MenuAnimation::longMenuGrowsFromItsAnchor()
{
    QFETCH(int, entries);
    QFETCH(int, milliseconds);
    QFETCH(qreal, height);

    SteppedScene scene(longMenuScene);
    QVERIFY(scene.isValid());
    QVERIFY(scene.root()->setProperty("entries", entries));
    QObject *menu = menuOf(scene);
    call(scene, "openMenu");
    scene.step(0);
    frame(scene);
    scene.step(milliseconds);
    frame(scene);

    const qreal top = sourceTop(height);
    COMPARE_RECT(sceneRect(backgroundOf(menu)), 16, top, 112, height);
    // the entries move with the top of the surface (Align with topEnd,
    // popup_menu.dart:809-813), the first one 8 below it (popup_menu_defaults_m3.g.dart:46)
    QQuickItem *first = nullptr;
    QVERIFY(QMetaObject::invokeMethod(menu, "itemAt", Q_RETURN_ARG(QQuickItem *, first),
                                      Q_ARG(int, 0)));
    QVERIFY(first);
    QCOMPARE(sceneRect(first).y(), top + 8);
    // and the list keeps the full height: the source lays its child out at the full size
    // and only the Align is smaller (flutter 3.47.9: rendering/shifted_box.dart:478-489)
    const QQuickItem *list = menu->property("contentItem").value<QQuickItem *>();
    // (the padding of 8 above and below the entries is in the list, Menu.qml)
    QCOMPARE(list->height(), qMin(entries * 48.0 + 16.0, 384.0));
    // the menu itself is the surface of the moment: a press below it is beside the menu,
    // as the source's Align is hit only within its size (flutter 3.47.9:
    // rendering/box.dart:2916, 2952-2958)
    QCOMPARE(menu->property("height").toDouble(), height);
}

// The closing runs the opening backwards (popup_menu.dart:999-1000): the menu shrinks
// and goes back down to where it was opened. Six entries, closed when open: at m ms after
// close(), from 100 ms on, the opening is at 300 - (m - 100) * 1.5 ms.
void tst_MenuAnimation::longMenuClosesTowardsItsAnchor()
{
    SteppedScene scene(longMenuScene);
    QVERIFY(scene.isValid());
    QObject *menu = menuOf(scene);
    call(scene, "openMenu");
    scene.step(0);
    frame(scene);
    scene.step(MenuMotion::duration);
    frame(scene);
    COMPARE_RECT(sceneRect(backgroundOf(menu)), 16, 400 - 8 - 304, 112, 304);

    call(scene, "closeMenu");
    scene.step(0);
    scene.step(200); // the opening at 150 ms
    frame(scene);
    qreal height = 304 * (150.0 / 300) / 0.8;
    COMPARE_RECT(sceneRect(backgroundOf(menu)), 16, sourceTop(height), 112, height);
    scene.step(50); // at 75 ms
    frame(scene);
    height = 304 * (75.0 / 300) / 0.8;
    COMPARE_RECT(sceneRect(backgroundOf(menu)), 16, 240, 112, height);
}

// With the second entry hidden the menu has two entries: unit = 1 / 3.5, 112 x 112
void tst_MenuAnimation::hiddenEntriesAreNotCounted()
{
    SteppedScene scene(menuScene);
    QVERIFY(scene.isValid());
    QObject *menu = menuOf(scene);
    QVERIFY(scene.root()->setProperty("hideSecond", true));
    call(scene, "openMenu");
    scene.step(0);
    frame(scene);
    QCOMPARE(menu->property("implicitHeight").toDouble(), 112.0);
    // 60 ms are 0.2 of the time: 0.7 of the width, 0.35 of the height
    scene.step(60);
    COMPARE_RECT(sceneRect(backgroundOf(menu)), 16, 16, 112 * 0.7, 112 * 0.35);
    // the third entry is the second one of two: over [2 / 3.5, 1], half there at 235.7 ms
    scene.step(120);
    QCOMPARE(scene.find(QStringLiteral("item0"))->opacity(),
             MenuMotion::entryOpacity(0.6, 0, 2));
    QCOMPARE(scene.find(QStringLiteral("item2"))->opacity(),
             MenuMotion::entryOpacity(0.6, 1, 2));
    QVERIFY(scene.find(QStringLiteral("item2"))->opacity() > 0.0);
    scene.step(120);
    COMPARE_RECT(sceneRect(backgroundOf(menu)), 16, 16, 112, 112);
}

void tst_MenuAnimation::closingMenuLetsThePointerThrough_data()
{
    QTest::addColumn<bool>("touch");
    QTest::addColumn<bool>("byEntry"); // closed by triggering an entry, else by close()
    QTest::newRow("mouse, close()") << false << false;
    QTest::newRow("touch, close()") << true << false;
    QTest::newRow("mouse, entry") << false << true;
    QTest::newRow("touch, entry") << true << true;
}

// While the menu closes it takes no pointer: the source's route ignores pointers on its
// barrier and on its content while it runs backwards (flutter: widgets/routes.dart:
// 1223-1225, 2281-2284, read at 3.41.7). A click beside the menu and a click on its
// entries reach what is below, the entries are neither triggered nor pressed nor
// hovered, and they keep their colors while they fade. Opened again while it closes, the
// menu takes the pointer again.
void tst_MenuAnimation::closingMenuLetsThePointerThrough()
{
    QFETCH(bool, touch);
    QFETCH(bool, byEntry);
    static QPointingDevice *touchScreen = QTest::createTouchDevice();

    SteppedScene scene(menuScene);
    QVERIFY(scene.isValid());
    QObject *menu = menuOf(scene);
    QQuickWindow *window = scene.root()->window();
    const auto click = [&](QPoint point) {
        if (touch) {
            QTest::touchEvent(window, touchScreen).press(0, point);
            QTest::touchEvent(window, touchScreen).release(0, point);
        } else {
            QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier, point);
        }
    };
    const auto below = [&] { return scene.root()->property("below").toInt(); };
    const auto triggered = [&] { return scene.root()->property("triggered").toInt(); };
    const QPoint onFirst(16 + 56, 24 + 24);
    const QPoint onSecond(16 + 56, 24 + 48 + 24);
    QQuickItem *first = scene.find(QStringLiteral("item0"));
    QQuickItem *second = scene.find(QStringLiteral("item1"));

    call(scene, "openMenu");
    scene.step(0);
    scene.step(MenuMotion::duration);
    QCOMPARE(menu->property("opened").toBool(), true);
    if (byEntry) {
        click(onFirst);
        SKIP_IF_ACTIVATION_LOST(scene);
        QCOMPARE(triggered(), 1);
    } else {
        call(scene, "closeMenu");
    }
    QCOMPARE(below(), 0);
    scene.step(0);
    scene.step(50);
    QCOMPARE(menu->property("visible").toBool(), true);
    QCOMPARE(menu->property("opened").toBool(), false);
    QCOMPARE(second->opacity(), 1.0);

    // on an entry: what is below gets the press
    click(onSecond);
    SKIP_IF_ACTIVATION_LOST(scene);
    scene.step(0);
    QCOMPARE(below(), 1);
    QCOMPARE(triggered(), byEntry ? 1 : 0);
    QCOMPARE(second->property("down").toBool(), false);
    QCOMPARE(second->isEnabled(), true);
    // beside the menu as well
    click(QPoint(200, 200));
    SKIP_IF_ACTIVATION_LOST(scene);
    scene.step(0);
    QCOMPARE(below(), 2);
    // a mouse on an entry does not hover it
    QTest::mouseMove(window, onSecond - QPoint(0, 1));
    QTest::mouseMove(window, onSecond);
    scene.step(0);
    QCOMPARE(second->property("hovered").toBool(), false);
    QCOMPARE(first->property("hovered").toBool(), false);

    // the closing goes on as if nothing had happened
    QCOMPARE(menu->property("visible").toBool(), true);
    scene.step(250);
    QCOMPARE(menu->property("visible").toBool(), false);
    QCOMPARE(triggered(), byEntry ? 1 : 0);
    click(QPoint(200, 200));
    SKIP_IF_ACTIVATION_LOST(scene);
    QCOMPARE(below(), 3);

    // Opened again while it closes, the menu goes on closing: the template does not
    // run the opening while the closing runs (Qt 6.11.3, found by this test). Opened
    // after that, it takes the pointer again: a click beside it closes it and reaches
    // nothing, an entry is triggered.
    call(scene, "openMenu");
    scene.step(0);
    scene.step(MenuMotion::duration);
    call(scene, "closeMenu");
    scene.step(0);
    scene.step(50);
    call(scene, "openMenu");
    scene.step(0);
    QCOMPARE(menu->property("opened").toBool(), false);
    scene.step(MenuMotion::duration);
    QCOMPARE(menu->property("visible").toBool(), false);
    call(scene, "openMenu");
    scene.step(0);
    scene.step(MenuMotion::duration);
    QCOMPARE(menu->property("opened").toBool(), true);
    QCOMPARE(menu->property("modal").toBool(), true);
    click(QPoint(200, 200));
    SKIP_IF_ACTIVATION_LOST(scene);
    QCOMPARE(below(), 3);
    QCOMPARE(menu->property("opened").toBool(), false);
    scene.step(0);
    scene.step(MenuMotion::duration);
    QCOMPARE(menu->property("visible").toBool(), false);
    call(scene, "openMenu");
    scene.step(0);
    scene.step(MenuMotion::duration);
    click(onFirst);
    SKIP_IF_ACTIVATION_LOST(scene);
    QCOMPARE(triggered(), byEntry ? 2 : 1);
    QCOMPARE(below(), 3);
}

void tst_MenuAnimation::entriesInsertedWhileOpening_data()
{
    QTest::addColumn<bool>("currentByItem"); // popup(parent, x, y, item), else by hover

    QTest::newRow("current through popup()") << true;
    QTest::newRow("current through hover") << false;
}

// Entries inserted in front of the others while the menu opens, with an entry that is
// the current one: in Qt's styles, whose list follows the menu's currentIndex by a
// binding, this ended in a binding loop in a shown window. The list of this style has no
// current item of its own.
void tst_MenuAnimation::entriesInsertedWhileOpening()
{
    QFETCH(bool, currentByItem);
    // any warning fails, a "Binding loop" above all
    QTest::failOnWarning();

    SteppedScene scene(menuScene);
    QVERIFY(scene.isValid());
    QObject *menu = menuOf(scene);
    QQuickWindow *window = scene.root()->window();
    QQuickItem *second = scene.find(QStringLiteral("item1"));
    QVERIFY(menu->setProperty("insertWhenShown", true));

    // where "Item 2" will be when two entries have been put in front of it
    const QPoint onSecond(16 + 56, 8 + 8 + 3 * 48 + 24);
    if (currentByItem) {
        QVERIFY(QMetaObject::invokeMethod(scene.root(), "openMenuAt",
                                          Q_ARG(QVariant, QVariant::fromValue(second))));
    } else {
        call(scene, "openMenu");
    }
    frame(scene);
    QCOMPARE(menu->property("count").toInt(), 4);
    if (!currentByItem) {
        // Whether Qt hovers what comes to lie under a pointer that rests depends on when
        // it looks again, which is not the test's clock: the pointer moves onto the entry
        QTest::mouseMove(window, sceneRect(second).center().toPoint());
        scene.step(0);
    }
    // The template keeps the entry as the current one (highlighted); its index is the
    // one the entry had before aboutToShow, which is the template's doing
    QCOMPARE(second->property("highlighted").toBool(), true);

    // one frame later, again
    scene.step(16);
    QVERIFY(QMetaObject::invokeMethod(scene.root(), "insertFront"));
    frame(scene);
    scene.step(16);
    QCOMPARE(menu->property("count").toInt(), 5);
    QCOMPARE(second->property("highlighted").toBool(), true);

    scene.step(MenuMotion::duration);
    frame(scene);
    QCOMPARE(menu->property("opened").toBool(), true);
    // five entries: 8 + 5 * 48 + 8 = 256 do not fit into 240, so 8 from both edges
    COMPARE_RECT(sceneRect(backgroundOf(menu)), 16, 8, 112, 224);
    QCOMPARE(sceneRect(second).y(), 8.0 + 8.0 + 3 * 48.0);
    QCOMPARE(second->opacity(), 1.0);
    const QQuickItem *list = menu->property("contentItem").value<QQuickItem *>();
    QCOMPARE(list->property("currentIndex").toInt(), -1);

    // The template's currentIndex does not follow entries inserted in front: it is still
    // the index the entry had when it became the current one, 1 before aboutToShow or 2
    // after it, while the entry itself stays highlighted (Qt 6.11.3, found by this test)
    QCOMPARE(menu->property("currentIndex").toInt(), currentByItem ? 1 : 2);
    // the pointer that comes onto it from the entry above makes it the current one
    QTest::mouseMove(window, onSecond - QPoint(0, 48));
    scene.step(0);
    QTest::mouseMove(window, onSecond);
    scene.step(0);
    QCOMPARE(menu->property("currentIndex").toInt(), 3);
    QCOMPARE(second->property("highlighted").toBool(), true);

    // and once more while it is open, and while it closes
    QVERIFY(QMetaObject::invokeMethod(scene.root(), "insertFront"));
    frame(scene);
    QCOMPARE(menu->property("count").toInt(), 6);
    QCOMPARE(second->property("highlighted").toBool(), true);
    QCOMPARE(list->property("currentIndex").toInt(), -1);
    call(scene, "closeMenu");
    scene.step(50);
    QVERIFY(QMetaObject::invokeMethod(scene.root(), "insertFront"));
    frame(scene);
    scene.step(MenuMotion::duration);
    QCOMPARE(menu->property("visible").toBool(), false);
}

// The roles and names come from the templates, which set them once assistive technology
// is in use; the style adds none and no texts of its own.
void tst_MenuAnimation::rolesForAssistiveTechnology()
{
    QAccessible::setActive(true);
    SteppedScene scene("import QtQuick.Controls\n"
                       "Item { width: 240; height: 240\n"
                       "function openMenu() { menu.popup(anchor, 0, 0) }\n"
                       "Item { id: anchor; x: 16; y: 16; width: 40; height: 40 }\n"
                       "Menu { id: menu; objectName: \"menu\"; title: \"Sorting\"\n"
                       "MenuItem { objectName: \"item\"; text: \"Item 1\" }\n"
                       "MenuSeparator { objectName: \"separator\" }\n"
                       "MenuItem { objectName: \"disabled\"; text: \"Item 2\"; enabled: false }\n"
                       "} }");
    QVERIFY(scene.isValid());
    QObject *menu = menuOf(scene);
    call(scene, "openMenu");
    scene.step(0);
    scene.step(MenuMotion::duration);

    QQuickItem *item = scene.find(QStringLiteral("item"));
    QAccessibleInterface *itemInterface = QAccessible::queryAccessibleInterface(item);
    QVERIFY(itemInterface);
    QCOMPARE(itemInterface->role(), QAccessible::MenuItem);
    QCOMPARE(itemInterface->text(QAccessible::Name), QStringLiteral("Item 1"));
    QVERIFY(!itemInterface->state().disabled);
    // the text is the entry's name and is not read a second time
    const QQuickItem *label = item->property("labelItem").value<QQuickItem *>();
    QVERIFY(label);
    QCOMPARE(itemInterface->childCount(), 0);

    QAccessibleInterface *disabled =
            QAccessible::queryAccessibleInterface(scene.find(QStringLiteral("disabled")));
    QVERIFY(disabled);
    QCOMPARE(disabled->role(), QAccessible::MenuItem);
    QVERIFY(disabled->state().disabled);

    QAccessibleInterface *separator =
            QAccessible::queryAccessibleInterface(scene.find(QStringLiteral("separator")));
    QVERIFY(separator);
    QCOMPARE(separator->role(), QAccessible::Separator);

    // the menu is its popup item, above the list of the entries
    QQuickItem *popupItem = menu->property("contentItem").value<QQuickItem *>()->parentItem();
    QAccessibleInterface *menuInterface = QAccessible::queryAccessibleInterface(popupItem);
    QVERIFY(menuInterface);
    QCOMPARE(menuInterface->role(), QAccessible::PopupMenu);
    // The template gives it no name, not from its title either. The source names its
    // menu "Popup menu" off the Apple platforms (popup_menu.dart:1207-1216); the library
    // has no texts of its own yet.
    QCOMPARE(menuInterface->text(QAccessible::Name), QString());
}

// The PopupMenuButton is a button for assistive technology, the template's role. Its name
// is its tooltip, "Show menu" by default (popup_menu.dart:1832;
// material_localizations.dart:1110); the app's tooltip, Accessible.name or text replaces
// it, and beside a text the tooltip is the description.
void tst_MenuAnimation::popupMenuButtonForAssistiveTechnology()
{
    QAccessible::setActive(true);
    SteppedScene scene("import QtQuick.Controls\n"
                       "Item { width: 240; height: 240\n"
                       "PopupMenuButton { objectName: \"plain\"; x: 16; y: 16\n"
                       "MenuItem { text: \"Item 1\" } }\n"
                       "PopupMenuButton { objectName: \"named\"; x: 16; y: 80\n"
                       "Accessible.name: \"More\"\n"
                       "MenuItem { text: \"Item 1\" } }\n"
                       "PopupMenuButton { objectName: \"text\"; x: 16; y: 140; text: \"Options\"\n"
                       "MenuItem { text: \"Item 1\" } }\n"
                       "}");
    QVERIFY(scene.isValid());
    scene.step(0);

    QAccessibleInterface *plain =
            QAccessible::queryAccessibleInterface(scene.find(QStringLiteral("plain")));
    QVERIFY(plain);
    QCOMPARE(plain->role(), QAccessible::Button);
    QCOMPARE(plain->text(QAccessible::Name), QStringLiteral("Show menu"));
    QVERIFY(plain->state().focusable);
    // the icon is no element beside the button, and the closed menu and the hidden
    // tooltip are none either
    QCOMPARE(plain->childCount(), 0);

    QAccessibleInterface *named =
            QAccessible::queryAccessibleInterface(scene.find(QStringLiteral("named")));
    QVERIFY(named);
    QCOMPARE(named->role(), QAccessible::Button);
    QCOMPARE(named->text(QAccessible::Name), QStringLiteral("More"));

    QAccessibleInterface *text =
            QAccessible::queryAccessibleInterface(scene.find(QStringLiteral("text")));
    QVERIFY(text);
    QCOMPARE(text->role(), QAccessible::Button);
    QCOMPARE(text->text(QAccessible::Name), QStringLiteral("Options"));
    QCOMPARE(text->text(QAccessible::Description), QStringLiteral("Show menu"));
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_MenuAnimation>(argc, argv);
}

#include "tst_menuanimation.moc"
