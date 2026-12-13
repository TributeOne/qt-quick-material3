// SPDX-License-Identifier: BSD-3-Clause
#include "expansiontile/expansionframe.h"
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

using Material3::ExpansionFrame;
using Material3::ListTileTexts;

// What an ExpansionTile tells assistive technology: its header is a button named by the texts,
// with the state and, on iOS and macOS, what a tap does (expansion_tile.dart:664-670;
// material_localizations.dart:1286-1301); the tile around it is nothing, so that the rows
// of the content are not inside a button. An app's own name and press action on the header win.
class tst_ExpansionTileTold : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void told_data();
    void told();
    void theHeaderIsTheButton();
    void ownNameAndPress();
    void press();
    void announced();

private:
    std::unique_ptr<QQuickItem> create(const QByteArray &more);

    QQuickView m_view;
};

static QStringList announcements;

static void listen(QAccessibleEvent *event)
{
    if (event->type() == QAccessible::Announcement)
        announcements << static_cast<QAccessibleAnnouncementEvent *>(event)->message();
}

static QAccessibleInterface *headerOf(const QQuickItem *tile)
{
    return QAccessible::queryAccessibleInterface(
            tile->property("headerItem").value<QQuickItem *>());
}

void tst_ExpansionTileTold::initTestCase()
{
    QAccessible::setActive(true);
    m_view.resize(400, 400);
    m_view.show();
    QVERIFY(QTest::qWaitForWindowExposed(&m_view));
}

std::unique_ptr<QQuickItem> tst_ExpansionTileTold::create(const QByteArray &more)
{
    QQmlComponent component(m_view.engine());
    component.setData("import QtQuick\nimport Material3\n"
                      "ExpansionTile { id: tile; width: 360; title: \"Title\"; subtitle: \"More\"\n"
                      "property int clicks: 0; property int presses: 0\n"
                      "property string name: \"Own\"\n"
                      "Theme.brightness: Theme.Light; onClicked: ++clicks\n"
                      "content: Column { ListTile { width: parent.width; title: \"Row\" } }\n"
                              + more + " }",
                      QUrl());
    std::unique_ptr<QQuickItem> item(qobject_cast<QQuickItem *>(component.create()));
    if (!item) {
        qWarning() << component.errorString();
        return nullptr;
    }
    item->setParentItem(m_view.contentItem());
    return item;
}

void tst_ExpansionTileTold::told_data()
{
    QTest::addColumn<QByteArray>("platform");
    QTest::addColumn<bool>("asOnIos");
    QTest::addColumn<QString>("name");
    QTest::addColumn<QString>("closed");
    QTest::addColumn<QString>("open");
    QTest::newRow("ios") << QByteArray("IOS") << true << QStringLiteral("Title\nMore")
                         << QStringLiteral("Collapsed\n double tap to expand")
                         << QStringLiteral("Expanded\n double tap to collapse");
    QTest::newRow("macos") << QByteArray("MacOS") << false << QStringLiteral("Title")
                           << QStringLiteral("More\nCollapsed\n double tap to expand")
                           << QStringLiteral("More\nExpanded\n double tap to collapse");
    QTest::newRow("windows") << QByteArray("Windows") << false << QStringLiteral("Title")
                             << QStringLiteral("More\nCollapsed")
                             << QStringLiteral("More\nExpanded");
    QTest::newRow("android") << QByteArray("Android") << false << QStringLiteral("Title")
                             << QStringLiteral("More\nCollapsed")
                             << QStringLiteral("More\nExpanded");
}

void tst_ExpansionTileTold::told()
{
    QFETCH(QByteArray, platform);
    QFETCH(bool, asOnIos);
    QFETCH(QString, name);
    QFETCH(QString, closed);
    QFETCH(QString, open);
    const auto tile = create("Theme.platform: Theme." + platform);
    QVERIFY(tile);
    auto *texts = tile->property("headerItem").value<QQuickItem *>()->property("contentItem")
                          .value<ListTileTexts *>();
    QVERIFY(texts);
    texts->setToldAsOnIos(asOnIos);
    const QAccessibleInterface *header = headerOf(tile.get());
    QVERIFY(header);
    QCOMPARE(header->role(), QAccessible::Button);
    for (const bool expanded : { false, true, false }) {
        tile->setProperty("expanded", expanded);
        QCOMPARE(header->text(QAccessible::Name), name);
        QCOMPARE(header->text(QAccessible::Description), expanded ? open : closed);
    }
    tile->setProperty("subtitle", QString());
    QCOMPARE(header->text(QAccessible::Name), QStringLiteral("Title"));
    QVERIFY(header->text(QAccessible::Description).startsWith(QStringLiteral("Collapsed")));
}

