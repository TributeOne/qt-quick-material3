// SPDX-License-Identifier: BSD-3-Clause
#include "ink/inkfeatures.h"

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

// The navigation rail as assistive technology sees it: SemanticsRole.tabBar around the
// destinations and SemanticsRole.tab, selected, with the label, also where it is not shown, and
// the place "Tab 1 of 3" (navigation_rail.dart:523-526, 799-804, 976-999;
// material_localizations.dart:1172-1176), enabled or not, and a press that chooses. Qt Quick
// Controls gives a control its role and its name only while accessibility is in use, so this is
// a program of its own that switches it on before anything is loaded.
class tst_NavigationRailAccessible : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void destinations();
    void place();
    void pressAction();
    void disabled();
    void checkedState_data();
    void checkedState();
    void checkedToldOnce();

private:
    std::unique_ptr<QQuickItem> create(const QByteArray &qml);
    static QQuickItem *destinationAt(QQuickItem *rail, int index);
    static QAccessibleInterface *interfaceAt(QQuickItem *rail, int index);
    static QObject *accessibleOf(QQuickItem *item);

    QQuickView m_view;
};

static const QByteArray threeDestinations =
        "NavigationRail { currentIndex: 1; trailing: Item { }\n"
        "NavigationRailDestination { text: \"Songs\"; icon.name: \"library_music\" }\n"
        "NavigationRailDestination { text: \"Search\"; icon.name: \"search\" }\n"
        "NavigationRailDestination { text: \"Queue\"; icon.name: \"queue_music\" } }";

void tst_NavigationRailAccessible::initTestCase()
{
    QAccessible::setActive(true);
    m_view.resize(400, 200);
    m_view.show();
    QVERIFY(QTest::qWaitForWindowExposed(&m_view));
}

std::unique_ptr<QQuickItem> tst_NavigationRailAccessible::create(const QByteArray &qml)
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

QQuickItem *tst_NavigationRailAccessible::destinationAt(QQuickItem *rail, int index)
{
    QQuickItem *destination = nullptr;
    if (auto *list = rail->property("tabListItem").value<QQuickItem *>()) {
        QMetaObject::invokeMethod(list, "itemAt", Q_RETURN_ARG(QQuickItem *, destination),
                                  Q_ARG(int, index));
    }
    return destination;
}

QAccessibleInterface *tst_NavigationRailAccessible::interfaceAt(QQuickItem *rail, int index)
{
    return QAccessible::queryAccessibleInterface(destinationAt(rail, index));
}

void tst_NavigationRailAccessible::destinations()
{
    const std::unique_ptr<QQuickItem> rail = create(threeDestinations);
    QVERIFY(rail);
    QAccessibleInterface *list = QAccessible::queryAccessibleInterface(
            rail->property("tabListItem").value<QQuickItem *>());
    QCOMPARE(list->role(), QAccessible::PageTabList);
    QCOMPARE(list->childCount(), 3);
    const QStringList names { QStringLiteral("Songs"), QStringLiteral("Search"),
                              QStringLiteral("Queue") };
    for (int i = 0; i < 3; ++i) {
        const QAccessibleInterface *interface = interfaceAt(rail.get(), i);
        QVERIFY(interface);
        QCOMPARE(interface->role(), QAccessible::PageTab);
        // the label, which this rail does not show
        QCOMPARE(interface->text(QAccessible::Name), names.at(i));
        QCOMPARE(bool(interface->state().selected), i == 1);
        QVERIFY(interface->state().focusable);
        // neither the label nor the icon is an element of its own (MergeSemantics,
        // navigation_rail.dart:976)
        QCOMPARE(interface->childCount(), 0);
    }
    rail->setProperty("currentIndex", 2);
    QVERIFY(interfaceAt(rail.get(), 2)->state().selected);
    QVERIFY(!interfaceAt(rail.get(), 1)->state().selected);
}

// localizations.tabLabel (navigation_rail.dart:557-560, 998; material_localizations.dart:1172-1176)
void tst_NavigationRailAccessible::place()
{
    const std::unique_ptr<QQuickItem> rail = create(threeDestinations);
    QVERIFY(rail);
    QCOMPARE(interfaceAt(rail.get(), 0)->text(QAccessible::Description),
             QStringLiteral("Tab 1 of 3"));
    QCOMPARE(interfaceAt(rail.get(), 2)->text(QAccessible::Description),
             QStringLiteral("Tab 3 of 3"));
    destinationAt(rail.get(), 0)->setParentItem(nullptr);
    QCOMPARE(interfaceAt(rail.get(), 1)->text(QAccessible::Description),
             QStringLiteral("Tab 2 of 2"));
}

