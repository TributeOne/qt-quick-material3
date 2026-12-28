// SPDX-License-Identifier: BSD-3-Clause
#include "datatable/datacellframe.h"
#include "datatable/datacolumnframe.h"
#include "datatable/datatablelayout.h"

#include <QtGui/QAccessible>
#include <QtQml/QQmlComponent>
#include <QtQml/QQmlEngine>
#include <QtQuick/QQuickItem>
#include <QtQuick/QQuickView>
#include <QtQuickControls2/QQuickStyle>
#include <QtTest/QSignalSpy>
#include <QtCore/QRegularExpression>
#include <QtTest/QTest>

#include <memory>

using Material3::DataCellFrame;
using Material3::DataColumnFrame;
using Material3::DataRowFrame;
using Material3::DataTableLayout;

// What a DataTable tells assistive technology (test/data_table_test.dart, "DataTable has correct
// roles in semantics"): a table, column headers, rows and cells, with the check boxes. Each text is
// told once; what takes a tap has the action.
class tst_DataTableTold : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void init();
    void plain();
    void reacting();
    void pressed();
    void cellPressed();

private:
    DataTableLayout *create(const QByteArray &table);

    QQuickView m_view;
    std::unique_ptr<QQuickItem> m_item;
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
    static const QHash<QAccessible::Role, QString> roles {
        { QAccessible::Table, QStringLiteral("table") },
        { QAccessible::ColumnHeader, QStringLiteral("header") },
        { QAccessible::Row, QStringLiteral("row") },
        { QAccessible::Cell, QStringLiteral("cell") },
        { QAccessible::Button, QStringLiteral("button") },
        { QAccessible::CheckBox, QStringLiteral("box") },
    };
    QList<QAccessibleInterface *> found;
    collect(QAccessible::queryAccessibleInterface(&view), found);
    QStringList lines;
    for (const QAccessibleInterface *one : std::as_const(found)) {
        QString line = roles.value(one->role(), QStringLiteral("other"));
        const QString name = one->text(QAccessible::Name);
        if (!name.isEmpty())
            line += QLatin1Char(' ') + name;
        if (one->state().selected)
            line += QStringLiteral(", selected");
        if (one->state().checked)
            line += QStringLiteral(", checked");
        if (one->state().checkStateMixed)
            line += QStringLiteral(", mixed");
        lines.append(line);
    }
    return lines;
}

void tst_DataTableTold::initTestCase()
{
    QAccessible::setActive(true);
    m_view.resize(500, 400);
    m_view.show();
    QVERIFY(QTest::qWaitForWindowExposed(&m_view));
}

void tst_DataTableTold::init()
{
    QTest::failOnWarning(
            QRegularExpression(QStringLiteral("TypeError|ReferenceError|[Bb]inding loop")));
}

DataTableLayout *tst_DataTableTold::create(const QByteArray &table)
{
    QQmlComponent component(m_view.engine());
    component.setData("import QtQuick\nimport Material3\nDataTable { " + table + " }", QUrl());
    m_item.reset(qobject_cast<QQuickItem *>(component.create()));
    if (!m_item) {
        qWarning() << component.errorString();
        return nullptr;
    }
    m_item->setParentItem(m_view.contentItem());
    return qobject_cast<DataTableLayout *>(m_item.get());
}

void tst_DataTableTold::plain()
{
    QVERIFY(create("DataColumn { label: \"Name\" }\nDataColumn { label: \"Count\" }\n"
                   "DataRow { DataCell { text: \"Alpha\" } DataCell { text: \"12\" } }"));
    QCOMPARE(told(m_view),
             QStringList({ "table", "header Name", "header Count", "row", "cell Alpha",
                           "cell 12" }));
}

void tst_DataTableTold::reacting()
{
    QVERIFY(create("DataColumn { label: \"Name\"; sortable: true }\nDataColumn { label: \"Count\" }\n"
                   "DataRow { selectable: true; selected: true\n"
                   "DataCell { text: \"Alpha\" } DataCell { text: \"12\"; onTapped: {} } }\n"
                   "DataRow { selectable: true\n"
                   "DataCell { text: \"Beta\" } DataCell { text: \"3\" } }\n"
                   // an item is called what the app says, and a cell too many is not there
                   "DataRow { selectable: true\n"
                   "DataCell { Accessible.name: \"Picture\"; content: Item { implicitWidth: 20 } }\n"
                   "DataCell { text: \"4\" } DataCell { text: \"More\" } }"));
    QTest::qWait(20);
    QStringList lines = told(m_view);
    // each once, whatever the order in which they are found
    lines.sort();
    QStringList expected { "table",
                           "header Name",
                           "header Count",
                           "box, mixed",
                           "row, selected",
                           "button Alpha, 12, selected",
                           "box, checked",
                           "cell Alpha",
                           "cell 12",
                           "row",
                           "button Beta, 3",
                           "box",
                           "cell Beta",
                           "cell 3",
                           "row",
                           "button Picture, 4",
                           "box",
                           "cell Picture",
                           "cell 4" };
    expected.sort();
    QCOMPARE(lines, expected);
}

void tst_DataTableTold::pressed()
{
    DataTableLayout *table = create("DataColumn { label: \"Name\"; sortable: true }\n"
                                    "DataRow { selectable: true\nDataCell { text: \"Alpha\" } }");
    QVERIFY(table);
    QTest::qWait(20);
    const DataRowFrame *row = table->rows().constFirst();
    const DataColumnFrame *column = table->columns().constFirst();
    QSignalSpy toggled(row, &DataRowFrame::toggled);
    QSignalSpy sort(column, &DataColumnFrame::sort);
    for (QQuickItem *item : { row->buttonItem(), column->buttonItem() }) {
        QAccessibleInterface *button = QAccessible::queryAccessibleInterface(item);
        QVERIFY(button && button->actionInterface());
        button->actionInterface()->doAction(QAccessibleActionInterface::pressAction());
    }
    // once and not twice
    QCOMPARE(toggled.size(), 1);
    QCOMPARE(sort.size(), 1);
}

// At once, without the wait for a second tap (ink_well.dart:940-943)
void tst_DataTableTold::cellPressed()
{
    const DataTableLayout *table =
            create("DataColumn { label: \"Name\" }\nDataRow { DataCell { text: \"Alpha\"\n"
                   "property string told; onTapped: told += \"tap \"\n"
                   "onDoubleTapped: told += \"twice \"; onPressed: told += \"down \" } }");
    QVERIFY(table);
    const DataCellFrame *cell = table->rows().constFirst()->cells().constFirst();
    QAccessibleInterface *button = QAccessible::queryAccessibleInterface(cell->buttonItem());
    QVERIFY(button && button->actionInterface());
    button->actionInterface()->doAction(QAccessibleActionInterface::pressAction());
    QCOMPARE(cell->property("told").toString(), QStringLiteral("tap "));
    button->actionInterface()->doAction(QAccessibleActionInterface::pressAction());
    QCOMPARE(cell->property("told").toString(), QStringLiteral("tap tap "));
}

int main(int argc, char *argv[])
{
    QQuickStyle::setStyle(QStringLiteral("Material3"));
    QGuiApplication app(argc, argv);
    tst_DataTableTold test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_datatabletold.moc"
