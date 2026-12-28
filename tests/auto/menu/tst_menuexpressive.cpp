// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include "theme/theme.h"

#include <QtGui/QAccessible>
#include <QtGui/QColor>
#include <QtQml/qqml.h>
#include <QtCore/QRegularExpression>
#include <QtTest/QSignalSpy>

#include <array>
#include <cmath>

using Material3::Theme;

// The look of a Menu with Material 3 Expressive at rest, against the numbers of its origin,
// Compose Material 3 1.5.0 (M is Menu.kt, D MenuDefaults.kt, both below
// commonMain/androidx/compose/material3/, and the tokens those read in tokens/): sizes and
// places, the shapes by place, the colors of both sets, what a selected and a disabled entry
// look like, the layout from right to left, the keys and what assistive technology is told.
// What moves is in tst_menuspring.cpp and tst_menuselection.cpp, how the entries of groups get
// into the menu in tst_menugroup.cpp.
class tst_MenuExpressive : public QObject
{
    Q_OBJECT

private slots:
    void init();
    void sizesOfOneGroup();
    void widths_data();
    void widths();
    void widthBeforeItOpens();
    void groupsAndTheirRoom();
    void hiddenGroupsAndEntries();
    void shapesOfTheEntries_data();
    void shapesOfTheEntries();
    void shapesOfTheGroups_data();
    void shapesOfTheGroups();
    void colors_data();
    void colors();
    void contentOfAnEntry();
    void rightToLeft();
    void selectedIconAlone();
    void separator();
    void scrolls();
    void ownLookStays();
    void levelChangesWhileOpen();
    void materialThreeWithGroups();
    void materialThreeMakesNothing();
    void keysAcrossGroups();
    void assistiveTechnology();
    void overflowOfAButtonGroup();
};

static const QByteArray level = "Theme.styleVariant: Theme.Material3Expressive; ";

struct Menu
{
    explicit Menu(const SteppedScene &scene) : scene(scene)
    {
        popup = scene.find<QObject>(QStringLiteral("menu"));
    }
    void open() const
    {
        QMetaObject::invokeMethod(popup, "open");
        settle();
    }
    void settle() const
    {
        const_cast<SteppedScene &>(scene).step(0);
        const_cast<SteppedScene &>(scene).step(1500);
        const_cast<SteppedScene &>(scene).step(0);
        const_cast<SteppedScene &>(scene).grab();
    }
    QQuickItem *at(int index) const
    {
        QQuickItem *item = nullptr;
        QMetaObject::invokeMethod(popup, "itemAt", Q_RETURN_ARG(QQuickItem *, item),
                                  Q_ARG(int, index));
        return item;
    }
    QQuickItem *group(int index) const
    {
        QQuickItem *item = nullptr;
        QMetaObject::invokeMethod(popup, "groupItemAt", Q_RETURN_ARG(QQuickItem *, item),
                                  Q_ARG(int, index));
        return item;
    }
    double number(const char *name) const { return popup->property(name).toDouble(); }

    const SteppedScene &scene;
    QObject *popup = nullptr;
};

static QQuickItem *part(const QObject *of, const char *name)
{
    return of ? of->property(name).value<QQuickItem *>() : nullptr;
}

// The container of an entry, which the template's background holds
static QQuickItem *containerOf(const QObject *entry)
{
    return part(entry, "containerItem");
}

// The title of the first group, which is no entry
static QQuickItem *firstTitle(const QObject *menu)
{
    const QObject *list = part(menu, "contentItem");
    return part(list ? list->property("title").value<QObject *>() : nullptr, "labelItem");
}

static QRectF boxOf(const QQuickItem *item)
{
    return item ? item->mapRectToScene(QRectF(0, 0, item->width(), item->height())) : QRectF();
}

// top left, top right, bottom right, bottom left
static std::array<double, 4> cornersOf(const QObject *item)
{
    std::array<double, 4> corners {};
    if (item) {
        corners = { item->property("topLeftRadius").toDouble(),
                    item->property("topRightRadius").toDouble(),
                    item->property("bottomRightRadius").toDouble(),
                    item->property("bottomLeftRadius").toDouble() };
    }
    return corners;
}

using Corners = std::array<double, 4>;

static QColor withAlpha(QColor color, double alpha)
{
    color.setAlphaF(float(alpha));
    return color;
}

static bool sameColor(const QColor &a, const QColor &b)
{
    return qAbs(a.redF() - b.redF()) < 0.003 && qAbs(a.greenF() - b.greenF()) < 0.003
            && qAbs(a.blueF() - b.blueF()) < 0.003 && qAbs(a.alphaF() - b.alphaF()) < 0.003;
}

