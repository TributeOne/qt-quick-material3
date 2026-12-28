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

// A badge as assistive technology sees it: its child, and after it the label as a text, as the
// source's Text in it is one (badge.dart:93, 204-219). The dot without a label is nothing, as
// a Container without semantics is. A program of its own, which switches accessibility on
// before anything is loaded.
class tst_BadgeAccessible : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void badge();

private:
    QQuickView m_view;
};

void tst_BadgeAccessible::initTestCase()
{
    QAccessible::setActive(true);
    m_view.resize(200, 200);
    m_view.show();
    QVERIFY(QTest::qWaitForWindowExposed(&m_view));
}

void tst_BadgeAccessible::badge()
{
    QQmlComponent component(m_view.engine());
    component.setData("import QtQuick\nimport Material3\n"
                      "Item { width: 100; height: 100\n"
                      "Accessible.role: Accessible.Grouping; Accessible.name: \"Group\"\n"
                      "property alias badge: badge\n"
                      "Badge { id: badge; label: \"3\"\n"
                      "IconButton { icon.name: \"mail\"; text: \"Inbox\" } } }",
                      QUrl());
    const std::unique_ptr<QQuickItem> group(qobject_cast<QQuickItem *>(component.create()));
    QVERIFY2(group, qPrintable(component.errorString()));
    group->setParentItem(m_view.contentItem());
    QAccessibleInterface *interface = QAccessible::queryAccessibleInterface(group.get());
    QVERIFY(interface);
    QCOMPARE(interface->childCount(), 2);
    QCOMPARE(interface->child(0)->role(), QAccessible::Button);
    QCOMPARE(interface->child(0)->text(QAccessible::Name), QStringLiteral("Inbox"));
    QCOMPARE(interface->child(1)->role(), QAccessible::StaticText);
    QCOMPARE(interface->child(1)->text(QAccessible::Name), QStringLiteral("3"));

    auto *badge = group->property("badge").value<QQuickItem *>();
    QVERIFY(badge);
    badge->setProperty("isLabelVisible", false);
    QCOMPARE(interface->childCount(), 1);
    badge->setProperty("isLabelVisible", true);
    QCOMPARE(interface->childCount(), 2);
    badge->setProperty("label", QString());
    QCOMPARE(interface->childCount(), 1);
    QCOMPARE(interface->child(0)->role(), QAccessible::Button);
}

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    QQuickStyle::setStyle(QStringLiteral("Material3"));
    tst_BadgeAccessible test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_badgeaccessible.moc"
