// SPDX-License-Identifier: BSD-3-Clause
#include <QtQuickControls2/QQuickStyle>
#include <QtQuick/QQuickItem>
#include <QtQuick/QQuickView>
#include <QtQml/QQmlComponent>
#include <QtQml/QQmlEngine>
#include <QtGui/QAccessible>
#include <QtGui/QGuiApplication>
#include <QtTest/QTest>

#include <memory>

// The bottom app bar as assistive technology sees it: a tool bar, the role Qt's template has,
// as the app bar, and what is in it is found below it. The source's bar has no semantics of
// its own (bottom_app_bar.dart:192-249). Qt Quick Controls gives a control its role only
// while accessibility is in use, so this is a program of its own that switches it on before
// anything is loaded.
class tst_BottomAppBarAccessible : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void bar();

private:
    std::unique_ptr<QQuickItem> create(const QByteArray &qml);

    QQuickView m_view;
};

void tst_BottomAppBarAccessible::initTestCase()
{
    QAccessible::setActive(true);
    m_view.resize(360, 200);
    m_view.show();
    QVERIFY(QTest::qWaitForWindowExposed(&m_view));
}

std::unique_ptr<QQuickItem> tst_BottomAppBarAccessible::create(const QByteArray &qml)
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

void tst_BottomAppBarAccessible::bar()
{
    const std::unique_ptr<QQuickItem> bar = create(
            "BottomAppBar { width: 360; Accessible.name: \"Player\"\n"
            "IconButton { icon.name: \"menu\"; text: \"Menu\" } }");
    QVERIFY(bar);
    QAccessibleInterface *interface = QAccessible::queryAccessibleInterface(bar.get());
    QVERIFY(interface);
    QCOMPARE(interface->role(), QAccessible::ToolBar);
    QCOMPARE(interface->text(QAccessible::Name), QStringLiteral("Player"));

    // its one element is the button: neither the fill nor the content's item is one
    QCOMPARE(interface->childCount(), 1);
    QAccessibleInterface *button = interface->child(0);
    QVERIFY(button);
    QCOMPARE(button->role(), QAccessible::Button);
    QCOMPARE(button->text(QAccessible::Name), QStringLiteral("Menu"));
}

int main(int argc, char **argv)
{
    QGuiApplication app(argc, argv);
    QQuickStyle::setStyle(QStringLiteral("Material3"));
    tst_BottomAppBarAccessible test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_bottomappbaraccessible.moc"