#define COMPARE_COLOR(actual, expected)                                                       \
    QVERIFY2(sameColor(actual, expected),                                                     \
             qPrintable(QStringLiteral("%1 is not %2")                                         \
                                .arg((actual).name(QColor::HexArgb), (expected).name(QColor::HexArgb))))

static QByteArray sceneOf(const QByteArray &content, const QByteArray &theme = level,
                          const QByteArray &ofMenu = QByteArray())
{
    return "import QtQuick.Controls\n"
           "Item { id: root; width: 500; height: 700; Theme.brightness: Theme.Light\n" + theme
            + "\nMenu { id: menu; objectName: \"menu\"; x: 20; y: 20\n" + ofMenu + "\n" + content
            + "\n} }";
}

static const QByteArray three = "MenuItem { text: \"One\" } MenuItem { text: \"Two\" }\n"
                                "MenuItem { text: \"Three\" }\n";

static QColor role(const QObject *of, const char *name)
{
    const auto *theme = qobject_cast<Theme *>(qmlAttachedPropertiesObject<Theme>(of));
    const QVariant scheme = theme->property("colorScheme");
    const QMetaObject *meta = scheme.metaType().metaObject();
    return meta->property(meta->indexOfProperty(name)).readOnGadget(scheme.constData()).value<QColor>();
}

// A menu without a MenuGroup is one group: 2 above and below its entries (M:2378-2379,
// D:886-887), each of which has a container of 44 (M:2060; tokens/SegmentedMenuTokens.kt:106)
// in the middle of the 48 that an element that can be pressed keeps, 4 from the sides (M:2381)
void tst_MenuExpressive::sizesOfOneGroup()
{
    SteppedScene scene(sceneOf(three));
    QVERIFY(scene.isValid());
    const Menu menu(scene);
    menu.open();
    QCOMPARE(menu.number("height"), 2.0 + 3 * 48.0 + 2.0);
    QCOMPARE(menu.popup->property("groupCount").toInt(), 1);
    const QRectF group = boxOf(menu.group(0));
    QCOMPARE(group, QRectF(20, 20, menu.number("width"), 148));
    for (int i = 0; i < 3; ++i) {
        const QRectF entry = boxOf(menu.at(i));
        QCOMPARE(entry, QRectF(20, 22 + 48 * i, group.width(), 48));
        QCOMPARE(boxOf(containerOf(menu.at(i))), entry.adjusted(4, 2, -4, -2));
        const QRectF label = boxOf(part(menu.at(i), "labelItem"));
        QCOMPARE(label.x(), 20.0 + 4 + 12);
        QCOMPARE(label.y(), entry.y() + 2 + 12);
        QCOMPARE(label.height(), 20.0);
    }
}

void tst_MenuExpressive::widths_data()
{
    QTest::addColumn<QByteArray>("text");
    QTest::addColumn<double>("width"); // 0: that of the text
    // 112 and 280 for the container (M:2388-2391) with 4 on either side
    QTest::newRow("least") << QByteArray("\"A\"") << 120.0;
    QTest::newRow("its own") << QByteArray("\"An entry with a longer text\"") << 0.0;
    QTest::newRow("largest") << QByteArray("\"Entry that is \".repeat(12)") << 288.0;
}

void tst_MenuExpressive::widths()
{
    QFETCH(QByteArray, text);
    QFETCH(double, width);
    SteppedScene scene(sceneOf("MenuItem { text: " + text + " }"));
    QVERIFY(scene.isValid());
    const Menu menu(scene);
    menu.open();
    const QQuickItem *label = part(menu.at(0), "labelItem");
    QVERIFY(label);
    if (width == 0.0) {
        // no steps of 56, as the source's menu has
        QCOMPARE(menu.number("width"), label->implicitWidth() + 2 * 12 + 2 * 4);
        QVERIFY(std::fmod(menu.number("width"), 56.0) != 0.0);
    } else {
        QCOMPARE(menu.number("width"), width);
    }
    if (width == 288.0) {
        // it breaks into lines and the entry grows with them
        QVERIFY(label->height() > 20.0);
        QCOMPARE(menu.at(0)->height(), label->height() + 2 * 12);
        QCOMPARE(containerOf(menu.at(0))->height(), menu.at(0)->height());
    }
}

// An app places a menu by its width before it has ever been open
void tst_MenuExpressive::widthBeforeItOpens()
{
    SteppedScene scene(sceneOf(
            "MenuItem { text: \"An entry with a text\"; icon.name: \"edit\"; trailingText: \"F11\" }\n"
            "MenuItem { text: \"Short\"; supportingText: \"but with a longer second line\" }\n"
            "MenuItem { text: \"With one more\"; trailingIcon: \"home\" }"));
    QVERIFY(scene.isValid());
    const Menu menu(scene);
    const double width = menu.number("implicitWidth");
    const double height = menu.number("implicitHeight");
    QVERIFY(width > 120.0);
    QCOMPARE(height, 4.0 + 48.0 + 68.0 + 48.0);
    menu.open();
    QCOMPARE(menu.number("width"), width);
    QCOMPARE(menu.number("height"), height);
}

