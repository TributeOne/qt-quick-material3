// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include "datatable/datacellframe.h"
#include "datatable/datacolumnframe.h"
#include "datatable/datarowframe.h"
#include "datatable/datatablelayout.h"

#include <QtCore/QEasingCurve>
#include <QtCore/QRegularExpression>
#include <QtGui/QCursor>
#include <QtQuick/QQuickWindow>
#include <QtTest/QSignalSpy>

#include <algorithm>
#include <cmath>

using Material3::DataCellFrame;
using Material3::DataColumnFrame;
using Material3::DataRowFrame;
using Material3::DataTableLayout;
using Material3::DataTablePart;

// DataTable with DataColumn, DataRow and DataCell (data_table.dart): the places at rest, the arrow
// at moments of its way on the test's own clock (ink/steppedscene.h), what is selected, the taps,
// the keys and the colors. The numbers are the source's constants. The widths of the columns by
// themselves: tst_tablecolumnwidth.cpp; for assistive technology: tst_datatabletold.cpp.
class tst_DataTable : public QObject
{
    Q_OBJECT

private slots:
    void init();
    void places();
    void partsAreTold();
    void givenWidth();
    void boundWidth();
    void widthThatFollowsTheHeight();
    void rowsThatGoWithTheWidth();
    void checkBoxColumn_data();
    void checkBoxColumn();
    void noCheckBoxes();
    void rowHeights();
    void editIcon();
    void mirrored();
    void headingAlignment_data();
    void headingAlignment();
    void texts();
    void narrowTexts();
    void textScale();
    void columnWidth();
    void contentWiderThanItsColumn();
    void model();
    void movedRows();
    void changedCell();
    void contentThatGoes();
    void hiddenRow();
    void hiddenColumn();
    void cellsWithoutAColumn();
    void sorts();
    void arrowAppears();
    void arrowTurns();
    void arrowTurnsBackOnTheWay();
    void arrowOfAnotherColumn();
    void arrowThatFadesOut();
    void selects();
    void selectsAll();
    void hiddenRowIsNotSelected();
    void selectAllOfTheApp();
    void rowIsRemovedByItsHandler();
    void rowGoesWhilePressed();
    void cellTakesItsTaps();
    void doubleTap();
    void secondTapThatIsNone();
    void longPressOfARow();
    void longPressBesideACheckBox();
    void longPressOfACell();
    void tapThatIsGivenUp();
    void itemInACell();
    void keys();
    void orderOfTheTabKey_data();
    void orderOfTheTabKey();
    void keyThatIsHeld();
    void keysTapAtOnce();
    void focusOfARowThatGoes();
    void rowsThatDoNotReact();
    void looks_data();
    void looks();
    void rowColors();
    void inkColors_data();
    void inkColors();
    void hover();
    void hoverFromCellToCell();
    void hoveredCellGoes();
    void hoverMirrored();
    void stopsReacting();
    void dividers();
    void borderLines();
    void borderOfOwnLines();
    void borderWithCorners();
    void cursors();
};

static bool near(double a, double b, double tolerance = 0.01)
{
    if (std::abs(a - b) <= tolerance)
        return true;
    qWarning() << a << "and not" << b;
    return false;
}

static bool sameColor(const QColor &a, const QColor &b, int tolerance = 1)
{
    const auto close = [tolerance](int x, int y) { return std::abs(x - y) <= tolerance; };
    if (close(a.red(), b.red()) && close(a.green(), b.green()) && close(a.blue(), b.blue())
        && close(a.alpha(), b.alpha()))
        return true;
    qWarning().noquote() << a.name(QColor::HexArgb) << "and not" << b.name(QColor::HexArgb);
    return false;
}

static double curve(double t, QPointF first, QPointF second)
{
    QEasingCurve curve(QEasingCurve::BezierSpline);
    curve.addCubicBezierSegment(first, second, { 1.0, 1.0 });
    return curve.valueForProgress(std::clamp(t, 0.0, 1.0));
}
static double fastOutSlowIn(double t) { return curve(t, { 0.4, 0.0 }, { 0.2, 1.0 }); }
static double easeIn(double t) { return curve(t, { 0.42, 0.0 }, { 1.0, 1.0 }); }

// A cell and a column with an item of a known size
static QByteArray cell(int width, int height = 20)
{
    return "DataCell { content: Item { implicitWidth: " + QByteArray::number(width)
            + "; implicitHeight: " + QByteArray::number(height) + " } }\n";
}
static QByteArray column(int width, const QByteArray &more = {})
{
    return "DataColumn { labelContent: Item { implicitWidth: " + QByteArray::number(width)
            + "; implicitHeight: 20 }\n" + more + " }\n";
}

static QByteArray scene(const QByteArray &table)
{
    return "Item { width: 600; height: 400\nDataTable { objectName: \"table\"\n" + table + " } }";
}

static DataTableLayout *tableOf(const SteppedScene &scene)
{
    return scene.find<DataTableLayout>(QStringLiteral("table"));
}

static QRectF placeOf(const QQuickItem *item)
{
    return { item->position(), item->size() };
}

static QPoint middleOf(const QQuickItem *item)
{
    return item->mapToScene({ item->width() / 2, item->height() / 2 }).toPoint();
}

static void click(const QQuickItem *item)
{
    QTest::mouseClick(item->window(), Qt::LeftButton, {}, middleOf(item));
}

static void draw(SteppedScene &scene)
{
    scene.grab();
    scene.step(0);
}

static const QRegularExpression faults(
        QStringLiteral("TypeError|ReferenceError|[Bb]inding loop|Unable to assign"));

void tst_DataTable::init()
{
    QTest::failOnWarning(faults);
}

static const QByteArray twoColumns = column(100) + column(50, "numeric: true");
static const QByteArray selectableRow = "DataRow { selectable: true\n" + cell(80) + cell(60) + "}";

// DT:1216-1237, 1167-1172
void tst_DataTable::places()
{
    SteppedScene scene(::scene(twoColumns + "DataRow { " + cell(80) + cell(60) + "}\nDataRow { "
                               + cell(20) + cell(30) + "}"));
    QVERIFY(scene.isValid());
    const DataTableLayout *table = tableOf(scene);
    // 24 + 100 + 28 and 28 + 60 + 24
    QCOMPARE(table->implicitWidth(), 264.0);
    QCOMPARE(table->width(), 264.0);
    QCOMPARE(table->height(), 56.0 + 2 * 48);
    const auto columns = table->columns();
    QCOMPARE(placeOf(columns.at(0)), QRectF(0, 0, 152, 56));
    QCOMPARE(placeOf(columns.at(1)), QRectF(152, 0, 112, 56));
    QCOMPARE(placeOf(columns.at(0)->labelContent()), QRectF(24, 18, 100, 20));
    // on the right: 112 - 24 - 50
    QCOMPARE(placeOf(columns.at(1)->labelContent()), QRectF(38, 18, 50, 20));
    const auto rows = table->rows();
    QCOMPARE(placeOf(rows.at(0)), QRectF(0, 56, 264, 48));
    QCOMPARE(placeOf(rows.at(1)), QRectF(0, 104, 264, 48));
    const auto cells = rows.at(1)->cells();
    QCOMPARE(placeOf(cells.at(0)), QRectF(0, 0, 152, 48));
    QCOMPARE(placeOf(cells.at(1)), QRectF(152, 0, 112, 48));
    QCOMPARE(placeOf(cells.at(0)->content()), QRectF(24, 14, 20, 20));
    QCOMPARE(placeOf(cells.at(1)->content()), QRectF(58, 14, 30, 20));
}

// What is made late is told, for a binding to it
void tst_DataTable::partsAreTold()
{
    SteppedScene scene(::scene("readonly property Item arrow: first.arrowItem\n"
                               "readonly property Item icon: only.editIconItem\n"
                               "DataColumn { id: first; label: \"Name\"; sortable: true }\n"
                               "DataRow { DataCell { id: only; text: \"A\"; showEditIcon: true } }"));
    const DataTableLayout *table = tableOf(scene);
    const QQuickItem *arrow = table->columns().constFirst()->arrowItem();
    const QQuickItem *icon = table->rows().constFirst()->cells().constFirst()->editIconItem();
    QVERIFY(arrow && icon);
    QCOMPARE(table->property("arrow").value<QQuickItem *>(), arrow);
    QCOMPARE(table->property("icon").value<QQuickItem *>(), icon);
}

void tst_DataTable::givenWidth()
{
    SteppedScene scene(::scene("width: 400\n" + twoColumns + "DataRow { " + cell(80) + cell(60)
                               + "}"));
    DataTableLayout *table = tableOf(scene);
    // the only column that is not numeric gets the rest (DT:1233)
    QCOMPARE(table->columns().at(0)->width(), 288.0);
    QCOMPARE(table->columns().at(1)->width(), 112.0);
    // what it wants does not depend on what it has
    QCOMPARE(table->implicitWidth(), 264.0);
    // with two of them all grow alike
    table->columns().at(1)->setNumeric(false);
    draw(scene);
    QCOMPARE(table->columns().at(0)->width(), 152.0 + 68);
    QCOMPARE(table->columns().at(1)->width(), 112.0 + 68);
}

// width: Math.max(implicitWidth, view.width), as DataTable.qml has it
void tst_DataTable::boundWidth()
{
    SteppedScene scene("Item { id: root; width: 600; height: 400; property int grown: 60\n"
                       "DataTable { objectName: \"table\"; width: Math.max(implicitWidth, 300)\n"
                       + column(60) + column(60, "numeric: true")
                       + "DataRow { DataCell { content: Item { implicitWidth: root.grown;"
                         " implicitHeight: 20 } }\n" + cell(60) + "} } }");
    const DataTableLayout *table = tableOf(scene);
    const auto widths = [table] {
        const auto columns = table->columns();
        const DataRowFrame *row = table->rows().constFirst();
        return QList<qreal> { table->width(), columns.at(0)->width(), columns.at(1)->width(),
                              row->width(), row->cells().at(0)->width() };
    };
    const QList<qreal> small { 300, 188, 112, 300, 188 };
    QCOMPARE(widths(), small);
    // past the view, and back
    scene.root()->setProperty("grown", 260);
    draw(scene);
    QCOMPARE(widths(), QList<qreal>({ 424, 312, 112, 424, 312 }));
    scene.root()->setProperty("grown", 60);
    draw(scene);
    QCOMPARE(widths(), small);
}

