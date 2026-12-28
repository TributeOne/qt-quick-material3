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

// A MaterialButtonGroup as assistive technology sees it: its buttons are what they are
// outside a group, the group itself is no element (the origin's is a layout without
// semantics, compose material3: ButtonGroup.kt:154-175), a button that does not fit is not
// there, and the indicator of what does not fit is a button named "More options"
// (ButtonGroup.kt:304, 326-329). Qt Quick Controls gives a control its role and its name only
// while accessibility is in use, so this is a program of its own that switches it on before
// anything is loaded.
class tst_ButtonGroupAccessible : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void buttonsAreWhatTheyAre_data();
    void buttonsAreWhatTheyAre();
    void toggleButtonsOfAConnectedGroup();
    void overflow();

private:
    std::unique_ptr<QQuickItem> create(const QByteArray &qml);

    QQuickView m_view;
};

void tst_ButtonGroupAccessible::initTestCase()
{
    QAccessible::setActive(true);
    m_view.resize(500, 200);
    m_view.show();
    QVERIFY(QTest::qWaitForWindowExposed(&m_view));
}

std::unique_ptr<QQuickItem> tst_ButtonGroupAccessible::create(const QByteArray &qml)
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

static QAccessibleInterface *interfaceOf(QQuickItem *item)
{
    return QAccessible::queryAccessibleInterface(item);
}

void tst_ButtonGroupAccessible::buttonsAreWhatTheyAre_data()
{
    QTest::addColumn<QByteArray>("group");

    QTest::newRow("standard") << QByteArray("MaterialButtonGroup { ");
    QTest::newRow("connected") << QByteArray("MaterialButtonGroup { connected: true; ");
    QTest::newRow("expressive")
            << QByteArray("MaterialButtonGroup { Theme.styleVariant: Theme.Material3Expressive; ");
}

void tst_ButtonGroupAccessible::buttonsAreWhatTheyAre()
{
    QFETCH(QByteArray, group);

    const std::unique_ptr<QQuickItem> item = create(
            group
            + "\nFilledButton { text: \"Reply\" }\n"
              "OutlinedButton { text: \"Forward\" }\n"
              "TextButton { text: \"Later\"; enabled: false }\n"
              "IconButton { icon.name: \"archive\"; tooltip: \"Archive\" } }");
    QVERIFY(item);
    QMetaObject::invokeMethod(item.get(), "forceLayout");
    const QList<QQuickItem *> buttons = item->childItems();
    QCOMPARE(buttons.size(), 4);
    const QStringList names { QStringLiteral("Reply"), QStringLiteral("Forward"),
                              QStringLiteral("Later"), QStringLiteral("Archive") };
    for (int i = 0; i < 4; ++i) {
        QAccessibleInterface *interface = interfaceOf(buttons.at(i));
        QVERIFY(interface);
        QCOMPARE(interface->role(), QAccessible::Button);
        QCOMPARE(interface->text(QAccessible::Name), names.at(i));
        QCOMPARE(bool(interface->state().disabled), i == 2);
        QVERIFY(!interface->state().invisible);
        QVERIFY(!interface->state().checkable);
    }
    // the group is no element between the window and its buttons
    QAccessibleInterface *own = interfaceOf(item.get());
    QVERIFY(!own);
    // a pressed button, which grows, is the same button
    QVERIFY(QQmlProperty::write(buttons.at(0), QStringLiteral("down"), true));
    QCOMPARE(interfaceOf(buttons.at(0))->role(), QAccessible::Button);
    QCOMPARE(interfaceOf(buttons.at(0))->text(QAccessible::Name), QStringLiteral("Reply"));
}