// The tap of the InkResponse: the press chooses, and it splashes from the middle of the
// destination (40, 22), in its icon box at (12, 6), confirmed at once
// (navigationbar/tst_navigationbaraccessible.cpp)
void tst_NavigationRailAccessible::pressAction()
{
    const std::unique_ptr<QQuickItem> rail = create(threeDestinations);
    QVERIFY(rail);
    QAccessibleActionInterface *actions = interfaceAt(rail.get(), 2)->actionInterface();
    QVERIFY(actions);
    QCOMPARE(actions->actionNames().count(QAccessibleActionInterface::pressAction()), 1);
    QSignalSpy clicked(destinationAt(rail.get(), 2), SIGNAL(clicked()));
    actions->doAction(QAccessibleActionInterface::pressAction());
    QCOMPARE(rail->property("currentIndex").toInt(), 2);
    QCOMPARE(clicked.count(), 1);
    QObject *pressLayer = destinationAt(rail.get(), 2)->findChild<QObject *>("pressLayer");
    QVERIFY(pressLayer);
    auto *ink = pressLayer->findChild<Material3::InkFeatures *>();
    QVERIFY(ink);
    QVERIFY(ink->isDrawn());
    QCOMPARE(ink->ripple0().toVector2D(), QVector2D(28, 16));
    QVERIFY(!ink->isPressed());
}

// Semantics(enabled: false) (navigation_rail.dart:980)
void tst_NavigationRailAccessible::disabled()
{
    const std::unique_ptr<QQuickItem> rail = create(threeDestinations);
    QVERIFY(rail);
    destinationAt(rail.get(), 2)->setEnabled(false);
    QAccessibleInterface *interface = interfaceAt(rail.get(), 2);
    QVERIFY(interface->state().disabled);
    interface->actionInterface()->doAction(QAccessibleActionInterface::pressAction());
    QCOMPARE(rail->property("currentIndex").toInt(), 1);
}

void tst_NavigationRailAccessible::checkedState_data()
{
    QTest::addColumn<bool>("ios");
    QTest::addColumn<bool>("late");
    QTest::newRow("told as checked") << false << false;
    QTest::newRow("told as checked, listened to later") << false << true;
    QTest::newRow("told as selected") << true << false;
    QTest::newRow("told as selected, listened to later") << true << true;
}

// As with the tabs: Qt tells iOS of selected, and the others of checked. Not both on iOS,
// which would say it twice. The template writes its own state when assistive technology is
// switched on.
void tst_NavigationRailAccessible::checkedState()
{
    QFETCH(bool, ios);
    QFETCH(bool, late);
    const auto active = qScopeGuard([] { QAccessible::setActive(true); });
    if (late)
        QAccessible::setActive(false);
    const std::unique_ptr<QQuickItem> rail = create(threeDestinations);
    QVERIFY(rail);
    for (int i = 0; i < 3; ++i) {
        auto *rule = destinationAt(rail.get(), i)->findChild<QObject *>("tellsChecked");
        QVERIFY(rule);
        QCOMPARE(rule->property("checkable").toBool(), true); // the test does not run on iOS
        rule->setProperty("checkable", !ios);
    }
    if (late)
        QAccessible::setActive(true);
    for (const int chosen : { 1, 0 }) {
        rail->setProperty("currentIndex", chosen);
        for (int i = 0; i < 3; ++i) {
            const QAccessibleInterface *interface = interfaceAt(rail.get(), i);
            QCOMPARE(interface->role(), QAccessible::PageTab);
            QCOMPARE(bool(interface->state().selected), i == chosen);
            QCOMPARE(bool(interface->state().checkable), !ios);
            QCOMPARE(bool(interface->state().checked), !ios && i == chosen);
        }
    }
}

// The Accessible of an item: the attached object, a child of the item
QObject *tst_NavigationRailAccessible::accessibleOf(QQuickItem *item)
{
    for (QObject *child : item->children()) {
        if (child->inherits("QQuickAccessibleAttached"))
            return child;
    }
    return nullptr;
}

// A change of the choice is told once per destination, not also the old state again in
// between: the template writes the new checked before it tells of its own change
// (accessibility/TellsChecked.qml)
void tst_NavigationRailAccessible::checkedToldOnce()
{
    const std::unique_ptr<QQuickItem> rail = create(threeDestinations);
    QVERIFY(rail);
    QObject *first = accessibleOf(destinationAt(rail.get(), 0));
    QObject *second = accessibleOf(destinationAt(rail.get(), 1));
    QVERIFY(first);
    QVERIFY(second);
    QSignalSpy firstTold(first, SIGNAL(checkedChanged(bool)));
    QSignalSpy secondTold(second, SIGNAL(checkedChanged(bool)));
    rail->setProperty("currentIndex", 0);
    QCOMPARE(firstTold.count(), 1);
    QCOMPARE(secondTold.count(), 1);
    QVERIFY(interfaceAt(rail.get(), 0)->state().checked);
    QVERIFY(!interfaceAt(rail.get(), 1)->state().checked);
    rail->setProperty("currentIndex", 1);
    QCOMPARE(firstTold.count(), 2);
    QCOMPARE(secondTold.count(), 2);
    QVERIFY(!interfaceAt(rail.get(), 0)->state().checked);
    QVERIFY(interfaceAt(rail.get(), 1)->state().checked);
}

int main(int argc, char **argv)
{
    QGuiApplication app(argc, argv);
    QQuickStyle::setStyle(QStringLiteral("Material3"));
    tst_NavigationRailAccessible test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_navigationrailaccessible.moc"