// As beside a scroll bar that takes its room only where it is needed
void tst_DataTable::widthThatFollowsTheHeight()
{
    SteppedScene scene(::scene("width: implicitHeight > 110 ? 250 : 300\n" + column(60) + "DataRow { "
                               + cell(60) + "}\nDataRow { visible: false\n" + cell(60) + "}"));
    const DataTableLayout *table = tableOf(scene);
    const auto rows = table->rows();
    QCOMPARE(rows.at(0)->width(), 300.0);
    rows.at(1)->setVisible(true);
    draw(scene);
    QCOMPARE(table->width(), 250.0);
    QCOMPARE(rows.at(0)->width(), 250.0);
    QCOMPARE(table->columns().constFirst()->width(), 250.0);
    rows.at(1)->setVisible(false);
    draw(scene);
    QCOMPARE(rows.at(0)->width(), 300.0);
}

// The app may answer the new width with other rows, while the old ones are being placed
void tst_DataTable::rowsThatGoWithTheWidth()
{
    SteppedScene scene("Item { id: root; width: 600; height: 400; property int grown: 60\n"
                       "DataTable { id: table; objectName: \"table\"\n"
                       "DataColumn { labelContent: Item { implicitWidth: root.grown;"
                       " implicitHeight: 20 } }\n"
                       "Repeater { model: table.implicitWidth > 200 ? 1 : 3\nDataRow { "
                       + cell(40) + "} } } }");
    const DataTableLayout *table = tableOf(scene);
    QCOMPARE(table->height(), 56.0 + 3 * 48);
    scene.root()->setProperty("grown", 300);
    draw(scene);
    QCOMPARE(table->rows().size(), 1);
    QCOMPARE(table->height(), 56.0 + 48);
    QCOMPARE(table->rows().constFirst()->width(), 348.0);
    scene.root()->setProperty("grown", 60);
    draw(scene);
    QCOMPARE(table->rows().size(), 3);
    QCOMPARE(table->height(), 56.0 + 3 * 48);
    QCOMPARE(table->rows().constLast()->y(), 56.0 + 2 * 48);
}

void tst_DataTable::checkBoxColumn_data()
{
    QTest::addColumn<QByteArray>("more");
    QTest::addColumn<qreal>("width");
    QTest::addColumn<qreal>("boxAt");
    QTest::addColumn<qreal>("contentAt");
    // 24 + 18 + 12, and 12 before the first column (DT:889-898, 1216-1218)
    QTest::newRow("default") << QByteArray() << 54.0 << 24.0 << 12.0;
    QTest::newRow("margin of the table")
            << QByteArray("horizontalMargin: 10") << 33.0 << 10.0 << 5.0;
    QTest::newRow("its own margin")
            << QByteArray("checkboxHorizontalMargin: 7") << 32.0 << 7.0 << 24.0;
}

void tst_DataTable::checkBoxColumn()
{
    QFETCH(QByteArray, more);
    QFETCH(qreal, width);
    QFETCH(qreal, boxAt);
    QFETCH(qreal, contentAt);
    SteppedScene scene(::scene(more + "\n" + twoColumns + selectableRow));
    const DataTableLayout *table = tableOf(scene);
    const DataRowFrame *row = table->rows().constFirst();
    QCOMPARE(row->cells().constFirst()->x(), width);
    QCOMPARE(table->columns().constFirst()->x(), width);
    QCOMPARE(row->cells().constFirst()->content()->x(), contentAt);
    for (const QQuickItem *box : { table->headingCheckBoxItem(), row->checkBoxItem() }) {
        QVERIFY(box && box->isVisible());
        QCOMPARE(box->x(), boxAt);
        QCOMPARE(box->width(), 18.0);
        QCOMPARE(box->y() + box->height() / 2, box->parentItem() == table ? 28.0 : 24.0);
    }
}

void tst_DataTable::noCheckBoxes()
{
    SteppedScene scene(::scene("showCheckboxColumn: false\n" + twoColumns + selectableRow));
    DataTableLayout *table = tableOf(scene);
    DataRowFrame *row = table->rows().constFirst();
    QCOMPARE(row->cells().constFirst()->x(), 0.0);
    QVERIFY(!row->checkBoxItem());
    // a tap still selects
    click(row);
    QVERIFY(row->isSelected());
    // they come and go with the first row that can be selected
    table->setShowCheckboxColumn(true);
    draw(scene);
    QCOMPARE(row->cells().constFirst()->x(), 54.0);
    row->setSelectable(false);
    draw(scene);
    QCOMPARE(row->cells().constFirst()->x(), 0.0);
    QVERIFY(!row->checkBoxItem()->isVisible());
    QVERIFY(!table->headingCheckBoxItem()->isVisible());
}

// DT:1043-1056, 1301
void tst_DataTable::rowHeights()
{
    SteppedScene scene(::scene("dataRowMinHeight: 40; dataRowMaxHeight: 60; headingRowHeight: 30\n"
                               + twoColumns + "DataRow { " + cell(80, 20) + cell(60, 20)
                               + "}\nDataRow { " + cell(80, 50) + cell(60, 20) + "}\nDataRow { "
                               + cell(80, 100) + cell(60, 20) + "}"));
    const DataTableLayout *table = tableOf(scene);
    const auto rows = table->rows();
    QCOMPARE(placeOf(rows.at(0)), QRectF(0, 30, 264, 40));
    QCOMPARE(placeOf(rows.at(1)), QRectF(0, 70, 264, 50));
    QCOMPARE(placeOf(rows.at(2)), QRectF(0, 120, 264, 60));
    QCOMPARE(table->height(), 180.0);
    // the lower cell is in the middle
    QCOMPARE(placeOf(rows.at(1)->cells().at(1)), QRectF(152, 5, 112, 40));
    // the one that is too high begins at the top and is cut off
    QCOMPARE(rows.at(2)->cells().at(0)->content()->y(), 0.0);
    QVERIFY(rows.at(2)->cells().at(0)->clip());
    QVERIFY(!rows.at(1)->cells().at(0)->clip());
}

// DT:1019-1026
void tst_DataTable::editIcon()
{
    SteppedScene scene(::scene(twoColumns
                               + "DataRow { DataCell { showEditIcon: true; content: Item {"
                                 " implicitWidth: 90; implicitHeight: 20 } }\n"
                                 "DataCell { showEditIcon: true; content: Item {"
                                 " implicitWidth: 40; implicitHeight: 20 } } }"));
    const auto cells = tableOf(scene)->rows().constFirst()->cells();
    // the icon counts: 90 + 18 is more than the 100 of the heading
    QCOMPARE(cells.at(0)->width(), 24.0 + 108 + 28);
    QCOMPARE(placeOf(cells.at(0)->content()), QRectF(24, 14, 90, 20));
    QCOMPARE(placeOf(cells.at(0)->editIconItem()), QRectF(24 + 90, 15, 18, 18));
    // before it in a numeric one
    QCOMPARE(cells.at(1)->width(), 28.0 + 58 + 24);
    QCOMPARE(placeOf(cells.at(1)->editIconItem()), QRectF(28, 15, 18, 18));
    QCOMPARE(placeOf(cells.at(1)->content()), QRectF(28 + 18, 14, 40, 20));
}

void tst_DataTable::mirrored()
{
    SteppedScene scene(::scene("LayoutMirroring.enabled: true\n" + twoColumns + selectableRow));
    const DataTableLayout *table = tableOf(scene);
    const DataRowFrame *row = table->rows().constFirst();
    const qreal width = 54 + 12 + 100 + 28 + 112;
    QCOMPARE(table->width(), width);
    QCOMPARE(row->checkBoxItem()->x(), width - 24 - 18);
    const auto cells = row->cells();
    QCOMPARE(cells.at(0)->x(), 112.0);
    QCOMPARE(cells.at(0)->content()->x(), 140.0 - 12 - 80);
    // the numeric one keeps its texts on the right; the margins are the other way round
    QCOMPARE(cells.at(1)->x(), 0.0);
    QCOMPARE(cells.at(1)->content()->x(), 112.0 - 28 - 60);
}

void tst_DataTable::headingAlignment_data()
{
    QTest::addColumn<QByteArray>("alignment");
    QTest::addColumn<bool>("sortable");
    QTest::addColumn<bool>("numeric");
    QTest::addColumn<qreal>("label");
    QTest::addColumn<qreal>("arrow");
    // 248 - 24 - 24 leaves 200, of which the label has 60 and the arrow with its gap 18
    // (DT:943-961; flutter: rendering/flex.dart, _distributeSpace)
    QTest::newRow("start") << QByteArray("Start") << true << false << 0.0 << 60.0;
    QTest::newRow("end") << QByteArray("End") << true << false << 122.0 << 182.0;
    QTest::newRow("center, with the same room before it")
            << QByteArray("Center") << true << false << 52.0 + 18 << 52.0 + 78;
    QTest::newRow("center, no arrow") << QByteArray("Center") << false << false << 70.0 << -1.0;
    QTest::newRow("space between")
            << QByteArray("SpaceBetween") << true << false << 0.0 << 60.0 + 61;
    QTest::newRow("space around")
            << QByteArray("SpaceAround") << true << false << 122.0 / 6 << 60 + 122.0 / 2;
    QTest::newRow("space evenly")
            << QByteArray("SpaceEvenly") << true << false << 122.0 / 4 << 60 + 122.0 / 2;
    QTest::newRow("numeric, from the right")
            << QByteArray("Start") << true << true << 200.0 - 60 << 200.0 - 76;
}

void tst_DataTable::headingAlignment()
{
    QFETCH(QByteArray, alignment);
    QFETCH(bool, sortable);
    QFETCH(bool, numeric);
    QFETCH(qreal, label);
    QFETCH(qreal, arrow);
    SteppedScene scene(::scene("width: 248\n"
                               + column(60, "headingRowAlignment: DataColumn." + alignment
                                                + "; sortable: " + (sortable ? "true" : "false")
                                                + "; numeric: " + (numeric ? "true" : "false"))));
    const DataColumnFrame *heading = tableOf(scene)->columns().constFirst();
    QVERIFY(near(heading->labelContent()->x(), 24 + label));
    if (arrow >= 0) {
        QVERIFY(near(heading->arrowItem()->x(), 24 + arrow));
        QCOMPARE(heading->arrowItem()->y(), 20.0);
    } else {
        QVERIFY(!heading->arrowItem());
    }
}