// The toggle buttons of the style, selected or not (buttons/ButtonToggle.qml); the shapes the
// group gives them tell nothing
void tst_ButtonGroupAccessible::toggleButtonsOfAConnectedGroup()
{
    const std::unique_ptr<QQuickItem> item = create(
            "MaterialButtonGroup { connected: true\n"
            "Theme.styleVariant: Theme.Material3Expressive\n"
            "FilledButton { text: \"Bold\"; checkable: true; checked: true }\n"
            "FilledButton { text: \"Italic\"; checkable: true }\n"
            "OutlinedButton { text: \"Underlined\"; checkable: true }\n"
            "ElevatedButton { text: \"Struck\"; checkable: true } }");
    QVERIFY(item);
    QMetaObject::invokeMethod(item.get(), "forceLayout");
    const QList<QQuickItem *> buttons = item->childItems();
    QCOMPARE(buttons.size(), 4);
    const QStringList names { QStringLiteral("Bold"), QStringLiteral("Italic"),
                              QStringLiteral("Underlined"), QStringLiteral("Struck") };
    for (int i = 0; i < 4; ++i) {
        QAccessibleInterface *interface = interfaceOf(buttons.at(i));
        QVERIFY(interface);
        QCOMPARE(interface->role(), QAccessible::Button);
        QCOMPARE(interface->text(QAccessible::Name), names.at(i));
        QVERIFY(interface->state().checkable);
        QCOMPARE(bool(interface->state().checked), i == 0);
        QCOMPARE(bool(interface->state().selected), i == 0);
    }
    QVERIFY(QQmlProperty::write(buttons.at(1), QStringLiteral("checked"), true));
    QVERIFY(interfaceOf(buttons.at(1))->state().checked);
    QVERIFY(interfaceOf(buttons.at(1))->state().selected);
    QVERIFY(QQmlProperty::write(buttons.at(0), QStringLiteral("checked"), false));
    QVERIFY(!interfaceOf(buttons.at(0))->state().checked);
    QVERIFY(!interfaceOf(buttons.at(0))->state().selected);
}

void tst_ButtonGroupAccessible::overflow()
{
    const std::unique_ptr<QQuickItem> item = create(
            "MaterialButtonGroup { width: 170\n"
            "FilledButton { text: \"Reply\" }\n"
            "FilledButton { text: \"Forward\" }\n"
            "FilledButton { text: \"Archive\"; checkable: true } }");
    QVERIFY(item);
    QMetaObject::invokeMethod(item.get(), "forceLayout");
    const int shown = item->property("visibleCount").toInt();
    QVERIFY(shown >= 1 && shown < 3);
    const QList<QQuickItem *> children = item->childItems();
    // a button that does not fit is not there
    for (int i = 0; i < 3; ++i) {
        QAccessibleInterface *interface = interfaceOf(children.at(i));
        QVERIFY(interface);
        QCOMPARE(bool(interface->state().invisible), i >= shown);
    }
    auto *indicator = item->property("overflowItem").value<QQuickItem *>();
    QVERIFY(indicator);
    QAccessibleInterface *interface = interfaceOf(indicator);
    QVERIFY(interface);
    QCOMPARE(interface->role(), QAccessible::Button);
    QCOMPARE(interface->text(QAccessible::Name), QStringLiteral("More options"));
    QVERIFY(!interface->state().invisible);
    QVERIFY(interface->state().focusable);

    // its menu names the buttons that do not fit
    QVERIFY(QMetaObject::invokeMethod(item.get(), "openMenu"));
    QObject *menu = item->property("menu").value<QObject *>();
    QVERIFY(menu);
    QTRY_VERIFY(menu->property("opened").toBool());
    QCOMPARE(menu->property("count").toInt(), 3 - shown);
    QQuickItem *entry = nullptr;
    QVERIFY(QMetaObject::invokeMethod(menu, "itemAt", Q_RETURN_ARG(QQuickItem *, entry),
                                      Q_ARG(int, 3 - shown - 1)));
    QVERIFY(entry);
    QAccessibleInterface *entryInterface = interfaceOf(entry);
    QVERIFY(entryInterface);
    QCOMPARE(entryInterface->role(), QAccessible::MenuItem);
    QCOMPARE(entryInterface->text(QAccessible::Name), QStringLiteral("Archive"));
    QVERIFY(QMetaObject::invokeMethod(menu, "close"));
    QTRY_VERIFY(!menu->property("visible").toBool());

    // with room for all of them they are there again, and the indicator is not
    item->setWidth(600);
    QMetaObject::invokeMethod(item.get(), "forceLayout");
    QCOMPARE(item->property("visibleCount").toInt(), 3);
    for (int i = 0; i < 3; ++i)
        QVERIFY(!interfaceOf(children.at(i))->state().invisible);
    QVERIFY(interfaceOf(indicator)->state().invisible);
}

int main(int argc, char **argv)
{
    QGuiApplication app(argc, argv);
    QQuickStyle::setStyle(QStringLiteral("Material3"));
    tst_ButtonGroupAccessible test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_accessible.moc"
