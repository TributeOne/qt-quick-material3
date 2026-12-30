// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include "menu/menugroup.h"

#include <QtGui/QCursor>
#include <QtGui/QGuiApplication>
#include <QtTest/QSignalSpy>
#include <QtCore/QRegularExpression>

using Material3::MenuGroup;

// The entries of the MenuGroups of a Menu among the menu's own (menu/menugroups.h): their
// order, whose they are, what comes and goes while the menu is open, and what is destroyed.
class tst_MenuGroup : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase_data();
    void init();
    void orderOfTheDeclaration();
    void actionsAndMenus();
    void aRepeaterBesideGroups();
    void inAPopupMenuButton();
    void insertedBeforeTheMenuHasIt();
    void insertedWhileOpen();
    void instantiatorInAGroup();
    void takenAndRemoved();
    void anEntryIsDestroyed();
    void theMenuGivesAnEntryAway();
    void theGroupIsDestroyed();
    void aGivenItemOutlivesTheGroup();
    void theMenuIsDestroyed();
    void aGroupThatComesLater();
    void looseEntriesBehindAGroup();
    void triggeredClosesTheMenu();
    void notSetApart();
};

// The menu of a scene
struct Menu
{
    explicit Menu(const SteppedScene &scene) : scene(scene)
    {
        popup = scene.find<QObject>(QStringLiteral("menu"));
    }
    void call(const char *function) const
    {
        QVERIFY2(QMetaObject::invokeMethod(scene.root(), function), function);
    }
    int count() const { return popup->property("count").toInt(); }
    QQuickItem *at(int index) const
    {
        QQuickItem *item = nullptr;
        QMetaObject::invokeMethod(popup, "itemAt", Q_RETURN_ARG(QQuickItem *, item),
                                  Q_ARG(int, index));
        return item;
    }
    // The texts of the entries; "|" for an edge and "-" for what has no text
    QString texts() const
    {
        QStringList texts;
        for (int i = 0; i < count(); ++i) {
            const QQuickItem *item = at(i);
            if (item && item->inherits("QQuickMenuItem"))
                texts << item->property("text").toString();
            else if (item && item->property("surroundings").isValid())
                texts << QStringLiteral("|");
            else
                texts << QStringLiteral("-");
        }
        return texts.join(QLatin1Char(' '));
    }
    MenuGroup *group(const char *name) const
    {
        return scene.root()->findChild<MenuGroup *>(QLatin1String(name));
    }

    const SteppedScene &scene;
    QObject *popup = nullptr;
};

static QByteArray sceneOf(const QByteArray &content, const QByteArray &more = QByteArray())
{
    QFETCH_GLOBAL(QByteArray, level);
    return "import QtQuick.Controls\n"
           "Item { id: root; width: 400; height: 600\n"
            + level
            + "Component { id: entry; MenuItem {} }\n"
           "function open() { menu.open() }\n"
            + more + "\nMenu { id: menu; objectName: \"menu\"\n" + content + "\n} }";
}

static void deleteDeferred()
{
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QCoreApplication::processEvents();
}

static const QByteArray twoGroups =
        "MenuGroup { id: first; objectName: \"first\"\n"
        "MenuItem { objectName: \"a\"; text: \"a\" } MenuItem { objectName: \"b\"; text: \"b\" } }\n"
        "MenuGroup { id: second; objectName: \"second\"; MenuItem { text: \"c\" } }\n";

// All of it with both levels: the entries are the same
void tst_MenuGroup::initTestCase_data()
{
    QTest::addColumn<QByteArray>("level");
    QTest::newRow("Material 3") << QByteArray();
    QTest::newRow("Expressive") << QByteArray("Theme.styleVariant: Theme.Material3Expressive\n");
}

void tst_MenuGroup::init()
{
    QTest::failOnWarning(QRegularExpression(QStringLiteral("TypeError|ReferenceError|Binding loop")));
}

void tst_MenuGroup::orderOfTheDeclaration()
{
    SteppedScene scene(sceneOf("MenuItem { text: \"x\" }\n" + twoGroups
                               + "MenuItem { text: \"y\" } MenuSeparator {} MenuItem { text: \"z\" }"));
    QVERIFY(scene.isValid());
    const Menu menu(scene);
    QCOMPARE(menu.texts(), QStringLiteral("x | a b | c | y - z"));
    QCOMPARE(menu.group("first")->count(), 2);
    QCOMPARE(menu.group("second")->itemAt(0), menu.at(5));
    // an entry of a group is an entry of the menu
    QCOMPARE(menu.at(2)->property("menu").value<QObject *>(), menu.popup);
    menu.call("open");
    scene.step(0);
    scene.step(400);
    QCOMPARE(menu.texts(), QStringLiteral("x | a b | c | y - z"));
}

