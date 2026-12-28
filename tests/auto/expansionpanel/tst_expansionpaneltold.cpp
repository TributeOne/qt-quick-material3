// SPDX-License-Identifier: BSD-3-Clause
#include "expansionpanel/expansionpanelframe.h"

#include <QtGui/QAccessible>
#include <QtQml/QQmlComponent>
#include <QtQml/QQmlEngine>
#include <QtQml/QQmlProperty>
#include <QtQuick/QQuickItem>
#include <QtQuick/QQuickView>
#include <QtQuickControls2/QQuickStyle>
#include <QtTest/QTest>

#include <memory>

using Material3::ExpansionPanelFrame;

// What an ExpansionPanel tells assistive technology (test/expansion_panel_test.dart, "Expansion
// Panel Semantics"): the arrow is a button "Expand" or "Collapse" (expansion_panel.dart:424-433;
// material_localizations.dart:1280, 1283) beside the header; with canTapOnHeader there is one
// button, named after the header (expansion_panel.dart:450-459).
class tst_ExpansionPanelTold : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void arrow();
    void header_data();
    void header();
    void switched();
    void bodyOfAClosedPanel();
    void rowOfTexts();
    void listTile();
    void exchangedHeader();

private:
    std::unique_ptr<QQuickItem> create(const QByteArray &more, const QByteArray &header);

    QQuickView m_view;
};

static void collect(QAccessibleInterface *of, QList<QAccessibleInterface *> &found)
{
    for (int i = 0; i < of->childCount(); ++i) {
        QAccessibleInterface *child = of->child(i);
        // what is hidden is no part of the tree that a platform shows
        if (!child || child->state().invisible)
            continue;
        found.append(child);
        collect(child, found);
    }
}

static QStringList told(QQuickView &view)
{
    QList<QAccessibleInterface *> found;
    collect(QAccessible::queryAccessibleInterface(&view), found);
    QStringList lines;
    for (const QAccessibleInterface *one : std::as_const(found)) {
        QString line = one->role() == QAccessible::Button ? QStringLiteral("button ")
                                                          : QStringLiteral("text ");
        line += one->text(QAccessible::Name);
        const QString description = one->text(QAccessible::Description);
        if (!description.isEmpty())
            line += QStringLiteral(", ") + description;
        lines.append(line);
    }
    return lines;
}

void tst_ExpansionPanelTold::initTestCase()
{
    QAccessible::setActive(true);
    m_view.resize(400, 400);
    m_view.show();
    QVERIFY(QTest::qWaitForWindowExposed(&m_view));
}

std::unique_ptr<QQuickItem> tst_ExpansionPanelTold::create(const QByteArray &more,
                                                           const QByteArray &header)
{
    QQmlComponent component(m_view.engine());
    component.setData("import QtQuick\nimport Material3\n"
                      "ExpansionPanelList { width: 360; animationDuration: 0\n"
                      "property alias panel: panel\n"
                      "ExpansionPanel { id: panel; header: " + header
                              + "\nbody: Label { text: \"Body\" }\n" + more + " } }",
                      QUrl());
    std::unique_ptr<QQuickItem> item(qobject_cast<QQuickItem *>(component.create()));
    if (!item) {
        qWarning() << component.errorString();
        return nullptr;
    }
    item->setParentItem(m_view.contentItem());
    return item;
}

static ExpansionPanelFrame *panelOf(const std::unique_ptr<QQuickItem> &list)
{
    return list->property("panel").value<ExpansionPanelFrame *>();
}

void tst_ExpansionPanelTold::arrow()
{
    const auto list = create({}, "Label { text: \"Title\" }");
    QVERIFY(list);
    QCOMPARE(told(m_view), QStringList({ "text Title", "button Expand" }));
    auto *arrow = QAccessible::queryAccessibleInterface(
            panelOf(list)->property("expandIconItem").value<QQuickItem *>());
    QVERIFY(arrow && arrow->actionInterface());
    arrow->actionInterface()->doAction(QAccessibleActionInterface::pressAction());
    QVERIFY(panelOf(list)->isExpanded());
    QTest::qWait(20);
    QCOMPARE(told(m_view), QStringList({ "text Title", "button Collapse", "text Body" }));
}

void tst_ExpansionPanelTold::header_data()
{
    QTest::addColumn<QByteArray>("header");
    QTest::newRow("text") << QByteArray("Label { text: \"Title\" }");
    QTest::newRow("name") << QByteArray("Item { implicitHeight: 48; Accessible.name: \"Title\" }");
}