// 2 of padding, 2 between the groups (D:173), 2 of padding, and the title 32 high in it, 12
// from the start (D:186-187, 311-333; M:2393-2394)
void tst_MenuExpressive::groupsAndTheirRoom()
{
    SteppedScene scene(sceneOf("MenuGroup { title: \"Edit\"; MenuItem { text: \"a\" }\n"
                               "MenuItem { text: \"b\" } }\n"
                               "MenuGroup { MenuItem { text: \"c\" } }\n"
                               "MenuItem { text: \"d\" }"));
    QVERIFY(scene.isValid());
    const Menu menu(scene);
    menu.open();
    QCOMPARE(menu.popup->property("groupCount").toInt(), 3);
    const double width = menu.number("width");
    QCOMPARE(boxOf(menu.group(0)), QRectF(20, 20, width, 2 + 32 + 96 + 2));
    QCOMPARE(boxOf(menu.group(1)), QRectF(20, 20 + 132 + 2, width, 52));
    QCOMPARE(boxOf(menu.group(2)), QRectF(20, 20 + 134 + 54, width, 52));
    QCOMPARE(menu.number("height"), 132.0 + 2 + 52 + 2 + 52);
    QCOMPARE(menu.popup->property("count").toInt(), 6);
    QCOMPARE(boxOf(menu.at(0)).y(), 20.0 + 2 + 32);
    QCOMPARE(boxOf(menu.at(3)).y(), 20.0 + 134 + 2);
    const QQuickItem *title = firstTitle(menu.popup);
    QVERIFY(title);
    QCOMPARE(title->property("text").toString(), QStringLiteral("Edit"));
    QCOMPARE(boxOf(title).topLeft(), QPointF(20 + 12, 20 + 2 + 6));
    QCOMPARE(title->property("font").value<QFont>(),
             part(menu.at(0), "labelItem")->property("font").value<QFont>());
}

void tst_MenuExpressive::hiddenGroupsAndEntries()
{
    SteppedScene scene(sceneOf(
            "MenuGroup { title: \"None\"; MenuItem { text: \"a\"; visible: false; height: 0 } }\n"
            "MenuGroup { MenuItem { text: \"b\"; visible: false; height: 0 }\n"
            "MenuItem { objectName: \"c\"; text: \"c\" } MenuItem { text: \"d\" } }"));
    QVERIFY(scene.isValid());
    const Menu menu(scene);
    menu.open();
    QCOMPARE(menu.popup->property("groupCount").toInt(), 1);
    QCOMPARE(menu.number("height"), 100.0);
    QCOMPARE(cornersOf(menu.group(0)), (Corners { 16, 16, 16, 16 }));
    // the first one that is shown is the first of its group
    QCOMPARE(cornersOf(containerOf(scene.find(QStringLiteral("c")))),
             (Corners { 12, 12, 4, 4 }));
}

void tst_MenuExpressive::shapesOfTheEntries_data()
{
    QTest::addColumn<int>("count");
    QTest::addColumn<QList<int>>("tops");
    QTest::addColumn<QList<int>>("bottoms");
    // D:219-229, 892-942; tokens/ShapeTokens.kt:76, 79: the only entry has the shape of one
    // in the middle
    QTest::newRow("one") << 1 << QList<int> { 4 } << QList<int> { 4 };
    QTest::newRow("two") << 2 << QList<int> { 12, 4 } << QList<int> { 4, 12 };
    QTest::newRow("four") << 4 << QList<int> { 12, 4, 4, 4 } << QList<int> { 4, 4, 4, 12 };
}

void tst_MenuExpressive::shapesOfTheEntries()
{
    QFETCH(int, count);
    QFETCH(QList<int>, tops);
    QFETCH(QList<int>, bottoms);
    QByteArray entries;
    for (int i = 0; i < count; ++i)
        entries += "MenuItem { text: \"e\"; checkable: true }\n";
    SteppedScene scene(sceneOf(entries));
    QVERIFY(scene.isValid());
    const Menu menu(scene);
    menu.open();
    for (int i = 0; i < count; ++i) {
        const double top = tops.at(i);
        const double bottom = bottoms.at(i);
        QCOMPARE(cornersOf(containerOf(menu.at(i))), (Corners { top, top, bottom, bottom }));
    }
    // selected 12 everywhere (tokens/SegmentedMenuTokens.kt:139)
    for (int i = 0; i < count; ++i)
        menu.at(i)->setProperty("checked", true);
    menu.settle();
    for (int i = 0; i < count; ++i)
        QCOMPARE(cornersOf(containerOf(menu.at(i))), (Corners { 12, 12, 12, 12 }));
}