void tst_DataTable::texts()
{
    SteppedScene scene(::scene("DataColumn { label: \"A long heading\" }\n"
                               "DataColumn { label: \"N\"; numeric: true }\n"
                               "DataRow { DataCell { text: \"Alpha\" } DataCell { text: \"4567\" } }"));
    const DataTableLayout *table = tableOf(scene);
    const QQuickItem *heading = table->columns().at(0)->labelItem();
    const auto cells = table->rows().constFirst()->cells();
    // a text is as wide as its glyphs, not rounded
    QVERIFY(near(table->columns().at(0)->width(), 24 + heading->implicitWidth() + 28));
    QVERIFY(near(cells.at(1)->width(), 28 + cells.at(1)->labelItem()->implicitWidth() + 24));
    QCOMPARE(heading->height(), 20.0);
    QCOMPARE(cells.at(0)->labelItem()->height(), 20.0);
    QCOMPARE(cells.at(0)->labelItem()->y(), 14.0);
    QCOMPARE(cells.at(0)->labelItem()->property("lineCount").toInt(), 1);
}

void tst_DataTable::narrowTexts()
{
    SteppedScene scene(::scene(
            "width: 220; dataRowMaxHeight: Infinity\n"
            "DataColumn { label: \"Name\" }\nDataColumn { label: \"Note\" }\n"
            "DataRow { DataCell { text: \"Alpha\" } DataCell { text: \"Some words of a note that is"
            " too long for a line\" } }\nDataRow { DataCell { text: \"Beta\" }"
            " DataCell { text: \"Short\" } }"));
    const DataTableLayout *table = tableOf(scene);
    const auto cells = table->rows().at(0)->cells();
    QCOMPARE(cells.at(0)->width() + cells.at(1)->width(), 220.0);
    const int lines = cells.at(1)->labelItem()->property("lineCount").toInt();
    QVERIFY(lines > 2);
    QCOMPARE(table->rows().at(0)->height(), std::max(48.0, lines * 20.0));
    QCOMPARE(table->rows().at(1)->height(), 48.0);
    QVERIFY(table->implicitWidth() > 300);
    // no column gets narrower than its longest word
    SteppedScene least(::scene("width: 60\nDataColumn { label: \"A heading\" }\n"
                               "DataRow { DataCell { text: \"Some words\" } }"));
    const DataColumnFrame *narrow = tableOf(least)->columns().constFirst();
    QVERIFY(narrow->width() > 48 + 30);
    QVERIFY(narrow->width() < tableOf(least)->implicitWidth());
}

void tst_DataTable::textScale()
{
    const QByteArray table = "DataColumn { label: \"Name\" }\n"
                             "DataRow { DataCell { text: \"Some words\" } }";
    SteppedScene once(::scene(table));
    SteppedScene twice("Item { width: 600; height: 400; Theme.textScale: 2\n"
                       "DataTable { objectName: \"table\"\n"
                       + table + " } }");
    const DataTableLayout *small = tableOf(once);
    const DataTableLayout *large = tableOf(twice);
    const qreal ratio = (large->width() - 48) / (small->width() - 48);
    QVERIFY(near(ratio, 2, 0.1));
    // the measures of the table are not scaled
    QCOMPARE(large->height(), 104.0);
}

void tst_DataTable::columnWidth()
{
    SteppedScene scene(::scene(
            "width: 500\n" + column(60, "columnWidth: TableColumnWidths.fixed(90)")
            + column(60, "columnWidth: TableColumnWidths.fraction(0.2)")
            + column(60, "columnWidth: TableColumnWidths.max(TableColumnWidths.fixed(30),"
                         " TableColumnWidths.intrinsic())")
            + column(60, "columnWidth: TableColumnWidths.flex()")));
    DataTableLayout *table = tableOf(scene);
    const auto columns = table->columns();
    QCOMPARE(columns.at(0)->width(), 90.0);
    QCOMPARE(columns.at(1)->width(), 100.0);
    QCOMPARE(columns.at(2)->width(), 28.0 + 60 + 28);
    QCOMPARE(columns.at(3)->width(), 500.0 - 90 - 100 - 116);
    columns.at(0)->resetColumnWidth();
    draw(scene);
    QCOMPARE(columns.at(0)->width(), 24.0 + 60 + 28);
}

// An item without an implicit width keeps the one the app gave it
void tst_DataTable::contentWiderThanItsColumn()
{
    SteppedScene scene(::scene(
            column(10, "columnWidth: TableColumnWidths.fixed(100)")
            + column(10, "columnWidth: TableColumnWidths.fixed(100); numeric: true")
            + "DataRow { DataCell { content: Item { width: 300; height: 20 } }\n"
              "DataCell { content: Item { width: 300; height: 20 } } }\nDataRow { "
            + cell(300) + "DataCell { content: Item { width: 30; height: 20 } } }"));
    const auto rows = tableOf(scene)->rows();
    QCOMPARE(rows.at(0)->cells().at(0)->width(), 100.0);
    QVERIFY(rows.at(0)->cells().at(0)->clip());
    QVERIFY(rows.at(0)->cells().at(1)->clip());
    // one with an implicit width gets the room there is
    QCOMPARE(rows.at(1)->cells().at(0)->content()->width(), 100.0 - 24 - 28);
    QVERIFY(!rows.at(1)->cells().at(0)->clip());
    QVERIFY(!rows.at(1)->cells().at(1)->clip());
}

void tst_DataTable::model()
{
    SteppedScene scene("Item { width: 600; height: 400\n"
                       "ListModel { id: items; objectName: \"items\"\n"
                       "ListElement { wide: 40 } ListElement { wide: 70 } }\n"
                       "function add() { items.append({ wide: 120 }) }\n"
                       "function drop() { items.remove(2) }\n"
                       "DataTable { objectName: \"table\"\n" + column(50)
                       + "Repeater { model: items\nDataRow { id: row; required property int wide\n"
                         "DataCell { content: Item { implicitWidth: row.wide; implicitHeight: 20 }"
                         " } } } } }");
    const DataTableLayout *table = tableOf(scene);
    QCOMPARE(table->rows().size(), 2);
    QCOMPARE(table->width(), 48.0 + 70);
    QMetaObject::invokeMethod(scene.root(), "add");
    draw(scene);
    QCOMPARE(table->width(), 48.0 + 120);
    QCOMPARE(table->height(), 56.0 + 3 * 48);
    QMetaObject::invokeMethod(scene.root(), "drop");
    draw(scene);
    QCOMPARE(table->width(), 48.0 + 70);
    QCOMPARE(table->height(), 56.0 + 2 * 48);
}

// Nothing tells of another order alone (childlayout.h)
void tst_DataTable::movedRows()
{
    SteppedScene scene("Item { width: 600; height: 400\n"
                       "ListModel { id: items\nListElement { name: \"a\" }"
                       " ListElement { name: \"b\" } ListElement { name: \"c\" } }\n"
                       "function move() { items.move(0, 2, 1) }\n"
                       "DataTable { objectName: \"table\"\n" + column(50)
                       + "Repeater { model: items\nDataRow { required property string name\n"
                       + cell(40) + "} } } }");
    DataTableLayout *table = tableOf(scene);
    QMetaObject::invokeMethod(scene.root(), "move");
    QVERIFY(QMetaObject::invokeMethod(table, "forceLayout"));
    const auto rows = table->rows();
    const char *names[] = { "b", "c", "a" };
    for (int i = 0; i < 3; ++i) {
        QCOMPARE(rows.at(i)->property("name").toString(), QLatin1String(names[i]));
        QCOMPARE(rows.at(i)->y(), 56.0 + i * 48);
    }
}

void tst_DataTable::changedCell()
{
    SteppedScene scene(::scene(column(50) + "DataRow { " + cell(60) + "}"));
    const DataTableLayout *table = tableOf(scene);
    QQuickItem *content = table->rows().constFirst()->cells().constFirst()->content();
    content->setImplicitWidth(130);
    draw(scene);
    QCOMPARE(table->width(), 48.0 + 130);
    content->setImplicitWidth(10);
    draw(scene);
    QCOMPARE(table->width(), 48.0 + 50);
}

void tst_DataTable::contentThatGoes()
{
    SteppedScene scene(::scene(
            "DataColumn { label: \"Name\"; labelContent: Item { implicitWidth: 200;"
            " implicitHeight: 20 } }\n"
            "DataRow { DataCell { text: \"Alpha\"; content: Item { implicitWidth: 250;"
            " implicitHeight: 20 } } }"));
    DataTableLayout *table = tableOf(scene);
    DataColumnFrame *column = table->columns().constFirst();
    DataCellFrame *cell = table->rows().constFirst()->cells().constFirst();
    QVERIFY(!cell->labelItem()->isVisible());
    // deleted by the app
    delete cell->content();
    draw(scene);
    QVERIFY(cell->labelItem()->isVisible());
    QCOMPARE(table->width(), 48.0 + 200);
    delete column->labelContent();
    draw(scene);
    QVERIFY(column->labelItem()->isVisible());
    QVERIFY(table->width() < 48 + 100);
    // another one, and none
    auto *first = new QQuickItem(table);
    first->setImplicitWidth(120);
    auto *second = new QQuickItem(table);
    second->setImplicitWidth(150);
    cell->setContent(first);
    draw(scene);
    QCOMPARE(table->width(), 48.0 + 120);
    cell->setContent(second);
    draw(scene);
    QCOMPARE(table->width(), 48.0 + 150);
    QVERIFY(!first->parentItem());
    // the one before has nothing to say any more
    first->setImplicitWidth(500);
    delete first;
    draw(scene);
    QCOMPARE(table->width(), 48.0 + 150);
    QVERIFY(!cell->labelItem()->isVisible());
    cell->setContent(nullptr);
    draw(scene);
    QVERIFY(cell->labelItem()->isVisible());
    QVERIFY(table->width() < 48 + 100);
}

void tst_DataTable::hiddenRow()
{
    SteppedScene scene(::scene(column(50) + "DataRow { " + cell(60) + "}\nDataRow { " + cell(90)
                               + "}"));
    const DataTableLayout *table = tableOf(scene);
    table->rows().at(1)->setVisible(false);
    draw(scene);
    QCOMPARE(table->height(), 56.0 + 48);
    QCOMPARE(table->width(), 48.0 + 60);
}

