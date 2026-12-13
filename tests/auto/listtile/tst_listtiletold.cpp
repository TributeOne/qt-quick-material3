// SPDX-License-Identifier: BSD-3-Clause
#include "listtile/listtiletexts.h"

#include <QtCore/QScopeGuard>
#include <QtGui/QAccessible>
#include <QtGui/QGuiApplication>
#include <QtQml/QQmlComponent>
#include <QtQml/QQmlEngine>
#include <QtQuick/QQuickItem>
#include <QtQuick/QQuickView>
#include <QtQuickControls2/QQuickStyle>
#include <QtTest/QTest>

#include <memory>

using Material3::ListTileTexts;

// What the tiles tell assistive technology of their texts and of their kind. On iOS the name
// is both texts, since a description is only a hint there, and the kind one that Qt makes
// something of (listtiletexts.h); elsewhere the subtitle is the description of a list item. An
// app's own name wins in both. Told as on iOS is switched on by the test.
class tst_ListTileTold : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void told_data();
    void told();
    void nameOfTheApp_data();
    void nameOfTheApp();

private:
    std::unique_ptr<QQuickItem> create(const QByteArray &code, bool asOnIos);

    QQuickView m_view;
};

void tst_ListTileTold::initTestCase()
{
    QAccessible::setActive(true);
    m_view.resize(400, 200);
    m_view.show();
    QVERIFY(QTest::qWaitForWindowExposed(&m_view));
}

std::unique_ptr<QQuickItem> tst_ListTileTold::create(const QByteArray &code, bool asOnIos)
{
    QQmlComponent component(m_view.engine());
    component.setData("import QtQuick\nimport QtQuick.Controls\nimport Material3\n" + code, QUrl());
    std::unique_ptr<QQuickItem> item(qobject_cast<QQuickItem *>(component.create()));
    if (!item) {
        qWarning() << component.errorString();
        return nullptr;
    }
    item->setParentItem(m_view.contentItem());
    auto *texts = item->property("contentItem").value<ListTileTexts *>();
    if (!texts)
        return nullptr;
#ifndef Q_OS_IOS
    if (texts->isToldAsOnIos())
        return nullptr;
#endif
    texts->setToldAsOnIos(asOnIos);
    return item;
}

void tst_ListTileTold::told_data()
{
    QTest::addColumn<QByteArray>("code");
    QTest::addColumn<QAccessible::Role>("role");
    QTest::addColumn<QAccessible::Role>("roleOnIos");
    QTest::newRow("ListTile") << QByteArray("ListTile {") << QAccessible::ListItem
                              << QAccessible::Button;
    QTest::newRow("ListTile without a tap") << QByteArray("ListTile { interactive: false;")
                                            << QAccessible::ListItem << QAccessible::StaticText;
    QTest::newRow("SwitchListTile")
            << QByteArray("SwitchListTile {") << QAccessible::ListItem << QAccessible::Switch;
    QTest::newRow("CheckboxListTile")
            << QByteArray("CheckboxListTile {") << QAccessible::ListItem << QAccessible::CheckBox;
    QTest::newRow("RadioListTile")
            << QByteArray("RadioListTile {") << QAccessible::RadioButton << QAccessible::RadioButton;
}

void tst_ListTileTold::told()
{
    QFETCH(QByteArray, code);
    QFETCH(QAccessible::Role, role);
    QFETCH(QAccessible::Role, roleOnIos);
    const QString first = QStringLiteral("Title");
    const QString second = QStringLiteral("Supporting text");
    for (const bool ios : { false, true }) {
        for (const bool late : { false, true }) {
            const auto active = qScopeGuard([] { QAccessible::setActive(true); });
            QAccessible::setActive(!late);
            const std::unique_ptr<QQuickItem> tile =
                    create(code + " title: \"Title\"; subtitle: \"Supporting text\" }", ios);
            QVERIFY(tile);
            QAccessible::setActive(true);
            const QAccessibleInterface *interface =
                    QAccessible::queryAccessibleInterface(tile.get());
            QVERIFY(interface);
            QCOMPARE(interface->role(), ios ? roleOnIos : role);
            QCOMPARE(interface->text(QAccessible::Name), ios ? first + u'\n' + second : first);
            QCOMPARE(interface->text(QAccessible::Description), ios ? QString() : second);
            // both follow the texts
            tile->setProperty("subtitle", QString());
            QCOMPARE(interface->text(QAccessible::Name), first);
            QCOMPARE(interface->text(QAccessible::Description), QString());
            tile->setProperty("title", QString());
            tile->setProperty("subtitle", second);
            QCOMPARE(interface->text(QAccessible::Name), ios ? second : QString());
        }
    }
}

void tst_ListTileTold::nameOfTheApp_data()
{
    QTest::addColumn<QByteArray>("type");
    for (const char *type :
         { "ListTile", "SwitchListTile", "CheckboxListTile", "RadioListTile", "ItemDelegate" })
        QTest::newRow(type) << QByteArray(type);
}

// A name an app gives a row wins over the texts, also when these change
void tst_ListTileTold::nameOfTheApp()
{
    QFETCH(QByteArray, type);
    const bool delegate = type == "ItemDelegate";
    for (const bool ios : { false, true }) {
        const std::unique_ptr<QQuickItem> tile =
                create(type + " { property string name: \"Own\"; Accessible.name: name; "
                               + (delegate ? "text: \"Title\" }"
                                           : "title: \"Title\"; subtitle: \"Supporting text\" }"),
                       ios);
        QVERIFY(tile);
        const QAccessibleInterface *interface = QAccessible::queryAccessibleInterface(tile.get());
        QVERIFY(interface);
        QCOMPARE(interface->text(QAccessible::Name), QStringLiteral("Own"));
        if (delegate)
            QCOMPARE(interface->role(), ios ? QAccessible::Button : QAccessible::ListItem);
        tile->setProperty(delegate ? "text" : "title", QStringLiteral("Another"));
        if (!delegate)
            tile->setProperty("subtitle", QStringLiteral("Other text"));
        QCOMPARE(interface->text(QAccessible::Name), QStringLiteral("Own"));
        tile->setProperty("name", QStringLiteral("Own, new"));
        QCOMPARE(interface->text(QAccessible::Name), QStringLiteral("Own, new"));
    }
}

int main(int argc, char **argv)
{
    QGuiApplication app(argc, argv);
    QQuickStyle::setStyle(QStringLiteral("Material3"));
    tst_ListTileTold test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_listtiletold.moc"