void tst_MenuExpressive::shapesOfTheGroups_data()
{
    QTest::addColumn<int>("count");
    QTest::addColumn<QList<int>>("tops");
    QTest::addColumn<QList<int>>("bottoms");
    // D:197-207, 944-994
    QTest::newRow("one") << 1 << QList<int> { 16 } << QList<int> { 16 };
    QTest::newRow("two") << 2 << QList<int> { 16, 8 } << QList<int> { 8, 16 };
    QTest::newRow("four") << 4 << QList<int> { 16, 8, 8, 8 } << QList<int> { 8, 8, 8, 16 };
}

void tst_MenuExpressive::shapesOfTheGroups()
{
    QFETCH(int, count);
    QFETCH(QList<int>, tops);
    QFETCH(QList<int>, bottoms);
    QByteArray groups;
    for (int i = 0; i < count; ++i)
        groups += "MenuGroup { MenuItem { text: \"e\" } }\n";
    SteppedScene scene(sceneOf(groups));
    QVERIFY(scene.isValid());
    const Menu menu(scene);
    menu.open();
    QCOMPARE(menu.popup->property("groupCount").toInt(), count);
    for (int i = 0; i < count; ++i) {
        const double top = tops.at(i);
        const double bottom = bottoms.at(i);
        QCOMPARE(cornersOf(menu.group(i)), (Corners { top, top, bottom, bottom }));
        // MenuTokens.ContainerElevation (D:56; tokens/MenuTokens.kt:26)
        QCOMPARE(part(menu.group(i), "shadowItem")->property("elevation").toDouble(), 3.0);
    }
}

void tst_MenuExpressive::colors_data()
{
    QTest::addColumn<QByteArray>("theme");
    QTest::addColumn<QByteArray>("ofMenu");
    QTest::addColumn<QByteArray>("group");
    QTest::addColumn<QByteArray>("text");
    QTest::addColumn<QByteArray>("icon");
    QTest::addColumn<QByteArray>("selected");
    QTest::addColumn<QByteArray>("onSelected");
    for (const bool dark : { false, true }) {
        const QByteArray name = dark ? "dark" : "light";
        const QByteArray brightness = dark ? "Theme.brightness: Theme.Dark" : "";
        // D:744-764, 788-816, tokens/StandardMenuTokens.kt
        QTest::newRow((name + " standard").constData())
                << brightness << QByteArray() << QByteArray("surfaceContainerLow")
                << QByteArray("onSurface") << QByteArray("onSurfaceVariant")
                << QByteArray("tertiaryContainer") << QByteArray("onTertiaryContainer");
        // D:766-786, 818-845, tokens/VibrantMenuTokens.kt
        QTest::newRow((name + " vibrant").constData())
                << brightness << QByteArray("colors: Menu.Vibrant")
                << QByteArray("tertiaryContainer") << QByteArray("onTertiaryContainer")
                << QByteArray("onTertiaryContainer") << QByteArray("tertiary")
                << QByteArray("onTertiary");
    }
}