void tst_DataTable::hiddenColumn()
{
    SteppedScene scene(::scene("sortColumnIndex: 2\n" + column(60) + column(80)
                               + column(100, "sortable: true") + "DataRow { " + cell(60) + cell(80)
                               + cell(100) + "}"));
    draw(scene);
    const DataTableLayout *table = tableOf(scene);
    const auto columns = table->columns();
    const auto cells = table->rows().constFirst()->cells();
    // the arrow has its room beside the third label
    const qreal all = 24 + 60 + 28 + 28 + 80 + 28 + 28 + 118 + 24;
    QCOMPARE(table->width(), all);
    columns.at(1)->setVisible(false);
    draw(scene);
    QCOMPARE(table->width(), all - 136);
    QVERIFY(!cells.at(1)->isVisible());
    QCOMPARE(cells.at(0)->x(), 0.0);
    QCOMPARE(cells.at(2)->x(), 112.0);
    QCOMPARE(columns.at(2)->x(), 112.0);
    QCOMPARE(table->columnEdges(), QList<qreal>({ 112 }));
    // it is counted
    QCOMPARE(columns.at(2)->arrowItem()->opacity(), 1.0);
    QSignalSpy sort(columns.at(2), &DataColumnFrame::sort);
    click(columns.at(2));
    QCOMPARE(sort.takeFirst(), QList<QVariant>({ 2, false }));
    // the last one that is shown has the margin of the last
    columns.at(1)->setVisible(true);
    columns.at(2)->setVisible(false);
    draw(scene);
    QVERIFY(cells.at(1)->isVisible());
    QVERIFY(!cells.at(2)->isVisible());
    QCOMPARE(table->width(), 24.0 + 60 + 28 + 28 + 80 + 24);
    QCOMPARE(cells.at(1)->x(), 112.0);
}

// The source asserts one for each column (DT:517-520)
void tst_DataTable::cellsWithoutAColumn()
{
    SteppedScene scene(::scene(column(60) + column(60) + "DataRow { " + cell(60) + cell(60)
                               + cell(300, 40) + "}\nDataRow { " + cell(50) + "}"));
    const DataTableLayout *table = tableOf(scene);
    const auto rows = table->rows();
    QCOMPARE(table->width(), 224.0);
    QVERIFY(rows.at(0)->cells().at(1)->isVisible());
    QVERIFY(!rows.at(0)->cells().at(2)->isVisible());
    QCOMPARE(placeOf(rows.at(1)->cells().at(0)), QRectF(0, 0, 112, 48));
}

// DT:1246-1251
void tst_DataTable::sorts()
{
    SteppedScene scene(::scene(column(60, "sortable: true") + column(60, "sortable: true")
                               + column(60)));
    DataTableLayout *table = tableOf(scene);
    const auto columns = table->columns();
    QSignalSpy first(columns.at(0), &DataColumnFrame::sort);
    QSignalSpy second(columns.at(1), &DataColumnFrame::sort);
    click(columns.at(0));
    QCOMPARE(first.takeFirst(), QList<QVariant>({ 0, true }));
    // the app sorts; nothing has changed yet
    QCOMPARE(table->sortColumnIndex(), -1);
    table->setSortColumnIndex(0);
    click(columns.at(0));
    QCOMPARE(first.takeFirst(), QList<QVariant>({ 0, false }));
    table->setSortAscending(false);
    click(columns.at(0));
    QCOMPARE(first.takeFirst(), QList<QVariant>({ 0, true }));
    click(columns.at(1));
    QCOMPARE(second.takeFirst(), QList<QVariant>({ 1, true }));
    QVERIFY(!columns.at(2)->buttonItem());
}

static double turnsOfArrow(const DataColumnFrame *column)
{
    return column->arrowItem()->property("halfTurns").toDouble();
}

// DT:1407-1518
void tst_DataTable::arrowAppears()
{
    SteppedScene scene(::scene(column(60, "sortable: true")));
    draw(scene);
    DataTableLayout *table = tableOf(scene);
    const DataColumnFrame *column = table->columns().constFirst();
    QCOMPARE(column->arrowItem()->opacity(), 0.0);
    // both at once, in either order: it comes with its direction
    table->setSortColumnIndex(0);
    table->setSortAscending(false);
    draw(scene);
    QCOMPARE(column->arrowItem()->opacity(), 0.0);
    QCOMPARE(turnsOfArrow(column), 1.0);
    scene.step(75);
    QVERIFY(near(column->arrowItem()->opacity(), fastOutSlowIn(0.5)));
    QCOMPARE(turnsOfArrow(column), 1.0);
    scene.step(75);
    QCOMPARE(column->arrowItem()->opacity(), 1.0);
    table->setSortColumnIndex(-1);
    draw(scene);
    scene.step(50);
    QVERIFY(near(column->arrowItem()->opacity(), fastOutSlowIn(2.0 / 3)));
    scene.step(100);
    QCOMPARE(column->arrowItem()->opacity(), 0.0);
    QCOMPARE(turnsOfArrow(column), 1.0);
}

void tst_DataTable::arrowTurns()
{
    SteppedScene scene(::scene("sortColumnIndex: 0\n" + column(60, "sortable: true")));
    draw(scene);
    DataTableLayout *table = tableOf(scene);
    const DataColumnFrame *column = table->columns().constFirst();
    // there from the start
    QCOMPARE(column->arrowItem()->opacity(), 1.0);
    QCOMPARE(turnsOfArrow(column), 0.0);
    table->setSortAscending(false);
    draw(scene);
    scene.step(75);
    QVERIFY(near(turnsOfArrow(column), easeIn(0.5)));
    scene.step(75);
    QCOMPARE(turnsOfArrow(column), 1.0);
    // on in the same direction, not back
    table->setSortAscending(true);
    draw(scene);
    scene.step(75);
    QVERIFY(near(turnsOfArrow(column), 1 + easeIn(0.5)));
    scene.step(75);
    QCOMPARE(turnsOfArrow(column), 0.0);
}

void tst_DataTable::arrowTurnsBackOnTheWay()
{
    SteppedScene scene(::scene("sortColumnIndex: 0\n" + column(60, "sortable: true")));
    draw(scene);
    DataTableLayout *table = tableOf(scene);
    const DataColumnFrame *column = table->columns().constFirst();
    table->setSortAscending(false);
    draw(scene);
    scene.step(100);
    table->setSortAscending(true);
    draw(scene);
    scene.step(50);
    QVERIFY(near(turnsOfArrow(column), easeIn(1.0 / 3)));
    scene.step(50);
    QCOMPARE(turnsOfArrow(column), 0.0);
}

void tst_DataTable::arrowOfAnotherColumn()
{
    SteppedScene scene(::scene("sortColumnIndex: 0; sortAscending: false\n"
                               + column(60, "sortable: true") + column(60, "sortable: true")));
    draw(scene);
    DataTableLayout *table = tableOf(scene);
    const auto columns = table->columns();
    table->setSortColumnIndex(1);
    table->setSortAscending(true);
    draw(scene);
    scene.step(75);
    // the one that goes keeps its direction
    QCOMPARE(turnsOfArrow(columns.at(0)), 1.0);
    QVERIFY(near(columns.at(0)->arrowItem()->opacity(), fastOutSlowIn(0.5)));
    QCOMPARE(turnsOfArrow(columns.at(1)), 0.0);
    QVERIFY(near(columns.at(1)->arrowItem()->opacity(), fastOutSlowIn(0.5)));
}

void tst_DataTable::arrowThatFadesOut()
{
    SteppedScene scene(::scene("sortColumnIndex: 0\n" + column(60, "sortable: true")));
    draw(scene);
    DataTableLayout *table = tableOf(scene);
    const DataColumnFrame *column = table->columns().constFirst();
    table->setSortColumnIndex(-1);
    draw(scene);
    scene.step(50);
    // the direction is of another column now (DT:956)
    table->setSortAscending(false);
    draw(scene);
    scene.step(25);
    QCOMPARE(turnsOfArrow(column), 0.0);
    QVERIFY(near(column->arrowItem()->opacity(), fastOutSlowIn(0.5)));
    // it comes back before it was gone, and turns where everybody sees it (DT:1473-1491)
    table->setSortColumnIndex(0);
    draw(scene);
    scene.step(30);
    QVERIFY(near(column->arrowItem()->opacity(), fastOutSlowIn(0.7)));
    QVERIFY(near(turnsOfArrow(column), easeIn(0.2)));
    scene.step(120);
    QCOMPARE(column->arrowItem()->opacity(), 1.0);
    QCOMPARE(turnsOfArrow(column), 1.0);
}

void tst_DataTable::selects()
{
    SteppedScene scene(::scene(twoColumns + selectableRow + "\n" + selectableRow));
    DataTableLayout *table = tableOf(scene);
    DataRowFrame *row = table->rows().constFirst();
    QSignalSpy toggled(row, &DataRowFrame::toggled);
    // anywhere in the row, also in the room between two cells
    click(row->cells().constFirst());
    QVERIFY(row->isSelected());
    QCOMPARE(toggled.takeFirst(), QVariantList { true });
    QCOMPARE(row->checkBoxItem()->property("checkState").toInt(), int(Qt::Checked));
    // the check box does the same, once
    click(row->checkBoxItem());
    QVERIFY(!row->isSelected());
    QCOMPARE(toggled.size(), 1);
    QCOMPARE(toggled.takeFirst(), QVariantList { false });
    QCOMPARE(row->checkBoxItem()->property("checkState").toInt(), int(Qt::Unchecked));
    // the app does it without a signal
    row->setSelected(true);
    QCOMPARE(toggled.size(), 0);
    QCOMPARE(row->checkBoxItem()->property("checkState").toInt(), int(Qt::Checked));
}

// DT:838-851, 1103-1111
void tst_DataTable::selectsAll()
{
    SteppedScene scene(::scene(twoColumns + selectableRow + "\nDataRow { " + cell(80) + cell(60)
                               + "}\n" + selectableRow));
    DataTableLayout *table = tableOf(scene);
    const auto rows = table->rows();
    QQuickItem *box = table->headingCheckBoxItem();
    QSignalSpy all(table, &DataTableLayout::selectAll);
    QSignalSpy toggled(rows.at(2), &DataRowFrame::toggled);
    const auto state = [box] { return box->property("checkState").toInt(); };
    QCOMPARE(state(), int(Qt::Unchecked));
    // the row that cannot be selected does not count
    QVERIFY(!rows.at(1)->checkBoxItem()->isEnabled());
    rows.at(0)->setSelected(true);
    QCOMPARE(state(), int(Qt::PartiallyChecked));
    // some: all
    click(box);
    QCOMPARE(state(), int(Qt::Checked));
    QVERIFY(rows.at(0)->isSelected() && !rows.at(1)->isSelected() && rows.at(2)->isSelected());
    QCOMPARE(toggled.size(), 1);
    QCOMPARE(all.takeFirst(), QVariantList { true });
    // all: none
    click(box);
    QCOMPARE(state(), int(Qt::Unchecked));
    QVERIFY(!rows.at(0)->isSelected() && !rows.at(2)->isSelected());
    QCOMPARE(all.takeFirst(), QVariantList { false });
    // none: all
    click(box);
    QCOMPARE(state(), int(Qt::Checked));
    // a row that goes counts no more
    rows.at(0)->setSelected(false);
    QCOMPARE(state(), int(Qt::PartiallyChecked));
    delete rows.at(0);
    QCOMPARE(state(), int(Qt::Checked));
}