void tst_MenuGroup::actionsAndMenus()
{
    SteppedScene scene(sceneOf("MenuGroup { objectName: \"first\"\n"
                               "Action { text: \"cut\" } MenuItem { text: \"copy\" }\n"
                               "Menu { title: \"more\"; Action { text: \"deep\" } } }\n"
                               "MenuGroup { Action { text: \"paste\" } }"));
    QVERIFY(scene.isValid());
    const Menu menu(scene);
    QCOMPARE(menu.texts(), QStringLiteral("cut copy more | paste"));
    QCOMPARE(menu.group("first")->itemAt(0), menu.at(0));
}

// The entries of a Repeater beside groups come after the groups. Not looked at: a Repeater that
// makes items again once the menu has been open. The template puts them behind the menu's first
// entry then, in a menu without groups too (Qt 6.11.3, found by test).
void tst_MenuGroup::aRepeaterBesideGroups()
{
    SteppedScene scene(sceneOf(twoGroups
                                       + "Repeater { model: root.many; MenuItem { required property int "
                                         "index; text: \"r\" + index } }",
                               "property int many: 2\nfunction more() { root.many = 3 }"));
    QVERIFY(scene.isValid());
    const Menu menu(scene);
    QCOMPARE(menu.texts(), QStringLiteral("a b | c | r0 r1"));
    menu.call("more");
    scene.step(0);
    scene.step(0);
    QCOMPARE(menu.texts(), QStringLiteral("a b | c | r0 r1 r2"));
    menu.call("open");
    scene.step(0);
    scene.step(400);
    QCOMPARE(menu.texts(), QStringLiteral("a b | c | r0 r1 r2"));
}

void tst_MenuGroup::inAPopupMenuButton()
{
    SteppedScene scene("Item { width: 400; height: 600\n"
                       "PopupMenuButton { id: button; objectName: \"button\"\n"
                       "MenuItem { text: \"x\" }\n"
                       + twoGroups + "} }");
    QVERIFY(scene.isValid());
    QObject *button = scene.find(QStringLiteral("button"));
    Menu menu(scene);
    menu.popup = button->property("menu").value<QObject *>();
    QVERIFY(menu.popup);
    QCOMPARE(menu.texts(), QStringLiteral("x | a b | c"));
}

void tst_MenuGroup::insertedBeforeTheMenuHasIt()
{
    SteppedScene scene("Item { width: 100; height: 100\n"
                       "MenuGroup { id: group; objectName: \"first\"; MenuItem { text: \"a\" }\n"
                       "Component.onCompleted: { insertItem(0, one); addItem(two) } }\n"
                       "MenuItem { id: one; text: \"0\" } MenuItem { id: two; text: \"z\" } }");
    QVERIFY(scene.isValid());
    const auto *group = scene.root()->findChild<MenuGroup *>(QStringLiteral("first"));
    QVERIFY(group);
    QCOMPARE(group->count(), 3);
    QCOMPARE(group->itemAt(0)->property("text").toString(), QStringLiteral("0"));
    QCOMPARE(group->itemAt(2)->property("text").toString(), QStringLiteral("z"));
}

void tst_MenuGroup::insertedWhileOpen()
{
    SteppedScene scene(sceneOf(
            twoGroups,
            "function add() { first.insertItem(1, entry.createObject(root, { text: \"n\" }));\n"
            "first.addItem(entry.createObject(root, { text: \"m\" }));\n"
            "second.insertItem(0, entry.createObject(root, { text: \"o\" })) }"));
    QVERIFY(scene.isValid());
    const Menu menu(scene);
    menu.call("open");
    scene.step(0);
    scene.step(400);
    QSignalSpy counted(menu.group("first"), &MenuGroup::countChanged);
    menu.call("add");
    QCOMPARE(menu.texts(), QStringLiteral("a n b m | o c"));
    QCOMPARE(counted.count(), 2);
    scene.step(0);
    scene.step(16);
    QCOMPARE(menu.texts(), QStringLiteral("a n b m | o c"));
    // it is seen: it has its look, and lies below the one before it
    const QQuickItem *added = menu.at(2);
    QVERIFY(added->property("labelItem").value<QQuickItem *>());
    scene.grab();
    QVERIFY(added->y() >= menu.at(1)->y() + menu.at(1)->height());
    QVERIFY(menu.at(3)->y() >= added->y() + added->height());
}