void tst_MenuExpressive::colors()
{
    QFETCH(QByteArray, theme);
    QFETCH(QByteArray, ofMenu);
    QFETCH(QByteArray, group);
    QFETCH(QByteArray, text);
    QFETCH(QByteArray, icon);
    QFETCH(QByteArray, selected);
    QFETCH(QByteArray, onSelected);
    const QByteArray look = "text: \"t\"; supportingText: \"s\"; trailingText: \"F1\";"
                            " trailingIcon: \"home\"; icon.name: \"edit\"";
    SteppedScene scene("import QtQuick.Controls\n"
                       "Item { width: 500; height: 700; " + level + "\n"
                       "Menu { objectName: \"menu\"; x: 20; y: 20; " + theme + "\n" + ofMenu + "\n"
                       "MenuGroup { title: \"g\"\nMenuItem { " + look + " }\n"
                       "MenuItem { checkable: true; checked: true; " + look + " }\n"
                       "MenuItem { enabled: false; " + look + " }\n"
                       "MenuItem { enabled: false; checkable: true; checked: true; " + look + " } }\n"
                       "} }");
    QVERIFY(scene.isValid());
    const Menu menu(scene);
    menu.open();
    const auto of = [&](const char *name) { return role(menu.popup, name); };
    const auto colorOf = [](const QObject *item, const char *name) {
        const QQuickItem *found = part(item, name);
        return found ? found->property("color").value<QColor>() : QColor();
    };
    COMPARE_COLOR(menu.group(0)->property("color").value<QColor>(), of(group));
    QVERIFY(firstTitle(menu.popup));
    COMPARE_COLOR(firstTitle(menu.popup)->property("color").value<QColor>(), of(text));
    struct Row { int index; QColor content; QColor icons; QColor container; };
    const Row rows[] = {
        { 0, of(text), of(icon), QColor(0, 0, 0, 0) },
        { 1, of(onSelected), of(onSelected), of(selected) },
        { 2, withAlpha(of(text), 0.38), withAlpha(of(text), 0.38), QColor(0, 0, 0, 0) },
        // disabled goes before selected (M:1299-1369)
        { 3, withAlpha(of(text), 0.38), withAlpha(of(text), 0.38), QColor(0, 0, 0, 0) },
    };
    for (const Row &row : rows) {
        const QQuickItem *entry = menu.at(row.index);
        COMPARE_COLOR(colorOf(entry, "labelItem"), row.content);
        COMPARE_COLOR(colorOf(entry, "supportingItem"), row.content);
        COMPARE_COLOR(colorOf(entry, "iconItem"), row.icons);
        COMPARE_COLOR(colorOf(entry, "trailingLabelItem"), row.icons);
        COMPARE_COLOR(colorOf(entry, "trailingIconItem"), row.icons);
        const QColor container = containerOf(entry)->property("color").value<QColor>();
        if (row.container.alpha() == 0)
            QCOMPARE(container.alpha(), 0);
        else
            COMPARE_COLOR(container, row.container);
    }
}

// The icon 20 (tokens/SegmentedMenuTokens.kt:133, 151), 8 between the parts (D:851-857), the
// trailing content at the end (M:2343-2369), the second line in bodyMedium (M:2259-2260)
void tst_MenuExpressive::contentOfAnEntry()
{
    SteppedScene scene(sceneOf(
            "MenuItem { text: \"One\"; icon.name: \"edit\"; trailingIcon: \"home\" }\n"
            "MenuItem { text: \"Two\"; supportingText: \"below\"; trailingText: \"F11\" }\n"
            "MenuItem { text: \"A text that makes the menu wide\" }"));
    QVERIFY(scene.isValid());
    const Menu menu(scene);
    menu.open();
    const double right = 20 + menu.number("width");
    const QRectF icon = boxOf(part(menu.at(0), "iconItem"));
    QCOMPARE(icon, QRectF(20 + 16, 22 + 14, 20, 20));
    QCOMPARE(boxOf(part(menu.at(0), "labelItem")).x(), icon.right() + 8);
    QCOMPARE(boxOf(part(menu.at(0), "trailingIconItem")), QRectF(right - 16 - 20, 22 + 14, 20, 20));

    // 12 + 20 + 20 + 12 and 2 above and below (M:2042-2046, 2382-2383)
    const QQuickItem *second = menu.at(1);
    QCOMPARE(second->height(), 68.0);
    QCOMPARE(containerOf(second)->height(), 64.0);
    const QRectF label = boxOf(part(second, "labelItem"));
    const QRectF below = boxOf(part(second, "supportingItem"));
    QCOMPARE(label.topLeft(), QPointF(36, 70 + 14));
    QCOMPARE(below.topLeft(), QPointF(36, 70 + 34));
    QCOMPARE(part(second, "supportingItem")->property("font").value<QFont>().weight(), QFont::Normal);
    QCOMPARE(part(second, "labelItem")->property("font").value<QFont>().weight(), QFont::Medium);
    const QRectF trailing = boxOf(part(second, "trailingLabelItem"));
    QCOMPARE(trailing.right(), right - 16);
    QCOMPARE(trailing.center().y(), 70.0 + 34);
    QCOMPARE(part(second, "trailingLabelItem")->property("font").value<QFont>(),
             part(second, "labelItem")->property("font").value<QFont>());
    QVERIFY(!part(second, "iconItem"));
}

void tst_MenuExpressive::rightToLeft()
{
    // a popup takes the mirroring of its window's overlay
    SteppedScene scene(sceneOf("MenuGroup { title: \"g\"; MenuItem { text: \"One\"; icon.name: \"edit\";"
                               " trailingText: \"F1\" } }")
                               .replace("Item { id: root;",
                                        "Item { id: root\nfunction mirror() {\n"
                                        "Overlay.overlay.LayoutMirroring.enabled = true;\n"
                                        "Overlay.overlay.LayoutMirroring.childrenInherit = true }\n"));
    QVERIFY(scene.isValid());
    const Menu menu(scene);
    QVERIFY(QMetaObject::invokeMethod(scene.root(), "mirror"));
    menu.open();
    const double left = boxOf(menu.group(0)).x();
    const double right = left + menu.number("width");
    const QRectF icon = boxOf(part(menu.at(0), "iconItem"));
    QCOMPARE(icon.right(), right - 16);
    QCOMPARE(boxOf(part(menu.at(0), "labelItem")).right(), icon.x() - 8);
    // in the middle of the 20 it has at least
    QCOMPARE(boxOf(part(menu.at(0), "trailingLabelItem")).center().x(), left + 16 + 10);
    QCOMPARE(boxOf(firstTitle(menu.popup)).right(), right - 12);
}