// What nobody sees does not count, and a tap does not select it
void tst_DataTable::hiddenRowIsNotSelected()
{
    SteppedScene scene(::scene(twoColumns + selectableRow + "\n" + selectableRow
                               + "\nDataRow { selectable: true; visible: false\n" + cell(80)
                               + cell(60) + "}"));
    DataTableLayout *table = tableOf(scene);
    const auto rows = table->rows();
    rows.at(0)->setSelected(true);
    rows.at(1)->setSelected(true);
    QCOMPARE(table->headingCheckState(), int(Qt::Checked));
    rows.at(1)->setSelected(false);
    click(table->headingCheckBoxItem());
    QVERIFY(rows.at(1)->isSelected());
    QVERIFY(!rows.at(2)->isSelected());
    // it counts when it comes
    rows.at(2)->setVisible(true);
    draw(scene);
    QCOMPARE(table->headingCheckState(), int(Qt::PartiallyChecked));
    // below a hidden table every row says that it is not visible
    table->setVisible(false);
    table->forceLayout();
    QCOMPARE(table->headingCheckState(), int(Qt::PartiallyChecked));
    table->setVisible(true);
    rows.at(2)->setVisible(false);
    draw(scene);
    QCOMPARE(table->headingCheckState(), int(Qt::Checked));
    // the only ones that can be selected are hidden
    rows.at(0)->setSelectable(false);
    rows.at(1)->setSelectable(false);
    draw(scene);
    QVERIFY(!table->headingCheckBoxItem()->isVisible());
    QCOMPARE(table->headingCheckState(), int(Qt::Unchecked));
}

void tst_DataTable::selectAllOfTheApp()
{
    SteppedScene scene(::scene("selectsAllRows: false\n" + twoColumns + selectableRow));
    DataTableLayout *table = tableOf(scene);
    QSignalSpy all(table, &DataTableLayout::selectAll);
    click(table->headingCheckBoxItem());
    QCOMPARE(all.takeFirst(), QVariantList { true });
    QVERIFY(!table->rows().constFirst()->isSelected());
    QCOMPARE(table->headingCheckState(), int(Qt::Unchecked));
    QCOMPARE(table->headingCheckBoxItem()->property("checkState").toInt(), int(Qt::Unchecked));
}

void tst_DataTable::rowIsRemovedByItsHandler()
{
    SteppedScene scene(::scene(
            twoColumns + "Repeater { id: many; model: 3\nDataRow { selectable: true\n"
                         "onToggled: many.model = 0\n" + cell(80) + cell(60) + "} }"));
    DataTableLayout *table = tableOf(scene);
    QSignalSpy all(table, &DataTableLayout::selectAll);
    click(table->headingCheckBoxItem());
    QCOMPARE(all.size(), 1);
    draw(scene);
    QCOMPARE(table->rows().size(), 0);
    QCOMPARE(table->height(), 56.0);
}

void tst_DataTable::rowGoesWhilePressed()
{
    SteppedScene scene("Item { id: root; width: 600; height: 400\n"
                       "property int count: 2; property int taps: 0\n"
                       "DataTable { objectName: \"table\"\n" + twoColumns
                       + "Repeater { model: root.count\nDataRow { selectable: true\n" + cell(80)
                       + "DataCell { text: \"5\"; onTapped: ++root.taps; onDoubleTapped: {} } }"
                         " } } }");
    const DataTableLayout *table = tableOf(scene);
    QQuickWindow *window = scene.root()->window();
    const auto press = [&](const QQuickItem *item) {
        const QPoint at = middleOf(item);
        QTest::mousePress(window, Qt::LeftButton, {}, at);
        scene.root()->setProperty("count", 1);
        draw(scene);
        QTest::mouseRelease(window, Qt::LeftButton, {}, at);
        scene.root()->setProperty("count", 2);
        draw(scene);
    };
    press(table->rows().at(1));
    press(table->rows().at(1)->cells().at(1));
    SKIP_IF_ACTIVATION_LOST(scene);
    QCOMPARE(table->headingCheckState(), int(Qt::Unchecked));
    const auto taps = [&] { return scene.root()->property("taps").toInt(); };
    click(table->rows().at(1)->cells().at(1));
    scene.step(400);
    QCOMPARE(taps(), 1);
    // while it waits for a second tap
    click(table->rows().at(1)->cells().at(1));
    scene.root()->setProperty("count", 1);
    scene.step(400);
    QCOMPARE(taps(), 1);
    // the Repeater has made this one anew
    draw(scene);
    DataRowFrame *row = table->rows().at(0);
    // a cell alone, taken out and put back
    DataCellFrame *cell = row->cells().at(1);
    click(cell);
    cell->setParentItem(nullptr);
    scene.step(400);
    QCOMPARE(taps(), 1);
    cell->setParentItem(row);
    draw(scene);
    click(cell);
    scene.step(400);
    QCOMPARE(taps(), 2);
    // and one that is deleted
    click(cell);
    delete cell;
    scene.step(400);
    draw(scene);
    QCOMPARE(taps(), 2);
    click(row->cells().at(0));
    QVERIFY(row->isSelected());
}

// DT:1057-1081
void tst_DataTable::cellTakesItsTaps()
{
    SteppedScene scene(::scene(twoColumns + "DataRow { selectable: true\n" + cell(80)
                               + "DataCell { text: \"5\"; property int taps: 0; onTapped: ++taps } }"));
    const DataRowFrame *row = tableOf(scene)->rows().constFirst();
    const auto cells = row->cells();
    QVERIFY(!cells.at(0)->isInteractive());
    QVERIFY(cells.at(1)->isInteractive());
    click(cells.at(1));
    QCOMPARE(cells.at(1)->property("taps").toInt(), 1);
    QVERIFY(!row->isSelected());
    click(cells.at(0));
    QVERIFY(row->isSelected());
}

void tst_DataTable::doubleTap()
{
    SteppedScene scene(::scene(column(100) + "DataRow { DataCell { text: \"Alpha\"\n"
                               "property int taps: 0; property int twice: 0\n"
                               "onTapped: ++taps; onDoubleTapped: ++twice } }"));
    const DataCellFrame *cell = tableOf(scene)->rows().constFirst()->cells().constFirst();
    click(cell);
    QCOMPARE(cell->property("taps").toInt(), 0);
    scene.step(299);
    QCOMPARE(cell->property("taps").toInt(), 0);
    scene.step(20);
    QCOMPARE(cell->property("taps").toInt(), 1);
    click(cell);
    scene.step(100);
    click(cell);
    QCOMPARE(cell->property("twice").toInt(), 1);
    scene.step(400);
    QCOMPARE(cell->property("taps").toInt(), 1);
}

// A cell that tells everything, in told
static const QByteArray tellingCell =
        "DataCell { text: \"Alpha\"; property string told; onTapped: told += \"tap \"\n"
        "onDoubleTapped: told += \"twice \"; onLongPressed: told += \"long \"\n"
        "onPressed: told += \"down \"; onCanceled: told += \"cancel \" }";

// The first tap was one all the same (flutter: gestures/multitap.dart:290-304, 312-326)
void tst_DataTable::secondTapThatIsNone()
{
    SteppedScene scene(::scene(column(100) + "DataRow { " + tellingCell + " }"));
    DataCellFrame *cell = tableOf(scene)->rows().constFirst()->cells().constFirst();
    QQuickWindow *window = cell->window();
    const auto told = [cell] { return cell->property("told").toString(); };
    click(cell);
    scene.step(50);
    QTest::mousePress(window, Qt::LeftButton, {}, middleOf(cell));
    QTest::mouseMove(window, { 500, 350 });
    QTest::mouseRelease(window, Qt::LeftButton, {}, { 500, 350 });
    SKIP_IF_ACTIVATION_LOST(scene);
    QCOMPARE(told(), QStringLiteral("down down cancel tap "));
    scene.step(400);
    QCOMPARE(told(), QStringLiteral("down down cancel tap "));
    cell->setProperty("told", QString());
    click(cell);
    scene.step(50);
    QTest::mousePress(window, Qt::LeftButton, {}, middleOf(cell));
    scene.step(510);
    QCOMPARE(told(), QStringLiteral("down down cancel tap long "));
    QTest::mouseRelease(window, Qt::LeftButton, {}, middleOf(cell));
    scene.step(400);
    SKIP_IF_ACTIVATION_LOST(scene);
    QCOMPARE(told(), QStringLiteral("down down cancel tap long "));
}

void tst_DataTable::longPressOfARow()
{
    SteppedScene scene(::scene(twoColumns + "DataRow { selectable: true; property int held: 0\n"
                               "onLongPressed: ++held\n" + cell(80) + cell(60) + "}\n"
                               + selectableRow + "\nDataRow { onLongPressed: {}\n" + cell(80)
                               + cell(60) + "}"));
    const auto rows = tableOf(scene)->rows();
    QTest::mousePress(rows.at(0)->window(), Qt::LeftButton, {}, middleOf(rows.at(0)));
    scene.step(490);
    QCOMPARE(rows.at(0)->property("held").toInt(), 0);
    scene.step(20);
    QCOMPARE(rows.at(0)->property("held").toInt(), 1);
    QTest::mouseRelease(rows.at(0)->window(), Qt::LeftButton, {}, middleOf(rows.at(0)));
    SKIP_IF_ACTIVATION_LOST(scene);
    QVERIFY(!rows.at(0)->isSelected());
    click(rows.at(0));
    QVERIFY(rows.at(0)->isSelected());
    // without a handler a press may last
    QTest::mousePress(rows.at(1)->window(), Qt::LeftButton, {}, middleOf(rows.at(1)));
    scene.step(900);
    QTest::mouseRelease(rows.at(1)->window(), Qt::LeftButton, {}, middleOf(rows.at(1)));
    QVERIFY(rows.at(1)->isSelected());
    // it reacts with one alone
    QVERIFY(rows.at(2)->isInteractive());
    click(rows.at(2));
    QVERIFY(!rows.at(2)->isSelected());
}

