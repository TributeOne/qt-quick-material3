// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include <QtGui/private/qguiapplication_p.h>
#include <QtGui/qpa/qplatformmenu.h>
#include <QtGui/qpa/qplatformtheme.h>
#include <QtCore/QRegularExpression>

#include <memory>

// What a Menu gives the platform where it is shown natively (docs/decisions/0022): a platform
// theme of the test's own stands in for the platform's, writes down the native entries and
// shows nothing.
struct NativeItem : QPlatformMenuItem
{
    void setText(const QString &value) override { text = value; }
    void setIcon(const QIcon &) override { }
    void setMenu(QPlatformMenu *) override { }
    void setVisible(bool value) override { visible = value; }
    void setIsSeparator(bool value) override { separator = value; }
    void setFont(const QFont &) override { }
    void setRole(MenuRole) override { }
    void setCheckable(bool) override { }
    void setChecked(bool) override { }
    void setShortcut(const QKeySequence &) override { }
    void setEnabled(bool) override { }
    void setIconSize(int) override { }

    QString text;
    bool visible = true;
    bool separator = false;
};

struct NativeMenu : QPlatformMenu
{
    NativeMenu() { last = this; }
    ~NativeMenu() override
    {
        if (last == this)
            last = nullptr;
    }
    void insertMenuItem(QPlatformMenuItem *item, QPlatformMenuItem *before) override
    {
        const qsizetype index = before ? items.indexOf(static_cast<NativeItem *>(before)) : -1;
        items.insert(index < 0 ? items.size() : index, static_cast<NativeItem *>(item));
    }
    void removeMenuItem(QPlatformMenuItem *item) override
    {
        items.removeAll(static_cast<NativeItem *>(item));
    }
    void syncMenuItem(QPlatformMenuItem *) override { }
    void syncSeparatorsCollapsible(bool enable) override { collapses = enable; }
    void setText(const QString &) override { }
    void setIcon(const QIcon &) override { }
    void setEnabled(bool) override { }
    void setVisible(bool) override { }
    void showPopup(const QWindow *, const QRect &, const QPlatformMenuItem *) override
    {
        ++shown;
        emit aboutToShow();
    }
    void dismiss() override { emit aboutToHide(); }
    QPlatformMenuItem *menuItemAt(int position) const override { return items.value(position); }
    QPlatformMenuItem *menuItemForTag(quintptr) const override { return nullptr; }
    QPlatformMenuItem *createMenuItem() const override { return new NativeItem; }
    QPlatformMenu *createSubMenu() const override { return new NativeMenu; }

    // The texts of the entries that are visible, "-" for a separator, "(x)" for a hidden one
    QString texts() const
    {
        QStringList texts;
        for (const NativeItem *item : items) {
            const QString text = item->separator ? QStringLiteral("-") : item->text;
            texts << (item->visible ? text : QStringLiteral("(%1)").arg(text));
        }
        return texts.join(QLatin1Char(' '));
    }

    static inline NativeMenu *last = nullptr;
    QList<NativeItem *> items;
    bool collapses = false;
    int shown = 0;
};

struct NativeBar : QPlatformMenuBar
{
    NativeBar() { ++count; }
    ~NativeBar() override { --count; }
    void insertMenu(QPlatformMenu *, QPlatformMenu *) override { }
    void removeMenu(QPlatformMenu *) override { }
    void syncMenu(QPlatformMenu *) override { }
    void handleReparent(QWindow *) override { }
    QPlatformMenu *menuForTag(quintptr) const override { return nullptr; }

    static inline int count = 0;
};

struct NativeTheme : QPlatformTheme
{
    explicit NativeTheme(QPlatformTheme *platform) : platform(platform) { }
    QPlatformMenu *createPlatformMenu() const override { return new NativeMenu; }
    QPlatformMenuBar *createPlatformMenuBar() const override { return new NativeBar; }
    QPlatformMenuItem *createPlatformMenuItem() const override { return new NativeItem; }
    const QPalette *palette(Palette type) const override
    {
        return platform ? platform->palette(type) : QPlatformTheme::palette(type);
    }
    const QFont *font(Font type) const override
    {
        return platform ? platform->font(type) : QPlatformTheme::font(type);
    }
    QVariant themeHint(ThemeHint hint) const override
    {
        return platform ? platform->themeHint(hint) : QPlatformTheme::themeHint(hint);
    }

    QPlatformTheme *platform;
};

class tst_MenuNative : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void cleanupTestCase();
    void initTestCase_data();
    void init();
    void groupsAreApart();
    void entriesInsertedInAGroup();
    void groupsThatEmptyAndGo();
    void nativeForOneOpening();
    void withoutGroups();
    void noScrollBar();
    void barGoesWithAnItem_data();
    void barGoesWithAnItem();

private:
    std::unique_ptr<NativeTheme> m_theme;
};

