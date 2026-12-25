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

// The navigation bar as assistive technology sees it: SemanticsRole.tabBar and
// SemanticsRole.tab, selected, with the label and the place "Tab 1 of 3"
// (navigation_bar.dart:314-327, 1031-1056; material_localizations.dart:1172-1176), enabled
// or not, and a press that chooses. The tooltip is not told (navigation_bar.dart:1080). Qt
// Quick Controls gives a control its role and its name only while accessibility is in use,
// so this is a program of its own that switches it on before anything is loaded.
class tst_NavigationBarAccessible : public QObject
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
    static QQuickItem *destinationAt(QQuickItem *bar, int index);
    static QAccessibleInterface *interfaceAt(QQuickItem *bar, int index);
    static QObject *accessibleOf(QQuickItem *item);

    QQuickView m_view;
};

static const QByteArray threeDestinations =
        "NavigationBar { width: 360; currentIndex: 1\n"
        "NavigationDestination { text: \"Songs\"; icon.name: \"library_music\" }\n"
        "NavigationDestination { text: \"Search\"; icon.name: \"search\" }\n"
        "NavigationDestination { text: \"Queue\"; icon.name: \"queue_music\"; "
        "tooltip: \"Up next\" } }";

void tst_NavigationBarAccessible::initTestCase()
{
    QAccessible::setActive(true);
    m_view.resize(400, 200);
    m_view.show();
    QVERIFY(QTest::qWaitForWindowExposed(&m_view));
}

std::unique_ptr<QQuickItem> tst_NavigationBarAccessible::create(const QByteArray &qml)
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

QQuickItem *tst_NavigationBarAccessible::destinationAt(QQuickItem *bar, int index)
{
    QQuickItem *destination = nullptr;
    QMetaObject::invokeMethod(bar, "itemAt", Q_RETURN_ARG(QQuickItem *, destination),
                              Q_ARG(int, index));
    return destination;
}

QAccessibleInterface *tst_NavigationBarAccessible::interfaceAt(QQuickItem *bar, int index)
{
    return QAccessible::queryAccessibleInterface(destinationAt(bar, index));
}

void tst_NavigationBarAccessible::destinations()
{
    const std::unique_ptr<QQuickItem> bar = create(threeDestinations);
    QVERIFY(bar);
    QCOMPARE(QAccessible::queryAccessibleInterface(bar.get())->role(), QAccessible::PageTabList);
    const QStringList names { QStringLiteral("Songs"), QStringLiteral("Search"),
                              QStringLiteral("Queue") };
    for (int i = 0; i < 3; ++i) {
        const QAccessibleInterface *interface = interfaceAt(bar.get(), i);
        QVERIFY(interface);
        QCOMPARE(interface->role(), QAccessible::PageTab);
        // the label, also where the tooltip is another text
        QCOMPARE(interface->text(QAccessible::Name), names.at(i));
        QCOMPARE(bool(interface->state().selected), i == 1);
        QVERIFY(interface->state().focusable);
        // neither the label nor the icon is an element of its own (MergeSemantics,
        // navigation_bar.dart:324)
        QCOMPARE(interface->childCount(), 0);
    }
    bar->setProperty("currentIndex", 2);
    QVERIFY(interfaceAt(bar.get(), 2)->state().selected);
    QVERIFY(!interfaceAt(bar.get(), 1)->state().selected);
}

// localizations.tabLabel (navigation_bar.dart:1049-1052, material_localizations.dart:1172-1176)
void tst_NavigationBarAccessible::place()
{
    const std::unique_ptr<QQuickItem> bar = create(threeDestinations);
    QVERIFY(bar);
    QCOMPARE(interfaceAt(bar.get(), 0)->text(QAccessible::Description),
             QStringLiteral("Tab 1 of 3"));
    // not the tooltip (excludeFromSemantics, navigation_bar.dart:1080)
    QCOMPARE(interfaceAt(bar.get(), 2)->text(QAccessible::Description),
             QStringLiteral("Tab 3 of 3"));
    QMetaObject::invokeMethod(bar.get(), "removeItem",
                              Q_ARG(QQuickItem *, destinationAt(bar.get(), 0)));
    QCOMPARE(interfaceAt(bar.get(), 1)->text(QAccessible::Description),
             QStringLiteral("Tab 2 of 2"));
}

// Semantics(button: true) with the tap (navigation_bar.dart:1040): the press chooses. Its
// tap is a tap down in the middle and the tap (flutter 3.47.9:
// widgets/gesture_detector.dart:1730-1747), and the InkResponse splashes from there
// (ink_well.dart:1212-1214, 1249-1271): the ripple begins in the middle of the destination
// (60, 40), in its icon box at (28, 14), and it is confirmed at once
void tst_NavigationBarAccessible::pressAction()
{
    const std::unique_ptr<QQuickItem> bar = create(threeDestinations);
    QVERIFY(bar);
    QAccessibleActionInterface *actions = interfaceAt(bar.get(), 2)->actionInterface();
    QVERIFY(actions);
    QCOMPARE(actions->actionNames().count(QAccessibleActionInterface::pressAction()), 1);
    QSignalSpy clicked(destinationAt(bar.get(), 2), SIGNAL(clicked()));
    actions->doAction(QAccessibleActionInterface::pressAction());
    QCOMPARE(bar->property("currentIndex").toInt(), 2);
    QCOMPARE(clicked.count(), 1);
    QObject *pressLayer = destinationAt(bar.get(), 2)->findChild<QObject *>("pressLayer");
    QVERIFY(pressLayer);
    auto *ink = pressLayer->findChild<Material3::InkFeatures *>();
    QVERIFY(ink);
    QVERIFY(ink->isDrawn());
    QCOMPARE(ink->ripple0().toVector2D(), QVector2D(32, 26));
    QVERIFY(!ink->isPressed());
}

// Semantics(enabled: enabled) (navigation_bar.dart:1040)
void tst_NavigationBarAccessible::disabled()
{
    const std::unique_ptr<QQuickItem> bar = create(threeDestinations);
    QVERIFY(bar);
    destinationAt(bar.get(), 2)->setEnabled(false);
    QAccessibleInterface *interface = interfaceAt(bar.get(), 2);
    QVERIFY(interface->state().disabled);
    interface->actionInterface()->doAction(QAccessibleActionInterface::pressAction());
    QCOMPARE(bar->property("currentIndex").toInt(), 1);
}

void tst_NavigationBarAccessible::checkedState_data()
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
void tst_NavigationBarAccessible::checkedState()
{
    QFETCH(bool, ios);
    QFETCH(bool, late);
    const auto active = qScopeGuard([] { QAccessible::setActive(true); });
    if (late)
        QAccessible::setActive(false);
    const std::unique_ptr<QQuickItem> bar = create(threeDestinations);
    QVERIFY(bar);
    for (int i = 0; i < 3; ++i) {
        auto *rule = destinationAt(bar.get(), i)->findChild<QObject *>("tellsChecked");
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

// The Accessible of an item: the attached object, a child of the item
QObject *tst_NavigationBarAccessible::accessibleOf(QQuickItem *item)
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
void tst_NavigationBarAccessible::checkedToldOnce()
{
    const std::unique_ptr<QQuickItem> bar = create(threeDestinations);
    QVERIFY(bar);
    QObject *first = accessibleOf(destinationAt(bar.get(), 0));
    QObject *second = accessibleOf(destinationAt(bar.get(), 1));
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
    tst_NavigationBarAccessible test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_navigationbaraccessible.moc"