// The cell of the check box only selects (DT:911-919)
void tst_DataTable::longPressBesideACheckBox()
{
    SteppedScene scene(::scene(twoColumns + "DataRow { selectable: true; property int held: 0\n"
                               "onLongPressed: ++held\n" + cell(80) + cell(60) + "}"));
    const DataRowFrame *row = tableOf(scene)->rows().constFirst();
    QQuickWindow *window = row->window();
    const auto press = [&](qreal x) {
        const QPoint at = row->mapToScene({ x, 24 }).toPoint();
        QTest::mousePress(window, Qt::LeftButton, {}, at);
        scene.step(600);
        QTest::mouseRelease(window, Qt::LeftButton, {}, at);
    };
    // before the box, which begins at 24, and after it: the column ends at 54
    press(8);
    QCOMPARE(row->property("held").toInt(), 0);
    QVERIFY(row->isSelected());
    press(50);
    QCOMPARE(row->property("held").toInt(), 0);
    QVERIFY(!row->isSelected());
    press(58);
    SKIP_IF_ACTIVATION_LOST(scene);
    QCOMPARE(row->property("held").toInt(), 1);
    QVERIFY(!row->isSelected());
}

void tst_DataTable::longPressOfACell()
{
    SteppedScene scene(::scene(column(100) + "DataRow { DataCell { text: \"Alpha\"\n"
                               "property string told; onLongPressed: told += \"long \"\n"
                               "onTapped: told += \"tap \"; onPressed: told += \"down \"\n"
                               "onCanceled: told += \"cancel \" } }"));
    const DataCellFrame *cell = tableOf(scene)->rows().constFirst()->cells().constFirst();
    const auto told = [cell] { return cell->property("told").toString(); };
    click(cell);
    QCOMPARE(told(), QStringLiteral("down tap "));
    QTest::mousePress(cell->window(), Qt::LeftButton, {}, middleOf(cell));
    scene.step(510);
    QCOMPARE(told(), QStringLiteral("down tap down cancel long "));
    QTest::mouseRelease(cell->window(), Qt::LeftButton, {}, middleOf(cell));
    SKIP_IF_ACTIVATION_LOST(scene);
    QCOMPARE(told(), QStringLiteral("down tap down cancel long "));
}

void tst_DataTable::tapThatIsGivenUp()
{
    SteppedScene scene(::scene(column(100) + "DataRow { DataCell { text: \"Alpha\"\n"
                               "property string told; onTapped: told += \"tap \"\n"
                               "onPressed: told += \"down \"; onCanceled: told += \"cancel \" } }"));
    const DataCellFrame *cell = tableOf(scene)->rows().constFirst()->cells().constFirst();
    QTest::mousePress(cell->window(), Qt::LeftButton, {}, middleOf(cell));
    QTest::mouseMove(cell->window(), { 500, 350 });
    QTest::mouseRelease(cell->window(), Qt::LeftButton, {}, { 500, 350 });
    SKIP_IF_ACTIVATION_LOST(scene);
    QCOMPARE(cell->property("told").toString(), QStringLiteral("down cancel "));
}

void tst_DataTable::itemInACell()
{
    SteppedScene scene(::scene(column(60) + "DataRow { selectable: true\nDataCell { content:"
                               " Switch { objectName: \"switch\" } } }"));
    const DataRowFrame *row = tableOf(scene)->rows().constFirst();
    const QQuickItem *own = scene.find(QStringLiteral("switch"));
    click(own);
    QVERIFY(own->property("checked").toBool());
    QVERIFY(!row->isSelected());
}

void tst_DataTable::keys()
{
    SteppedScene scene(::scene(column(60, "sortable: true") + "DataRow { selectable: true\n"
                               + cell(60) + "}\nDataRow { " + cell(60) + "}"));
    DataTableLayout *table = tableOf(scene);
    QQuickWindow *window = scene.root()->window();
    window->requestActivate();
    QVERIFY(QTest::qWaitForWindowActive(window));
    const DataRowFrame *row = table->rows().constFirst();
    const DataColumnFrame *heading = table->columns().constFirst();
    QSignalSpy sort(heading, &DataColumnFrame::sort);
    QList<const QQuickItem *> stops;
    for (int i = 0; i < 8; ++i) {
        QTest::keyClick(window, Qt::Key_Tab);
        const QQuickItem *stop = window->activeFocusItem();
        if (stops.contains(stop))
            break;
        stops.append(stop);
    }
    QVERIFY(stops.contains(heading->buttonItem()));
    QVERIFY(stops.contains(table->headingCheckBoxItem()));
    QVERIFY(stops.contains(row->buttonItem()));
    QVERIFY(stops.contains(row->checkBoxItem()));
    heading->buttonItem()->forceActiveFocus(Qt::TabFocusReason);
    QTest::keyClick(window, Qt::Key_Return);
    QCOMPARE(sort.size(), 1);
    bool selected = false;
    for (const Qt::Key key : { Qt::Key_Space, Qt::Key_Return, Qt::Key_Enter }) {
        row->buttonItem()->forceActiveFocus(Qt::TabFocusReason);
        QTest::keyClick(window, key);
        selected = !selected;
        QCOMPARE(row->isSelected(), selected);
    }
}

void tst_DataTable::orderOfTheTabKey_data()
{
    QTest::addColumn<bool>("mirrored");
    QTest::newRow("from left to right") << false;
    QTest::newRow("from right to left") << true;
}

// As they are read: the boxes of the check boxes stand first (DT:1185-1211)
void tst_DataTable::orderOfTheTabKey()
{
    QFETCH(bool, mirrored);
    SteppedScene scene(::scene(
            (mirrored ? QByteArray("LayoutMirroring.enabled: true\n") : QByteArray())
            + column(60, "sortable: true") + column(60, "sortable: true")
            + "Repeater { model: 2\nDataRow { selectable: true\nRepeater { model: 1\n"
            + "DataCell { text: \"5\"; onTapped: {} } }\n"
              "DataCell { content: Switch { objectName: \"switch\" } } } }"));
    const DataTableLayout *table = tableOf(scene);
    QQuickWindow *window = scene.root()->window();
    window->requestActivate();
    QVERIFY(QTest::qWaitForWindowActive(window));
    QList<const QQuickItem *> expected { table->headingCheckBoxItem() };
    const auto columns = table->columns();
    for (const DataColumnFrame *column : columns)
        expected.append(column->buttonItem());
    const auto rows = table->rows();
    for (const DataRowFrame *row : rows) {
        expected.append({ row->buttonItem(), row->checkBoxItem(), row->cells().at(0)->buttonItem(),
                          row->cells().at(1)->content() });
    }
    for (const QQuickItem *stop : std::as_const(expected)) {
        QVERIFY(stop);
        QTest::keyClick(window, Qt::Key_Tab);
        QCOMPARE(window->activeFocusItem(), stop);
    }
    for (qsizetype i = expected.size() - 2; i >= 0; --i) {
        QTest::keyClick(window, Qt::Key_Backtab, Qt::ShiftModifier);
        QCOMPARE(window->activeFocusItem(), expected.at(i));
    }
    // the box of the heading, with some of the rows selected
    rows.at(0)->setSelected(true);
    QCOMPARE(table->headingCheckState(), int(Qt::PartiallyChecked));
    QTest::keyClick(window, Qt::Key_Space);
    QVERIFY(rows.at(0)->isSelected() && rows.at(1)->isSelected());
    QTest::keyClick(window, Qt::Key_Space);
    QVERIFY(!rows.at(0)->isSelected() && !rows.at(1)->isSelected());
}

static void repeatSpace(SteppedScene &scene)
{
    QKeyEvent repeated(QEvent::KeyPress, Qt::Key_Space, {}, QStringLiteral(" "), true);
    for (int i = 0; i < 4; ++i) {
        scene.step(200);
        QCoreApplication::sendEvent(scene.root()->window(), &repeated);
    }
    scene.step(600);
}

// The keyboard has no long press (ink_well.dart:940-943)
void tst_DataTable::keyThatIsHeld()
{
    SteppedScene scene(::scene(column(100) + column(100)
                               + "DataRow { selectable: true; property int held: 0\n"
                                 "onLongPressed: ++held\n" + tellingCell + cell(60) + "}"));
    DataRowFrame *row = tableOf(scene)->rows().constFirst();
    QQuickWindow *window = row->window();
    window->requestActivate();
    QVERIFY(QTest::qWaitForWindowActive(window));
    row->buttonItem()->forceActiveFocus(Qt::TabFocusReason);
    QTest::keyPress(window, Qt::Key_Space);
    repeatSpace(scene);
    QCOMPARE(row->property("held").toInt(), 0);
    QTest::keyRelease(window, Qt::Key_Space);
    QVERIFY(row->isSelected());
    const DataCellFrame *cell = row->cells().constFirst();
    cell->buttonItem()->forceActiveFocus(Qt::TabFocusReason);
    QTest::keyPress(window, Qt::Key_Space);
    repeatSpace(scene);
    QCOMPARE(cell->property("told").toString(), QString());
    QTest::keyRelease(window, Qt::Key_Space);
    QCOMPARE(cell->property("told").toString(), QStringLiteral("tap "));
    // given up with the focus
    QTest::keyPress(window, Qt::Key_Space);
    row->buttonItem()->forceActiveFocus(Qt::TabFocusReason);
    QTest::keyRelease(window, Qt::Key_Space);
    QCOMPARE(cell->property("told").toString(), QStringLiteral("tap "));
    // a press of the mouse after it is one again
    QTest::mousePress(window, Qt::LeftButton, {}, middleOf(row->cells().at(1)));
    scene.step(510);
    QTest::mouseRelease(window, Qt::LeftButton, {}, middleOf(row->cells().at(1)));
    SKIP_IF_ACTIVATION_LOST(scene);
    QCOMPARE(row->property("held").toInt(), 1);
}

// They do not wait for a second tap, and two of them are two taps
void tst_DataTable::keysTapAtOnce()
{
    SteppedScene scene(::scene(column(100) + "DataRow { " + tellingCell + " }"));
    const DataCellFrame *cell = tableOf(scene)->rows().constFirst()->cells().constFirst();
    QQuickWindow *window = cell->window();
    window->requestActivate();
    QVERIFY(QTest::qWaitForWindowActive(window));
    cell->buttonItem()->forceActiveFocus(Qt::TabFocusReason);
    QString expected;
    for (const Qt::Key key : { Qt::Key_Return, Qt::Key_Enter, Qt::Key_Space, Qt::Key_Return }) {
        QTest::keyClick(window, key);
        expected += QStringLiteral("tap ");
        QCOMPARE(cell->property("told").toString(), expected);
    }
    scene.step(400);
    QCOMPARE(cell->property("told").toString(), expected);
}