// A checkable entry without an icon has the check once it is selected, and the gap of 8 before
// its text always (M:2022, 2066-2094, 2356)
void tst_MenuExpressive::selectedIconAlone()
{
    SteppedScene scene(sceneOf("MenuItem { text: \"One\"; checkable: true }\n"
                               "MenuItem { text: \"Two\"; checkable: true; checked: true }\n"
                               "MenuItem { text: \"Three\"; checkable: true; checked: true;"
                               " icon.name: \"edit\"; selectedIcon: \"done\" }"));
    QVERIFY(scene.isValid());
    const Menu menu(scene);
    menu.open();
    QCOMPARE(boxOf(part(menu.at(0), "labelItem")).x(), 36.0 + 8);
    QVERIFY(!part(menu.at(0), "iconItem"));
    QCOMPARE(boxOf(part(menu.at(1), "labelItem")).x(), 36.0 + 20 + 8);
    QCOMPARE(part(menu.at(1), "iconItem")->property("name").toString(), QStringLiteral("check"));
    QCOMPARE(part(menu.at(2), "iconItem")->property("name").toString(), QStringLiteral("done"));
}

// A line of 1 with 12 at its sides and 2 above and below (D:179-180). It is no entry with a
// place: those around it keep theirs, as in the origin's sample
void tst_MenuExpressive::separator()
{
    SteppedScene scene(sceneOf("MenuItem { text: \"a\" } MenuSeparator {} MenuItem { text: \"b\" }"));
    QVERIFY(scene.isValid());
    const Menu menu(scene);
    menu.open();
    QCOMPARE(menu.at(1)->height(), 5.0);
    QCOMPARE(boxOf(part(menu.at(1), "dividerItem")),
             QRectF(20 + 12, 22 + 48 + 2, menu.number("width") - 24, 1));
    QCOMPARE(menu.popup->property("groupCount").toInt(), 1);
    QCOMPARE(cornersOf(containerOf(menu.at(0))), (Corners { 12, 12, 4, 4 }));
    QCOMPARE(cornersOf(containerOf(menu.at(2))), (Corners { 4, 4, 12, 12 }));
}

// A menu that does not fit scrolls, and the groups go with the entries: what is seen of each
// has its corners, within the menu
void tst_MenuExpressive::scrolls()
{
    SteppedScene scene("import QtQuick.Controls\n"
                       "Item { width: 300; height: 216; " + level + "\n"
                       "Menu { objectName: \"menu\"\n"
                       "MenuGroup { id: one; Instantiator { model: 3; MenuItem { text: \"a\" }\n"
                       "onObjectAdded: (index, object) => one.addItem(object) } }\n"
                       "MenuGroup { MenuItem { text: \"b\" } MenuItem { text: \"c\" } } } }");
    QVERIFY(scene.isValid());
    const Menu menu(scene);
    menu.open();
    QCOMPARE(menu.number("height"), 200.0);
    const QRectF box(8, 8, menu.number("width"), 200);
    QCOMPARE(boxOf(menu.group(0)).topLeft(), QPointF(0 + 8, 8));
    QCOMPARE(boxOf(menu.group(0)).height(), 148.0);
    QCOMPARE(boxOf(menu.group(1)).top(), 8.0 + 150);
    QCOMPARE(boxOf(menu.group(1)).bottom(), box.bottom());
    auto *list = part(menu.popup, "contentItem");
    QCOMPARE(list->property("interactive").toBool(), true);
    // to the end: 148 + 2 + 100 - 200 further
    menu.popup->setProperty("currentIndex", 5);
    menu.settle();
    list->setProperty("contentY", 250.0 - 200 - 2);
    menu.settle();
    QCOMPARE(boxOf(menu.group(0)).top(), box.top());
    QCOMPARE(boxOf(menu.group(0)).bottom(), 8.0 + 148 - 50);
    QCOMPARE(boxOf(menu.group(1)), QRectF(8, 8 + 100, box.width(), 100));
}

