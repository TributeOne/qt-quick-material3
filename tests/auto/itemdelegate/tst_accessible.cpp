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

// The style's ItemDelegate as assistive technology sees it: a list item named by its text,
// selected while it is highlighted (list_tile.dart:1003). Qt Quick Controls gives a control
// its role and its name only while accessibility is in use, so this is a program of its own
// that switches it on before anything is loaded.
class tst_ItemDelegateAccessible : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void roleNameAndSelected();
    void checkable();
    void notInteractive();

private:
    std::unique_ptr<QQuickItem> create(const QByteArray &qml);

    QQuickView m_view;
};

void tst_ItemDelegateAccessible::initTestCase()
{
    QAccessible::setActive(true);
    m_view.resize(400, 200);
    m_view.show();
    QVERIFY(QTest::qWaitForWindowExposed(&m_view));
}

std::unique_ptr<QQuickItem> tst_ItemDelegateAccessible::create(const QByteArray &qml)
{
    QQmlComponent component(m_view.engine());
    // The control of the style, as an app gets it
    component.setData("import QtQuick\nimport QtQuick.Controls\n" + qml, QUrl());
    std::unique_ptr<QQuickItem> item(qobject_cast<QQuickItem *>(component.create()));
    if (!item) {
        qWarning() << component.errorString();
        return nullptr;
    }
    item->setParentItem(m_view.contentItem());
    return item;
}

void tst_ItemDelegateAccessible::roleNameAndSelected()
{
    const std::unique_ptr<QQuickItem> delegate = create(
            "ItemDelegate { width: 360; text: \"Inbox\"; icon.name: \"inbox\" }");
    QVERIFY(delegate);
    // the style's control, not the fallback's
    QVERIFY(QQmlProperty(delegate.get(), QStringLiteral("labelItem")).isValid());
    QAccessibleInterface *interface = QAccessible::queryAccessibleInterface(delegate.get());
    QVERIFY(interface);
    QCOMPARE(interface->role(), QAccessible::ListItem);
    QCOMPARE(interface->text(QAccessible::Name), QStringLiteral("Inbox"));
    QVERIFY(interface->state().focusable);
    QVERIFY(interface->state().selectable);
    QVERIFY(!interface->state().selected);
    QVERIFY(!interface->state().disabled);
    // neither the line of the text nor the icon is an element beside the delegate
    QCOMPARE(interface->childCount(), 0);

    QVERIFY(QQmlProperty::write(delegate.get(), QStringLiteral("highlighted"), true));
    QVERIFY(interface->state().selected);
    QCOMPARE(interface->role(), QAccessible::ListItem);
    QVERIFY(QQmlProperty::write(delegate.get(), QStringLiteral("highlighted"), false));
    QVERIFY(!interface->state().selected);

    QVERIFY(QQmlProperty::write(delegate.get(), QStringLiteral("text"), QStringLiteral("Sent")));
    QCOMPARE(interface->text(QAccessible::Name), QStringLiteral("Sent"));

    delegate->setEnabled(false);
    QVERIFY(interface->state().disabled);
}

void tst_ItemDelegateAccessible::checkable()
{
    const std::unique_ptr<QQuickItem> delegate =
            create("ItemDelegate { width: 360; text: \"Starred\"; checkable: true }");
    QVERIFY(delegate);
    QAccessibleInterface *interface = QAccessible::queryAccessibleInterface(delegate.get());
    QVERIFY(interface);
    QVERIFY(interface->state().checkable);
    QVERIFY(!interface->state().checked);
    QVERIFY(QQmlProperty::write(delegate.get(), QStringLiteral("checked"), true));
    QVERIFY(interface->state().checked);
    QCOMPARE(interface->role(), QAccessible::ListItem);
}

// interactive false: still a list item and enabled, but no longer focusable, and no action
// clicks it (the source's tile without onTap has no button semantics, list_tile.dart:1002)
void tst_ItemDelegateAccessible::notInteractive()
{
    const std::unique_ptr<QQuickItem> delegate =
            create("ItemDelegate { width: 360; text: \"Format\"; interactive: false }");
    QVERIFY(delegate);
    QAccessibleInterface *interface = QAccessible::queryAccessibleInterface(delegate.get());
    QVERIFY(interface);
    QCOMPARE(interface->role(), QAccessible::ListItem);
    QCOMPARE(interface->text(QAccessible::Name), QStringLiteral("Format"));
    QVERIFY(!interface->state().disabled);
    QVERIFY(!interface->state().focusable);
    QAccessibleActionInterface *actions = interface->actionInterface();
    const QStringList names = actions ? actions->actionNames() : QStringList();
    QVERIFY(!names.contains(QAccessibleActionInterface::pressAction()));
    QVERIFY(!names.contains(QAccessibleActionInterface::setFocusAction()));

    QVERIFY(QQmlProperty::write(delegate.get(), QStringLiteral("interactive"), true));
    QVERIFY(interface->state().focusable);
}

int main(int argc, char **argv)
{
    QGuiApplication app(argc, argv);
    QQuickStyle::setStyle(QStringLiteral("Material3"));
    tst_ItemDelegateAccessible test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_accessible.moc"
