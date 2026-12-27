// SPDX-License-Identifier: BSD-3-Clause
#include <QtQuickControls2/QQuickStyle>
#include <QtQuick/QQuickItem>
#include <QtQuick/QQuickView>
#include <QtQml/QQmlComponent>
#include <QtQml/QQmlEngine>
#include <QtQml/QQmlProperty>
#include <QtGui/QAccessible>
#include <QtGui/QGuiApplication>
#include <QtTest/QTest>

#include <memory>

// A FloatingActionButtonMenu as assistive technology sees it: its button, a button that is
// checked or not (the origin's is a toggleable, compose material3:
// FloatingActionButtonMenu.kt:548-553), named by its text; its items, buttons named by their
// labels (a clickable surface, :350-381), which are there only while they are shown
// (:665-711); and the menu itself no element (a layout, :126-191, 222-226). Qt Quick Controls
// gives a control its role and its name only while accessibility is in use, so this is a
// program of its own that switches it on before anything is loaded.
class tst_FabMenuAccessible : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void toggleButton_data();
    void toggleButton();
    void toggleButtonOnIos();
    void items();
    void itemsOfACollapsedMenu();
    void menuIsNoElement();

private:
    std::unique_ptr<QQuickItem> create(const QByteArray &qml);

    QQuickView m_view;
};

void tst_FabMenuAccessible::initTestCase()
{
    QAccessible::setActive(true);
    m_view.resize(400, 500);
    m_view.show();
    QVERIFY(QTest::qWaitForWindowExposed(&m_view));
}

std::unique_ptr<QQuickItem> tst_FabMenuAccessible::create(const QByteArray &qml)
{
    QQmlComponent component(m_view.engine());
    component.setData("import QtQuick\nimport Material3\n" + qml, QUrl());
    std::unique_ptr<QQuickItem> item(qobject_cast<QQuickItem *>(component.create()));
    if (!item) {
        qWarning() << component.errorString();
        return nullptr;
    }
    item->setParentItem(m_view.contentItem());
    return item;
}

static QByteArray menuSource(bool expanded)
{
    return QByteArray("FloatingActionButtonMenu {\nexpanded: fab.checked\n"
              "button: ToggleFloatingActionButton { id: fab; objectName: \"fab\"\n"
              "icon.name: \"add\"; checkedIconName: \"close\"; text: \"Toggle menu\"\n"
              "checked: parent.checkedAtFirst }\n"
              "property bool checkedAtFirst: ")
            + (expanded ? "true" : "false")
            + "\n"
              "FloatingActionButtonMenuItem { text: \"Reply\"; icon.name: \"reply\" }\n"
              "FloatingActionButtonMenuItem { text: \"Forward\"; icon.name: \"forward\" }\n}";
}

// The element with a name below an element, whether it says that it is seen or not
static QAccessibleInterface *named(QAccessibleInterface *interface, const QString &name)
{
    if (!interface)
        return nullptr;
    if (interface->text(QAccessible::Name) == name)
        return interface;
    for (int i = 0; i < interface->childCount(); ++i) {
        if (QAccessibleInterface *found = named(interface->child(i), name))
            return found;
    }
    return nullptr;
}

static QQuickItem *itemAt(QQuickItem *menu, int index)
{
    QQuickItem *item = nullptr;
    QMetaObject::invokeMethod(menu, "itemAt", Q_RETURN_ARG(QQuickItem *, item), Q_ARG(int, index));
    return item;
}

void tst_FabMenuAccessible::toggleButton_data()
{
    QTest::addColumn<QByteArray>("more");

    QTest::newRow("baseline") << QByteArray();
    QTest::newRow("medium") << QByteArray("sizeVariant: ToggleFloatingActionButton.Medium; ");
    QTest::newRow("large") << QByteArray("sizeVariant: ToggleFloatingActionButton.Large; ");
    QTest::newRow("expressive") << QByteArray("Theme.styleVariant: Theme.Material3Expressive; ");
}

void tst_FabMenuAccessible::toggleButton()
{
    QFETCH(QByteArray, more);

    const std::unique_ptr<QQuickItem> fab =
            create("ToggleFloatingActionButton { " + more
                   + "icon.name: \"add\"; checkedIconName: \"close\"; text: \"Toggle menu\" }");
    QVERIFY(fab);
    QAccessibleInterface *interface = QAccessible::queryAccessibleInterface(fab.get());
    QVERIFY(interface);
    QCOMPARE(interface->role(), QAccessible::Button);
    QCOMPARE(interface->text(QAccessible::Name), QStringLiteral("Toggle menu"));
    QVERIFY(interface->state().focusable);
    QVERIFY(!interface->state().disabled);
    // the icon is no element beside the button
    QCOMPARE(interface->childCount(), 0);
    // told as a button that is selected or not is (accessibility/TellsChecked.qml): checked,
    // of one that can be, on every platform but iOS
    QVERIFY(interface->state().checkable);
    QVERIFY(!interface->state().checked);
    QVERIFY(!interface->state().selected);
    QVERIFY(QQmlProperty::write(fab.get(), QStringLiteral("checked"), true));
    QVERIFY(interface->state().checked);
    QVERIFY(interface->state().selected);
    QCOMPARE(interface->role(), QAccessible::Button);
    QVERIFY(QQmlProperty::write(fab.get(), QStringLiteral("checked"), false));
    QVERIFY(!interface->state().checked);
    QVERIFY(!interface->state().selected);
    // the action of a button
    QVERIFY(interface->actionInterface());
    interface->actionInterface()->doAction(QAccessibleActionInterface::pressAction());
    QVERIFY(fab->property("checked").toBool());
    QVERIFY(interface->state().checked);

    fab->setEnabled(false);
    QVERIFY(interface->state().disabled);
}

