// SPDX-License-Identifier: BSD-3-Clause
#include <QtQuickControls2/QQuickStyle>
#include <QtQuick/QQuickItem>
#include <QtQuick/QQuickView>
#include <QtQml/QQmlComponent>
#include <QtQml/QQmlEngine>
#include <QtGui/QAccessible>
#include <QtGui/QGuiApplication>
#include <QtTest/QSignalSpy>
#include <QtTest/QTest>
#include <QtCore/QScopeGuard>

#include <memory>

// The tabs as assistive technology sees them. Qt Quick Controls gives a control its role and
// its name only while accessibility is in use, so this is a program of its own that switches
// it on before anything is loaded.
class tst_TabsAccessible : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void tabs();
    void place();
    void pressAction();
    void pressActionOfTheApp();
    void checkedState_data();
    void checkedState();
    void checkedToldOnce();

private:
    std::unique_ptr<QQuickItem> create(const QByteArray &qml);
    static QQuickItem *tabAt(QQuickItem *bar, int index);
    static QAccessibleInterface *interfaceAt(QQuickItem *bar, int index);
    static QObject *accessibleOf(QQuickItem *item);

    QQuickView m_view;
};

static const QByteArray threeTabs = "TabBar { width: 360; currentIndex: 1\n"
                                    "TabButton { text: \"Artists\" }\n"
                                    "TabButton { text: \"Albums\"; icon.name: \"album\" }\n"
                                    "TabButton { text: \"Tracks\" } }";

void tst_TabsAccessible::initTestCase()
{
    QAccessible::setActive(true);
    m_view.resize(400, 200);
    m_view.show();
    QVERIFY(QTest::qWaitForWindowExposed(&m_view));
}

std::unique_ptr<QQuickItem> tst_TabsAccessible::create(const QByteArray &qml)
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

QQuickItem *tst_TabsAccessible::tabAt(QQuickItem *bar, int index)
{
    QQuickItem *tab = nullptr;
    QMetaObject::invokeMethod(bar, "itemAt", Q_RETURN_ARG(QQuickItem *, tab), Q_ARG(int, index));
    return tab;
}

QAccessibleInterface *tst_TabsAccessible::interfaceAt(QQuickItem *bar, int index)
{
    return QAccessible::queryAccessibleInterface(tabAt(bar, index));
}

// The Accessible of an item: the attached object, a child of the item
QObject *tst_TabsAccessible::accessibleOf(QQuickItem *item)
{
    for (QObject *child : item->children()) {
        if (child->inherits("QQuickAccessibleAttached"))
            return child;
    }
    return nullptr;
}

// SemanticsRole.tabBar and SemanticsRole.tab, selected (tabs.dart:2187-2209)
void tst_TabsAccessible::tabs()
{
    const std::unique_ptr<QQuickItem> bar = create(threeTabs);
    QVERIFY(bar);
    QCOMPARE(QAccessible::queryAccessibleInterface(bar.get())->role(), QAccessible::PageTabList);
    const QStringList names { QStringLiteral("Artists"), QStringLiteral("Albums"),
                              QStringLiteral("Tracks") };
    for (int i = 0; i < 3; ++i) {
        const QAccessibleInterface *interface = interfaceAt(bar.get(), i);
        QVERIFY(interface);
        QCOMPARE(interface->role(), QAccessible::PageTab);
        QCOMPARE(interface->text(QAccessible::Name), names.at(i));
        QCOMPARE(bool(interface->state().selected), i == 1);
        QVERIFY(interface->state().focusable);
        // neither the text nor the icon is an element of its own
        QCOMPARE(interface->childCount(), 0);
    }
    bar->setProperty("currentIndex", 2);
    QVERIFY(interfaceAt(bar.get(), 2)->state().selected);
    QVERIFY(!interfaceAt(bar.get(), 1)->state().selected);
}

// localizations.tabLabel (material_localizations.dart:1172-1176)
void tst_TabsAccessible::place()
{
    const std::unique_ptr<QQuickItem> bar = create(threeTabs);
    QVERIFY(bar);
    QCOMPARE(interfaceAt(bar.get(), 0)->text(QAccessible::Description),
             QStringLiteral("Tab 1 of 3"));
    QCOMPARE(interfaceAt(bar.get(), 2)->text(QAccessible::Description),
             QStringLiteral("Tab 3 of 3"));
    QMetaObject::invokeMethod(bar.get(), "removeItem", Q_ARG(QQuickItem *, tabAt(bar.get(), 0)));
    QCOMPARE(interfaceAt(bar.get(), 1)->text(QAccessible::Description),
             QStringLiteral("Tab 2 of 2"));
}

