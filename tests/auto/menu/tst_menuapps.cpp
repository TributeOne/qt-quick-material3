// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include "menu/menugroup.h"
#include "menu/menumotion.h"
#include "theme/theme.h"

#include <QtGui/QAccessible>
#include <QtGui/QColor>
#include <QtGui/QCursor>
#include <QtQml/qqml.h>
#include <QtTest/QSignalSpy>
#include <QtCore/QElapsedTimer>
#include <QtCore/QRegularExpression>

#include <array>
#include <functional>
#include <limits>
#include <memory>

using Material3::MenuGroup;
using Material3::MenuMotion;
using Material3::Theme;

// A Menu with Material 3 Expressive in an app's hands: entries and menus with parts, sizes and
// insets of the app's own, what assistive technology is told, entries that come, go, hide and
// are refilled, and the level that changes on the way. The numbers of the look itself are in
// tst_menuexpressive.cpp. M is Menu.kt, D MenuDefaults.kt of Compose Material 3 1.5.0.
class tst_MenuApps : public QObject
{
    Q_OBJECT

private slots:
    void init();
    void widthByTheTemplatesFormula();
    void contentItemOfTheMenusOwn();
    void contentItemOfTheMenusOwnVibrant();
    void ownContentOfAnEntry();
    void linesOfText_data();
    void linesOfText();
    void insetsOfAnEntry();
    void iconColor();
    void descriptionBoundToSomethingEmpty();
    void descriptionFollowsTheLevel();
    void narrowTrailingText();
    void longTitle();
    void emptyMenu_data();
    void emptyMenu();
    void upShowsTheTitle();
    void entriesHiddenAndShownWhileOpen();
    void levelSwitchedWhileOpening();
    void clearedAndFilledAgain_data();
    void clearedAndFilledAgain();
    void actionOfAGroupIsDestroyed();
    void refillOfALargeGroup();
    void filledEntryAtTheRoundedCorner();
    void widthsOfTexts();
    void groupsNotSetApart();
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

static QColor role(const QObject *of, const char *name)
{
    const auto *theme = qobject_cast<Theme *>(qmlAttachedPropertiesObject<Theme>(of));
    const QVariant scheme = theme->property("colorScheme");
    const QMetaObject *meta = scheme.metaType().metaObject();
    return meta->property(meta->indexOfProperty(name)).readOnGadget(scheme.constData()).value<QColor>();
}

// The container of an entry, which the template's background holds
static QQuickItem *containerOf(const QObject *entry)
{
    QQuickItem *container = part(entry, "containerItem");
    return container ? container : part(entry, "background");
}

static QByteArray sceneOf(const QByteArray &content, const QByteArray &theme = level,
                          const QByteArray &ofMenu = QByteArray())
{
    return "import QtQuick.Controls\n"
           "Item { id: root; width: 500; height: 700; Theme.brightness: Theme.Light\n" + theme
            + "\nMenu { id: menu; objectName: \"menu\"; x: 20; y: 20\n" + ofMenu + "\n" + content
            + "\n} }";
}


static const QByteArray two = "MenuItem { text: \"One\" } MenuItem { text: \"Two\" }\n";

void tst_MenuApps::init()
{
    // the entry of a menu that opens below the pointer becomes the current one and shows a hover
    QCursor::setPos(790, 790);
    QTest::failOnWarning(QRegularExpression(QStringLiteral("TypeError|ReferenceError|Binding loop")));
}

// The formula of Qt's styles for the implicit width of a control
void tst_MenuApps::widthByTheTemplatesFormula()
{
    const QByteArray look = "text: \"An entry with a text\"; icon.name: \"edit\"; trailingText: \"F2\"";
    SteppedScene scene(sceneOf(
            "MenuItem { " + look + " }\nMenuItem { " + look + "\n"
            "implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset,"
            " implicitContentWidth + leftPadding + rightPadding) }"));
    QVERIFY(scene.isValid());
    const Menu menu(scene);
    menu.open();
    QVERIFY(menu.at(0)->implicitWidth() > 150.0);
    QCOMPARE(menu.at(1)->implicitWidth(), menu.at(0)->implicitWidth());
}

static QByteArray ownList(const QByteArray &ofMenu)
{
    return sceneOf("MenuItem { text: \"One\"; checkable: true; checked: true }\n"
                   "MenuItem { text: \"Two\" } MenuItem { text: \"Three\" }",
                   level,
                   ofMenu + "\ncontentItem: ListView { implicitHeight: contentHeight + 20\n"
                            "topMargin: 10; bottomMargin: 10; model: menu.contentModel\n"
                            "header: Rectangle { width: 100; height: 40 } }");
}

// One surface behind all of the menu, with the corners of the only group: the menu cannot know
// where such a contentItem has its entries
void tst_MenuApps::contentItemOfTheMenusOwn()
{
    SteppedScene scene(ownList(QByteArray()));
    QVERIFY(scene.isValid());
    const Menu menu(scene);
    menu.open();
    QCOMPARE(menu.number("height"), 40.0 + 3 * 48 + 20);
    QCOMPARE(menu.popup->property("groupCount").toInt(), 1);
    QCOMPARE(boxOf(menu.group(0)), QRectF(20, 20, menu.number("width"), 204));
    QCOMPARE(cornersOf(menu.group(0)), (Corners { 16, 16, 16, 16 }));
    // selected as in any menu; the others have the shape of one in the middle, since none is
    // known to lie at an end of the surface
    const QQuickItem *selected = containerOf(menu.at(0));
    COMPARE_COLOR(selected->property("color").value<QColor>(), role(menu.popup, "tertiaryContainer"));
    QCOMPARE(cornersOf(selected), (Corners { 12, 12, 12, 12 }));
    QCOMPARE(cornersOf(containerOf(menu.at(1))), (Corners { 4, 4, 4, 4 }));
    QCOMPARE(cornersOf(containerOf(menu.at(2))), (Corners { 4, 4, 4, 4 }));
}

void tst_MenuApps::contentItemOfTheMenusOwnVibrant()
{
    SteppedScene scene(ownList("colors: Menu.Vibrant"));
    QVERIFY(scene.isValid());
    const Menu menu(scene);
    menu.open();
    COMPARE_COLOR(menu.group(0)->property("color").value<QColor>(),
                  role(menu.popup, "tertiaryContainer"));
    COMPARE_COLOR(containerOf(menu.at(0))->property("color").value<QColor>(),
                  role(menu.popup, "tertiary"));
    COMPARE_COLOR(part(menu.at(1), "labelItem")->property("color").value<QColor>(),
                  role(menu.popup, "onTertiaryContainer"));
}

// An entry's own content begins where the texts of the others do
void tst_MenuApps::ownContentOfAnEntry()
{
    SteppedScene scene(sceneOf("MenuItem { text: \"One\" }\n"
                               "MenuItem { contentItem: Rectangle { implicitWidth: 50; implicitHeight: 20 } }"));
    QVERIFY(scene.isValid());
    const Menu menu(scene);
    menu.open();
    QCOMPARE(boxOf(part(menu.at(1), "contentItem")).x(), boxOf(part(menu.at(0), "labelItem")).x());
}

void tst_MenuApps::linesOfText_data()
{
    QTest::addColumn<QByteArray>("entry");
    QTest::addColumn<double>("height");
    QTest::addColumn<double>("container");
    // the container is the content and 12 above and below it, at least 44 (M:2060-2062; D:863);
    // an entry is that, and at least 48 (InteractiveComponentSize.kt:101-136). Only one with a
    // supporting text has 2 above and below (M:2042-2046)
    QTest::newRow("one line") << QByteArray("text: \"One\"") << 48.0 << 44.0;
    QTest::newRow("two lines") << QByteArray("text: \"One\\nTwo\"") << 64.0 << 64.0;
    QTest::newRow("three lines") << QByteArray("text: \"One\\nTwo\\nThree\"") << 84.0 << 84.0;
    QTest::newRow("second line") << QByteArray("text: \"One\"; supportingText: \"s\"") << 68.0 << 64.0;
}

void tst_MenuApps::linesOfText()
{
    QFETCH(QByteArray, entry);
    QFETCH(double, height);
    QFETCH(double, container);
    SteppedScene scene(sceneOf("MenuItem { " + entry + " }\nMenuItem { text: \"Next\" }"));
    QVERIFY(scene.isValid());
    const Menu menu(scene);
    menu.open();
    QCOMPARE(menu.at(0)->height(), height);
    const QRectF box = boxOf(containerOf(menu.at(0)));
    QCOMPARE(box.height(), container);
    QCOMPARE(box.center().y(), boxOf(menu.at(0)).center().y());
}

void tst_MenuApps::insetsOfAnEntry()
{
    SteppedScene scene(sceneOf("MenuItem { text: \"One\"; leftInset: 10; topInset: 6 }\n"
                               "MenuItem { text: \"A longer entry than that\" }"));
    QVERIFY(scene.isValid());
    const Menu menu(scene);
    menu.open();
    const QRectF entry = boxOf(menu.at(0));
    const QRectF container = boxOf(containerOf(menu.at(0)));
    QCOMPARE(container.left(), entry.left() + 10 + 4);
    QCOMPARE(container.right(), entry.right() - 4);
    QCOMPARE(container.top(), entry.top() + 6 + 2);
    QCOMPARE(container.bottom(), entry.bottom() - 2);
}

void tst_MenuApps::iconColor()
{
    SteppedScene scene(sceneOf("MenuItem { text: \"One\"; icon.name: \"edit\"; icon.color: \"#ff0000\" }"));
    QVERIFY(scene.isValid());
    const Menu menu(scene);
    menu.open();
    QCOMPARE(part(menu.at(0), "iconItem")->property("color").value<QColor>(), QColor(255, 0, 0));
}

static QString descriptionOf(QObject *entry)
{
    QAccessibleInterface *interface = QAccessible::queryAccessibleInterface(entry);
    return interface ? interface->text(QAccessible::Description) : QStringLiteral("no interface");
}

// The names of the texts in an entry, which are told beside its own name
static QString textsIn(QObject *entry)
{
    QStringList texts;
    QAccessibleInterface *interface = QAccessible::queryAccessibleInterface(entry);
    for (int i = 0; interface && i < interface->childCount(); ++i) {
        if (interface->child(i)->role() == QAccessible::StaticText)
            texts << interface->child(i)->text(QAccessible::Name);
    }
    return texts.join(QLatin1Char('|'));
}

// The app's own description stays the app's, also while it is empty
void tst_MenuApps::descriptionBoundToSomethingEmpty()
{
    QAccessible::setActive(true);
    SteppedScene scene(sceneOf("MenuItem { text: \"One\"; supportingText: \"second\""
                               "\nAccessible.description: root.said }")
                               .replace("Item { id: root;", "Item { id: root; property string said;"));
    QVERIFY(scene.isValid());
    const Menu menu(scene);
    menu.open();
    QCOMPARE(descriptionOf(menu.at(0)), QString());
    scene.root()->setProperty("said", QStringLiteral("later"));
    QCOMPARE(descriptionOf(menu.at(0)), QStringLiteral("later"));
    QCOMPARE(textsIn(menu.at(0)), QStringLiteral("second"));
}

void tst_MenuApps::descriptionFollowsTheLevel()
{
    QAccessible::setActive(true);
    SteppedScene scene(sceneOf("MenuItem { text: \"One\"; supportingText: \"second\" }"));
    QVERIFY(scene.isValid());
    const Menu menu(scene);
    menu.open();
    QCOMPARE(textsIn(menu.at(0)), QStringLiteral("second"));
    auto *theme = qobject_cast<Theme *>(qmlAttachedPropertiesObject<Theme>(scene.root()));
    // what is not shown is not told
    theme->setStyleVariant(Theme::Material3);
    menu.settle();
    QCOMPARE(textsIn(menu.at(0)), QString());
    theme->setStyleVariant(Theme::Material3Expressive);
    menu.settle();
    QCOMPARE(textsIn(menu.at(0)), QStringLiteral("second"));
    menu.at(0)->setProperty("supportingText", QStringLiteral("other"));
    QCOMPARE(textsIn(menu.at(0)), QStringLiteral("other"));
}

// What is at the end is at least 20 wide, and in the middle of that (M:2112-2118)
void tst_MenuApps::narrowTrailingText()
{
    SteppedScene scene(sceneOf("MenuItem { text: \"One\"; trailingText: \"i\" }\n"
                               "MenuItem { text: \"A longer entry than that\"; trailingIcon: \"home\" }"));
    QVERIFY(scene.isValid());
    const Menu menu(scene);
    menu.open();
    const QRectF text = boxOf(part(menu.at(0), "trailingLabelItem"));
    QVERIFY(text.width() < 20.0);
    QCOMPARE(text.center().x(), boxOf(part(menu.at(1), "trailingIconItem")).center().x());
}

// A title takes no more than 280 with its paddings (D:320-327), also where the menu is wider
void tst_MenuApps::longTitle()
{
    SteppedScene scene(sceneOf("MenuItem { text: \"An entry that is as wide as an entry can be, and more\" }\n"
                               "MenuGroup { title: \"A title \".repeat(12); MenuItem { text: \"a\" } }"));
    QVERIFY(scene.isValid());
    const Menu menu(scene);
    menu.open();
    QCOMPARE(menu.number("width"), 288.0);
    const QQuickItem *title = nullptr;
    for (int i = 0; i < menu.popup->property("count").toInt() && !title; ++i) {
        if (!menu.at(i)->inherits("QQuickMenuItem"))
            title = part(menu.at(i), "labelItem");
    }
    QVERIFY(title);
    QCOMPARE(title->width(), 280.0 - 16);
    QVERIFY(title->height() > 20.0);
}

void tst_MenuApps::emptyMenu_data()
{
    QTest::addColumn<QByteArray>("content");
    QTest::newRow("no entry") << QByteArray();
    QTest::newRow("all hidden") << QByteArray("MenuItem { text: \"a\"; visible: false; height: 0 }");
}

// Material 3 shows its surface without entries, 112 by 16; so does this level, in its own look:
// a menu that is open is seen
void tst_MenuApps::emptyMenu()
{
    QFETCH(QByteArray, content);
    SteppedScene scene(sceneOf(content));
    QVERIFY(scene.isValid());
    const Menu menu(scene);
    menu.open();
    QCOMPARE(menu.number("height"), 16.0);
    QCOMPARE(menu.popup->property("groupCount").toInt(), 1);
    QCOMPARE(boxOf(menu.group(0)), QRectF(20, 20, 120, 16));
}

void tst_MenuApps::upShowsTheTitle()
{
    SteppedScene scene("import QtQuick.Controls\n"
                       "Item { width: 300; height: 200; " + level + "\n"
                       "Menu { objectName: \"menu\"\n"
                       "MenuGroup { title: \"t\"; MenuItem { text: \"a\" } MenuItem { text: \"b\" } }\n"
                       "MenuGroup { title: \"u\"; MenuItem { text: \"c\" } MenuItem { text: \"d\" }\n"
                       "MenuItem { text: \"e\" } } } }");
    QVERIFY(scene.isValid());
    const Menu menu(scene);
    menu.open();
    const auto currentTo = [&](const QString &text) {
        for (int i = 0; i < menu.popup->property("count").toInt(); ++i) {
            if (menu.at(i)->property("text").toString() == text)
                menu.popup->setProperty("currentIndex", i);
        }
        menu.settle();
    };
    const auto titleTop = [&](const QString &text) {
        std::function<double(const QQuickItem *)> find = [&](const QQuickItem *item) -> double {
            if (item->inherits("QQuickText") && item->property("text").toString() == text)
                return boxOf(item).top();
            for (const QQuickItem *child : item->childItems()) {
                const double top = find(child);
                if (top > -1e5)
                    return top;
            }
            return -1e6;
        };
        return find(part(menu.popup, "contentItem"));
    };
    currentTo(QStringLiteral("e"));
    QVERIFY(titleTop(QStringLiteral("t")) < 8.0);
    currentTo(QStringLiteral("c"));
    QVERIFY(titleTop(QStringLiteral("u")) >= 8.0);
    currentTo(QStringLiteral("a"));
    // as at the opening: 2 above the title's box of 32, whose line is in its middle
    QCOMPARE(titleTop(QStringLiteral("t")), 8.0 + 2 + 6);
}

void tst_MenuApps::entriesHiddenAndShownWhileOpen()
{
    SteppedScene scene(sceneOf("MenuGroup { MenuItem { id: a; text: \"a\"; property bool on: true; visible: on; height: on ? implicitHeight : 0 }\n"
                               "MenuItem { objectName: \"b\"; text: \"b\" } }\n"
                               "MenuGroup { MenuItem { id: c; text: \"c\"; property bool on: true; visible: on; height: on ? implicitHeight : 0 } }")
                               .replace("Item { id: root;", "Item { id: root; function set(on) { a.on = on; c.on = on }\n"
                                                            "function hide() { set(false) } function show() { set(true) }\n"));
    QVERIFY(scene.isValid());
    const Menu menu(scene);
    menu.open();
    QCOMPARE(menu.number("height"), 100.0 + 2 + 52);
    for (int round = 0; round < 2; ++round) {
        QMetaObject::invokeMethod(scene.root(), "hide");
        menu.settle();
        QCOMPARE(menu.popup->property("groupCount").toInt(), 1);
        QCOMPARE(menu.number("height"), 52.0);
        QCOMPARE(cornersOf(menu.group(0)), (Corners { 16, 16, 16, 16 }));
        const QQuickItem *b = scene.find(QStringLiteral("b"));
        QCOMPARE(cornersOf(containerOf(b)), (Corners { 4, 4, 4, 4 }));
        QCOMPARE(boxOf(b).top(), 22.0);
        QMetaObject::invokeMethod(scene.root(), "show");
        menu.settle();
        QCOMPARE(menu.popup->property("groupCount").toInt(), 2);
        QCOMPARE(menu.number("height"), 154.0);
        QCOMPARE(cornersOf(containerOf(b)), (Corners { 4, 4, 12, 12 }));
    }
}

void tst_MenuApps::levelSwitchedWhileOpening()
{
    for (const bool expressive : { true, false }) {
        SteppedScene scene(sceneOf(two, expressive ? level : QByteArray()));
        QVERIFY(scene.isValid());
        const Menu menu(scene);
        auto *theme = qobject_cast<Theme *>(qmlAttachedPropertiesObject<Theme>(scene.root()));
        QMetaObject::invokeMethod(menu.popup, "open");
        scene.step(0);
        scene.step(40);
        theme->setStyleVariant(expressive ? Theme::Material3 : Theme::Material3Expressive);
        scene.step(8);
        scene.grab();
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
        menu.settle();
        QVERIFY(menu.popup->property("opened").toBool());
        QCOMPARE(menu.number("opacity"), 1.0);
        QCOMPARE(menu.number("height"), expressive ? 112.0 : 100.0);
        QCOMPARE(part(menu.popup, "surfaceItem")->isVisible(), expressive);
        QCOMPARE(menu.popup->property("groupCount").toInt(), expressive ? 0 : 1);
        QVERIFY(part(menu.at(1), "labelItem"));
    }
}

void tst_MenuApps::clearedAndFilledAgain_data()
{
    QTest::addColumn<QByteArray>("clear");
    QTest::newRow("take") << QByteArray("while (menu.count > 0) menu.takeItem(0)");
    QTest::newRow("remove") << QByteArray("while (menu.count > 0) menu.removeItem(menu.itemAt(0))");
    QTest::newRow("by group") << QByteArray(
            "for (const g of [first, second]) while (g.count > 0) g.removeItem(g.itemAt(0))");
}

// An app that clears its menu and fills the groups again: the groups are where they were
void tst_MenuApps::clearedAndFilledAgain()
{
    QFETCH(QByteArray, clear);
    SteppedScene scene(sceneOf("MenuGroup { id: first; title: \"One\"; MenuItem { text: \"a\" }\n"
                               "MenuItem { text: \"b\" } }\n"
                               "MenuGroup { id: second; title: \"Two\"; MenuItem { text: \"c\" } }")
                               .replace("Item { id: root;", "Item { id: root; Component { id: entry; MenuItem {} }\n"
                                                            "function clear() { " + clear + " }\n"
                                                            "function add(group, text) { group.addItem(entry.createObject(root, { text: text })) }\n"
                                                            "function fill() { add(second, \"x\"); add(first, \"y\"); add(first, \"z\") }\n"));
    QVERIFY(scene.isValid());
    const Menu menu(scene);
    const auto texts = [&] {
        QStringList texts;
        for (int i = 0; i < menu.popup->property("count").toInt(); ++i) {
            if (menu.at(i)->inherits("QQuickMenuItem"))
                texts << menu.at(i)->property("text").toString();
        }
        return texts.join(QLatin1Char(' '));
    };
    for (int round = 0; round < 2; ++round) {
        menu.open();
        QMetaObject::invokeMethod(scene.root(), "clear");
        if (round == 1)
            menu.settle();
        QMetaObject::invokeMethod(scene.root(), "fill");
        menu.settle();
        QCOMPARE(texts(), QStringLiteral("y z x"));
        QCOMPARE(menu.popup->property("groupCount").toInt(), 2);
        // 2 + title + two entries + 2, 2, and 2 + title + one entry + 2
        QCOMPARE(menu.number("height"), 132.0 + 2 + 84);
        QMetaObject::invokeMethod(menu.popup, "close");
        menu.settle();
    }
}

void tst_MenuApps::actionOfAGroupIsDestroyed()
{
    SteppedScene scene(sceneOf("MenuGroup { id: group; objectName: \"group\"; Action { id: cut; text: \"cut\" }\n"
                               "Action { text: \"copy\" } }")
                               .replace("Item { id: root;", "Item { id: root; function drop() { cut.destroy() }\n"));
    QVERIFY(scene.isValid());
    const Menu menu(scene);
    menu.open();
    QMetaObject::invokeMethod(scene.root(), "drop");
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    menu.settle();
    QCOMPARE(menu.popup->findChild<MenuGroup *>(QStringLiteral("group"))->count(), 1);
    QCOMPARE(menu.number("height"), 52.0);
}

// What a refill costs is told; what fails is a cost that grows with the cube of the entries, as
// it did where each insertion searched every entry among all others
void tst_MenuApps::refillOfALargeGroup()
{
    const auto refill = [](int entries) {
        SteppedScene scene(sceneOf("MenuGroup { id: group; objectName: \"group\" }\n"
                                   "MenuGroup { MenuItem { text: \"last\" } }")
                                   .replace("Item { id: root;", "Item { id: root; property list<MenuItem> made\n"
                                                                "Component { id: entry; MenuItem { text: \"e\" } }\n"));
        const Menu menu(scene);
        auto *group = menu.popup->findChild<MenuGroup *>(QStringLiteral("group"));
        QQmlComponent component(qmlEngine(scene.root()));
        component.setData("import Material3\nMenuItem { text: \"e\" }", QUrl());
        QList<QQuickItem *> items;
        for (int i = 0; i < entries; ++i) {
            items << qobject_cast<QQuickItem *>(component.create());
            items.last()->setParent(scene.root());
        }
        qint64 best = std::numeric_limits<qint64>::max();
        for (int round = 0; round < 6; ++round) {
            QElapsedTimer timer;
            timer.start();
            while (group->count() > 0)
                group->takeItem(group->count() - 1);
            for (QQuickItem *item : items)
                group->addItem(item);
            QCoreApplication::processEvents();
            if (round > 0)
                best = qMin(best, timer.nsecsElapsed());
        }
        return best / 1e6;
    };
    const double ten = refill(10);
    const double hundred = refill(100);
    qInfo("a refill of 10 entries: %.2f ms, of 100: %.2f ms", ten, hundred);
    QVERIFY(hundred < 100 * ten);
}

// A menu that scrolls cuts its entries at its box: a filled one that is cut there is drawn to
// the edge, with a straight side, beyond the rounded corner of the surface by what lies in the
// corner (documented in known-differences.md)
void tst_MenuApps::filledEntryAtTheRoundedCorner()
{
    SteppedScene scene("import QtQuick.Controls\n"
                       "Item { width: 300; height: 200; Theme.brightness: Theme.Light; " + level + "\n"
                       "Menu { objectName: \"menu\"; Repeater { model: 8; MenuItem { required property int index\n"
                       "text: \"e\"; checkable: true; checked: true } } } }");
    QVERIFY(scene.isValid());
    const Menu menu(scene);
    menu.open();
    part(menu.popup, "contentItem")->setProperty("contentY", 20.0);
    menu.settle();
    const QRectF surface = boxOf(menu.group(0));
    QCOMPARE(surface.top(), 8.0);
    const QImage image = scene.grab();
    const QColor filled = role(menu.popup, "tertiaryContainer");
    // 5 from the side and 1 from the top: outside of a corner of 16, inside of the cut container
    COMPARE_COLOR(SteppedScene::colorAt(image, surface.left() + 5, surface.top() + 1), filled);
    COMPARE_COLOR(SteppedScene::colorAt(image, surface.left() + 2, surface.top() + 1), QColor(Qt::white));
    // and nothing of it above the menu, where the entry goes on
    QVERIFY(boxOf(containerOf(menu.at(0))).top() < surface.top() - 4);
    COMPARE_COLOR(SteppedScene::colorAt(image, surface.left() + 30, surface.top() - 3), QColor(Qt::white));
}

// The width of a text is remembered (menumotion.cpp): for the text and the font it was asked for
void tst_MenuApps::widthsOfTexts()
{
    QFont small;
    small.setPixelSize(14);
    QFont large;
    large.setPixelSize(28);
    const auto fresh = [](const QString &text, const QFont &font) {
        QQmlEngine engine;
        QQmlComponent component(&engine);
        component.setData("import QtQuick\nText { textFormat: Text.PlainText }", QUrl());
        const std::unique_ptr<QObject> item(component.create());
        item->setProperty("font", font);
        item->setProperty("text", text);
        return item->property("implicitWidth").toDouble();
    };
    for (int round = 0; round < 2; ++round) {
        for (int i = 0; i < 12; ++i) {
            const QString text = QStringLiteral("text ").repeated(i + 1);
            for (const QFont &font : { small, large })
                QCOMPARE(MenuMotion::textWidth(text, font), fresh(text, font));
        }
    }
}

// Menu.grouped false: one surface, and the corners of the entries of one group. Changed while
// the menu is open, the places follow, and so does the title of the first group.
void tst_MenuApps::groupsNotSetApart()
{
    SteppedScene scene(sceneOf("MenuGroup { title: \"t\"; MenuItem { text: \"a\" } MenuItem { text: \"b\" } }\n"
                               "MenuGroup { MenuItem { text: \"c\" } MenuItem { text: \"d\" } }"));
    QVERIFY(scene.isValid());
    const Menu menu(scene);
    menu.popup->setProperty("grouped", false);
    menu.open();
    for (int round = 0; round < 2; ++round) {
        QCOMPARE(menu.popup->property("groupCount").toInt(), 1);
        QCOMPARE(boxOf(menu.group(0)), QRectF(20, 20, menu.number("width"), 4 + 4 * 48));
        QCOMPARE(cornersOf(menu.group(0)), (Corners { 16, 16, 16, 16 }));
        QCOMPARE(boxOf(menu.at(0)).top(), 22.0);
        QCOMPARE(cornersOf(containerOf(menu.at(0))), (Corners { 12, 12, 4, 4 }));
        QCOMPARE(cornersOf(containerOf(menu.at(1))), (Corners { 4, 4, 4, 4 }));
        QCOMPARE(cornersOf(containerOf(menu.at(2))), (Corners { 4, 4, 4, 4 }));
        QCOMPARE(cornersOf(containerOf(menu.at(3))), (Corners { 4, 4, 12, 12 }));
        menu.popup->setProperty("grouped", true);
        menu.settle();
        QCOMPARE(menu.popup->property("groupCount").toInt(), 2);
        QCOMPARE(menu.number("height"), (4 + 32 + 96) + 2.0 + 100);
        QCOMPARE(boxOf(menu.at(0)).top(), 20.0 + 2 + 32);
        QCOMPARE(cornersOf(containerOf(menu.at(1))), (Corners { 4, 4, 12, 12 }));
        menu.popup->setProperty("grouped", false);
        menu.settle();
    }
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_MenuApps>(argc, argv);
}

#include "tst_menuapps.moc"