void tst_MenuGroup::instantiatorInAGroup()
{
    SteppedScene scene(sceneOf(
            "MenuGroup { id: first; objectName: \"first\"; MenuItem { text: \"a\" }\n"
            "Instantiator { model: root.many; delegate: MenuItem { required property int index;\n"
            "text: \"i\" + index }\n"
            "onObjectAdded: (index, object) => first.insertItem(index, object)\n"
            "onObjectRemoved: (index, object) => first.removeItem(object) } }\n"
            "MenuGroup { MenuItem { text: \"c\" } }",
            "property int many: 2\nfunction change(many: int) { root.many = many }\n"
            "function three() { root.many = 3 }\nfunction one() { root.many = 1 }"));
    QVERIFY(scene.isValid());
    const Menu menu(scene);
    QCOMPARE(menu.texts(), QStringLiteral("i0 i1 a | c"));
    menu.call("open");
    scene.step(0);
    scene.step(400);
    menu.call("three");
    QCOMPARE(menu.texts(), QStringLiteral("i0 i1 i2 a | c"));
    menu.call("one");
    deleteDeferred();
    QCOMPARE(menu.texts(), QStringLiteral("i0 a | c"));
}

void tst_MenuGroup::takenAndRemoved()
{
    SteppedScene scene(sceneOf(twoGroups));
    QVERIFY(scene.isValid());
    const Menu menu(scene);
    MenuGroup *first = menu.group("first");
    const QPointer<QQuickItem> a = first->itemAt(0);
    const QPointer<QQuickItem> b = first->itemAt(1);
    QCOMPARE(first->takeItem(0), a.data());
    QCOMPARE(menu.texts(), QStringLiteral("b | c"));
    deleteDeferred();
    QVERIFY(a);
    first->removeItem(b);
    QCOMPARE(menu.texts(), QStringLiteral("c"));
    deleteDeferred();
    QVERIFY(!b);
    QCOMPARE(first->count(), 0);
    first->addItem(a);
    QCOMPARE(menu.texts(), QStringLiteral("a | c"));
}

void tst_MenuGroup::anEntryIsDestroyed()
{
    SteppedScene scene(sceneOf(twoGroups));
    QVERIFY(scene.isValid());
    const Menu menu(scene);
    menu.call("open");
    scene.step(0);
    scene.step(400);
    QSignalSpy counted(menu.group("first"), &MenuGroup::countChanged);
    delete menu.group("first")->itemAt(0);
    QCOMPARE(menu.group("first")->count(), 1);
    QCOMPARE(counted.count(), 1);
    QCOMPARE(menu.texts(), QStringLiteral("b | c"));
    scene.step(0);
    scene.step(16);
    scene.grab();
    QCOMPARE(menu.group("first")->itemAt(0), menu.at(0));
}

// The app takes an entry of a group from the menu itself
void tst_MenuGroup::theMenuGivesAnEntryAway()
{
    SteppedScene scene(sceneOf(twoGroups, "property Item taken\n"
                                          "function take() { root.taken = menu.takeItem(0) }"));
    QVERIFY(scene.isValid());
    const Menu menu(scene);
    menu.call("take");
    scene.step(0);
    scene.step(0);
    QCOMPARE(menu.texts(), QStringLiteral("b | c"));
    QCOMPARE(menu.group("first")->count(), 1);
}

void tst_MenuGroup::theGroupIsDestroyed()
{
    SteppedScene scene(sceneOf(twoGroups));
    QVERIFY(scene.isValid());
    const Menu menu(scene);
    menu.call("open");
    scene.step(0);
    scene.step(400);
    const QPointer<QQuickItem> a = menu.group("first")->itemAt(0);
    delete menu.group("first");
    QVERIFY(!a);
    deleteDeferred();
    scene.step(16);
    scene.grab();
    QCOMPARE(menu.texts(), QStringLiteral("c"));
}

void tst_MenuGroup::aGivenItemOutlivesTheGroup()
{
    SteppedScene scene(sceneOf(twoGroups, "property Item given\n"
                                          "function give() { root.given = entry.createObject(root,\n"
                                          "{ text: \"g\" }); first.addItem(root.given) }"));
    QVERIFY(scene.isValid());
    const Menu menu(scene);
    menu.call("give");
    QCOMPARE(menu.texts(), QStringLiteral("a b g | c"));
    const QPointer<QQuickItem> given = scene.root()->property("given").value<QQuickItem *>();
    delete menu.group("first");
    deleteDeferred();
    QCOMPARE(menu.texts(), QStringLiteral("c"));
    QVERIFY(given);
    QVERIFY(!given->property("menu").value<QObject *>());
}

void tst_MenuGroup::theMenuIsDestroyed()
{
    SteppedScene scene(sceneOf(twoGroups + "MenuItem { text: \"l\" }"));
    QVERIFY(scene.isValid());
    const Menu menu(scene);
    menu.call("open");
    scene.step(0);
    scene.step(40);
    const QPointer<QQuickItem> a = menu.group("first")->itemAt(0);
    delete menu.popup;
    deleteDeferred();
    scene.step(400);
    QVERIFY(!a);
}