void tst_MenuNative::initTestCase()
{
    m_theme = std::make_unique<NativeTheme>(QGuiApplicationPrivate::platform_theme);
    QGuiApplicationPrivate::platform_theme = m_theme.get();
}

void tst_MenuNative::init()
{
    QTest::failOnWarning(QRegularExpression(QStringLiteral("TypeError|ReferenceError|Binding loop")));
}

void tst_MenuNative::cleanupTestCase()
{
    QGuiApplicationPrivate::platform_theme = m_theme->platform;
}

struct Menu
{
    explicit Menu(const SteppedScene &scene) : scene(scene)
    {
        popup = scene.find<QObject>(QStringLiteral("menu"));
    }
    void call(const char *function) const
    {
        QVERIFY2(QMetaObject::invokeMethod(scene.root(), function), function);
        const_cast<SteppedScene &>(scene).step(0);
        const_cast<SteppedScene &>(scene).step(0);
    }
    static QString texts()
    {
        return NativeMenu::last ? NativeMenu::last->texts() : QStringLiteral("no native menu");
    }
    // the entries the menu itself has, in the same words
    QString own() const
    {
        QStringList texts;
        for (int i = 0; i < popup->property("count").toInt(); ++i) {
            QQuickItem *item = nullptr;
            QMetaObject::invokeMethod(popup, "itemAt", Q_RETURN_ARG(QQuickItem *, item),
                                      Q_ARG(int, i));
            texts << (item->inherits("QQuickMenuSeparator") ? QStringLiteral("-")
                      : item->inherits("QQuickMenuItem")    ? item->property("text").toString()
                                                            : QStringLiteral("?"));
        }
        return texts.join(QLatin1Char(' '));
    }

    const SteppedScene &scene;
    QObject *popup = nullptr;
};

static QByteArray sceneOf(const QByteArray &content, const QByteArray &more = QByteArray())
{
    QFETCH_GLOBAL(QByteArray, level);
    return "import QtQuick.Controls\n"
           "Item { id: root; width: 300; height: 400\n" + level
            + "Component { id: entry; MenuItem {} }\n"
              "function open() { menu.open() }\nfunction close() { menu.close() }\n"
            + more + "\nMenu { id: menu; objectName: \"menu\"; popupType: Popup.Native\n" + content
            + "\n} }";
}

static const QByteArray twoGroups =
        "MenuGroup { id: first; title: \"One\"; MenuItem { text: \"a\" } MenuItem { text: \"b\" } }\n"
        "MenuGroup { id: second; title: \"Two\"; MenuItem { text: \"c\" } }\n";

void tst_MenuNative::initTestCase_data()
{
    QTest::addColumn<QByteArray>("level");
    QTest::newRow("Material 3") << QByteArray();
    QTest::newRow("Expressive") << QByteArray("Theme.styleVariant: Theme.Material3Expressive\n");
}

// A separator between two groups, and none before the first or after the last one: the
// platform shows every entry of a menu, also one with visible: false (Qt 6.11.3, found with
// this theme)
void tst_MenuNative::groupsAreApart()
{
    SteppedScene scene(sceneOf(twoGroups + "MenuItem { text: \"l\" }"));
    QVERIFY(scene.isValid());
    const Menu menu(scene);
    menu.call("open");
    QCOMPARE(NativeMenu::last->shown, 1);
    QCOMPARE(menu.texts(), QStringLiteral("a b - c - l"));
    QCOMPARE(menu.own(), menu.texts());
}

void tst_MenuNative::entriesInsertedInAGroup()
{
    SteppedScene scene(sceneOf(twoGroups,
                               "function end() { first.addItem(make(\"e\")) }\n"
                               "function begin() { second.insertItem(0, make(\"f\")) }\n"
                               "function loose() { menu.addItem(make(\"l\")) }\n"
                               "function make(text) { const item = entry.createObject(root);\n"
                               "item.text = text; return item }"));
    QVERIFY(scene.isValid());
    const Menu menu(scene);
    menu.call("open");
    for (const char *function : { "end", "begin", "loose" })
        menu.call(function);
    QCOMPARE(menu.own(), QStringLiteral("a b e - f c - l"));
    // the texts of entries made later are read when the menu is shown
    QCOMPARE(NativeMenu::last->items.size(), 8);
    menu.call("close");
    menu.call("open");
    QCOMPARE(menu.texts(), menu.own());
}

void tst_MenuNative::groupsThatEmptyAndGo()
{
    SteppedScene scene(sceneOf(twoGroups + "MenuGroup { id: third; MenuItem { text: \"d\" } }",
                               "function empty() { second.takeItem(0) }\n"
                               "function fill() { const item = entry.createObject(root, { text: \"n\" });\n"
                               "second.addItem(item) }\n"
                               "function drop() { first.destroy() }"));
    QVERIFY(scene.isValid());
    const Menu menu(scene);
    menu.call("open");
    QCOMPARE(menu.texts(), QStringLiteral("a b - c - d"));
    menu.call("empty");
    QCOMPARE(menu.texts(), QStringLiteral("a b - d"));
    menu.call("fill");
    QCOMPARE(menu.own(), QStringLiteral("a b - n - d"));
    QCOMPARE(NativeMenu::last->items.size(), 6);
    menu.call("drop");
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    scene.step(0);
    QCOMPARE(menu.own(), QStringLiteral("n - d"));
    QCOMPARE(NativeMenu::last->items.size(), 3);
}

