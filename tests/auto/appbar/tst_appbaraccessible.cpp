// SPDX-License-Identifier: BSD-3-Clause
#include <QtQuickControls2/QQuickStyle>
#include <QtQuick/QQuickItem>
#include <QtQuick/QQuickView>
#include <QtQml/QQmlComponent>
#include <QtQml/QQmlEngine>
#include <QtQml/QQmlProperty>
#include <QtGui/QAccessible>
#include <QtGui/QGuiApplication>
#include <QtGui/QStyleHints>
#include <QtTest/QTest>

#include <memory>

// The app bar as assistive technology sees it: a tool bar (the source's
// Semantics(container: true), app_bar.dart:1253-1254) with its title as a heading
// (app_bar.dart:1097-1107) and its back button as a button named "Back", the source's
// backButtonTooltip (material_localizations.dart:1077; action_buttons.dart:200-202), or a
// close button named "Close" (material_localizations.dart:1083; action_buttons.dart:
// 269-271). Qt Quick Controls gives a control its role and its name only while
// accessibility is in use, so this is a program of its own that switches it on before
// anything is loaded.
class tst_AppBarAccessible : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void bar();
    void ownBackButton();
    void order();

private:
    std::unique_ptr<QQuickItem> create(const QByteArray &qml);
    static QAccessibleInterface *findChild(QAccessibleInterface *parent, QAccessible::Role role);

    QQuickView m_view;
};

void tst_AppBarAccessible::initTestCase()
{
    QAccessible::setActive(true);
    m_view.resize(360, 200);
    m_view.show();
    QVERIFY(QTest::qWaitForWindowExposed(&m_view));
}

std::unique_ptr<QQuickItem> tst_AppBarAccessible::create(const QByteArray &qml)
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

// The first shown element below parent, at any depth, that has the role
QAccessibleInterface *tst_AppBarAccessible::findChild(QAccessibleInterface *parent,
                                                      QAccessible::Role role)
{
    for (int i = 0; i < parent->childCount(); ++i) {
        QAccessibleInterface *child = parent->child(i);
        // Qt keeps a hidden item in the tree with the state invisible; the bar's own
        // button that is not in use is one
        if (!child || child->state().invisible)
            continue;
        if (child->role() == role)
            return child;
        if (QAccessibleInterface *found = findChild(child, role))
            return found;
    }
    return nullptr;
}

void tst_AppBarAccessible::bar()
{
    const std::unique_ptr<QQuickItem> bar = create(
            "AppBar { width: 360; title: \"Settings\"; canPop: true }");
    QVERIFY(bar);
    QAccessibleInterface *interface = QAccessible::queryAccessibleInterface(bar.get());
    QVERIFY(interface);
    QCOMPARE(interface->role(), QAccessible::ToolBar);

    QAccessibleInterface *title = findChild(interface, QAccessible::Heading);
    QVERIFY(title);
    QCOMPARE(title->text(QAccessible::Name), QStringLiteral("Settings"));

    QAccessibleInterface *back = findChild(interface, QAccessible::Button);
    QVERIFY(back);
    QCOMPARE(back->text(QAccessible::Name), QStringLiteral("Back"));

    // the close button of a fullscreen dialog in its place
    QVERIFY(QQmlProperty::write(bar.get(), QStringLiteral("fullscreenDialog"), true));
    QAccessibleInterface *close = findChild(interface, QAccessible::Button);
    QVERIFY(close);
    QCOMPARE(close->text(QAccessible::Name), QStringLiteral("Close"));

    // without a way back there is no button
    QVERIFY(QQmlProperty::write(bar.get(), QStringLiteral("canPop"), false));
    QCOMPARE(findChild(interface, QAccessible::Button), nullptr);
}

void tst_AppBarAccessible::ownBackButton()
{
    const std::unique_ptr<QQuickItem> button = create("BackButton {}");
    QVERIFY(button);
    QAccessibleInterface *interface = QAccessible::queryAccessibleInterface(button.get());
    QVERIFY(interface);
    QCOMPARE(interface->role(), QAccessible::Button);
    QCOMPARE(interface->text(QAccessible::Name), QStringLiteral("Back"));
    QVERIFY(interface->state().focusable);
}

static void collect(QAccessibleInterface *parent, QStringList *names)
{
    for (int i = 0; i < parent->childCount(); ++i) {
        QAccessibleInterface *child = parent->child(i);
        if (!child || child->state().invisible)
            continue;
        if (child->role() == QAccessible::Button)
            names->append(child->text(QAccessible::Name));
        collect(child, names);
    }
}

// The app's own leading item comes before the title's and the actions (the slots of
// NavigationToolbar, flutter 3.47.9: widgets/navigation_toolbar.dart:70-74), for assistive
// technology and for the Tab key, also when it comes after them
void tst_AppBarAccessible::order()
{
    const Qt::TabFocusBehavior before = QGuiApplication::styleHints()->tabFocusBehavior();
    QGuiApplication::styleHints()->setTabFocusBehavior(Qt::TabFocusAllControls);
    const std::unique_ptr<QQuickItem> bar = create(
            "AppBar { id: bar; width: 360\n"
            "property Item menu: IconButton { text: \"Menu\"; parent: null }\n"
            "property Item other: IconButton { text: \"Other\"; parent: null }\n"
            "leading: IconButton { text: \"First\" }\n"
            "titleContent: IconButton { text: \"Title\" }\n"
            "IconButton { text: \"Search\" }\nIconButton { text: \"More\" } }");
    QVERIFY(bar);
    QAccessibleInterface *interface = QAccessible::queryAccessibleInterface(bar.get());
    const auto names = [interface] {
        QStringList list;
        collect(interface, &list);
        return list;
    };
    const auto tabs = [&bar] {
        QStringList list;
        const QQuickItem *item = bar.get();
        for (int i = 0; i < 4; ++i) {
            item = const_cast<QQuickItem *>(item)->nextItemInFocusChain();
            list.append(item->property("text").toString());
        }
        return list;
    };
    const QStringList own { QStringLiteral("First"), QStringLiteral("Title"),
                            QStringLiteral("Search"), QStringLiteral("More") };
    QCOMPARE(names(), own);
    QCOMPARE(tabs(), own);
    const QStringList later { QStringLiteral("Menu"), QStringLiteral("Other"),
                              QStringLiteral("Search"), QStringLiteral("More") };
    bar->setProperty("leading", bar->property("menu"));
    bar->setProperty("titleContent", bar->property("other"));
    QCOMPARE(names(), later);
    QCOMPARE(tabs(), later);
    QGuiApplication::styleHints()->setTabFocusBehavior(before);
}

int main(int argc, char **argv)
{
    QGuiApplication app(argc, argv);
    QQuickStyle::setStyle(QStringLiteral("Material3"));
    tst_AppBarAccessible test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_appbaraccessible.moc"