void tst_MenuExpressive::ownLookStays()
{
    SteppedScene scene(sceneOf("MenuItem { text: \"Own\"; leftPadding: 30\n"
                               "contentItem: Rectangle { objectName: \"content\"; implicitWidth: 180;"
                               " implicitHeight: 20 }\n"
                               "background: Rectangle { objectName: \"ground\"; implicitHeight: 60 } }"));
    QVERIFY(scene.isValid());
    const Menu menu(scene);
    menu.open();
    QCOMPARE(part(menu.at(0), "contentItem")->objectName(), QStringLiteral("content"));
    QCOMPARE(part(menu.at(0), "background")->objectName(), QStringLiteral("ground"));
    QVERIFY(!part(menu.at(0), "labelItem"));
    QCOMPARE(menu.at(0)->implicitWidth(), 180.0 + 30 + 16);
    QCOMPARE(menu.at(0)->height(), 60.0);
    QCOMPARE(part(menu.at(0), "background")->width(), menu.at(0)->width());
}

void tst_MenuExpressive::levelChangesWhileOpen()
{
    SteppedScene scene(sceneOf(three, ""));
    QVERIFY(scene.isValid());
    const Menu menu(scene);
    menu.open();
    QCOMPARE(menu.number("height"), 160.0);
    auto *theme = qobject_cast<Theme *>(qmlAttachedPropertiesObject<Theme>(scene.root()));
    theme->setStyleVariant(Theme::Material3Expressive);
    menu.settle();
    QCOMPARE(menu.number("height"), 148.0);
    QCOMPARE(boxOf(menu.group(0)).height(), 148.0);
    QCOMPARE(cornersOf(containerOf(menu.at(0))), (Corners { 12, 12, 4, 4 }));
    QVERIFY(!part(menu.popup, "surfaceItem")->isVisible());
    theme->setStyleVariant(Theme::Material3);
    menu.settle();
    QCOMPARE(menu.number("height"), 160.0);
    QVERIFY(part(menu.popup, "surfaceItem")->isVisible());
    QCOMPARE(part(menu.at(0), "background")->height(), 48.0);
    QCOMPARE(boxOf(part(menu.at(0), "labelItem")).x(), 32.0);
    QVERIFY(!menu.group(0) || !menu.group(0)->isVisible());
}

// Without the level the entries of all groups are those of one menu, with the source's divider,
// 16 high (popup_menu.dart:46), between two groups, and no title
void tst_MenuExpressive::materialThreeWithGroups()
{
    SteppedScene scene(sceneOf("MenuGroup { title: \"Edit\"; MenuItem { text: \"a\" } }\n"
                               "MenuGroup { title: \"More\"; MenuItem { text: \"b\" } }\n"
                               "MenuItem { text: \"c\" }",
                               ""));
    QVERIFY(scene.isValid());
    const Menu menu(scene);
    menu.open();
    QCOMPARE(menu.number("height"), 8.0 + 48 + 16 + 48 + 16 + 48 + 8);
    QCOMPARE(menu.number("width"), 112.0);
    QCOMPARE(boxOf(menu.at(0)).y(), 28.0);
    QCOMPARE(boxOf(menu.at(2)).y(), 28.0 + 48 + 16);
    const QQuickItem *line = part(menu.at(1), "dividerItem");
    QVERIFY(line);
    QCOMPARE(boxOf(line), QRectF(20, 28 + 48 + 7.5, 112, 1));
    QVERIFY(!firstTitle(menu.popup) || !firstTitle(menu.popup)->isVisible());
    const QQuickItem *title = part(menu.at(1), "labelItem");
    QVERIFY(!title || !title->isVisible());
}

// With Material 3 a menu has nothing of the other level: no group surface, no motion, no scale
void tst_MenuExpressive::materialThreeMakesNothing()
{
    SteppedScene scene(sceneOf("MenuItem { text: \"a\"; icon.name: \"edit\"; checkable: true;"
                               " checked: true; supportingText: \"s\"; trailingText: \"t\" }",
                               ""));
    QVERIFY(scene.isValid());
    const Menu menu(scene);
    menu.open();
    QCOMPARE(menu.at(0)->height(), 48.0);
    QCOMPARE(menu.number("width"), 112.0);
    QVERIFY(!menu.group(0));
    for (const char *name : { "iconItem", "supportingItem", "trailingLabelItem", "trailingIconItem" })
        QVERIFY2(!part(menu.at(0), name), name);
    for (QObject *object : menu.popup->findChildren<QObject *>()) {
        const QByteArray type = object->metaObject()->className();
        QVERIFY2(!type.contains("MenuShapeMotion") && !type.contains("SpringMotion")
                         && !type.contains("MenuSurfaces") && !type.contains("QQuickScale"),
                 type.constData());
    }
}