// iOS hears selected and would hear checked beside it: there the button is not checkable
// (accessibility/TellsChecked.qml)
void tst_FabMenuAccessible::toggleButtonOnIos()
{
    const std::unique_ptr<QQuickItem> fab =
            create("ToggleFloatingActionButton { text: \"Toggle menu\"; checked: true }");
    QVERIFY(fab);
    QObject *tellsChecked = nullptr;
    const QObjectList children = fab->children();
    for (QObject *child : children) {
        if (child->property("checkable").isValid() && child->property("selected").isValid()
            && child->property("control").isValid())
            tellsChecked = child;
    }
    QVERIFY(tellsChecked);
    QAccessibleInterface *interface = QAccessible::queryAccessibleInterface(fab.get());
    QVERIFY(interface);
    QVERIFY(interface->state().checkable && interface->state().checked);
    QVERIFY(tellsChecked->setProperty("checkable", false));
    QVERIFY(!interface->state().checkable);
    QVERIFY(!interface->state().checked);
    QVERIFY(interface->state().selected);
    // and the template does not write its own over it with the next change
    QVERIFY(QQmlProperty::write(fab.get(), QStringLiteral("checked"), false));
    QVERIFY(!interface->state().checkable);
    QVERIFY(!interface->state().checked);
    QVERIFY(!interface->state().selected);
}

void tst_FabMenuAccessible::items()
{
    const std::unique_ptr<QQuickItem> menu = create(menuSource(true));
    QVERIFY(menu);
    QCOMPARE(menu->property("shownCount").toInt(), 2);
    const QStringList names { QStringLiteral("Reply"), QStringLiteral("Forward") };
    for (int i = 0; i < 2; ++i) {
        QAccessibleInterface *interface =
                QAccessible::queryAccessibleInterface(itemAt(menu.get(), i));
        QVERIFY(interface);
        QCOMPARE(interface->role(), QAccessible::Button);
        QCOMPARE(interface->text(QAccessible::Name), names.at(i));
        QVERIFY(interface->state().focusable);
        QVERIFY(!interface->state().invisible);
        QVERIFY(!interface->state().checkable);
        // neither the label nor the icon is an element beside the item
        QCOMPARE(interface->childCount(), 0);
    }
    QAccessibleInterface *fab = QAccessible::queryAccessibleInterface(
            menu->findChild<QQuickItem *>(QStringLiteral("fab")));
    QVERIFY(fab);
    QVERIFY(fab->state().checked);
}

// An item that is not shown is not there for assistive technology (:665-711)
void tst_FabMenuAccessible::itemsOfACollapsedMenu()
{
    const std::unique_ptr<QQuickItem> menu = create(menuSource(false));
    QVERIFY(menu);
    QCOMPARE(menu->property("shownCount").toInt(), 0);
    for (int i = 0; i < 2; ++i) {
        QQuickItem *item = itemAt(menu.get(), i);
        QVERIFY(item);
        QVERIFY(!item->isVisible());
        QAccessibleInterface *interface = QAccessible::queryAccessibleInterface(item);
        QVERIFY(interface);
        QVERIFY(interface->state().invisible);
    }
    // and none is among what the window offers, where its button is
    QAccessibleInterface *window = QAccessible::queryAccessibleInterface(&m_view);
    QVERIFY(window);
    // Qt lists what is not visible too, and says of it that it is not seen: that is what
    // "not there" is for assistive technology, which the platforms then leave out
    QAccessibleInterface *button = named(window, QStringLiteral("Toggle menu"));
    QVERIFY(button && !button->state().invisible);
    for (const QString &name : { QStringLiteral("Reply"), QStringLiteral("Forward") }) {
        QAccessibleInterface *item = named(window, name);
        QVERIFY(item);
        QVERIFY(item->state().invisible);
    }
    // expanded, they are seen
    QVERIFY(QQmlProperty::write(menu->findChild<QQuickItem *>(QStringLiteral("fab")),
                                QStringLiteral("checked"), true));
    QTRY_COMPARE(menu->property("shownCount").toInt(), 2);
    QTRY_VERIFY(!menu->property("moving").toBool());
    for (const QString &name : { QStringLiteral("Reply"), QStringLiteral("Forward") }) {
        QAccessibleInterface *item = named(window, name);
        QVERIFY(item);
        QVERIFY(!item->state().invisible);
    }
}

void tst_FabMenuAccessible::menuIsNoElement()
{
    const std::unique_ptr<QQuickItem> menu = create(menuSource(true));
    QVERIFY(menu);
    QVERIFY(!QAccessible::queryAccessibleInterface(menu.get()));
}

int main(int argc, char **argv)
{
    QGuiApplication app(argc, argv);
    QQuickStyle::setStyle(QStringLiteral("Material3"));
    tst_FabMenuAccessible test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_accessible.moc"
