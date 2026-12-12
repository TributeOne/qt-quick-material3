// SPDX-License-Identifier: BSD-3-Clause
#include <QtQuickControls2/QQuickStyle>
#include <QtQuick/QQuickItem>
#include <QtQuick/QQuickView>
#include <QtQml/QQmlComponent>
#include <QtQml/QQmlEngine>
#include <QtQml/QQmlProperty>
#include <QtGui/QAccessible>
#include <QtGui/QGuiApplication>
#include <QtTest/QTest>

#include <memory>

// CheckboxListTile as assistive technology sees it: one element, as the source's
// MergeSemantics makes it (checkbox_list_tile.dart:609), a list item named by its title,
// described by its subtitle, checked and mixed as the check box would be
// (checkbox.dart:650-653), selected while the tile is. The check box inside is no element
// of its own. Qt Quick Controls gives a control its role and its name only while
// accessibility is in use, so this is a program of its own that switches it on before
// anything is loaded.
class tst_CheckboxListTileAccessible : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void roleNameAndStates();

private:
    std::unique_ptr<QQuickItem> create(const QByteArray &qml);

    QQuickView m_view;
};

void tst_CheckboxListTileAccessible::initTestCase()
{
    QAccessible::setActive(true);
    m_view.resize(400, 200);
    m_view.show();
    QVERIFY(QTest::qWaitForWindowExposed(&m_view));
}

std::unique_ptr<QQuickItem> tst_CheckboxListTileAccessible::create(const QByteArray &qml)
{
    QQmlComponent component(m_view.engine());
    // The control of the style, as an app gets it
    component.setData("import QtQuick\nimport QtQuick.Controls\n" + qml, QUrl());
    std::unique_ptr<QQuickItem> item(qobject_cast<QQuickItem *>(component.create()));
    if (!item) {
        qWarning() << component.errorString();
        return nullptr;
    }
    item->setParentItem(m_view.contentItem());
    return item;
}

void tst_CheckboxListTileAccessible::roleNameAndStates()
{
    const std::unique_ptr<QQuickItem> tile = create(
            "import Material3\n"
            "CheckboxListTile { width: 360; title: \"Alice\"; subtitle: \"Member\" }");
    QVERIFY(tile);
    QAccessibleInterface *interface = QAccessible::queryAccessibleInterface(tile.get());
    QVERIFY(interface);
    QCOMPARE(interface->role(), QAccessible::ListItem);
    QCOMPARE(interface->text(QAccessible::Name), QStringLiteral("Alice"));
    QCOMPARE(interface->text(QAccessible::Description), QStringLiteral("Member"));
    QVERIFY(interface->state().checkable);
    QVERIFY(interface->state().focusable);
    QVERIFY(interface->state().selectable);
    QVERIFY(!interface->state().checked);
    QVERIFY(!interface->state().checkStateMixed);
    // one element: neither the texts nor the check box are elements beside the tile
    QCOMPARE(interface->childCount(), 0);

    QVERIFY(QQmlProperty::write(tile.get(), QStringLiteral("checked"), true));
    QVERIFY(interface->state().checked);
    QVERIFY(QQmlProperty::write(tile.get(), QStringLiteral("tristate"), true));
    QVERIFY(QQmlProperty::write(tile.get(), QStringLiteral("checkState"),
                                int(Qt::PartiallyChecked)));
    QVERIFY(!interface->state().checked);
    QVERIFY(interface->state().checkStateMixed);
    QVERIFY(!interface->state().selected);
    QVERIFY(QQmlProperty::write(tile.get(), QStringLiteral("selected"), true));
    QVERIFY(interface->state().selected);
    // the same with the check box at the start
    QVERIFY(QQmlProperty::write(tile.get(), QStringLiteral("controlAffinity"), 0));
    QCOMPARE(interface->childCount(), 0);

    tile->setEnabled(false);
    QVERIFY(interface->state().disabled);
}

int main(int argc, char **argv)
{
    QGuiApplication app(argc, argv);
    QQuickStyle::setStyle(QStringLiteral("Material3"));
    tst_CheckboxListTileAccessible test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_checkboxlisttileaccessible.moc"