// A group that comes to a menu's contentData later is taken when the menu opens
void tst_MenuGroup::aGroupThatComesLater()
{
    SteppedScene scene(sceneOf("MenuItem { text: \"x\" }",
                               "Component { id: made; MenuGroup { MenuItem { text: \"l\" } } }\n"
                               "function later() { menu.contentData.push(made.createObject(menu)) }"));
    QVERIFY(scene.isValid());
    const Menu menu(scene);
    QCOMPARE(menu.texts(), QStringLiteral("x"));
    menu.call("later");
    menu.call("open");
    scene.step(0);
    QCOMPARE(menu.texts(), QStringLiteral("x | l"));
}

void tst_MenuGroup::looseEntriesBehindAGroup()
{
    SteppedScene scene(sceneOf(twoGroups,
                               "property Item loose\n"
                               "function add() { root.loose = entry.createObject(root, { text: \"l\" });\n"
                               "menu.addItem(root.loose) }\n"
                               "function drop() { menu.takeItem(menu.count - 1) }"));
    QVERIFY(scene.isValid());
    const Menu menu(scene);
    menu.call("open");
    scene.step(0);
    scene.step(400);
    menu.call("add");
    scene.step(0);
    scene.step(0);
    QCOMPARE(menu.texts(), QStringLiteral("a b | c | l"));
    menu.call("drop");
    scene.step(0);
    scene.step(0);
    QCOMPARE(menu.texts(), QStringLiteral("a b | c"));
}

void tst_MenuGroup::triggeredClosesTheMenu()
{
    SteppedScene scene(sceneOf(twoGroups));
    QVERIFY(scene.isValid());
    const Menu menu(scene);
    menu.call("open");
    scene.step(0);
    scene.step(1500);
    scene.step(0);
    QVERIFY(menu.popup->property("opened").toBool());
    QMetaObject::invokeMethod(menu.group("first")->itemAt(1), "click");
    scene.step(0);
    scene.step(400);
    scene.step(0);
    QVERIFY(!menu.popup->property("visible").toBool());
}

// Menu.grouped false: the menu is the one its entries make without a group, and it changes
// while it is open, where the current entry stays the current one
void tst_MenuGroup::notSetApart()
{
    // the entry that comes to lie below the pointer would become the current one
    QCursor::setPos(790, 790);
    SteppedScene loose(sceneOf("MenuItem { text: \"a\" } MenuItem { text: \"b\" } MenuItem { text: \"c\" }"));
    const Menu plain(loose);
    plain.call("open");
    loose.step(0);
    loose.step(1500);
    const QVariant height = plain.popup->property("height");
    const QVariant width = plain.popup->property("width");

    SteppedScene scene(sceneOf("grouped: root.apart\n"
                               "MenuGroup { title: \"A title that is wide\"; objectName: \"first\"; MenuItem { text: \"a\" } MenuItem { text: \"b\" } }\n"
                               "MenuGroup { title: \"t\"; id: second; MenuItem { text: \"c\" } }",
                               "property bool apart: false\n"
                               "function toggle() { root.apart = !root.apart }\n"
                               "function add() { second.addItem(entry.createObject(root, { text: \"d\" })) }"));
    QVERIFY(scene.isValid());
    const Menu menu(scene);
    QCOMPARE(menu.texts(), QStringLiteral("a b c"));
    menu.call("open");
    scene.step(0);
    scene.step(1500);
    scene.step(0);
    QCOMPARE(menu.popup->property("height"), height);
    QCOMPARE(menu.popup->property("width"), width);

    menu.popup->setProperty("currentIndex", 2);
    menu.call("toggle");
    scene.step(0);
    QCOMPARE(menu.texts(), QStringLiteral("a b | c"));
    QCOMPARE(menu.at(menu.popup->property("currentIndex").toInt()), menu.at(3));
    QVERIFY(menu.popup->property("height").toDouble() > height.toDouble());
    menu.call("toggle");
    deleteDeferred();
    scene.step(0);
    QCOMPARE(menu.texts(), QStringLiteral("a b c"));
    QCOMPARE(menu.popup->property("currentIndex").toInt(), 2);
    QVERIFY(menu.at(2)->property("highlighted").toBool());
    QCOMPARE(menu.popup->property("height"), height);
    QCOMPARE(menu.popup->property("width"), width);
    // the groups go on taking entries
    menu.call("add");
    QCOMPARE(menu.texts(), QStringLiteral("a b c d"));
    menu.call("toggle");
    QCOMPARE(menu.texts(), QStringLiteral("a b | c d"));
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_MenuGroup>(argc, argv);
}

#include "tst_menugroup.moc"
