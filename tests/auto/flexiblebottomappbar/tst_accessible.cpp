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

// The docked toolbar as assistive technology sees it: a tool bar, the role Qt's template
// has, as the style's BottomAppBar, and what is in it is found below it. The origin's bar
// has no semantics of its own (compose material3: AppBar.kt:1357-1388). Qt Quick Controls
// gives a control its role only while accessibility is in use, so this is a program of its
// own that switches it on before anything is loaded.
class tst_FlexibleBottomAppBarAccessible : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void bar();

private:
    QQuickView m_view;
};

void tst_FlexibleBottomAppBarAccessible::initTestCase()
{
    QAccessible::setActive(true);
    m_view.resize(360, 200);
    m_view.show();
    QVERIFY(QTest::qWaitForWindowExposed(&m_view));
}

void tst_FlexibleBottomAppBarAccessible::bar()
{
    QQmlComponent component(m_view.engine());
    component.setData("import QtQuick\nimport Material3\n"
                      "FlexibleBottomAppBar { width: 360; Accessible.name: \"Actions\"\n"
                      "IconButton { icon.name: \"edit\"; text: \"Edit\" }\n"
                      "IconButton { icon.name: \"share\"; text: \"Share\"; visible: false }\n"
                      "IconButton { icon.name: \"more_vert\"; text: \"More\" } }",
                      QUrl());
    const std::unique_ptr<QQuickItem> bar(qobject_cast<QQuickItem *>(component.create()));
    QVERIFY2(bar, qPrintable(component.errorString()));
    bar->setParentItem(m_view.contentItem());
    QAccessibleInterface *interface = QAccessible::queryAccessibleInterface(bar.get());
    QVERIFY(interface);
    QCOMPARE(interface->role(), QAccessible::ToolBar);
    QCOMPARE(interface->text(QAccessible::Name), QStringLiteral("Actions"));
    // its elements are the buttons: neither the fill nor the row of the content is one
    QCOMPARE(interface->childCount(), 3);
    const QStringList names { QStringLiteral("Edit"), QStringLiteral("Share"),
                              QStringLiteral("More") };
    for (int i = 0; i < 3; ++i) {
        QAccessibleInterface *button = interface->child(i);
        QVERIFY(button);
        QCOMPARE(button->role(), QAccessible::Button);
        QCOMPARE(button->text(QAccessible::Name), names.at(i));
        // the one the app has hidden says so
        QCOMPARE(bool(button->state().invisible), i == 1);
    }
}

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    QQuickStyle::setStyle(QStringLiteral("Material3"));
    tst_FlexibleBottomAppBarAccessible test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_accessible.moc"