void tst_ExpansionTileTold::theHeaderIsTheButton()
{
    const auto tile = create("expanded: true");
    QVERIFY(tile);
    QVERIFY(!QAccessible::queryAccessibleInterface(tile.get()));
    // the row is a list item beside the header, not in it
    const auto *body = tile->property("bodyItem").value<QQuickItem *>();
    QVERIFY(body);
    QQuickItem *row = body->childItems().constFirst()->childItems().constFirst();
    const QAccessibleInterface *interface = QAccessible::queryAccessibleInterface(row);
    QVERIFY(interface);
    QCOMPARE(interface->text(QAccessible::Name), QStringLiteral("Row"));
    for (const QAccessibleInterface *around = interface->parent(); around;
         around = around->parent())
        QVERIFY(around->role() != QAccessible::Button);
}

// As the comment in ExpansionTile.qml has it
void tst_ExpansionTileTold::ownNameAndPress()
{
    const auto tile = create("Binding { target: tile.headerItem.Accessible; property: \"name\"\n"
                             "value: tile.name }\n"
                             "Connections { target: tile.headerItem.Accessible\n"
                             "function onPressAction() { ++tile.presses } }");
    QVERIFY(tile);
    QAccessibleInterface *header = headerOf(tile.get());
    QVERIFY(header);
    QCOMPARE(header->role(), QAccessible::Button);
    QCOMPARE(header->text(QAccessible::Name), QStringLiteral("Own"));
    tile->setProperty("title", QStringLiteral("Another"));
    tile->setProperty("subtitle", QStringLiteral("Less"));
    QCOMPARE(header->text(QAccessible::Name), QStringLiteral("Own"));
    tile->setProperty("name", QStringLiteral("Own, new"));
    QCOMPARE(header->text(QAccessible::Name), QStringLiteral("Own, new"));

    header->actionInterface()->doAction(QAccessibleActionInterface::pressAction());
    QCOMPARE(tile->property("presses").toInt(), 1);
    QCOMPARE(tile->property("clicks").toInt(), 0);
    QVERIFY(!tile->property("expanded").toBool());
}

void tst_ExpansionTileTold::press()
{
    const auto tile = create({});
    QVERIFY(tile);
    QAccessibleInterface *header = headerOf(tile.get());
    QVERIFY(header && header->actionInterface());
    QVERIFY(header->actionInterface()->actionNames().contains(
            QAccessibleActionInterface::pressAction()));
    for (const bool open : { true, false }) {
        header->actionInterface()->doAction(QAccessibleActionInterface::pressAction());
        QCOMPARE(tile->property("expanded").toBool(), open);
    }
    QCOMPARE(tile->property("clicks").toInt(), 2);
}

// A change in sight is said, after a second on iOS; the last one counts
void tst_ExpansionTileTold::announced()
{
    const int before = ExpansionFrame::announcementDelay;
    QAccessible::installUpdateHandler(listen);
    const auto restore = qScopeGuard([before] {
        QAccessible::installUpdateHandler(nullptr);
        ExpansionFrame::announcementDelay = before;
    });
    const auto tile = create({});
    QVERIFY(tile);
    QVERIFY(QTest::qWaitForWindowExposed(&m_view));
    m_view.grabWindow();
    announcements.clear();
    ExpansionFrame::announcementDelay = 0;
    tile->setProperty("expanded", true);
    QTRY_COMPARE(announcements, QStringList { QStringLiteral("Expanded") });
    tile->setProperty("expanded", false);
    QTRY_COMPARE(announcements.size(), 2);
    QCOMPARE(announcements.constLast(), QStringLiteral("Collapsed"));

    ExpansionFrame::announcementDelay = 200;
    tile->setProperty("expanded", true);
    tile->setProperty("expanded", false);
    tile->setProperty("expanded", true);
    QCoreApplication::processEvents();
    QCOMPARE(announcements.size(), 2);
    QTRY_COMPARE(announcements.size(), 3);
    QCOMPARE(announcements.constLast(), QStringLiteral("Expanded"));

    // nobody sees it
    tile->setVisible(false);
    tile->setProperty("expanded", false);
    QTest::qWait(250);
    QCOMPARE(announcements.size(), 3);
}

int main(int argc, char **argv)
{
    QGuiApplication app(argc, argv);
    QQuickStyle::setStyle(QStringLiteral("Material3"));
    tst_ExpansionTileTold test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_expansiontiletold.moc"