void tst_DataTable::focusOfARowThatGoes()
{
    SteppedScene scene("Item { id: root; width: 600; height: 400; property int count: 3\n"
                       "DataTable { objectName: \"table\"\n" + column(60, "sortable: true")
                       + "Repeater { model: root.count\nDataRow { selectable: true\n" + cell(60)
                       + "} } } }");
    const DataTableLayout *table = tableOf(scene);
    QQuickWindow *window = scene.root()->window();
    window->requestActivate();
    QVERIFY(QTest::qWaitForWindowActive(window));
    for (const bool box : { false, true }) {
        const DataRowFrame *row = table->rows().constLast();
        QQuickItem *focused = box ? row->checkBoxItem() : row->buttonItem();
        focused->forceActiveFocus(Qt::TabFocusReason);
        QCOMPARE(window->activeFocusItem(), focused);
        scene.root()->setProperty("count", int(table->rows().size()) - 1);
        // nobody in the table has it: a key does nothing
        const QQuickItem *left = window->activeFocusItem();
        QVERIFY(!left || !table->isAncestorOf(left));
        QTest::keyClick(window, Qt::Key_Space);
        QTest::keyClick(window, Qt::Key_Return);
        QCOMPARE(table->headingCheckState(), int(Qt::Unchecked));
        draw(scene);
        // and Tab finds the table again
        QTest::keyClick(window, Qt::Key_Tab);
        QVERIFY(window->activeFocusItem());
        QVERIFY(table->isAncestorOf(window->activeFocusItem()));
    }
}

void tst_DataTable::rowsThatDoNotReact()
{
    SteppedScene scene(::scene(twoColumns + "DataRow { " + cell(80) + cell(60) + "}"));
    const DataRowFrame *row = tableOf(scene)->rows().constFirst();
    click(row);
    QVERIFY(!row->isSelected());
    // most tables have many of them: nothing is made for what they do not do
    QVERIFY(!row->buttonItem());
    QVERIFY(!row->inkItem());
    QVERIFY(!row->checkBoxItem());
    QVERIFY(!tableOf(scene)->headingCheckBoxItem());
}

static QColor role(const SteppedScene &scene, const char *name)
{
    return scene.root()->property(name).value<QColor>();
}

static QByteArray themed(bool dark, const QByteArray &table)
{
    return QByteArray("Item { id: root; width: 600; height: 400; Theme.brightness: ")
            + (dark ? "Theme.Dark" : "Theme.Light")
            + "\nreadonly property color primary: root.Theme.colorScheme.primary\n"
              "readonly property color onSurface: root.Theme.colorScheme.onSurface\n"
              "readonly property color line: root.Theme.colorScheme.outlineVariant\n"
              "readonly property color low: root.Theme.colorScheme.surfaceContainerLow\n"
              "DataTable { objectName: \"table\"\n"
            + table + " } }";
}

void tst_DataTable::looks_data()
{
    QTest::addColumn<bool>("dark");
    QTest::newRow("light") << false;
    QTest::newRow("dark") << true;
}

void tst_DataTable::looks()
{
    QFETCH(bool, dark);
    SteppedScene scene(themed(dark, "DataColumn { label: \"Name\" }\n"
                                    "DataRow { selectable: true; selected: true\n"
                                    "DataCell { text: \"Alpha\" } }\n"
                                    "DataRow { selectable: true\n"
                                    "DataCell { text: \"Beta\"; placeholder: true } }"));
    QVERIFY(scene.isValid());
    const DataTableLayout *table = tableOf(scene);
    const auto rows = table->rows();
    const auto color = [](const QQuickItem *item) { return item->property("color").value<QColor>(); };
    const QColor onSurface = role(scene, "onSurface");
    // DT:969, 1032: titleSmall and bodyMedium
    const QQuickItem *heading = table->columns().constFirst()->labelItem();
    QVERIFY(sameColor(color(heading), onSurface));
    QCOMPARE(heading->property("font").value<QFont>().pixelSize(), 14);
    QCOMPARE(heading->property("font").value<QFont>().weight(), QFont::Medium);
    const QQuickItem *text = rows.at(0)->cells().constFirst()->labelItem();
    QVERIFY(sameColor(color(text), onSurface));
    QCOMPARE(text->property("font").value<QFont>().weight(), QFont::Normal);
    // DT:1053
    QColor lighter = onSurface;
    lighter.setAlphaF(0.6f);
    QVERIFY(sameColor(color(rows.at(1)->cells().constFirst()->labelItem()), lighter));
    // DT:1099
    QColor selected = role(scene, "primary");
    selected.setAlphaF(0.08f);
    const auto fill = [](const DataRowFrame *row) {
        return row->property("fillItem").value<QQuickItem *>();
    };
    QVERIFY(fill(rows.at(0))->isVisible());
    QVERIFY(sameColor(color(fill(rows.at(0))), selected));
    QVERIFY(!fill(rows.at(1))->isVisible());
    QVERIFY(sameColor(color(rows.at(0)->property("dividerItem").value<QQuickItem *>()),
                      role(scene, "line")));
}

// DT:1140-1151
void tst_DataTable::rowColors()
{
    SteppedScene scene(::scene(
            "dataRowColor.base: \"#112233\"; dataRowColor.selected: \"#223344\"\n"
            "dataRowColor.disabled: \"#334455\"\n" + column(60)
            + "DataRow { selectable: true\n" + cell(60) + "}\nDataRow { " + cell(60)
            + "}\nDataRow { selectable: true; color.selected: \"#445566\"\n" + cell(60) + "}"));
    DataTableLayout *table = tableOf(scene);
    const auto rows = table->rows();
    const auto fill = [](const DataRowFrame *row) {
        return row->property("fillItem").value<QQuickItem *>()->property("color").value<QColor>();
    };
    QCOMPARE(fill(rows.at(0)), QColor(0x11, 0x22, 0x33));
    QCOMPARE(fill(rows.at(1)), QColor(0x33, 0x44, 0x55));
    rows.at(0)->setSelected(true);
    QCOMPARE(fill(rows.at(0)), QColor(0x22, 0x33, 0x44));
    // a row with colors of its own has nothing of the table's
    QCOMPARE(fill(rows.at(2)).alpha(), 0);
    rows.at(2)->setSelected(true);
    QCOMPARE(fill(rows.at(2)), QColor(0x44, 0x55, 0x66));
    rows.at(2)->color()->resetSelected();
    QCOMPARE(fill(rows.at(2)), QColor(0x22, 0x33, 0x44));
    table->dataRowColor()->resetSelected();
    QCOMPARE(fill(rows.at(0)), QColor(0x11, 0x22, 0x33));
}

void tst_DataTable::inkColors_data()
{
    QTest::addColumn<bool>("dark");
    QTest::addColumn<QByteArray>("more");
    QTest::addColumn<QColor>("hovered");
    QTest::addColumn<QColor>("focused");
    QTest::addColumn<QColor>("pressed");
    QTest::addColumn<QColor>("splash");
    // theme_data.dart:563-564, 597-598
    QTest::newRow("light") << false << QByteArray() << QColor(0, 0, 0, 10) << QColor(0, 0, 0, 31)
                           << QColor("#66bcbcbc") << QColor("#66c8c8c8");
    QTest::newRow("dark") << true << QByteArray() << QColor(255, 255, 255, 10)
                          << QColor(255, 255, 255, 31) << QColor("#40cccccc")
                          << QColor("#40cccccc");
    QTest::newRow("of the app")
            << false
            << QByteArray("dataRowColor.hovered: \"#112233\"; dataRowColor.focused: \"#223344\";"
                          " dataRowColor.pressed: \"#334455\"")
            << QColor("#112233") << QColor("#223344") << QColor("#334455") << QColor("#334455");
    QTest::newRow("one for all") << false << QByteArray("dataRowColor.base: \"#80112233\"")
                                 << QColor("#80112233") << QColor("#80112233")
                                 << QColor("#80112233") << QColor("#80112233");
}

void tst_DataTable::inkColors()
{
    QFETCH(bool, dark);
    QFETCH(QByteArray, more);
    QFETCH(QColor, hovered);
    QFETCH(QColor, focused);
    QFETCH(QColor, pressed);
    QFETCH(QColor, splash);
    SteppedScene scene(themed(dark, more + "\n" + twoColumns + selectableRow));
    const DataRowFrame *row = tableOf(scene)->rows().constFirst();
    row->buttonItem()->forceActiveFocus(Qt::TabFocusReason);
    const QQuickItem *ink = row->inkItem();
    QVERIFY(ink);
    // the whole row, below its color
    QCOMPARE(ink->parentItem(), row);
    QCOMPARE(placeOf(ink), QRectF(0, 0, row->width(), 48));
    QVERIFY(ink->z() < 0);
    const auto color = [ink](const char *name) { return ink->property(name).value<QColor>(); };
    QVERIFY(sameColor(color("hoverColor"), hovered));
    QVERIFY(sameColor(color("focusColor"), focused));
    QVERIFY(sameColor(color("highlightColor"), pressed));
    QVERIFY(sameColor(color("splashColor"), splash));
}

static bool shows(const DataTablePart *part, const char *layer)
{
    const QQuickItem *ink = part->inkItem();
    const auto *item = ink ? ink->property(layer).value<QQuickItem *>() : nullptr;
    return item && item->isVisible() && item->opacity() == 1.0;
}

void tst_DataTable::hover()
{
    SteppedScene scene(::scene(column(100, "sortable: true") + column(60)
                               + "DataRow { selectable: true\n" + cell(80)
                               + "DataCell { text: \"5\"; onTapped: {} } }"));
    const DataTableLayout *table = tableOf(scene);
    QQuickWindow *window = scene.root()->window();
    DataRowFrame *row = table->rows().constFirst();
    DataCellFrame *plain = row->cells().at(0);
    DataCellFrame *own = row->cells().at(1);
    QTest::mouseMove(window, middleOf(plain));
    scene.step(0);
    QVERIFY(row->isHovered());
    // at once (DT:877)
    QVERIFY(shows(row, "hoverItem"));
    // still over its check box
    QTest::mouseMove(window, middleOf(row->checkBoxItem()));
    scene.step(0);
    QVERIFY(row->isHovered());
    // a cell that takes the taps takes the hover too
    QTest::mouseMove(window, middleOf(own));
    scene.step(0);
    QVERIFY(own->isHovered());
    QVERIFY(!row->isHovered());
    QVERIFY(!shows(row, "hoverItem"));
    // that one fades in 50 ms (ink_well.dart:1038-1040)
    scene.step(25);
    QVERIFY(!shows(own, "hoverItem"));
    scene.step(30);
    QVERIFY(shows(own, "hoverItem"));
    QCOMPARE(own->inkItem()->parentItem(), row);
    QCOMPARE(placeOf(own->inkItem()), placeOf(own));
    DataColumnFrame *heading = table->columns().constFirst();
    QTest::mouseMove(window, middleOf(heading));
    scene.step(0);
    scene.step(60);
    QVERIFY(shows(heading, "hoverItem"));
    QCOMPARE(heading->inkItem()->parentItem(), table);
    QCOMPARE(placeOf(heading->inkItem()), placeOf(heading));
}