// A tool asks for the native menu for one opening (docs/decisions/0022)
void tst_MenuNative::nativeForOneOpening()
{
    SteppedScene scene(sceneOf(twoGroups,
                               "function item() { menu.popupType = Popup.Item }\n"
                               "function native() { menu.popupType = Popup.Native }"));
    QVERIFY(scene.isValid());
    const Menu menu(scene);
    menu.call("item");
    menu.call("open");
    scene.step(1500);
    menu.call("close");
    scene.step(1500);
    scene.step(0);
    menu.call("native");
    menu.call("open");
    QCOMPARE(menu.texts(), QStringLiteral("a b - c"));
}

// Menu.grouped false: the native menu is that of the entries alone, and it may change
void tst_MenuNative::withoutGroups()
{
    SteppedScene scene(sceneOf("grouped: root.apart\nMenuItem { text: \"x\" }\n" + twoGroups
                                       + "MenuSeparator {} MenuItem { text: \"y\" }",
                               "property bool apart: false\n"
                               "function groups() { root.apart = true }\n"
                               "function none() { root.apart = false }"));
    QVERIFY(scene.isValid());
    const Menu menu(scene);
    menu.call("open");
    QCOMPARE(menu.texts(), QStringLiteral("x a b c - y"));
    QCOMPARE(menu.own(), menu.texts());
    // Changed while it is open: Qt tells the platform what an entry is that has come to an open
    // native menu, any entry, when the menu is shown the next time (6.11.3, found by test)
    menu.call("groups");
    QCOMPARE(NativeMenu::last->items.size(), 9);
    menu.call("close");
    menu.call("open");
    // the app's own separator stays beside the menu's
    QCOMPARE(menu.texts(), QStringLiteral("x - a b - c - - y"));
    QCOMPARE(menu.own(), menu.texts());
    menu.call("none");
    QCOMPARE(menu.texts(), QStringLiteral("x a b c - y"));
}

// The platform's menu scrolls by itself: the list that is not shown gets no scroll bar
void tst_MenuNative::noScrollBar()
{
    SteppedScene scene(sceneOf("Repeater { model: 40; MenuItem { text: \"a\" } }",
                               "function bar() { return menu.contentItem.ScrollBar.vertical }"));
    QVERIFY(scene.isValid());
    const Menu menu(scene);
    menu.call("open");
    QCOMPARE(NativeMenu::last->shown, 1);
    scene.step(1500);
    QVariant bar;
    QVERIFY(QMetaObject::invokeMethod(scene.root(), "bar", Q_RETURN_ARG(QVariant, bar)));
    QVERIFY(!bar.value<QQuickItem *>());
}

void tst_MenuNative::barGoesWithAnItem_data()
{
    QTest::addColumn<bool>("destroyed");
    QTest::newRow("delete") << false;
    QTest::newRow("destroy") << true;
}

// An item that goes takes the bar in it out of the window first, and Qt gives a bar that was a
// native one its height back then (6.11.3: qquickmenubar.cpp, removeNativeMenuBar()). Its surface
// and the shadow follow, whose objects are gone for QML already. init() has the messages fail.
void tst_MenuNative::barGoesWithAnItem()
{
#ifndef Q_OS_MACOS
    QSKIP("Qt has a native menu bar on macOS alone");
#endif
    QFETCH_GLOBAL(QByteArray, level);
    QFETCH(bool, destroyed);
    SteppedScene scene("import QtQuick.Controls\n"
                       "Item { id: root; width: 300; height: 400\n" + level
                       + "function drop() { holder.destroy() }\n"
                         "Item { id: holder; objectName: \"holder\"; width: 300; height: 100\n"
                         "MenuBar { objectName: \"bar\"\n"
                         "Menu { title: \"File\"; MenuItem { text: \"New\" } }\n"
                         "Menu { title: \"View\"; MenuItem { text: \"Zoom\" } } } } }");
    QVERIFY(scene.isValid());
    scene.step(0);
    QCOMPARE(NativeBar::count, 1);
    QCOMPARE(scene.find(QStringLiteral("bar"))->height(), 0.0);
    if (destroyed) {
        QVERIFY(QMetaObject::invokeMethod(scene.root(), "drop"));
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    } else {
        delete scene.find(QStringLiteral("holder"));
    }
    QCOMPARE(NativeBar::count, 0);
    scene.step(0);
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_MenuNative>(argc, argv);
}

#include "tst_menunative.moc"