// Qt gives a tab no press action of its own (Qt 6.11.3: qaccessiblequickitem.cpp:515-546)
void tst_TabsAccessible::pressAction()
{
    const std::unique_ptr<QQuickItem> bar = create(threeTabs);
    QVERIFY(bar);
    QAccessibleActionInterface *actions = interfaceAt(bar.get(), 2)->actionInterface();
    QVERIFY(actions);
    QCOMPARE(actions->actionNames().count(QAccessibleActionInterface::pressAction()), 1);
    QSignalSpy clicked(tabAt(bar.get(), 2), SIGNAL(clicked()));
    actions->doAction(QAccessibleActionInterface::pressAction());
    QCOMPARE(bar->property("currentIndex").toInt(), 2);
    QCOMPARE(clicked.count(), 1);
}

// An app that brought the action itself before the style did: both are the same choice, and
// what else the handler of the app does is done once
void tst_TabsAccessible::pressActionOfTheApp()
{
    const std::unique_ptr<QQuickItem> bar =
            create("TabBar { width: 360; property int pressed: 0\n"
                   "component AppTab: TabButton { Accessible.name: \"Tab \" + text\n"
                   "Accessible.onPressAction: { const bar = TabBar.tabBar; bar.pressed += 1;\n"
                   "bar.setCurrentIndex(TabBar.index) } }\n"
                   "AppTab { text: \"One\" }\n"
                   "AppTab { text: \"Two\" }\n"
                   "}");
    QVERIFY(bar);
    QAccessibleActionInterface *actions = interfaceAt(bar.get(), 1)->actionInterface();
    QCOMPARE(interfaceAt(bar.get(), 1)->text(QAccessible::Name), QStringLiteral("Tab Two"));
    QCOMPARE(actions->actionNames().count(QAccessibleActionInterface::pressAction()), 1);
    actions->doAction(QAccessibleActionInterface::pressAction());
    QCOMPARE(bar->property("pressed").toInt(), 1);
    QCOMPARE(bar->property("currentIndex").toInt(), 1);
}

void tst_TabsAccessible::checkedState_data()
{
    QTest::addColumn<bool>("ios");
    QTest::addColumn<bool>("late");
    QTest::newRow("told as checked") << false << false;
    QTest::newRow("told as checked, listened to later") << false << true;
    QTest::newRow("told as selected") << true << false;
    QTest::newRow("told as selected, listened to later") << true << true;
}

// As with the segments of a SegmentedButton: Qt tells iOS of selected, and the others of
// checked. Not both on iOS, which would say it twice. The template writes its own state when
// assistive technology is switched on.
void tst_TabsAccessible::checkedState()
{
    QFETCH(bool, ios);
    QFETCH(bool, late);
    const auto active = qScopeGuard([] { QAccessible::setActive(true); });
    if (late)
        QAccessible::setActive(false);
    const std::unique_ptr<QQuickItem> bar = create(threeTabs);
    QVERIFY(bar);
    for (int i = 0; i < 3; ++i) {
        auto *rule = tabAt(bar.get(), i)->findChild<QObject *>("look");
        QVERIFY(rule);
        QCOMPARE(rule->property("checkable").toBool(), true); // the test does not run on iOS
        rule->setProperty("checkable", !ios);
    }
    if (late)
        QAccessible::setActive(true);
    for (const int chosen : { 1, 0 }) {
        bar->setProperty("currentIndex", chosen);
        for (int i = 0; i < 3; ++i) {
            const QAccessibleInterface *interface = interfaceAt(bar.get(), i);
            QCOMPARE(interface->role(), QAccessible::PageTab);
            QCOMPARE(bool(interface->state().selected), i == chosen);
            QCOMPARE(bool(interface->state().checkable), !ios);
            QCOMPARE(bool(interface->state().checked), !ios && i == chosen);
        }
    }
}

// A change of the choice is told once per tab, not also the old state again in between: the
// template writes the new checked before it tells of its own change
// (accessibility/TellsChecked.qml)
void tst_TabsAccessible::checkedToldOnce()
{
    const std::unique_ptr<QQuickItem> bar = create(threeTabs);
    QVERIFY(bar);
    QObject *first = accessibleOf(tabAt(bar.get(), 0));
    QObject *second = accessibleOf(tabAt(bar.get(), 1));
    QVERIFY(first);
    QVERIFY(second);
    QSignalSpy firstTold(first, SIGNAL(checkedChanged(bool)));
    QSignalSpy secondTold(second, SIGNAL(checkedChanged(bool)));
    bar->setProperty("currentIndex", 0);
    QCOMPARE(firstTold.count(), 1);
    QCOMPARE(secondTold.count(), 1);
    QVERIFY(interfaceAt(bar.get(), 0)->state().checked);
    QVERIFY(!interfaceAt(bar.get(), 1)->state().checked);
    bar->setProperty("currentIndex", 1);
    QCOMPARE(firstTold.count(), 2);
    QCOMPARE(secondTold.count(), 2);
    QVERIFY(!interfaceAt(bar.get(), 0)->state().checked);
    QVERIFY(interfaceAt(bar.get(), 1)->state().checked);
}

int main(int argc, char **argv)
{
    QGuiApplication app(argc, argv);
    QQuickStyle::setStyle(QStringLiteral("Material3"));
    tst_TabsAccessible test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_accessible.moc"