// Qt tells the item that the mouse comes to before the one it leaves
void tst_DataTable::hoverFromCellToCell()
{
    SteppedScene scene(::scene(column(60) + column(60) + column(60) + "DataRow { selectable: true\n"
                               "DataCell { text: \"5\"; onTapped: {} }\n"
                               "DataCell { text: \"6\"; onTapped: {} }\n" + cell(60) + "}"));
    const DataRowFrame *row = tableOf(scene)->rows().constFirst();
    const auto cells = row->cells();
    QQuickWindow *window = row->window();
    for (const int at : { 0, 1, 0 }) {
        QTest::mouseMove(window, middleOf(cells.at(at)));
        scene.step(0);
        QCOMPARE(cells.at(0)->isHovered(), at == 0);
        QCOMPARE(cells.at(1)->isHovered(), at == 1);
        QVERIFY(!row->isHovered());
        QVERIFY(!shows(row, "hoverItem"));
    }
    QTest::mouseMove(window, middleOf(cells.at(2)));
    scene.step(0);
    QVERIFY(row->isHovered());
}

void tst_DataTable::hoveredCellGoes()
{
    SteppedScene scene("Item { id: root; width: 600; height: 400; property int count: 2\n"
                       "DataTable { objectName: \"table\"\n" + column(60) + column(60)
                       + "DataRow { selectable: true\nRepeater { model: root.count\n"
                         "DataCell { text: \"5\"; onTapped: {} } } } } }");
    const DataRowFrame *row = tableOf(scene)->rows().constFirst();
    QQuickWindow *window = row->window();
    const QPoint at = middleOf(row->cells().at(1));
    QTest::mouseMove(window, at);
    scene.step(0);
    QVERIFY(row->cells().at(1)->isHovered());
    QVERIFY(!row->isHovered());
    scene.root()->setProperty("count", 1);
    draw(scene);
    QTest::mouseMove(window, at + QPoint(2, 0));
    scene.step(0);
    QVERIFY(row->isHovered());
    QVERIFY(shows(row, "hoverItem"));
}

void tst_DataTable::hoverMirrored()
{
    SteppedScene scene(::scene("LayoutMirroring.enabled: true\n" + column(100) + column(60)
                               + "DataRow { selectable: true\n" + cell(80)
                               + "DataCell { text: \"5\"; onTapped: {} } }"));
    const DataRowFrame *row = tableOf(scene)->rows().constFirst();
    const DataCellFrame *own = row->cells().at(1);
    QCOMPARE(own->x(), 0.0);
    QTest::mouseMove(row->window(), middleOf(row->cells().at(0)));
    scene.step(0);
    QVERIFY(shows(row, "hoverItem"));
    QTest::mouseMove(row->window(), middleOf(own));
    scene.step(0);
    scene.step(60);
    QVERIFY(!row->isHovered());
    QVERIFY(shows(own, "hoverItem"));
    QCOMPARE(placeOf(own->inkItem()), placeOf(own));
}

// A part without a handler has no InkWell (DT:1071), and one that loses it no hover and no focus
void tst_DataTable::stopsReacting()
{
    SteppedScene scene(::scene(column(100, "sortable: true") + "DataRow { selectable: true\n"
                               + cell(80) + "}"));
    const DataTableLayout *table = tableOf(scene);
    QQuickWindow *window = scene.root()->window();
    window->requestActivate();
    QVERIFY(QTest::qWaitForWindowActive(window));
    DataRowFrame *row = table->rows().constFirst();
    DataColumnFrame *column = table->columns().constFirst();
    const auto react = [&](DataTablePart *part, bool reacts) {
        if (part == row)
            row->setSelectable(reacts);
        else
            column->setSortable(reacts);
        draw(scene);
    };
    for (DataTablePart *part : { static_cast<DataTablePart *>(row),
                                 static_cast<DataTablePart *>(column) }) {
        QTest::mouseMove(window, middleOf(part));
        part->buttonItem()->forceActiveFocus(Qt::TabFocusReason);
        scene.step(0);
        scene.step(60);
        QVERIFY(shows(part, "hoverItem"));
        QVERIFY(shows(part, "focusItem"));
        react(part, false);
        scene.step(60);
        QVERIFY(!part->isHovered());
        QVERIFY(!shows(part, "hoverItem"));
        QVERIFY(!part->buttonItem()->hasActiveFocus());
        QVERIFY(!shows(part, "focusItem"));
        // nor when the mouse comes again
        QTest::mouseMove(window, { 550, 380 });
        scene.step(0);
        QTest::mouseMove(window, middleOf(part));
        scene.step(0);
        scene.step(60);
        QVERIFY(!part->isHovered());
        react(part, true);
        QTest::mouseMove(window, middleOf(part) + QPoint(2, 0));
        scene.step(0);
        QVERIFY(part->isHovered());
        QTest::mouseMove(window, { 550, 380 });
        scene.step(0);
    }
}

// DT:1152-1164
void tst_DataTable::dividers()
{
    SteppedScene scene(::scene(column(60) + "DataRow { " + cell(60) + "}\nDataRow { " + cell(60)
                               + "}"));
    DataTableLayout *table = tableOf(scene);
    const auto rows = table->rows();
    const auto divider = [](const DataRowFrame *row) {
        return row->property("dividerItem").value<QQuickItem *>();
    };
    QCOMPARE(placeOf(divider(rows.at(0))), QRectF(0, 0, 108, 1));
    const auto *heading = table->property("headingDividerItem").value<QQuickItem *>();
    QVERIFY(!heading->isVisible());
    table->setProperty("showBottomBorder", true);
    table->setProperty("dividerThickness", 3);
    QVERIFY(heading->isVisible());
    QCOMPARE(placeOf(heading), QRectF(0, 53, 108, 3));
    QCOMPARE(placeOf(divider(rows.at(1))), QRectF(0, 45, 108, 3));
    // a pixel of the screen
    table->setProperty("dividerThickness", 0);
    QCOMPARE(heading->height(), 1 / heading->window()->effectiveDevicePixelRatio());
}

void tst_DataTable::borderLines()
{
    SteppedScene scene(::scene("border.width: 2; border.color: \"#ff0000\"\n" + column(60)
                               + column(60, "numeric: true") + "DataRow { " + cell(60) + cell(60)
                               + "}\nDataRow { " + cell(60) + cell(60) + "}"));
    const DataTableLayout *table = tableOf(scene);
    QCOMPARE(table->columnEdges(), QList<qreal>({ 112 }));
    // the heading counts as a row
    QCOMPARE(table->rowEdges(), QList<qreal>({ 56, 104 }));
    QCOMPARE(table->size(), QSizeF(224, 152));
    const QImage image = scene.grab();
    const auto red = [&image](qreal x, qreal y) {
        return SteppedScene::colorAt(image, x, y) == QColor(Qt::red);
    };
    // around it inside the edges, in between in the middle of them
    QVERIFY(red(0.5, 30) && red(1.5, 30) && !red(3, 30));
    QVERIFY(red(222.5, 30) && red(30, 151.5) && red(30, 0.5));
    QVERIFY(!red(110, 30) && red(111.5, 30) && red(112.5, 30) && !red(114, 30));
    QVERIFY(red(30, 55.5) && red(30, 56.5) && !red(30, 58));
    QVERIFY(red(30, 103.5) && red(30, 104.5));
    table->property("border").value<QObject *>()->setProperty("width", 0);
    QVERIFY(!table->property("borderItem").value<QQuickItem *>());
}

void tst_DataTable::borderOfOwnLines()
{
    SteppedScene scene(::scene("border.width: 1; border.left: 6; border.verticalInside: 0\n"
                               "border.horizontalInside: 4; border.radius: 20\n"
                               "border.color: \"#ff0000\"\n" + column(60) + column(60)
                               + "DataRow { " + cell(60) + cell(60) + "}"));
    QCOMPARE(tableOf(scene)->size(), QSizeF(224, 104));
    const QImage image = scene.grab();
    const auto red = [&image](qreal x, qreal y) {
        return SteppedScene::colorAt(image, x, y) == QColor(Qt::red);
    };
    QVERIFY(red(5.5, 30) && !red(7, 30));
    QVERIFY(red(223.5, 30) && !red(222.5, 30));
    QVERIFY(red(30, 0.5) && !red(30, 1.5) && red(30, 103.5));
    // none between the columns, 4 between the rows
    QVERIFY(!red(111.5, 30) && !red(112.5, 30));
    QVERIFY(red(30, 54.5) && red(30, 57.5) && !red(30, 58.5));
    // four different lines have no round corners (a known deviation)
    QVERIFY(red(0.5, 0.5));
}

void tst_DataTable::borderWithCorners()
{
    SteppedScene scene(::scene("border.width: 2; border.radius: 20; border.color: \"#ff0000\"\n"
                               + column(60) + "DataRow { " + cell(60) + "}"));
    const QImage image = scene.grab();
    const auto red = [&image](qreal x, qreal y) {
        return SteppedScene::colorAt(image, x, y) == QColor(Qt::red);
    };
    QVERIFY(red(0.5, 40) && red(54, 0.5));
    QVERIFY(!red(1, 1) && !red(107, 103));
}

void tst_DataTable::cursors()
{
    SteppedScene scene(::scene(column(60, "mouseCursor: Qt.PointingHandCursor")
                               + "DataRow { selectable: true; mouseCursor: Qt.OpenHandCursor\n"
                               + cell(60) + "}"));
    const DataTableLayout *table = tableOf(scene);
    QCOMPARE(table->columns().constFirst()->cursor().shape(), Qt::PointingHandCursor);
    QCOMPARE(table->rows().constFirst()->cursor().shape(), Qt::OpenHandCursor);
    QCOMPARE(table->rows().constFirst()->cells().constFirst()->cursor().shape(), Qt::ArrowCursor);
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_DataTable>(argc, argv);
}

#include "tst_datatable.moc"