void tst_ExpansionPanelTold::header()
{
    QFETCH(QByteArray, header);
    const auto list = create("canTapOnHeader: true", header);
    QVERIFY(list);
    QCOMPARE(told(m_view), QStringList({ "button Title, Expand" }));
    QList<QAccessibleInterface *> found;
    collect(QAccessible::queryAccessibleInterface(&m_view), found);
    found.constFirst()->actionInterface()->doAction(QAccessibleActionInterface::pressAction());
    QVERIFY(panelOf(list)->isExpanded());
    QTest::qWait(20);
    QCOMPARE(told(m_view), QStringList({ "button Title, Collapse", "text Body" }));
}

void tst_ExpansionPanelTold::switched()
{
    const auto list = create({}, "Label { text: \"Title\" }");
    QVERIFY(list);
    panelOf(list)->setCanTapOnHeader(true);
    QCOMPARE(told(m_view), QStringList({ "button Title, Expand" }));
    panelOf(list)->setCanTapOnHeader(false);
    QCOMPARE(told(m_view), QStringList({ "text Title", "button Expand" }));
}

void tst_ExpansionPanelTold::bodyOfAClosedPanel()
{
    const auto list = create("expanded: true", "Label { text: \"Title\" }");
    QVERIFY(list);
    QVERIFY(told(m_view).contains(QStringLiteral("text Body")));
    panelOf(list)->setExpanded(false);
    QTRY_VERIFY(!told(m_view).contains(QStringLiteral("text Body")));
}

// A header without a text of its own is nothing that is told; its texts make the name of the button
void tst_ExpansionPanelTold::rowOfTexts()
{
    const auto list = create({}, "Row { Label { text: \"One\" } Label { text: \"Two\" } }");
    QVERIFY(list);
    const QStringList apart { "text One", "text Two", "button Expand" };
    QCOMPARE(told(m_view), apart);
    // the source has the texts in the button alone; Qt cannot leave them out with the row
    panelOf(list)->setCanTapOnHeader(true);
    QCOMPARE(told(m_view), QStringList({ "button One\nTwo, Expand", "text One", "text Two" }));
}

// What the ListTile itself has as Accessible.ignored is in effect again afterwards
void tst_ExpansionPanelTold::listTile()
{
    const QByteArray tile = "ListTile { title: \"Title\"; interactive: false }";
    QList<QStringList> lines[2];
    for (const bool merges : { false, true }) {
        const auto list = create({}, tile);
        QVERIFY(list);
        if (merges) {
            panelOf(list)->setCanTapOnHeader(true);
            QCOMPARE(told(m_view), QStringList({ "button Title, Expand" }));
            panelOf(list)->setCanTapOnHeader(false);
        }
        lines[merges].append(told(m_view));
        // the tile's own binding: a dimmed one is told by its container
        QQuickItem *header = panelOf(list)->header();
        const QQmlProperty ignored(header, QStringLiteral("Accessible.ignored"),
                                   qmlContext(header));
        QVERIFY(ignored.isValid());
        for (const bool dimmed : { true, false }) {
            QVERIFY(header->setProperty("dimmed", dimmed));
            QCOMPARE(ignored.read().toBool(), dimmed);
            lines[merges].append(told(m_view));
        }
    }
    QCOMPARE(lines[1], lines[0]);
}

// A header that is exchanged is told again where the app puts it
void tst_ExpansionPanelTold::exchangedHeader()
{
    const auto list = create("canTapOnHeader: true", "Label { text: \"Title\" }");
    QVERIFY(list);
    QQmlComponent component(m_view.engine());
    component.setData("import Material3\nLabel { text: \"Other\" }", QUrl());
    const std::unique_ptr<QQuickItem> other(qobject_cast<QQuickItem *>(component.create()));
    QVERIFY(other);
    QQuickItem *before = panelOf(list)->header();
    panelOf(list)->setHeader(other.get());
    QCOMPARE(told(m_view), QStringList({ "button Other, Expand" }));
    before->setParentItem(m_view.contentItem());
    QCOMPARE(told(m_view), QStringList({ "button Other, Expand", "text Title" }));
    before->setParentItem(nullptr);
    panelOf(list)->setHeader(nullptr);
}

int main(int argc, char *argv[])
{
    QQuickStyle::setStyle(QStringLiteral("Material3"));
    QGuiApplication app(argc, argv);
    tst_ExpansionPanelTold test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_expansionpaneltold.moc"