void tst_MenuExpressive::keysAcrossGroups()
{
    SteppedScene scene(sceneOf("MenuGroup { title: \"g\"; MenuItem { text: \"a\" }\n"
                               "MenuItem { text: \"b\"; enabled: false } }\n"
                               "MenuGroup { title: \"h\"; MenuItem { objectName: \"c\"; text: \"c\" } }"));
    QVERIFY(scene.isValid());
    const Menu menu(scene);
    QQuickWindow *window = scene.root()->window();
    window->requestActivate();
    if (!QTest::qWaitForWindowActive(window))
        QSKIP("no keys reach a window that is not active");
    menu.open();
    QTest::keyClick(window, Qt::Key_Down);
    QCOMPARE(menu.popup->property("currentIndex").toInt(), 0);
    QTest::keyClick(window, Qt::Key_Down);
    QCOMPARE(menu.popup->property("currentIndex").toInt(), 3);
    QVERIFY(menu.at(3)->hasActiveFocus());
    QTest::keyClick(window, Qt::Key_Down);
    QCOMPARE(menu.popup->property("currentIndex").toInt(), 3);
    QTest::keyClick(window, Qt::Key_Up);
    QCOMPARE(menu.popup->property("currentIndex").toInt(), 0);
    QSignalSpy triggered(menu.at(0), SIGNAL(triggered()));
    QTest::keyClick(window, Qt::Key_Return);
    QCOMPARE(triggered.count(), 1);
}

void tst_MenuExpressive::assistiveTechnology()
{
    QAccessible::setActive(true);
    SteppedScene scene(sceneOf("MenuGroup { title: \"Group\"\n"
                               "MenuItem { text: \"a\"; icon.name: \"edit\"; supportingText: \"more\";"
                               " trailingText: \"F1\" }\n"
                               "MenuItem { text: \"b\"; checkable: true; checked: true }\n"
                               "MenuItem { text: \"c\"; Accessible.description: \"own\";"
                               " supportingText: \"s\" } }"));
    QVERIFY(scene.isValid());
    const Menu menu(scene);
    menu.open();
    const auto of = [](QObject *object) { return QAccessible::queryAccessibleInterface(object); };
    QAccessibleInterface *title = of(firstTitle(menu.popup));
    QVERIFY(title);
    QCOMPARE(title->role(), QAccessible::StaticText);
    QCOMPARE(title->text(QAccessible::Name), QStringLiteral("Group"));
    QAccessibleInterface *plain = of(menu.at(0));
    QVERIFY(plain);
    QCOMPARE(plain->role(), QAccessible::MenuItem);
    QCOMPARE(plain->text(QAccessible::Name), QStringLiteral("a"));
    // what is shown beside its text is one text in it
    QCOMPARE(plain->childCount(), 1);
    QCOMPARE(plain->child(0)->role(), QAccessible::StaticText);
    QCOMPARE(plain->child(0)->text(QAccessible::Name), QStringLiteral("more, F1"));
    QVERIFY(!plain->state().checkable);
    QAccessibleInterface *checked = of(menu.at(1));
    QCOMPARE(checked->role(), QAccessible::MenuItem);
    QCOMPARE(checked->childCount(), 0);
    QVERIFY(checked->state().checkable);
    QVERIFY(checked->state().checked);
    QCOMPARE(of(menu.at(2))->text(QAccessible::Description), QStringLiteral("own"));
}

// The entries of the menu of a MaterialButtonGroup have the icons of their buttons with the
// level, and none without it
void tst_MenuExpressive::overflowOfAButtonGroup()
{
    for (const bool expressive : { true, false }) {
        SteppedScene scene("import QtQuick.Controls\n"
                           "Item { width: 500; height: 700; " + (expressive ? level : QByteArray())
                           + "\nMaterialButtonGroup { id: group; objectName: \"group\"; width: 150\n"
                             "FilledButton { text: \"First\" } FilledButton { text: \"Second\" }\n"
                             "FilledButton { text: \"Third\"; icon.name: \"edit\" } }\n"
                             "function openMenu() { group.openMenu() } }");
        QVERIFY(scene.isValid());
        scene.step(0);
        QVERIFY(QMetaObject::invokeMethod(scene.root(), "openMenu"));
        Menu menu(scene);
        menu.popup = scene.find(QStringLiteral("group"))->property("menu").value<QObject *>();
        QVERIFY(menu.popup);
        menu.settle();
        const QQuickItem *last = menu.at(menu.popup->property("count").toInt() - 1);
        QVERIFY(last);
        QCOMPARE(last->property("text").toString(), QStringLiteral("Third"));
        QCOMPARE(bool(part(last, "iconItem")), expressive);
    }
}

void tst_MenuExpressive::init()
{
    QTest::failOnWarning(QRegularExpression(QStringLiteral("TypeError|ReferenceError|Binding loop")));
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_MenuExpressive>(argc, argv);
}

#include "tst_menuexpressive.moc"
