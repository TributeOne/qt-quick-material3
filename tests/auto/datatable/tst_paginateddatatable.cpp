// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include "datatable/datacellframe.h"
#include "datatable/datacolumnframe.h"
#include "datatable/datarowframe.h"
#include "datatable/datatablelayout.h"
#include "datatable/datatablepages.h"

#include <QtGui/QKeyEvent>
#include <QtCore/QPointer>
#include <QtCore/QRegularExpression>
#include <QtGui/QAccessible>
#include <QtGui/QFontMetricsF>
#include <QtQml/QJSValue>
#include <QtQuick/QQuickWindow>
#include <QtTest/QSignalSpy>

#include <algorithm>
#include <cmath>

using namespace Qt::StringLiterals;
using Material3::DataCellFrame;
using Material3::DataRowFrame;
using Material3::DataTableLayout;
using Material3::DataTablePages;

// PaginatedDataTable (paginated_data_table.dart; its tests in test/paginated_data_table_test.dart):
// which rows are on which page, the texts and the buttons of the footer, the header, the places
// and the colors. Short references: PT is paginated_data_table.dart.
class tst_PaginatedDataTable : public QObject
{
    Q_OBJECT

private slots:
    void init();
    void places();
    void pages();
    void pageTo();
    void pageOfAnotherStart();
    void rowsThatStay();
    void emptyRows();
    void noEmptyRows();
    void rowsThatGrowLeaveARoom();
    void approximate();
    void waitingRow();
    void waitingRowOfNumbers();
    void rowsPerPage();
    void rowsPerPageKeepsTheBinding();
    void rowsPerPageOfNothing();
    void offeredNumbers();
    void menuOpensByKey();
    void header();
    void headerOfTheApp();
    void actions();
    void selecting();
    void selectsThePage();
    void sorts();
    void fills();
    void scrolls();
    void aMouseDoesNotDrag();
    void wheelAndFingerScroll();
    void dragIsNoTap_data();
    void dragIsNoTap();
    void mirrored();
    void mirroredScrolls();
    void looks_data();
    void looks();
    void delegateOfAnotherKind();
    void columnsThatComeLater();
    void columnThatBecomesNumeric();
    void refreshReadsTheData();
    void refreshWhileItAsks();
    void boundCountChangesMeanwhile_data();
    void boundCountChangesMeanwhile();
    void inputBeforeTheFrame_data();
    void inputBeforeTheFrame();
    void countThatComesBack();
    void changesBeforeOneFrame();
    void allInOnePicture();
    void changesWhileNotShown_data();
    void changesWhileNotShown();
    void goesBeforeTheFrame();
    void changesWithoutEnd();
    void theSameNumberAgain();
    void keyThatIsHeld();
    void tabShowsWhatIsOutOfSight();
    void orderOfTheTabKey();
    void rowGoesWhilePressed();
    void rowThatTurnsThePage();
    void hoverAfterThePageTurned();
    void manyRowsInTheData();
    void widthWhileHidden();
    void refusedNumber();
    void numberThatIsNotOffered();
    void nothingToChoose();
    void actionsKeepTheirColors();
    void choiceHovers();
    void requiredPropertyWithoutAValue();
    void delegateThatChangesMeanwhile();
    void footerKeepsToItsEnd_data();
    void footerKeepsToItsEnd();
    void tableStaysWhereItWasMoved_data();
    void tableStaysWhereItWasMoved();
    void widthChangesWhileItIsDragged();
    void tabShowsATextField();
    void emptyRowsTellNoCheckBox();
    void rowCountChangesOnALatePage();
    void waitingRowWithCheckBoxes();
    void uprightWheelGoesOn();
    void headerContentIsExchanged();
    void widthFollowsTheFont_data();
    void widthFollowsTheFont();
    void columnsAreLookedThroughOnce();
    void columnsThatComeWhileRowsAreMade();
    void columnThatComesWithTheLayout();
    void goesWithASignal_data();
    void goesWithASignal();
    void told();
};

static const QRegularExpression faults(
        QStringLiteral("TypeError|ReferenceError|[Bb]inding loop|Unable to assign|not defined"));

void tst_PaginatedDataTable::init()
{
    QTest::failOnWarning(faults);
}

// 23 rows, 5 on a page, 600 wide, where more says nothing else
static QByteArray scene(const QByteArray &more, const QByteArray &around = {})
{
    return "Item { id: root; width: 600; height: 800; property int rows: 5\n" + around
            + "\nPaginatedDataTable { id: table; objectName: \"table\"\n"
            + (more.startsWith("width: ") || more.startsWith("/*") ? "" : "width: 600\n")
            + (more.contains("rowCount: ") ? "" : "rowCount: 23\n")
            + "rowsPerPage: root.rows; availableRowsPerPage: [5, 10, 30]\n"
              "delegate: DataRow { required property int index\n"
              "    DataCell { text: \"Row \" + index } DataCell { text: index } }\n"
              "DataColumn { label: \"Name\" }\nDataColumn { label: \"Count\"; numeric: true }\n"
            + more + " } }";
}

static QQuickItem *tableOf(const SteppedScene &scene)
{
    return scene.find<QQuickItem>(QStringLiteral("table"));
}
static QQuickItem *itemOf(const QQuickItem *of, const char *name)
{
    return of->property(name).value<QQuickItem *>();
}
static DataTableLayout *layoutOf(const SteppedScene &scene)
{
    return qobject_cast<DataTableLayout *>(itemOf(tableOf(scene), "tableItem"));
}
static QQuickItem *footerOf(const SteppedScene &scene)
{
    return itemOf(tableOf(scene), "footerItem");
}
static DataTablePages *stateOf(const SteppedScene &scene)
{
    return footerOf(scene)->property("pages").value<DataTablePages *>();
}

// What the first cell of each row says
static QStringList namesIn(const SteppedScene &scene)
{
    QStringList names;
    const auto rows = layoutOf(scene)->rows();
    for (const DataRowFrame *row : rows) {
        const auto cells = row->cells();
        names.append(cells.isEmpty() ? QString() : cells.constFirst()->property("text").toString());
    }
    return names;
}
static QStringList numbered(int first, int count)
{
    QStringList names;
    for (int i = first; i < first + count; ++i)
        names.append(QStringLiteral("Row %1").arg(i));
    return names;
}
static QString infoIn(const SteppedScene &scene)
{
    return itemOf(footerOf(scene), "pageInfoItem")->property("text").toString();
}

static void draw(SteppedScene &scene)
{
    scene.grab();
    scene.step(0);
}
// A frame of the window itself. Qt Quick keeps the moves of a finger until there is one
static void frame(const SteppedScene &scene)
{
    QQuickWindow *window = scene.root()->window();
    QSignalSpy spy(window, &QQuickWindow::afterAnimating);
    window->update();
    QVERIFY(spy.wait(5000));
    QCoreApplication::processEvents();
}
static void click(const QQuickItem *item)
{
    const QPoint at =
            item->mapToScene({ item->width() / 2, item->height() / 2 }).toPoint();
    QTest::mouseClick(item->window(), Qt::LeftButton, {}, at);
}
// The menu opens and closes on the clock of the scene. Its list places the entries when it is drawn
static void letTheMenuMove(SteppedScene &scene)
{
    draw(scene);
    for (int i = 0; i < 12; ++i)
        scene.step(50);
    draw(scene);
}
static void press(SteppedScene &scene, const char *button)
{
    click(itemOf(footerOf(scene), button));
    draw(scene);
}
static QRectF placeIn(const QQuickItem *item, const QQuickItem *of)
{
    return item->mapRectToItem(of, QRectF(0, 0, item->width(), item->height()));
}
static bool near(double a, double b, double tolerance = 0.01)
{
    if (std::abs(a - b) <= tolerance)
        return true;
    qWarning() << a << "and not" << b;
    return false;
}
static bool sameColor(const QColor &a, const QColor &b)
{
    const auto close = [](int x, int y) { return std::abs(x - y) <= 1; };
    if (close(a.red(), b.red()) && close(a.green(), b.green()) && close(a.blue(), b.blue())
        && close(a.alpha(), b.alpha()))
        return true;
    qWarning().noquote() << a.name(QColor::HexArgb) << "and not" << b.name(QColor::HexArgb);
    return false;
}
static qreal shownOpacity(const QQuickItem *button)
{
    // the glyph is the first child of the Icon
    const QQuickItem *icon = button->metaObject()->indexOfProperty("iconItem") >= 0
            ? itemOf(button, "iconItem")
            : button;
    return icon->childItems().constFirst()->opacity();
}

static QColor at54(QColor color)
{
    color.setAlphaF(color.alphaF() * 0.54F);
    return color;
}

// Header 64, heading 56, rows of 48, footer 56, in a card with a margin of 4
void tst_PaginatedDataTable::places()
{
    SteppedScene scene(::scene("header: \"Items\""));
    QVERIFY(scene.isValid());
    draw(scene);
    const QQuickItem *table = tableOf(scene);
    QCOMPARE(table->height(), 4.0 + 64 + 56 + 5 * 48 + 56 + 4);
    QCOMPARE(placeIn(itemOf(table, "headerItem"), table), QRectF(4, 4, 592, 64));
    QCOMPARE(placeIn(layoutOf(scene), table), QRectF(4, 68, 592, 56 + 5 * 48));
    const QQuickItem *footer = footerOf(scene);
    QCOMPARE(placeIn(footer, table), QRectF(4, 364, 592, 56));
    QVERIFY(near(placeIn(itemOf(table, "titleItem"), table).x(), 28));
    // from the right: 14, the button, 24, the button, 32, the text (PT:602-634)
    const QRectF next = placeIn(itemOf(footer, "nextPageButton"), footer);
    const QRectF previous = placeIn(itemOf(footer, "previousPageButton"), footer);
    const QRectF info = placeIn(itemOf(footer, "pageInfoItem"), footer);
    QVERIFY(near(next.right(), 592 - 14));
    QVERIFY(near(previous.right(), next.left() - 24));
    QVERIFY(near(info.right(), previous.left() - 32));
    QVERIFY(near(next.center().y(), 28));
    QVERIFY(near(info.center().y(), 28));
    // the source's lines are below every row
    QVERIFY(layoutOf(scene)->property("showBottomBorder").toBool());
}

// 'PaginatedDataTable paging'
void tst_PaginatedDataTable::pages()
{
    SteppedScene scene(::scene("showFirstLastButtons: true"));
    draw(scene);
    QSignalSpy turned(tableOf(scene), SIGNAL(pageChanged(int)));
    QCOMPARE(namesIn(scene), numbered(0, 5));
    QCOMPARE(infoIn(scene), QStringLiteral("1–5 of 23"));
    const QQuickItem *footer = footerOf(scene);
    QVERIFY(!itemOf(footer, "firstPageButton")->isEnabled());
    QVERIFY(!itemOf(footer, "previousPageButton")->isEnabled());

    press(scene, "nextPageButton");
    QCOMPARE(turned, QList<QVariantList>({ { 5 } }));
    QCOMPARE(namesIn(scene), numbered(5, 5));
    QCOMPARE(infoIn(scene), QStringLiteral("6–10 of 23"));
    press(scene, "previousPageButton");
    QCOMPARE(turned.last(), QVariantList { 0 });
    press(scene, "previousPageButton"); // disabled
    QCOMPARE(turned.count(), 2);

    press(scene, "lastPageButton");
    QCOMPARE(turned.last(), QVariantList { 20 });
    QCOMPARE(infoIn(scene), QStringLiteral("21–23 of 23"));
    QVERIFY(!itemOf(footer, "nextPageButton")->isEnabled());
    QVERIFY(!itemOf(footer, "lastPageButton")->isEnabled());
    press(scene, "firstPageButton");
    QCOMPARE(turned.last(), QVariantList { 0 });
    QCOMPARE(namesIn(scene), numbered(0, 5));
}

// state.pageTo(23) of 'PaginatedDataTable control test'
void tst_PaginatedDataTable::pageTo()
{
    SteppedScene scene(::scene("rowCount: 500"));
    draw(scene);
    QQuickItem *table = tableOf(scene);
    QSignalSpy turned(table, SIGNAL(pageChanged(int)));
    QVERIFY(QMetaObject::invokeMethod(table, "pageTo", 23));
    draw(scene);
    QCOMPARE(turned, QList<QVariantList>({ { 20 } }));
    QCOMPARE(namesIn(scene), numbered(20, 5));
    // the same page is none that changes
    QVERIFY(QMetaObject::invokeMethod(table, "pageTo", 24));
    QCOMPARE(turned.count(), 1);
}

void tst_PaginatedDataTable::pageOfAnotherStart()
{
    SteppedScene scene(::scene("firstRowIndex: 7"));
    draw(scene);
    QCOMPARE(namesIn(scene), numbered(7, 5));
    QCOMPARE(infoIn(scene), QStringLiteral("8–12 of 23"));
    // no whole page before it: to the first one
    press(scene, "previousPageButton");
    QCOMPARE(namesIn(scene), numbered(0, 5));
}

void tst_PaginatedDataTable::rowsThatStay()
{
    SteppedScene scene(::scene({}));
    draw(scene);
    const auto before = layoutOf(scene)->rows();
    QVERIFY(scene.root()->setProperty("rows", 8));
    draw(scene);
    const auto after = layoutOf(scene)->rows();
    QCOMPARE(namesIn(scene), numbered(0, 8));
    QCOMPARE(after.first(5), before);
    // in the order of the data also where rows come before others
    tableOf(scene)->setProperty("firstRowIndex", 3);
    draw(scene);
    tableOf(scene)->setProperty("firstRowIndex", 1);
    draw(scene);
    QCOMPARE(namesIn(scene), numbered(1, 8));
    for (qsizetype i = 0; i < 8; ++i)
        QCOMPARE(layoutOf(scene)->rows().at(i)->y(), 56.0 + 48 * i);
}

void tst_PaginatedDataTable::emptyRows()
{
    SteppedScene scene(::scene("firstRowIndex: 20"));
    draw(scene);
    QCOMPARE(namesIn(scene), numbered(20, 3) + QStringList({ QString(), QString() }));
    QCOMPARE(layoutOf(scene)->height(), 56.0 + 5 * 48);
    QCOMPARE(layoutOf(scene)->rows().last()->height(), 48.0);
}

// PT:704-712
void tst_PaginatedDataTable::noEmptyRows()
{
    SteppedScene scene(::scene("firstRowIndex: 20; showEmptyRows: false"));
    draw(scene);
    QCOMPARE(namesIn(scene), numbered(20, 3));
    QCOMPARE(layoutOf(scene)->height(), 56.0 + 3 * 48);
    // the room is there all the same
    QCOMPARE(tableOf(scene)->height(), 8.0 + 56 + 5 * 48 + 56);
}

void tst_PaginatedDataTable::rowsThatGrowLeaveARoom()
{
    SteppedScene scene(::scene("firstRowIndex: 20; showEmptyRows: false; dataRowMinHeight: 40;"
                               " dataRowMaxHeight: Infinity"));
    draw(scene);
    QCOMPARE(tableOf(scene)->height(), 8.0 + 56 + 5 * 40 + 56);
}

void tst_PaginatedDataTable::approximate()
{
    SteppedScene scene(::scene("rowCountApproximate: true; firstRowIndex: 20;"
                               " rowAvailable: index => index < 24"));
    draw(scene);
    QCOMPARE(infoIn(scene), QStringLiteral("21–23 of about 23"));
    // there may be more than was said
    QCOMPARE(namesIn(scene).first(4), numbered(20, 4));
    QVERIFY(itemOf(footerOf(scene), "nextPageButton")->isEnabled());
}

// _getProgressIndicatorRowFor() (PT:472-486)
void tst_PaginatedDataTable::waitingRow()
{
    SteppedScene scene(::scene("property int there: 2; rowAvailable: index => index < there"));
    draw(scene);
    QCOMPARE(namesIn(scene), numbered(0, 2) + QStringList({ QString(), QString(), QString() }));
    const auto spins = [&scene](qsizetype row) {
        QList<bool> found;
        const auto cells = layoutOf(scene)->rows().at(row)->cells();
        for (const DataCellFrame *cell : cells)
            found.append(cell->content() && cell->content()->implicitWidth() > 0);
        return found;
    };
    // in the first one that is not there, not in the column with numbers
    QCOMPARE(spins(2), QList<bool>({ true, false }));
    QCOMPARE(spins(3), QList<bool>({ false }));

    // more has come
    const auto before = layoutOf(scene)->rows();
    tableOf(scene)->setProperty("there", 4);
    QVERIFY(QMetaObject::invokeMethod(tableOf(scene), "refresh"));
    draw(scene);
    QCOMPARE(namesIn(scene), numbered(0, 4) + QStringList({ QString() }));
    QCOMPARE(spins(4), QList<bool>({ true, false }));
    QCOMPARE(layoutOf(scene)->rows().first(2), before.first(2));
}

void tst_PaginatedDataTable::waitingRowOfNumbers()
{
    SteppedScene scene("Item { width: 400; height: 400\nPaginatedDataTable {"
                       " objectName: \"table\"; width: 400; rowCount: 1;"
                       " rowAvailable: () => false; delegate: DataRow {}\n"
                       "DataColumn { label: \"A\"; numeric: true }\n"
                       "DataColumn { label: \"B\"; numeric: true } } }");
    draw(scene);
    QCOMPARE(stateOf(scene)->indicators(), QVariantList({ true, false }));
}

void tst_PaginatedDataTable::rowsPerPage()
{
    SteppedScene scene(::scene("rowsPerPageSelectable: true; firstRowIndex: 5"));
    draw(scene);
    QSignalSpy chosen(tableOf(scene), SIGNAL(rowsPerPageSelected(int)));
    QQuickItem *button = itemOf(footerOf(scene), "rowsPerPageButton");
    QVERIFY(button->isVisible());
    // 14, the text, a box of at least 64 with the button at its end, 32 (PT:573-593)
    const QQuickItem *footer = footerOf(scene);
    const QRectF label = placeIn(itemOf(footer, "rowsPerPageLabel"), footer);
    const QRectF info = placeIn(itemOf(footer, "pageInfoItem"), footer);
    QVERIFY(near(placeIn(button, footer).right(), label.right() + 64));
    QVERIFY(near(info.left(), label.right() + 64 + 32));
    QCOMPARE(button->height(), 48.0);

    click(button);
    letTheMenuMove(scene);
    QVERIFY(button->property("menu").value<QObject *>());
    QObject *menu = button->property("menu").value<QObject *>();
    QVERIFY(menu->property("opened").toBool());
    QCOMPARE(menu->property("count").toInt(), 2);
    QQuickItem *ten = nullptr;
    QVERIFY(QMetaObject::invokeMethod(menu, "itemAt", qReturnArg(ten), 1));
    QCOMPARE(ten->property("text").toString(), QStringLiteral("10"));
    click(ten);
    letTheMenuMove(scene);
    QCOMPARE(chosen, QList<QVariantList>({ { 10 } }));
    QVERIFY(!button->property("menu").value<QObject *>());
    draw(scene);
    // the first row stays the first one
    QCOMPARE(namesIn(scene), numbered(5, 10));
}

void tst_PaginatedDataTable::rowsPerPageKeepsTheBinding()
{
    SteppedScene scene(::scene({}));
    draw(scene);
    stateOf(scene)->selectRowsPerPage(10);
    QCOMPARE(tableOf(scene)->property("rowsPerPage").toInt(), 10);
    scene.root()->setProperty("rows", 7);
    QCOMPARE(tableOf(scene)->property("rowsPerPage").toInt(), 7);
}

void tst_PaginatedDataTable::rowsPerPageOfNothing()
{
    SteppedScene scene(::scene({}));
    draw(scene);
    QTest::ignoreMessage(QtWarningMsg, QRegularExpression(QStringLiteral("must be above 0")));
    scene.root()->setProperty("rows", 0);
    QCOMPARE(tableOf(scene)->property("rowsPerPage").toInt(), 5);
}

// PT:566-567
void tst_PaginatedDataTable::offeredNumbers()
{
    SteppedScene scene(::scene("rowsPerPageSelectable: true"));
    draw(scene);
    const QQuickItem *button = itemOf(footerOf(scene), "rowsPerPageButton");
    const auto offered = [button]() {
        return button->property("options").toList();
    };
    QCOMPARE(offered(), QVariantList({ 5, 10 }));
    // the one that holds is always there
    scene.root()->setProperty("rows", 30);
    QCOMPARE(offered(), QVariantList({ 5, 10, 30 }));
}

void tst_PaginatedDataTable::menuOpensByKey()
{
    SteppedScene scene(::scene("rowsPerPageSelectable: true"));
    draw(scene);
    QQuickItem *button = itemOf(footerOf(scene), "rowsPerPageButton");
    button->forceActiveFocus(Qt::TabFocusReason);
    QTest::keyClick(button->window(), Qt::Key_Return);
    letTheMenuMove(scene);
    QVERIFY(button->property("menu").value<QObject *>());
    QObject *menu = button->property("menu").value<QObject *>();
    QVERIFY(menu->property("opened").toBool());
    QTest::keyClick(button->window(), Qt::Key_Escape);
    letTheMenuMove(scene);
    QVERIFY(!button->property("menu").value<QObject *>());
    QVERIFY(button->hasActiveFocus());
}

void tst_PaginatedDataTable::header()
{
    SteppedScene scene(::scene({}));
    draw(scene);
    const QQuickItem *header = itemOf(tableOf(scene), "headerItem");
    QVERIFY(!header->isVisible());
    QCOMPARE(layoutOf(scene)->mapToItem(tableOf(scene), QPointF()).y(), 4.0);
    tableOf(scene)->setProperty("header", QStringLiteral("Items"));
    draw(scene);
    QVERIFY(header->isVisible());
    QCOMPARE(layoutOf(scene)->mapToItem(tableOf(scene), QPointF()).y(), 68.0);
}

void tst_PaginatedDataTable::headerOfTheApp()
{
    SteppedScene scene(::scene("headerContent: Item { objectName: \"own\"; implicitWidth: 10;"
                               " implicitHeight: 20 }"));
    draw(scene);
    QQuickItem *own = scene.find<QQuickItem>(QStringLiteral("own"));
    // all the room between 24 and 14 (Expanded), in the middle
    QCOMPARE(placeIn(own, itemOf(tableOf(scene), "headerItem")), QRectF(24, 22, 554, 20));
    // the selection takes its place
    tableOf(scene)->setProperty("selectedRowCount", 1);
    QVERIFY(!own->isVisible());
    QVERIFY(itemOf(tableOf(scene), "titleItem")->isVisible());
}

// PT:551-560, 663
void tst_PaginatedDataTable::actions()
{
    SteppedScene scene(::scene("header: \"Items\"\nactions: [ Item { objectName: \"one\";"
                               " width: 40; height: 40 }, IconButton { objectName: \"two\";"
                               " icon.name: \"add\" }, IconButton { objectName: \"three\";"
                               " icon.name: \"add\"; color: \"red\" } ]"));
    draw(scene);
    const QQuickItem *header = itemOf(tableOf(scene), "headerItem");
    const QQuickItem *one = scene.find<QQuickItem>(QStringLiteral("one"));
    const QQuickItem *two = scene.find<QQuickItem>(QStringLiteral("two"));
    const QQuickItem *three = scene.find<QQuickItem>(QStringLiteral("three"));
    QVERIFY(near(placeIn(three, header).right(), 592 - 14));
    QVERIFY(near(placeIn(two, header).right(), placeIn(three, header).left() - 8));
    QVERIFY(near(placeIn(one, header).right(), placeIn(two, header).left() - 8));
    const QQuickItem *title = itemOf(tableOf(scene), "titleItem");
    QVERIFY(near(placeIn(title, header).right(), placeIn(one, header).left() - 8));
    QCOMPARE(three->property("color").value<QColor>(), QColor(Qt::red));
    // the glyph alone, see actionsKeepTheirColors()
    for (const QQuickItem *button : { two, three })
        QVERIFY(near(shownOpacity(button), 0.54, 0.001));
}

// PT:542-549, 653-661
void tst_PaginatedDataTable::selecting()
{
    SteppedScene scene(::scene("header: \"Items\"; selectedRowCount: 1"));
    draw(scene);
    QQuickItem *table = tableOf(scene);
    const QQuickItem *title = itemOf(table, "titleItem");
    QCOMPARE(title->property("text").toString(), QStringLiteral("1 item selected"));
    table->setProperty("selectedRowCount", 4);
    QCOMPARE(title->property("text").toString(), QStringLiteral("4 items selected"));
    table->setProperty("selectedRowCount", 0);
    QCOMPARE(title->property("text").toString(), QStringLiteral("Items"));
}

void tst_PaginatedDataTable::selectsThePage()
{
    SteppedScene scene("Item { width: 600; height: 600; id: root; property list<int> chosen: []\n"
                       "PaginatedDataTable { objectName: \"table\"; width: 600; rowCount: 7;"
                       " rowsPerPage: 3; selectedRowCount: root.chosen.length\n"
                       "delegate: DataRow { id: row; required property int index;"
                       " selectable: true\n"
                       "    selected: root.chosen.includes(row.index)\n"
                       "    onToggled: on => root.chosen = on ? [...root.chosen, row.index]"
                       " : root.chosen.filter(one => one !== row.index)\n"
                       "    DataCell { text: row.index } }\n"
                       "DataColumn { label: \"Name\" } } }");
    QVERIFY(scene.isValid());
    draw(scene);
    QSignalSpy all(tableOf(scene), SIGNAL(selectAll(bool)));
    click(layoutOf(scene)->headingCheckBoxItem());
    draw(scene);
    QCOMPARE(all, QList<QVariantList>({ { true } }));
    QCOMPARE(tableOf(scene)->property("selectedRowCount").toInt(), 3);
    // only this page; what is selected comes back with it
    press(scene, "nextPageButton");
    QCOMPARE(layoutOf(scene)->property("headingCheckState").toInt(), int(Qt::Unchecked));
    press(scene, "previousPageButton");
    QCOMPARE(layoutOf(scene)->property("headingCheckState").toInt(), int(Qt::Checked));
}

void tst_PaginatedDataTable::sorts()
{
    SteppedScene scene("Item { width: 600; height: 600; id: root; property bool down: false\n"
                       "PaginatedDataTable { objectName: \"table\"; width: 600; rowCount: 4;"
                       " rowsPerPage: 2; sortColumnIndex: 0; sortAscending: !root.down\n"
                       "delegate: DataRow { id: row; required property int index\n"
                       "    DataCell { text: \"Row \""
                       " + (root.down ? 3 - row.index : row.index) } }\n"
                       "DataColumn { label: \"Name\"; sortable: true;"
                       " onSort: (column, ascending) => root.down = !ascending } } }");
    draw(scene);
    click(layoutOf(scene)->columns().constFirst());
    draw(scene);
    QCOMPARE(namesIn(scene), QStringList({ QStringLiteral("Row 3"), QStringLiteral("Row 2") }));
}

void tst_PaginatedDataTable::fills()
{
    // without a width it is as wide as the widest part
    SteppedScene scene(::scene("/* no width */"));
    draw(scene);
    const QQuickItem *table = tableOf(scene);
    const DataTableLayout *layout = layoutOf(scene);
    QVERIFY(near(table->width(),
                 8 + std::max(layout->implicitWidth(),
                              footerOf(scene)->property("contentWanted").toReal())));
    QVERIFY(near(layout->width(), table->width() - 8));
}

void tst_PaginatedDataTable::scrolls()
{
    SteppedScene scene(::scene("width: 150; rowsPerPageSelectable: true"));
    draw(scene);
    const QQuickItem *view = itemOf(tableOf(scene), "view");
    const DataTableLayout *layout = layoutOf(scene);
    QCOMPARE(view->width(), 142.0);
    QCOMPARE(layout->width(), layout->implicitWidth());
    QVERIFY(layout->width() > 142);
    QCOMPARE(view->property("contentX").toReal(), 0.0);
    QVERIFY(view->property("interactive").toBool());
    // the footer shows its end (reverse, PT:724)
    const QQuickItem *footer = footerOf(scene);
    QVERIFY(near(placeIn(itemOf(footer, "nextPageButton"), footer).right(), 142 - 14));

    // what fits takes no drag from the list around it
    tableOf(scene)->setWidth(600);
    draw(scene);
    QVERIFY(!view->property("interactive").toBool());
    QVERIFY(near(placeIn(itemOf(footer, "nextPageButton"), footer).right(), 592 - 14));
}

// Only a finger, a stylus and a trackpad drag what scrolls (flutter 3.47.9:
// widgets/scroll_configuration.dart:29-38, 120). A press that moves less than 18 is a tap, with a
// mouse too (gestures/constants.dart:65; gestures/recognizer.dart:668, 724-737).
static QByteArray sceneThatScrolls()
{
    return "Item { id: root; width: 200; height: 600\n"
           "property int toggles: 0; property int sorts: 0\n"
           "PaginatedDataTable { objectName: \"table\"; width: 200; rowCount: 9; rowsPerPage: 3\n"
           "rowsPerPageSelectable: true; availableRowsPerPage: [3]\n"
           "delegate: DataRow { required property int index; selectable: true;"
           " onToggled: ++root.toggles\n"
           "    DataCell { text: \"Row \" + index } DataCell { text: index }"
           " DataCell { text: index } DataCell { text: index } }\n"
           "DataColumn { label: \"Name\"; sortable: true; onSort: ++root.sorts }\n"
           "DataColumn { label: \"Count\" } DataColumn { label: \"Weight\" }"
           " DataColumn { label: \"Price\" } } }";
}

void tst_PaginatedDataTable::aMouseDoesNotDrag()
{
    SteppedScene scene(sceneThatScrolls());
    QVERIFY(scene.isValid());
    draw(scene);
    QQuickWindow *window = scene.root()->window();
    const QQuickItem *view = itemOf(tableOf(scene), "view");
    const QQuickItem *footer = footerOf(scene);
    QVERIFY(view->property("interactive").toBool());
    QVERIFY(footer->property("interactive").toBool());
    // the texts of the footer change its width with the page, and it stays at its end
    const auto end = [footer] {
        return footer->property("contentWidth").toReal() - footer->width();
    };
    QVERIFY(end() > 100);
    // from the place to the side, in steps
    const auto drag = [&](QPoint at, int way) {
        QTest::mousePress(window, Qt::LeftButton, {}, at);
        for (int i = 1; i <= 5; ++i) {
            QTest::mouseMove(window, at + QPoint(i * way / 5, 0));
            scene.step(16);
        }
        QTest::mouseRelease(window, Qt::LeftButton, {}, at + QPoint(way, 0));
        draw(scene);
    };
    const auto middle = [](const QQuickItem *item) {
        return item->mapToScene({ item->width() / 2, item->height() / 2 }).toPoint();
    };
    const DataTableLayout *layout = layoutOf(scene);
    const auto told = [&scene](const char *name) { return scene.root()->property(name).toInt(); };
    const QPoint row(100, middle(layout->rows().constFirst()).y());

    drag(row, -15);
    SKIP_IF_ACTIVATION_LOST(scene);
    QCOMPARE(view->property("contentX").toReal(), 0.0);
    QCOMPARE(told("toggles"), 1);
    drag(middle(layout->columns().constFirst()), -15);
    SKIP_IF_ACTIVATION_LOST(scene);
    QCOMPARE(view->property("contentX").toReal(), 0.0);
    QCOMPARE(told("sorts"), 1);
    drag(middle(itemOf(footer, "nextPageButton")), 15);
    SKIP_IF_ACTIVATION_LOST(scene);
    QCOMPARE(footer->property("contentX").toReal(), end());
    QCOMPARE(tableOf(scene)->property("firstRowIndex").toInt(), 3);

    drag(row, -80);
    QCOMPARE(view->property("contentX").toReal(), 0.0);
    drag(middle(footer), 80);
    QCOMPARE(footer->property("contentX").toReal(), end());
}

void tst_PaginatedDataTable::wheelAndFingerScroll()
{
    static QPointingDevice *touch = QTest::createTouchDevice();
    for (const bool finger : { false, true }) {
        SteppedScene scene(sceneThatScrolls());
        QVERIFY(scene.isValid());
        draw(scene);
        QQuickWindow *window = scene.root()->window();
        const QQuickItem *view = itemOf(tableOf(scene), "view");
        const QQuickItem *footer = footerOf(scene);
        const qreal atEnd = footer->property("contentX").toReal();
        const auto scroll = [&](const QQuickItem *item, int way) {
            QPoint at = item->mapToScene({ 100, item->height() / 2 }).toPoint();
            if (finger)
                QTest::touchEvent(window, touch).press(0, at, window);
            for (int i = 0; i < 4; ++i) {
                at.rx() += way;
                if (finger)
                    QTest::touchEvent(window, touch).move(0, at, window);
                else
                    QTest::wheelEvent(window, at, QPoint(way < 0 ? -120 : 120, 0));
                frame(scene);
                scene.step(16);
            }
            if (finger)
                QTest::touchEvent(window, touch).release(0, at, window);
            for (int i = 0; i < 20; ++i)
                scene.step(16);
        };
        scroll(view, -20);
        SKIP_IF_ACTIVATION_LOST(scene);
        QVERIFY2(view->property("contentX").toReal() > 0, finger ? "finger" : "wheel");
        scroll(footer, 20);
        SKIP_IF_ACTIVATION_LOST(scene);
        QVERIFY2(footer->property("contentX").toReal() < atEnd, finger ? "finger" : "wheel");
        // neither is a tap
        QCOMPARE(scene.root()->property("toggles").toInt(), 0);
    }
}

// A drag that has moved something is no tap, wherever the finger is lifted
void tst_PaginatedDataTable::dragIsNoTap_data()
{
    QTest::addColumn<QByteArray>("from");
    QTest::addColumn<QByteArray>("to");
    QTest::newRow("row, and back") << QByteArray("row") << QByteArray("row");
    QTest::newRow("heading, and back") << QByteArray("heading") << QByteArray("heading");
    QTest::newRow("next button, and back")
            << QByteArray("nextPageButton") << QByteArray("nextPageButton");
    QTest::newRow("from the info to the next button")
            << QByteArray("pageInfoItem") << QByteArray("nextPageButton");
    QTest::newRow("from the previous to the next button")
            << QByteArray("previousPageButton") << QByteArray("nextPageButton");
}

void tst_PaginatedDataTable::dragIsNoTap()
{
    QFETCH(QByteArray, from);
    QFETCH(QByteArray, to);
    static QPointingDevice *touch = QTest::createTouchDevice();
    SteppedScene scene(sceneThatScrolls());
    QVERIFY(scene.isValid());
    tableOf(scene)->setProperty("firstRowIndex", 3);
    draw(scene);
    QQuickWindow *window = scene.root()->window();
    const DataTableLayout *layout = layoutOf(scene);
    const auto place = [&](const QByteArray &name) {
        const QQuickItem *item = name == "row" ? layout->rows().constFirst()
                : name == "heading"           ? layout->columns().constFirst()
                                              : itemOf(footerOf(scene), name.constData());
        const QPoint at = item->mapToScene({ item->width() / 2, item->height() / 2 }).toPoint();
        return name == "row" ? QPoint(100, at.y()) : at;
    };
    const bool inTheTable = from == "row" || from == "heading";
    const QQuickItem *moved = inTheTable ? itemOf(tableOf(scene), "view") : footerOf(scene);
    const auto contentX = [moved] { return moved->property("contentX").toReal(); };
    QVERIFY(moved->property("contentWidth").toReal() - moved->width() > 60);
    const qreal before = contentX();
    const QPoint start = place(from);
    // where it is now, which is where it is again when the content has come back
    const QPoint end = place(to);
    QPoint at = start;
    const auto moveTo = [&](QPoint target) {
        const QPoint first = at;
        for (int i = 1; i <= 6; ++i) {
            at = first + (target - first) * i / 6;
            QTest::touchEvent(window, touch).move(0, at, window);
            frame(scene);
            scene.step(16);
        }
    };
    QTest::touchEvent(window, touch).press(0, at, window);
    // the table begins with its start, the footer with its end
    moveTo(start + QPoint(inTheTable ? -60 : 60, 0));
    const qreal away = contentX();
    moveTo(end);
    QTest::touchEvent(window, touch).release(0, at, window);
    for (int i = 0; i < 100; ++i)
        scene.step(16);
    SKIP_IF_ACTIVATION_LOST(scene);
    QCOMPARE(scene.root()->property("toggles").toInt(), 0);
    QCOMPARE(scene.root()->property("sorts").toInt(), 0);
    QCOMPARE(tableOf(scene)->property("firstRowIndex").toInt(), 3);
    QVERIFY2(inTheTable ? away > before + 20 : away < before - 20,
             qPrintable(QStringLiteral("%1 from %2").arg(away).arg(before)));
    if (from == to)
        QVERIFY(near(contentX(), before));
    else // the finger was lifted to the right of where it began
        QVERIFY(contentX() < before - 20);
}

void tst_PaginatedDataTable::mirrored()
{
    SteppedScene scene(::scene("header: \"Items\"; LayoutMirroring.enabled: true"));
    draw(scene);
    const QQuickItem *table = tableOf(scene);
    const QQuickItem *footer = footerOf(scene);
    QVERIFY(near(placeIn(itemOf(footer, "nextPageButton"), footer).left(), 14));
    QVERIFY(placeIn(itemOf(footer, "pageInfoItem"), footer).left()
            > placeIn(itemOf(footer, "previousPageButton"), footer).right());
    QVERIFY(near(placeIn(itemOf(table, "titleItem"), table).right(), 600 - 28));
    // the first column is on the right
    QVERIFY(layoutOf(scene)->columns().at(0)->x() > layoutOf(scene)->columns().at(1)->x());
}

void tst_PaginatedDataTable::mirroredScrolls()
{
    SteppedScene scene(::scene("width: 150; LayoutMirroring.enabled: true"));
    draw(scene);
    const QQuickItem *view = itemOf(tableOf(scene), "view");
    // the table begins on the right, the footer shows its end, which is on the left
    QVERIFY(near(view->property("contentX").toReal(), layoutOf(scene)->width() - 142));
    QVERIFY(near(footerOf(scene)->property("contentX").toReal(), 0));
}

void tst_PaginatedDataTable::looks_data()
{
    QTest::addColumn<bool>("dark");
    QTest::addColumn<QColor>("selectedFill");
    // secondaryHeaderColor (theme_data.dart:582; colors.dart:984, 2009)
    QTest::newRow("light") << false << QColor(0xe3, 0xf2, 0xfd);
    QTest::newRow("dark") << true << QColor(0x61, 0x61, 0x61);
}

void tst_PaginatedDataTable::looks()
{
    QFETCH(bool, dark);
    QFETCH(QColor, selectedFill);
    SteppedScene scene(::scene("header: \"Items\"; rowsPerPageSelectable: true",
                               QByteArray("Theme.brightness: ")
                                       + (dark ? "Theme.Dark" : "Theme.Light")
                                       + "\nreadonly property color secondary:"
                                         " root.Theme.colorScheme.secondary\n"
                                         "readonly property color variant:"
                                         " root.Theme.colorScheme.onSurfaceVariant\n"
                                         "readonly property color onSurface:"
                                         " root.Theme.colorScheme.onSurface\n"));
    QVERIFY(scene.isValid());
    draw(scene);
    const auto role = [&scene](const char *name) {
        return scene.root()->property(name).value<QColor>();
    };
    QQuickItem *table = tableOf(scene);
    const QQuickItem *header = itemOf(table, "headerItem");
    const QQuickItem *title = itemOf(table, "titleItem");
    QCOMPARE(header->property("color").value<QColor>().alpha(), 0);
    QVERIFY(sameColor(title->property("color").value<QColor>(), role("onSurface")));
    QCOMPARE(title->property("font").value<QFont>().pixelSize(), 22);
    table->setProperty("selectedRowCount", 2);
    QVERIFY(sameColor(header->property("color").value<QColor>(), selectedFill));
    QVERIFY(sameColor(title->property("color").value<QColor>(), role("secondary")));
    QCOMPARE(title->property("font").value<QFont>().pixelSize(), 16);

    const QQuickItem *footer = footerOf(scene);
    QQuickItem *next = itemOf(footer, "nextPageButton");
    QVERIFY(sameColor(next->property("color").value<QColor>(), at54(role("variant"))));
    QColor disabled = role("onSurface");
    disabled.setAlphaF(0.38F * 0.54F);
    QVERIFY(sameColor(next->property("disabledColor").value<QColor>(), disabled));
    // 'PaginatedDataTable arrowHeadColor set properly'
    table->setProperty("arrowHeadColor", QColor(0xe5, 0x39, 0x35));
    QVERIFY(sameColor(next->property("color").value<QColor>(), at54(QColor(0xe5, 0x39, 0x35))));
    QCOMPARE(itemOf(footer, "pageInfoItem")->property("font").value<QFont>().pixelSize(), 12);
}

void tst_PaginatedDataTable::delegateOfAnotherKind()
{
    QTest::ignoreMessage(QtWarningMsg, QRegularExpression(QStringLiteral("no DataRow")));
    SteppedScene scene("Item { width: 400; height: 400\nPaginatedDataTable {"
                       " objectName: \"table\"; width: 400; rowCount: 1; rowsPerPage: 1;"
                       " delegate: Item {}\nDataColumn { label: \"A\" } } }");
    draw(scene);
    QVERIFY(layoutOf(scene)->rows().isEmpty());
}

void tst_PaginatedDataTable::columnsThatComeLater()
{
    SteppedScene scene("Item { width: 400; height: 400\nPaginatedDataTable {"
                       " objectName: \"table\"; width: 400; rowCount: 1; rowsPerPage: 1;"
                       " rowAvailable: () => false; delegate: DataRow {}\n"
                       "property int count: 1\nid: table\n"
                       "Repeater { model: table.count; DataColumn { label: \"A\" } } } }");
    draw(scene);
    tableOf(scene)->setProperty("count", 3);
    draw(scene);
    QCOMPARE(layoutOf(scene)->rows().constFirst()->cells().size(), 3);
}

void tst_PaginatedDataTable::columnThatBecomesNumeric()
{
    SteppedScene scene("Item { width: 400; height: 400\nPaginatedDataTable {"
                       " objectName: \"table\"; width: 400; rowCount: 1; rowsPerPage: 1;"
                       " rowAvailable: () => false; delegate: DataRow {}\n"
                       "DataColumn { objectName: \"a\"; label: \"A\" }\n"
                       "DataColumn { label: \"B\" } } }");
    draw(scene);
    QCOMPARE(stateOf(scene)->indicators(), QVariantList({ true, true }));
    scene.find<QQuickItem>(QStringLiteral("a"))->setProperty("numeric", true);
    QCOMPARE(stateOf(scene)->indicators(), QVariantList({ false, true }));
}

// notifyListeners() of the source has every row read anew (PT:442-451)
void tst_PaginatedDataTable::refreshReadsTheData()
{
    SteppedScene scene("Item { id: root; width: 600; height: 600\n"
                       "ListModel { id: items; ListElement { name: \"b\" }"
                       " ListElement { name: \"c\" }"
                       " ListElement { name: \"a\" } }\n"
                       "function sort() { items.move(2, 0, 1); table.refresh() }\n"
                       "PaginatedDataTable { id: table; objectName: \"table\"; width: 600;"
                       " rowCount: items.count; rowsPerPage: 2\n"
                       "delegate: DataRow { id: row; required property int index\n"
                       "    selectable: true\n"
                       "    DataCell { text: items.get(row.index).name } }\n"
                       "DataColumn { label: \"Name\" } } }");
    QVERIFY(scene.isValid());
    draw(scene);
    QCOMPARE(namesIn(scene), QStringList({ QStringLiteral("b"), QStringLiteral("c") }));
    const auto before = layoutOf(scene)->rows();
    QVERIFY(QMetaObject::invokeMethod(scene.root(), "sort"));
    QCOMPARE(namesIn(scene), QStringList({ QStringLiteral("a"), QStringLiteral("b") }));
    QCOMPARE(layoutOf(scene)->rows(), before);
}

// Data that is there at once when it is asked for
void tst_PaginatedDataTable::refreshWhileItAsks()
{
    SteppedScene scene(::scene("property int there: 0; property int asked: 0\n"
                               "rowAvailable: index => { ++asked; if (there === 0) { there = 23;"
                               " refresh() } return index < 1 }"));
    draw(scene);
    QCOMPARE(namesIn(scene).first(1), numbered(0, 1));
    // the five of the page twice, and not for ever
    QCOMPARE(tableOf(scene)->property("asked").toInt(), 10);
}

// What decides rowCount may change while the rows are made
void tst_PaginatedDataTable::boundCountChangesMeanwhile_data()
{
    QTest::addColumn<QByteArray>("asked");
    QTest::addColumn<QByteArray>("made");
    const QByteArray more = "if (index === 2 && root.there < 6) root.there = 6";
    QTest::newRow("by rowAvailable")
            << QByteArray("rowAvailable: index => { " + more + "; return true }\n") << QByteArray();
    QTest::newRow("by a row") << QByteArray() << QByteArray("Component.onCompleted: " + more);
}

void tst_PaginatedDataTable::boundCountChangesMeanwhile()
{
    QFETCH(QByteArray, asked);
    QFETCH(QByteArray, made);
    SteppedScene scene("Item { id: root; width: 600; height: 600; property int there: 0\n"
                       "PaginatedDataTable { objectName: \"table\"; width: 600;"
                       " rowsPerPage: 5; rowCount: root.there\n"
                       + asked
                       + "delegate: DataRow { required property int index\n"
                         "    DataCell { text: index }\n"
                       + made
                       + " }\n"
                         "DataColumn { label: \"Name\" } } }");
    QVERIFY(scene.isValid());
    draw(scene);
    // a binding loop fails the test, see init()
    scene.root()->setProperty("there", 3);
    draw(scene);
    // in the same picture
    QCOMPARE(tableOf(scene)->property("rowCount").toInt(), 6);
    QCOMPARE(namesIn(scene), QStringLiteral("0 1 2 3 4").split(u' '));
}

// The rows of a change are made with the next frame. Until then the old ones are there, and what is
// told must not have an index that is outside of the data.
static QByteArray sceneThatTells()
{
    return "Item { id: root; width: 600; height: 700; property int count: 23\n"
           "property var told: []; property int sorted: 0; property var opened: []\n"
           "property int made: 0; property var asked: []\n"
           "function forget() { made = 0; asked = [] }\n"
           "PaginatedDataTable { id: table; objectName: \"table\"; width: 600; header: \"Items\"\n"
           "rowsPerPage: 5; firstRowIndex: 5; rowCount: root.count\n"
           "rowAvailable: index => { root.asked.push(index); return true }\n"
           "onPageChanged: firstRowIndex => root.opened.push(firstRowIndex)\n"
           "delegate: DataRow { id: row; required property int index; selectable: true\n"
           "    onToggled: root.told.push(row.index); Component.onCompleted: ++root.made\n"
           "    DataCell { text: \"Row \" + row.index }\n"
           "    DataCell { text: \"twice\"; onTapped: root.told.push(row.index);"
           " onDoubleTapped: root.told.push(row.index) }\n"
           "    DataCell { content: IconButton { objectName: \"inner\" + row.index;"
           " icon.name: \"add\"; onClicked: root.told.push(row.index) } } }\n"
           "DataColumn { label: \"A\"; sortable: true; onSort: ++root.sorted }\n"
           "DataColumn { label: \"B\" } DataColumn { label: \"C\" } } }";
}

static QList<int> numbersOf(const SteppedScene &scene, const char *name)
{
    QList<int> numbers;
    const QVariantList all = scene.root()->property(name).value<QJSValue>().toVariant().toList();
    for (const QVariant &number : all)
        numbers.append(number.toInt());
    return numbers;
}

void tst_PaginatedDataTable::inputBeforeTheFrame_data()
{
    QTest::addColumn<int>("count");
    QTest::addColumn<int>("first");
    QTest::addColumn<QString>("input");
    for (const char *input : { "row", "check box", "button in a cell", "key", "two taps", "all",
                               "sort", "next", "pressed before" }) {
        QTest::addRow("fewer, %s", input) << 7 << 5 << QString::fromLatin1(input);
        QTest::addRow("none, %s", input) << 0 << 5 << QString::fromLatin1(input);
        QTest::addRow("past the end, %s", input) << 23 << 40 << QString::fromLatin1(input);
    }
}

void tst_PaginatedDataTable::inputBeforeTheFrame()
{
    QFETCH(int, count);
    QFETCH(int, first);
    QFETCH(QString, input);
    SteppedScene scene(sceneThatTells());
    QVERIFY(scene.isValid());
    draw(scene);
    QQuickWindow *window = scene.root()->window();
    window->requestActivate();
    QVERIFY(QTest::qWaitForWindowActive(window));
    const DataTableLayout *layout = layoutOf(scene);
    DataRowFrame *last = layout->rows().constLast();
    QCOMPARE(last->property("index").toInt(), 9);
    const QPoint at = last->mapToScene({ 40, last->height() / 2 }).toPoint();
    if (input == "key"_L1)
        last->buttonItem()->forceActiveFocus(Qt::TabFocusReason);
    if (input == "two taps"_L1)
        click(last->cells().at(1));
    if (input == "pressed before"_L1)
        QTest::mousePress(window, Qt::LeftButton, {}, at);
    QCOMPARE(numbersOf(scene, "told"), QList<int>());

    scene.root()->setProperty("count", count);
    tableOf(scene)->setProperty("firstRowIndex", first);
    // the old rows are still there
    QCOMPARE(layout->rows().constLast(), last);
    if (input == "row"_L1)
        QTest::mouseClick(window, Qt::LeftButton, {}, at);
    else if (input == "check box"_L1)
        click(last->checkBoxItem());
    else if (input == "button in a cell"_L1)
        click(scene.find<QQuickItem>(QStringLiteral("inner9")));
    else if (input == "key"_L1)
        QTest::keyClick(window, Qt::Key_Space);
    else if (input == "two taps"_L1)
        scene.step(400);
    else if (input == "all"_L1)
        click(layout->headingCheckBoxItem());
    else if (input == "sort"_L1)
        click(layout->columns().constFirst());
    else if (input == "next"_L1)
        click(itemOf(footerOf(scene), "nextPageButton"));
    else
        QTest::mouseRelease(window, Qt::LeftButton, {}, at);
    SKIP_IF_ACTIVATION_LOST(scene);
    const QList<int> told = numbersOf(scene, "told");
    for (const int index : told)
        QVERIFY2(index >= first && index < count, QByteArray::number(index));
    // the two that stay
    QCOMPARE(told, input == "all"_L1 && count == 7 ? QList<int>({ 5, 6 }) : QList<int>());
    QCOMPARE(scene.root()->property("sorted").toInt(), int(input == "sort"_L1));
    QCOMPARE(numbersOf(scene, "opened"), QList<int>());
    draw(scene);
    QCOMPARE(namesIn(scene).size(), 5);
    QCOMPARE(namesIn(scene).count(QString()), count == 7 ? 3 : 5);
}

// A model that is filled anew: its number is 0 for a moment
void tst_PaginatedDataTable::countThatComesBack()
{
    SteppedScene scene(sceneThatTells());
    draw(scene);
    QQuickWindow *window = scene.root()->window();
    window->requestActivate();
    QVERIFY(QTest::qWaitForWindowActive(window));
    const auto rows = layoutOf(scene)->rows();
    QQuickItem *button = rows.at(2)->buttonItem();
    button->forceActiveFocus(Qt::TabFocusReason);
    const int made = scene.root()->property("made").toInt();
    scene.root()->setProperty("count", 0);
    QVERIFY(!rows.at(2)->isEnabled());
    scene.root()->setProperty("count", 23);
    draw(scene);
    QCOMPARE(layoutOf(scene)->rows(), rows);
    QCOMPARE(scene.root()->property("made").toInt(), made);
    QCOMPARE(window->activeFocusItem(), button);
    QTest::keyClick(window, Qt::Key_Space);
    click(layoutOf(scene)->headingCheckBoxItem());
    QCOMPARE(numbersOf(scene, "told"), QList<int>({ 7, 5, 6, 8, 9 }));
}

void tst_PaginatedDataTable::changesBeforeOneFrame()
{
    SteppedScene scene(sceneThatTells());
    draw(scene);
    QVERIFY(QMetaObject::invokeMethod(scene.root(), "forget"));
    scene.root()->setProperty("count", 40);
    tableOf(scene)->setProperty("rowsPerPage", 8);
    tableOf(scene)->setProperty("firstRowIndex", 16);
    QCOMPARE(numbersOf(scene, "asked"), QList<int>());
    draw(scene);
    draw(scene);
    QCOMPARE(numbersOf(scene, "asked"), QList<int>({ 16, 17, 18, 19, 20, 21, 22, 23 }));
    QCOMPARE(scene.root()->property("made").toInt(), 8);
    QCOMPARE(namesIn(scene), numbered(16, 8));
    // set by the app: no page was opened
    QCOMPARE(numbersOf(scene, "opened"), QList<int>());
    // refresh() makes them at once, and not once more with the frame
    QVERIFY(QMetaObject::invokeMethod(scene.root(), "forget"));
    scene.root()->setProperty("count", 41);
    QVERIFY(QMetaObject::invokeMethod(tableOf(scene), "refresh"));
    draw(scene);
    QCOMPARE(numbersOf(scene, "asked").size(), 8);
    // two buttons before one frame: each is a page
    stateOf(scene)->toNextPage();
    stateOf(scene)->toNextPage();
    draw(scene);
    QCOMPARE(numbersOf(scene, "opened"), QList<int>({ 24, 32 }));
    QCOMPARE(namesIn(scene), numbered(32, 8));
}

// What the footer says, the header, the rows and the place of what lies below, in every picture
void tst_PaginatedDataTable::allInOnePicture()
{
    SteppedScene scene("Item { id: root; width: 600; height: 900; property int count: 23\n"
                       "property int more: 0\n"
                       "Column { PaginatedDataTable { objectName: \"table\"; width: 600\n"
                       "header: \"Items\"; rowsPerPage: 5; rowCount: root.count\n"
                       "delegate: DataRow { required property int index\n"
                       "    Component.onCompleted:"
                       " if (root.more > root.count) root.count = root.more\n"
                       "    DataCell { text: \"Row \" + index } }\n"
                       "DataColumn { label: \"A\" } }\n"
                       "Rectangle { objectName: \"below\"; width: 10; height: 10 } } }");
    QVERIFY(scene.isValid());
    draw(scene);
    const QQuickItem *below = scene.find<QQuickItem>(QStringLiteral("below"));
    const auto picture = [&scene, below] {
        const QQuickItem *table = tableOf(scene);
        const QQuickItem *footer = footerOf(scene);
        return QStringList({ infoIn(scene), itemOf(table, "titleItem")->property("text").toString(),
                             namesIn(scene).join(u'|'),
                             near(below->y(), table->y() + table->height())
                                     ? QStringLiteral("below") : QStringLiteral("moved later"),
                             QString::number(footer->height()
                                             + footer->mapToItem(table, { 0, 0 }).y()) });
    };
    QStringList pictures;
    const auto look = [&] { pictures.append(picture().join(u'\n')); };
    const auto connection = connect(scene.root()->window(), &QQuickWindow::beforeSynchronizing,
                                    this, look, Qt::DirectConnection);
    const auto check = [&](const QString &info, const QStringList &names) {
        pictures.clear();
        // first the picture that comes without a turn of the event loop
        draw(scene);
        QVERIFY(!pictures.isEmpty());
        frame(scene);
        draw(scene);
        QCOMPARE(picture().at(0), info);
        QCOMPARE(picture().at(2), names.join(u'|'));
        QCOMPARE(picture().at(3), QStringLiteral("below"));
        for (const QString &one : std::as_const(pictures))
            QCOMPARE(one, picture().join(u'\n'));
    };
    // higher, another page and a selection
    tableOf(scene)->setProperty("rowsPerPage", 8);
    tableOf(scene)->setProperty("firstRowIndex", 8);
    tableOf(scene)->setProperty("selectedRowCount", 2);
    check(QStringLiteral("9–16 of 23"), numbered(8, 8));
    QCOMPARE(picture().at(1), QStringLiteral("2 items selected"));
    // lower
    tableOf(scene)->setProperty("rowsPerPage", 3);
    tableOf(scene)->setProperty("showEmptyRows", false);
    scene.root()->setProperty("count", 9);
    check(QStringLiteral("9–9 of 9"), numbered(8, 1));
    // a number that changes again while the rows are made
    scene.root()->setProperty("more", 11);
    tableOf(scene)->setProperty("firstRowIndex", 6);
    tableOf(scene)->setProperty("rowsPerPage", 5);
    check(QStringLiteral("7–11 of 11"), numbered(6, 5));
    disconnect(connection);
}

void tst_PaginatedDataTable::changesWhileNotShown_data()
{
    QTest::addColumn<bool>("inTheWindow");
    QTest::newRow("hidden") << true;
    QTest::newRow("in no window") << false;
}

void tst_PaginatedDataTable::changesWhileNotShown()
{
    QFETCH(bool, inTheWindow);
    SteppedScene scene(sceneThatTells());
    draw(scene);
    QQuickItem *table = tableOf(scene);
    if (inTheWindow)
        table->setVisible(false);
    else
        table->setParentItem(nullptr);
    scene.root()->setProperty("count", 13);
    table->setProperty("firstRowIndex", 10);
    if (inTheWindow)
        table->setVisible(true);
    else
        table->setParentItem(scene.root());
    QStringList inThePicture;
    const auto connection = connect(
            scene.root()->window(), &QQuickWindow::beforeSynchronizing, this,
            [&] {
                if (inThePicture.isEmpty())
                    inThePicture = namesIn(scene);
            },
            Qt::DirectConnection);
    draw(scene);
    disconnect(connection);
    QCOMPARE(inThePicture, numbered(10, 3) + QStringList({ QString(), QString() }));
    QCOMPARE(infoIn(scene), QStringLiteral("11–13 of 13"));
}

void tst_PaginatedDataTable::goesBeforeTheFrame()
{
    SteppedScene scene(sceneThatTells());
    draw(scene);
    const QPointer<QQuickItem> table = tableOf(scene);
    scene.root()->setProperty("count", 7);
    delete table;
    QVERIFY(!table);
    draw(scene);
    QCoreApplication::processEvents();
    draw(scene);
    QCOMPARE(numbersOf(scene, "told"), QList<int>());
}

// A fault of the app: every row that is asked for changes the number of them
void tst_PaginatedDataTable::changesWithoutEnd()
{
    SteppedScene scene("Item { id: root; width: 600; height: 600; property int count: 5\n"
                       "property bool on: false; property int asked: 0\n"
                       "PaginatedDataTable { objectName: \"table\"; width: 600; rowsPerPage: 5\n"
                       "rowCount: root.count\n"
                       "rowAvailable: index => { ++root.asked; if (root.on) ++root.count;"
                       " return true }\n"
                       "delegate: DataRow { required property int index\n"
                       "    DataCell { text: \"Row \" + index } }\n"
                       "DataColumn { label: \"A\" } } }");
    draw(scene);
    scene.root()->setProperty("asked", 0);
    scene.root()->setProperty("on", true);
    scene.root()->setProperty("count", 6);
    scene.grab();
    // twice for a picture, and then the app has its turn
    QCOMPARE(scene.root()->property("asked").toInt(), 10);
    for (int i = 0; i < 3; ++i)
        frame(scene);
    QVERIFY(scene.root()->property("asked").toInt() < 200);
    QCOMPARE(namesIn(scene), numbered(0, 5));
    // and it comes to rest when the app does
    scene.root()->setProperty("on", false);
    frame(scene);
    draw(scene);
    scene.root()->setProperty("asked", 0);
    frame(scene);
    draw(scene);
    QCOMPARE(scene.root()->property("asked").toInt(), 0);
    QCOMPARE(infoIn(scene).section(u' ', 0, 0), QStringLiteral("1–5"));
}

static QObject *openMenu(SteppedScene &scene, const QQuickItem *button)
{
    click(button);
    letTheMenuMove(scene);
    return button->property("menu").value<QObject *>();
}

// The source tells of it too (dropdown.dart:1576)
void tst_PaginatedDataTable::theSameNumberAgain()
{
    SteppedScene scene(::scene("rowsPerPageSelectable: true"));
    draw(scene);
    QSignalSpy chosen(tableOf(scene), SIGNAL(rowsPerPageSelected(int)));
    const QQuickItem *button = itemOf(footerOf(scene), "rowsPerPageButton");
    QObject *menu = openMenu(scene, button);
    QVERIFY(menu);
    QQuickItem *five = nullptr;
    QVERIFY(QMetaObject::invokeMethod(menu, "itemAt", qReturnArg(five), 0));
    QVERIFY(five->property("checked").toBool());
    click(five);
    QCOMPARE(chosen, QList<QVariantList>({ { 5 } }));
    // while the menu fades out
    QVERIFY(five->property("checked").toBool());
    letTheMenuMove(scene);
    QCOMPARE(tableOf(scene)->property("rowsPerPage").toInt(), 5);
}

void tst_PaginatedDataTable::keyThatIsHeld()
{
    SteppedScene scene(::scene("rowsPerPageSelectable: true"));
    draw(scene);
    QQuickWindow *window = scene.root()->window();
    window->requestActivate();
    QVERIFY(QTest::qWaitForWindowActive(window));
    QQuickItem *button = itemOf(footerOf(scene), "rowsPerPageButton");
    button->forceActiveFocus(Qt::TabFocusReason);
    const auto repeat = [&](Qt::Key key) {
        QKeyEvent event(QEvent::KeyPress, key, {}, QStringLiteral("\r"), true);
        QCoreApplication::sendEvent(window, &event);
        letTheMenuMove(scene);
    };
    repeat(Qt::Key_Return);
    repeat(Qt::Key_Enter);
    QVERIFY(!button->property("menu").value<QObject *>());
    QTest::keyClick(window, Qt::Key_Enter);
    letTheMenuMove(scene);
    QVERIFY(button->property("menu").value<QObject *>());
}

void tst_PaginatedDataTable::tabShowsWhatIsOutOfSight()
{
    SteppedScene scene(::scene("width: 200; rowsPerPageSelectable: true;"
                               " showFirstLastButtons: true;"
                               " firstRowIndex: 5"));
    draw(scene);
    QQuickWindow *window = scene.root()->window();
    window->requestActivate();
    QVERIFY(QTest::qWaitForWindowActive(window));
    const QQuickItem *footer = footerOf(scene);
    const auto inSight = [&](const char *name) {
        const QRectF place = placeIn(itemOf(footer, name), footer);
        return place.left() >= -0.01 && place.right() <= footer->width() + 0.01;
    };
    QVERIFY(!inSight("rowsPerPageButton"));
    // a tap or a program does not move it
    itemOf(footer, "rowsPerPageButton")->forceActiveFocus(Qt::OtherFocusReason);
    QVERIFY(!inSight("rowsPerPageButton"));
    itemOf(footer, "lastPageButton")->forceActiveFocus(Qt::TabFocusReason);
    QVERIFY(inSight("lastPageButton"));
    itemOf(footer, "rowsPerPageButton")->forceActiveFocus(Qt::BacktabFocusReason);
    QVERIFY(inSight("rowsPerPageButton"));
    QVERIFY(!inSight("lastPageButton"));
    itemOf(footer, "lastPageButton")->forceActiveFocus(Qt::TabFocusReason);
    QVERIFY(inSight("lastPageButton"));
}

// Header, table, footer
void tst_PaginatedDataTable::orderOfTheTabKey()
{
    SteppedScene scene("Item { width: 600; height: 600\nPaginatedDataTable {"
                       " objectName: \"table\"; width: 600; rowCount: 6; rowsPerPage: 2;"
                       " firstRowIndex: 2; header: \"Items\"; rowsPerPageSelectable: true;"
                       " availableRowsPerPage: [2]\n"
                       "actions: IconButton { objectName: \"add\"; icon.name: \"add\" }\n"
                       "delegate: DataRow { required property int index; selectable: true\n"
                       "    DataCell { text: index } }\n"
                       "DataColumn { label: \"Name\"; sortable: true } } }");
    QVERIFY(scene.isValid());
    draw(scene);
    // rows that came before the others
    tableOf(scene)->setProperty("firstRowIndex", 1);
    draw(scene);
    QQuickWindow *window = scene.root()->window();
    window->requestActivate();
    QVERIFY(QTest::qWaitForWindowActive(window));
    const DataTableLayout *layout = layoutOf(scene);
    const QQuickItem *footer = footerOf(scene);
    const auto rows = layout->rows();
    QCOMPARE(namesIn(scene), QStringList({ QStringLiteral("1"), QStringLiteral("2") }));
    const QList<QQuickItem *> expected {
        scene.find<QQuickItem>(QStringLiteral("add")),
        layout->headingCheckBoxItem(),
        layout->columns().constFirst()->buttonItem(),
        rows.at(0)->buttonItem(),
        rows.at(0)->checkBoxItem(),
        rows.at(1)->buttonItem(),
        rows.at(1)->checkBoxItem(),
        itemOf(footer, "rowsPerPageButton"),
        itemOf(footer, "previousPageButton"),
        itemOf(footer, "nextPageButton"),
    };
    for (qsizetype i = 0; i < expected.size(); ++i) {
        QTest::keyClick(window, Qt::Key_Tab);
        QVERIFY2(window->activeFocusItem() == expected.at(i), QByteArray::number(i));
    }
}

void tst_PaginatedDataTable::rowGoesWhilePressed()
{
    SteppedScene scene("Item { id: root; width: 600; height: 600; property int told: 0\n"
                       "property int there: 6\n"
                       "PaginatedDataTable { objectName: \"table\"; width: 600; rowCount: 6;"
                       " rowsPerPage: 2; rowAvailable: index => index < root.there\n"
                       "delegate: DataRow { required property int index; selectable: true;"
                       " onToggled: ++root.told\n    DataCell { text: \"Row \" + index } }\n"
                       "DataColumn { label: \"Name\" } } }");
    draw(scene);
    QQuickWindow *window = scene.root()->window();
    const QQuickItem *row = layoutOf(scene)->rows().constFirst();
    const QPoint at = row->mapToScene({ row->width() / 2, row->height() / 2 }).toPoint();
    QTest::mousePress(window, Qt::LeftButton, {}, at);
    tableOf(scene)->setProperty("firstRowIndex", 2);
    draw(scene);
    QTest::mouseRelease(window, Qt::LeftButton, {}, at);
    QCOMPARE(scene.root()->property("told").toInt(), 0);
    // one whose data has gone, on the page as it is
    QTest::mousePress(window, Qt::LeftButton, {}, at);
    scene.root()->setProperty("there", 0);
    QVERIFY(QMetaObject::invokeMethod(tableOf(scene), "refresh"));
    QTest::mouseRelease(window, Qt::LeftButton, {}, at);
    QCOMPARE(scene.root()->property("told").toInt(), 0);
    scene.root()->setProperty("there", 6);
    QVERIFY(QMetaObject::invokeMethod(tableOf(scene), "refresh"));
    draw(scene);
    // one that stays keeps its press
    QTest::mousePress(window, Qt::LeftButton, {}, at);
    QVERIFY(QMetaObject::invokeMethod(tableOf(scene), "refresh"));
    draw(scene);
    QTest::mouseRelease(window, Qt::LeftButton, {}, at);
    QCOMPARE(scene.root()->property("told").toInt(), 1);
}

void tst_PaginatedDataTable::rowThatTurnsThePage()
{
    SteppedScene scene("Item { width: 600; height: 600\n"
                       "PaginatedDataTable { id: all; objectName: \"table\"; width: 600;"
                       " rowCount: 6; rowsPerPage: 2\n"
                       "delegate: DataRow { id: row; required property int index; selectable: true;"
                       " onToggled: all.pageTo(row.index + 2)\n"
                       "    DataCell { text: \"Row \" + row.index } }\n"
                       "DataColumn { label: \"Name\" } } }");
    draw(scene);
    click(layoutOf(scene)->rows().constFirst());
    draw(scene);
    QCOMPARE(namesIn(scene), numbered(2, 2));
    QCOMPARE(layoutOf(scene)->headingCheckState(), int(Qt::Unchecked));
    // all rows of the page, of which the first one turns it
    click(layoutOf(scene)->headingCheckBoxItem());
    draw(scene);
    QCOMPARE(namesIn(scene), numbered(4, 2));
    QCOMPARE(layoutOf(scene)->headingCheckState(), int(Qt::Unchecked));
}

void tst_PaginatedDataTable::hoverAfterThePageTurned()
{
    SteppedScene scene("Item { width: 600; height: 600\nPaginatedDataTable {"
                       " objectName: \"table\"; width: 600; rowCount: 6; rowsPerPage: 2\n"
                       "delegate: DataRow { required property int index; selectable: true\n"
                       "    DataCell { text: index } }\nDataColumn { label: \"Name\" } } }");
    draw(scene);
    const DataTableLayout *layout = layoutOf(scene);
    const QQuickItem *row = layout->rows().constFirst();
    const QPoint at = row->mapToScene({ row->width() / 2, row->height() / 2 }).toPoint();
    // from elsewhere: a test before may have left the mouse at this place, where it does not move
    QTest::mouseMove(scene.root()->window(), QPoint(2, 598));
    QTest::mouseMove(scene.root()->window(), at);
    draw(scene);
    QVERIFY(layout->rows().at(0)->isHovered());
    tableOf(scene)->setProperty("firstRowIndex", 2);
    draw(scene);
    QTest::mouseMove(scene.root()->window(), at + QPoint(2, 0));
    draw(scene);
    QVERIFY(layout->rows().at(0)->isHovered());
    QVERIFY(!layout->rows().at(1)->isHovered());
}

// S1: the largest number there is
void tst_PaginatedDataTable::manyRowsInTheData()
{
    SteppedScene scene(::scene("rowCount: 2147483647; firstRowIndex: 2147483645;"
                               " showEmptyRows: false"));
    draw(scene);
    QCOMPARE(namesIn(scene), numbered(2147483645, 2));
    QVERIFY(!stateOf(scene)->hasNextPage());
    QCOMPARE(stateOf(scene)->missingRows(), 3);
    tableOf(scene)->setProperty("rowCountApproximate", true);
    stateOf(scene)->toNextPage();
    QVERIFY(stateOf(scene)->firstRowIndex() > 0);
}

// Item.visible is false in a page that is hidden
void tst_PaginatedDataTable::widthWhileHidden()
{
    SteppedScene scene("Item { width: 900; height: 600\n"
                       "Item { objectName: \"page\"; visible: false; anchors.fill: parent\n"
                       "PaginatedDataTable { objectName: \"table\"; rowCount: 1; rowsPerPage: 1\n"
                       "header: \"A header that is wider than the table and than its footer are\"\n"
                       "delegate: DataRow { DataCell { text: \"1\" } }\n"
                       "DataColumn { label: \"A\" } } } }");
    draw(scene);
    const qreal hidden = tableOf(scene)->width();
    scene.find<QQuickItem>(QStringLiteral("page"))->setVisible(true);
    draw(scene);
    QCOMPARE(tableOf(scene)->width(), hidden);
}

void tst_PaginatedDataTable::refusedNumber()
{
    SteppedScene scene(::scene({}));
    draw(scene);
    QSignalSpy chosen(tableOf(scene), SIGNAL(rowsPerPageSelected(int)));
    QTest::ignoreMessage(QtWarningMsg, QRegularExpression(QStringLiteral("must be above 0")));
    stateOf(scene)->selectRowsPerPage(0);
    QVERIFY(chosen.isEmpty());
    QCOMPARE(tableOf(scene)->property("rowsPerPage").toInt(), 5);
}

// PT:163-168
void tst_PaginatedDataTable::numberThatIsNotOffered()
{
    QTest::ignoreMessage(QtWarningMsg, QRegularExpression(QStringLiteral(
                                               "rowsPerPage 7 is not in availableRowsPerPage")));
    SteppedScene scene("Item { width: 600; height: 600\nPaginatedDataTable {"
                       " objectName: \"table\"; width: 600; rowCount: 40; rowsPerPage: 7;"
                       " availableRowsPerPage: [5, 10]; rowsPerPageSelectable: true\n"
                       "delegate: DataRow { DataCell { text: \"1\" } }\n"
                       "DataColumn { label: \"A\" } } }");
    draw(scene);
    const QQuickItem *button = itemOf(footerOf(scene), "rowsPerPageButton");
    QCOMPARE(button->property("options").toList(), QVariantList({ 5, 7, 10 }));
    QVERIFY(button->isEnabled());
    QCoreApplication::processEvents();
    // both change before anybody is told
    QTest::failOnWarning(QRegularExpression(QStringLiteral("availableRowsPerPage")));
    tableOf(scene)->setProperty("rowsPerPage", 20);
    tableOf(scene)->setProperty("availableRowsPerPage", QVariant::fromValue(QList<int>({ 20 })));
    draw(scene);
    QCoreApplication::processEvents();
    QCOMPARE(button->property("options").toList(), QVariantList() << 20);
}

// A DropdownButton without items (dropdown.dart:1631)
void tst_PaginatedDataTable::nothingToChoose()
{
    QTest::ignoreMessage(QtWarningMsg, QRegularExpression(QStringLiteral(
                                               "rowsPerPage 100 is not in availableRowsPerPage")));
    SteppedScene scene("Item { width: 600; height: 600\nPaginatedDataTable {"
                       " objectName: \"table\"; width: 600; rowCount: 3; rowsPerPage: 100;"
                       " showEmptyRows: false; availableRowsPerPage: [5];"
                       " rowsPerPageSelectable: true\n"
                       "delegate: DataRow { DataCell { text: \"1\" } }\n"
                       "DataColumn { label: \"A\" } } }");
    draw(scene);
    QQuickItem *button = itemOf(footerOf(scene), "rowsPerPageButton");
    QVERIFY(!button->isEnabled());
    // the number is not below the arrow
    const QQuickItem *number = itemOf(button, "valueItem");
    QVERIFY(number->width() > 15);
    QVERIFY(number->x() + number->width() <= itemOf(button, "arrowItem")->x() + 0.51);
    QCOMPARE(itemOf(button, "arrowItem")->property("color").value<QColor>(),
             QColor(0xbd, 0xbd, 0xbd));
    click(button);
    QVERIFY(!button->property("menu").value<QObject *>());
}

// PT:657-658; flutter 3.47.9: widgets/icon.dart:293-297
void tst_PaginatedDataTable::actionsKeepTheirColors()
{
    SteppedScene scene("Item { id: root; width: 700; height: 600\n"
                       "function takeOut() { table.actions = [root.all[1]] }\n"
                       "readonly property color front: root.Theme.colorScheme.onPrimary\n"
                       "readonly property color accent: root.Theme.colorScheme.primary\n"
                       "property list<Item> all: [\n"
                       "Icon { objectName: \"own\"; name: \"add\"; color: \"red\"; opacity: 0.5\n"
                       "    Badge { objectName: \"badge\" } },\n"
                       "IconButton { objectName: \"filled\"; icon.name: \"add\";"
                       " variant: IconButton.Filled },\n"
                       "IconButton { objectName: \"checked\"; icon.name: \"add\"; checkable: true;"
                       " checked: true },\n"
                       "IconButton { objectName: \"disabled\"; icon.name: \"add\";"
                       " enabled: false },\n"
                       "IconButton { objectName: \"moving\"; animatedIcon: AnimatedIcon {"
                       " objectName: \"animated\"; icon: AnimatedIcons.PlayPause; progress: 0;"
                       " opacity: 0.7 } },\n"
                       "Row { IconButton { objectName: \"nested\"; icon.name: \"add\" } } ]\n"
                       "PaginatedDataTable { id: table; objectName: \"table\"; width: 700;"
                       " rowCount: 1; rowsPerPage: 1; header: \"Items\"; actions: root.all\n"
                       "delegate: DataRow { DataCell { text: \"1\" } }\n"
                       "DataColumn { label: \"A\" } } }");
    QVERIFY(scene.isValid());
    draw(scene);
    const auto item = [&scene](const char *name) {
        return scene.find<QQuickItem>(QString::fromLatin1(name));
    };
    const auto color = [](const QQuickItem *of) { return of->property("color").value<QColor>(); };
    for (const char *name : { "own", "filled", "checked", "disabled", "nested" })
        QVERIFY2(near(shownOpacity(item(name)), 0.54, 0.001), name);
    QCOMPARE(color(item("own")), QColor(Qt::red));
    QCOMPARE(color(itemOf(item("filled"), "iconItem")), color(item("filled")));
    QCOMPARE(color(item("filled")), scene.root()->property("front").value<QColor>());
    QCOMPARE(color(item("checked")), scene.root()->property("accent").value<QColor>());
    // 0.38 x 0.54
    QVERIFY(near(color(itemOf(item("disabled"), "iconItem")).alphaF(), 0.38, 0.005));
    // what the app gave, and what is beside the glyph
    QCOMPARE(item("own")->opacity(), 0.5);
    QCOMPARE(item("animated")->opacity(), 0.7);
    QCOMPARE(item("badge")->opacity(), 1.0);
    QCOMPARE(itemOf(item("filled"), "background")->opacity(), 1.0);
    int shapes = 0;
    const auto paths = item("animated")->childItems();
    for (const QQuickItem *path : paths) {
        if (path->inherits("QQuickShape")) {
            ++shapes;
            QVERIFY(near(path->opacity(), 0.54, 0.001));
        }
    }
    QVERIFY(shapes > 0);

    // taken out
    QQuickItem *own = item("own");
    QQuickItem *filled = item("filled");
    QVERIFY(QMetaObject::invokeMethod(scene.root(), "takeOut"));
    draw(scene);
    QVERIFY(!itemOf(tableOf(scene), "headerItem")->isAncestorOf(own));
    QVERIFY(itemOf(tableOf(scene), "headerItem")->isAncestorOf(filled));
    QCOMPARE(shownOpacity(own), 1.0);
    QCOMPARE(own->opacity(), 0.5);
    QVERIFY(near(shownOpacity(filled), 0.54, 0.001));
}

// CONTRIBUTING.md, Controls: a finger does not hover
void tst_PaginatedDataTable::choiceHovers()
{
    static QPointingDevice *touch = QTest::createTouchDevice();
    SteppedScene scene(::scene("rowsPerPageSelectable: true"));
    draw(scene);
    QQuickWindow *window = scene.root()->window();
    const QQuickItem *button = itemOf(footerOf(scene), "rowsPerPageButton");
    const QPoint at = button->mapToScene({ button->width() / 2, 24 }).toPoint();
    const auto hover = [&] { return itemOf(button, "hoverItem")->opacity(); };
    QTest::mouseMove(window, QPoint(2, 598));
    QTest::mouseMove(window, at);
    draw(scene);
    scene.step(60);
    QCOMPARE(hover(), 1.0);
    QTest::mouseMove(window, QPoint(2, 598));
    draw(scene);
    scene.step(60);
    QCOMPARE(hover(), 0.0);
    QTest::touchEvent(window, touch).press(0, at, window);
    frame(scene);
    scene.step(60);
    const qreal touched = hover();
    QTest::touchEvent(window, touch).release(0, QPoint(2, 598), window);
    QCOMPARE(touched, 0.0);
}

void tst_PaginatedDataTable::requiredPropertyWithoutAValue()
{
    QTest::ignoreMessage(QtWarningMsg, QRegularExpression(QStringLiteral(
                                               "Required property name was not initialized")));
    SteppedScene scene("Item { width: 400; height: 400\nPaginatedDataTable {"
                       " objectName: \"table\"; width: 400; rowCount: 1; rowsPerPage: 1\n"
                       "delegate: DataRow { required property string name;"
                       " DataCell { text: \"1\" } }\n"
                       "DataColumn { label: \"A\" } } }");
    draw(scene);
    QCOMPARE(layoutOf(scene)->rows().size(), 1);
}

// One of the old delegate that has the same index is none of the page any more
void tst_PaginatedDataTable::delegateThatChangesMeanwhile()
{
    SteppedScene scene("Item { id: root; width: 400; height: 400; property bool change: false\n"
                       "Component { id: other; DataRow { DataCell { text: \"new\" } } }\n"
                       "PaginatedDataTable { id: all; objectName: \"table\"; width: 400;"
                       " rowCount: 2; rowsPerPage: 2\n"
                       "rowAvailable: index => { if (root.change) { root.change = false;"
                       " all.delegate = other; } return true }\n"
                       "delegate: DataRow { DataCell { text: \"old\" } }\n"
                       "DataColumn { label: \"A\" } } }");
    draw(scene);
    QCOMPARE(namesIn(scene), QStringList({ QStringLiteral("old"), QStringLiteral("old") }));
    scene.root()->setProperty("change", true);
    QVERIFY(QMetaObject::invokeMethod(tableOf(scene), "refresh"));
    draw(scene);
    QCOMPARE(namesIn(scene), QStringList({ QStringLiteral("new"), QStringLiteral("new") }));

    // by a row, when those before it are made already
    SteppedScene made("Item { id: root; width: 400; height: 400; property bool change: false\n"
                      "Component { id: other; DataRow { DataCell { text: \"new\" } } }\n"
                      "PaginatedDataTable { id: all; objectName: \"table\"; width: 400;"
                      " rowCount: 4; rowsPerPage: 2\n"
                      "delegate: DataRow { DataCell { text: \"old\" }\n"
                      "    Component.onCompleted: if (root.change) { root.change = false;"
                      " all.delegate = other } }\n"
                      "DataColumn { label: \"A\" } } }");
    draw(made);
    QCOMPARE(namesIn(made), QStringList({ QStringLiteral("old"), QStringLiteral("old") }));
    made.root()->setProperty("change", true);
    tableOf(made)->setProperty("firstRowIndex", 2);
    draw(made);
    QCOMPARE(namesIn(made), QStringList({ QStringLiteral("new"), QStringLiteral("new") }));
}

// PT:721-726; the offset of a reversed scroll view counts from its end
void tst_PaginatedDataTable::footerKeepsToItsEnd_data()
{
    QTest::addColumn<bool>("mirrored");
    QTest::newRow("plain") << false;
    QTest::newRow("mirrored") << true;
}

void tst_PaginatedDataTable::footerKeepsToItsEnd()
{
    QFETCH(bool, mirrored);
    SteppedScene scene(::scene(QByteArray("width: 200; rowCount: 200; LayoutMirroring.enabled: ")
                               + (mirrored ? "true" : "false")));
    draw(scene);
    QQuickItem *footer = footerOf(scene);
    const auto away = [&] {
        const qreal x = footer->property("contentX").toReal();
        const qreal farthest = footer->property("contentWidth").toReal() - footer->width();
        return mirrored ? x : farthest - x;
    };
    const auto move = [&](qreal to) {
        const qreal farthest = footer->property("contentWidth").toReal() - footer->width();
        footer->setProperty("contentX", mirrored ? to : farthest - to);
    };
    QVERIFY(near(away(), 0));
    // moved away and back, then a longer text
    move(40);
    move(0);
    const qreal narrow = footer->property("contentWidth").toReal();
    tableOf(scene)->setProperty("firstRowIndex", 195);
    draw(scene);
    QVERIFY(footer->property("contentWidth").toReal() > narrow + 5);
    QVERIFY(near(away(), 0));
    // a little further in, and a text that is shorter by more than that
    move(10);
    tableOf(scene)->setProperty("firstRowIndex", 0);
    draw(scene);
    QVERIFY(near(away(), 10));
    // a room in which all of it fits, and back
    tableOf(scene)->setWidth(700);
    draw(scene);
    QVERIFY(near(footer->property("contentX").toReal(), 0));
    tableOf(scene)->setWidth(200);
    draw(scene);
    QVERIFY(near(away(), 0));
}

// What a ScrollBar and an app write
void tst_PaginatedDataTable::tableStaysWhereItWasMoved_data()
{
    footerKeepsToItsEnd_data();
}

void tst_PaginatedDataTable::tableStaysWhereItWasMoved()
{
    QFETCH(bool, mirrored);
    SteppedScene scene("Item { id: root; width: 200; height: 600; property bool mirrored: "
                       + QByteArray(mirrored ? "true" : "false") + "\n"
                       "PaginatedDataTable { objectName: \"table\"; width: 200; rowCount: 9;"
                       " rowsPerPage: 3; LayoutMirroring.enabled: root.mirrored\n"
                       "id: all; Component.onCompleted: all.view.ScrollBar.horizontal = bar\n"
                       "delegate: DataRow { required property int index\n"
                       "    DataCell { text: index < 3 ? \"A\" : \"A text that is far longer\" }"
                       " DataCell { text: index } DataCell { text: index } }\n"
                       "DataColumn { label: \"Name\" } DataColumn { label: \"Count\" }"
                       " DataColumn { label: \"Weight\" } }\n"
                       "ScrollBar { id: bar; objectName: \"bar\" } }");
    QVERIFY(scene.isValid());
    draw(scene);
    const QQuickItem *view = itemOf(tableOf(scene), "view");
    const auto farthest = [&] {
        return view->property("contentWidth").toReal() - view->width();
    };
    const auto fromStart = [&] {
        const qreal x = view->property("contentX").toReal();
        return mirrored ? farthest() - x : x;
    };
    QVERIFY(farthest() > 30);
    QVERIFY(near(fromStart(), 0));
    QObject *bar = scene.root()->findChild<QObject *>(QStringLiteral("bar"));
    QVERIFY(bar);
    const qreal wanted = mirrored ? farthest() - 20 : 20;
    bar->setProperty("position", wanted / view->property("contentWidth").toReal());
    QVERIFY(near(fromStart(), 20, 0.1));
    const qreal before = farthest();
    tableOf(scene)->setProperty("firstRowIndex", 3);
    draw(scene);
    QVERIFY(farthest() > before + 20);
    QVERIFY(near(fromStart(), 20, 0.1));
    tableOf(scene)->setWidth(180);
    draw(scene);
    QVERIFY(near(fromStart(), 20, 0.1));
    // within the bounds: a page that needs less room
    tableOf(scene)->setWidth(260);
    tableOf(scene)->setProperty("firstRowIndex", 0);
    draw(scene);
    QVERIFY(fromStart() <= std::max(0.0, farthest()) + 0.01);
}

// Nothing is written over a movement
void tst_PaginatedDataTable::widthChangesWhileItIsDragged()
{
    static QPointingDevice *touch = QTest::createTouchDevice();
    SteppedScene scene(sceneThatScrolls());
    draw(scene);
    QQuickWindow *window = scene.root()->window();
    const QQuickItem *footer = footerOf(scene);
    const auto contentX = [footer] { return footer->property("contentX").toReal(); };
    QPoint at = footer->mapToScene({ 60, footer->height() / 2 }).toPoint();
    const auto moveBy = [&](int way) {
        at.rx() += way;
        QTest::touchEvent(window, touch).move(0, at, window);
        frame(scene);
        scene.step(16);
    };
    QTest::touchEvent(window, touch).press(0, at, window);
    for (int i = 0; i < 4; ++i)
        moveBy(15);
    QVERIFY(footer->property("moving").toBool());
    const qreal before = contentX();
    tableOf(scene)->setWidth(180);
    draw(scene);
    QCOMPARE(contentX(), before);
    // and it follows the finger as before
    moveBy(10);
    const qreal after = contentX();
    QTest::touchEvent(window, touch).release(0, at, window);
    SKIP_IF_ACTIVATION_LOST(scene);
    QVERIFY(near(after, before - 10, 0.5));
    for (int i = 0; i < 100; ++i)
        scene.step(16);
    QVERIFY(contentX() >= 0);
    // where it came to rest is where it stays
    const auto away = [&] {
        return footer->property("contentWidth").toReal() - footer->width() - contentX();
    };
    const qreal rest = away();
    // narrower: it may have come to rest at its start, and a wider room would take from that
    tableOf(scene)->setWidth(170);
    draw(scene);
    QVERIFY2(near(away(), rest),
             qPrintable(QStringLiteral("%1 and before %2").arg(away()).arg(rest)));
}

// A TextField is no Control
void tst_PaginatedDataTable::tabShowsATextField()
{
    SteppedScene scene("Item { width: 200; height: 600\nPaginatedDataTable {"
                       " objectName: \"table\"; width: 200; rowCount: 1; rowsPerPage: 1\n"
                       "delegate: DataRow { DataCell { text: \"A text that is long enough\" }\n"
                       "    DataCell { content: TextField { objectName: \"field\";"
                       " implicitWidth: 100 } } }\n"
                       "DataColumn { label: \"A\" } DataColumn { label: \"B\" } } }");
    QVERIFY(scene.isValid());
    draw(scene);
    QQuickWindow *window = scene.root()->window();
    window->requestActivate();
    QVERIFY(QTest::qWaitForWindowActive(window));
    QQuickItem *field = scene.find<QQuickItem>(QStringLiteral("field"));
    const QQuickItem *view = itemOf(tableOf(scene), "view");
    QVERIFY(placeIn(field, view).right() > view->width());
    field->forceActiveFocus(Qt::MouseFocusReason);
    QVERIFY(placeIn(field, view).right() > view->width());
    // one that has the focus is not given it again
    field->setFocus(false);
    field->forceActiveFocus(Qt::TabFocusReason);
    QCOMPARE(window->activeFocusItem(), field);
    QCOMPARE(field->property("focusReason").toInt(), int(Qt::TabFocusReason));
    QVERIFY(placeIn(field, view).right() <= view->width() + 0.01);
}

static int checkBoxesTold(QAccessibleInterface *of)
{
    int found = 0;
    for (int i = 0; i < of->childCount(); ++i) {
        QAccessibleInterface *child = of->child(i);
        found += (child->role() == QAccessible::CheckBox) + checkBoxesTold(child);
    }
    return found;
}

void tst_PaginatedDataTable::emptyRowsTellNoCheckBox()
{
    QAccessible::setActive(true);
    SteppedScene scene("Item { width: 400; height: 600\nPaginatedDataTable {"
                       " objectName: \"table\"; width: 400; rowCount: 2; rowsPerPage: 5\n"
                       "delegate: DataRow { required property int index; selectable: true\n"
                       "    DataCell { text: index } }\n"
                       "DataColumn { label: \"A\" } } }");
    draw(scene);
    QCOMPARE(layoutOf(scene)->rows().size(), 5);
    // the one of the heading and those of the two rows
    QCOMPARE(checkBoxesTold(QAccessible::queryAccessibleInterface(layoutOf(scene))), 3);
}

void tst_PaginatedDataTable::rowCountChangesOnALatePage()
{
    SteppedScene scene(::scene("firstRowIndex: 20"));
    draw(scene);
    QCOMPARE(infoIn(scene), QStringLiteral("21–23 of 23"));
    const auto set = [&scene](int count) {
        tableOf(scene)->setProperty("rowCount", count);
        draw(scene);
    };
    // the page stays, as in the source, where _firstRowIndex is not touched (PT:446-451)
    set(24);
    QCOMPARE(namesIn(scene).first(4), numbered(20, 4));
    set(12);
    QCOMPARE(namesIn(scene), QStringList(5, QString()));
    QCOMPARE(infoIn(scene), QStringLiteral("21–12 of 12"));
    QVERIFY(!stateOf(scene)->hasNextPage());
    press(scene, "previousPageButton");
    QCOMPARE(tableOf(scene)->property("firstRowIndex").toInt(), 15);
    set(0);
    QCOMPARE(namesIn(scene), QStringList(5, QString()));
    QVERIFY(stateOf(scene)->hasPreviousPage());
}

// _getProgressIndicatorRowFor() makes a row that cannot be selected (PT:472-486)
void tst_PaginatedDataTable::waitingRowWithCheckBoxes()
{
    SteppedScene scene("Item { width: 400; height: 600\nPaginatedDataTable {"
                       " objectName: \"table\"; width: 400; rowCount: 2; rowsPerPage: 2;"
                       " rowAvailable: index => index < 1\n"
                       "delegate: DataRow { required property int index; selectable: true\n"
                       "    DataCell { text: index } }\n"
                       "DataColumn { label: \"A\" } } }");
    draw(scene);
    const auto rows = layoutOf(scene)->rows();
    QCOMPARE(rows.size(), 2);
    QVERIFY(rows.at(1)->checkBoxItem());
    QVERIFY(!rows.at(1)->checkBoxItem()->isEnabled());
    click(rows.at(1)->checkBoxItem());
    QCOMPARE(layoutOf(scene)->headingCheckState(), int(Qt::Unchecked));
    // the heading is that of the rows that can be selected
    click(layoutOf(scene)->headingCheckBoxItem());
    QCOMPARE(layoutOf(scene)->headingCheckState(), int(Qt::Checked));
}

void tst_PaginatedDataTable::uprightWheelGoesOn()
{
    SteppedScene scene("Item { width: 200; height: 300\n"
                       "Flickable { objectName: \"page\"; anchors.fill: parent;"
                       " contentHeight: 900\n"
                       "PaginatedDataTable { objectName: \"table\"; width: 200; rowCount: 3;"
                       " rowsPerPage: 3\n"
                       "delegate: DataRow { DataCell { text: \"A text that is long enough\" }"
                       " DataCell { text: \"B\" } }\n"
                       "DataColumn { label: \"A\" } DataColumn { label: \"B\" } } } }");
    draw(scene);
    const QQuickItem *page = scene.find<QQuickItem>(QStringLiteral("page"));
    QVERIFY(itemOf(tableOf(scene), "view")->property("interactive").toBool());
    for (int i = 0; i < 3; ++i) {
        QTest::wheelEvent(scene.root()->window(), QPointF(100, 100), QPoint(0, -120));
        frame(scene);
        scene.step(50);
    }
    QVERIFY(page->property("contentY").toReal() > 0);
    QCOMPARE(itemOf(tableOf(scene), "view")->property("contentX").toReal(), 0.0);
}

void tst_PaginatedDataTable::headerContentIsExchanged()
{
    SteppedScene scene("Item { id: root; width: 600; height: 600\n"
                       "property Item one: Item { objectName: \"one\"; width: 33; y: 7;"
                       " implicitHeight: 20 }\n"
                       "property Item two: Item { objectName: \"two\"; implicitHeight: 30 }\n"
                       "PaginatedDataTable { objectName: \"table\"; width: 600; rowCount: 1;"
                       " rowsPerPage: 1; headerContent: root.one\n"
                       "delegate: DataRow { DataCell { text: \"1\" } }\n"
                       "DataColumn { label: \"A\" } } }");
    draw(scene);
    const QQuickItem *header = itemOf(tableOf(scene), "headerItem");
    QQuickItem *one = scene.root()->property("one").value<QQuickItem *>();
    QQuickItem *two = scene.root()->property("two").value<QQuickItem *>();
    QCOMPARE(placeIn(one, header), QRectF(24, 22, 554, 20));
    tableOf(scene)->setProperty("headerContent", QVariant::fromValue(two));
    draw(scene);
    QCOMPARE(placeIn(two, header), QRectF(24, 17, 554, 30));
    // the first one has its own place again
    QCOMPARE(one->width(), 33.0);
    QCOMPARE(one->y(), 7.0);
    QVERIFY(!one->parentItem() || !header->isAncestorOf(one));
}

// Another scale or font at run time: the widths are those of the font that is drawn, and of a table
// that was made with it
void tst_PaginatedDataTable::widthFollowsTheFont_data()
{
    QTest::addColumn<QByteArray>("property");
    QTest::addColumn<QVariantList>("values");
    QTest::newRow("scale") << QByteArray("factor") << QVariantList({ 1.0, 2.0, 1.0, 0.8, 1.5 });
    QTest::newRow("family") << QByteArray("family")
                            << QVariantList({ QStringLiteral("Roboto"),
                                              QStringLiteral("Courier New"),
                                              QStringLiteral("Roboto") });
}

void tst_PaginatedDataTable::widthFollowsTheFont()
{
    QFETCH(QByteArray, property);
    QFETCH(QVariantList, values);
    const auto sceneOf = [&property](const QVariant &value) {
        const QByteArray given = "property real factor: "
                + (property == "factor" ? value.toByteArray() : QByteArray("1"))
                + "; property string family: \""
                + (property == "family" ? value.toByteArray() : QByteArray("Roboto")) + "\"\n";
        return ::scene("header: \"Items\"; rowsPerPageSelectable: true",
                       given + "Theme.textScale: root.factor; Theme.fontFamily: root.family");
    };
    const auto widths = [](const SteppedScene &scene) {
        const QQuickItem *footer = footerOf(scene);
        const QQuickItem *header = itemOf(tableOf(scene), "headerItem");
        return QList<qreal>({ itemOf(footer, "rowsPerPageButton")->implicitWidth(),
                              footer->property("contentWanted").toReal(),
                              header->implicitWidth(), layoutOf(scene)->implicitWidth() });
    };
    SteppedScene scene(sceneOf(values.constFirst()));
    QVERIFY(scene.isValid());
    draw(scene);
    const QQuickItem *button = itemOf(footerOf(scene), "rowsPerPageButton");
    qreal last = 0;
    for (const QVariant &value : std::as_const(values)) {
        scene.root()->setProperty(property.constData(), value);
        draw(scene);
        const QFontMetricsF metrics(
                itemOf(button, "valueItem")->property("font").value<QFont>());
        const qreal wanted = metrics.horizontalAdvance(QStringLiteral("10")) + 24;
        if (std::abs(wanted - last) < 0.2)
            QSKIP("The two fonts have the same width here.");
        last = wanted;
        QVERIFY2(near(button->implicitWidth(), wanted), qPrintable(value.toString()));
        SteppedScene fresh(sceneOf(value));
        draw(fresh);
        const QList<qreal> now = widths(scene);
        const QList<qreal> made = widths(fresh);
        for (qsizetype i = 0; i < now.size(); ++i)
            QVERIFY2(near(now.at(i), made.at(i)), qPrintable(value.toString()));
    }
}

// Among the children of a table it is asked for its type each time the columns are looked through
class CountingItem : public QQuickItem
{
public:
    using QQuickItem::QQuickItem;
    const QMetaObject *metaObject() const override
    {
        ++asked;
        return QQuickItem::metaObject();
    }
    mutable int asked = 0;
};

// A row that comes or goes is no column: a page of many rows does not look for them at each one
void tst_PaginatedDataTable::columnsAreLookedThroughOnce()
{
    const auto askedWith = [](int rows) {
        SteppedScene scene("Item { width: 600; height: 800\nPaginatedDataTable {"
                           " objectName: \"table\"; width: 600; rowCount: 300; rowsPerPage: "
                           + QByteArray::number(rows)
                           + "\ndelegate: DataRow { DataCell { text: \"a\" } }\n"
                             "DataColumn { label: \"A\" } } }");
        draw(scene);
        auto *counter = new CountingItem(layoutOf(scene));
        draw(scene);
        counter->asked = 0;
        tableOf(scene)->setProperty("firstRowIndex", rows);
        draw(scene);
        return counter->asked;
    };
    const int few = askedWith(10);
    const int many = askedWith(100);
    QVERIFY(few > 0);
    // the layout asks too, as often for a long page as for a short one
    QVERIFY2(many < few + 50,
             qPrintable(QStringLiteral("%1 for 10 rows, %2 for 100").arg(few).arg(many)));
}

// The indicators are those of the columns there are, whenever one comes or goes
void tst_PaginatedDataTable::columnsThatComeWhileRowsAreMade()
{
    SteppedScene scene("Item { id: root; width: 600; height: 600\n"
                       "property int more: 0; property int first: -1; property int second: -1\n"
                       "function made() {\n"
                       "    if (root.first >= 0) { root.more = root.first; root.first = -1 }\n"
                       "    else if (root.second >= 0) {"
                       " root.more = root.second; root.second = -1 } }\n"
                       "PaginatedDataTable { objectName: \"table\"; width: 600; rowCount: 8;"
                       " rowsPerPage: 4; rowAvailable: index => index % 4 !== 2\n"
                       "delegate: DataRow { Component.onCompleted: root.made()\n"
                       "    DataCell { text: \"a\" } }\n"
                       "DataColumn { label: \"A\" }\n"
                       "Repeater { model: root.more; DataColumn { label: \"B\" } } } }");
    QVERIFY(scene.isValid());
    draw(scene);
    const auto check = [&scene](int columns) {
        QCOMPARE(layoutOf(scene)->columns().size(), columns);
        QCOMPARE(stateOf(scene)->indicators().size(), columns);
        // the row that waits
        QCOMPARE(layoutOf(scene)->rows().size(), 4);
        QCOMPARE(layoutOf(scene)->rows().at(2)->cells().size(), columns);
    };
    const auto turn = [&scene](int page, int first, int second) {
        scene.root()->setProperty("first", first);
        scene.root()->setProperty("second", second);
        tableOf(scene)->setProperty("firstRowIndex", page);
        draw(scene);
        // both were asked for
        QCOMPARE(scene.root()->property("first").toInt(), -1);
        QCOMPARE(scene.root()->property("second").toInt(), -1);
    };
    check(1);
    // between two pages, at once
    scene.root()->setProperty("more", 2);
    check(3);
    scene.root()->setProperty("more", 0);
    check(1);
    // one comes with a row, before the one that waits is made
    turn(4, 2, -1);
    check(3);
    // it goes with a row
    turn(0, 0, -1);
    check(1);
    // it comes with one row and goes with the next
    turn(4, 1, 0);
    check(1);
    turn(0, 0, 2);
    check(3);
    // and at once again
    scene.root()->setProperty("more", 1);
    check(2);
}

// Its height is told while the rows are still being placed
void tst_PaginatedDataTable::columnThatComesWithTheLayout()
{
    SteppedScene scene("Item { width: 600; height: 800\nPaginatedDataTable { id: all;"
                       " objectName: \"table\"; width: 600; rowCount: 20; rowsPerPage: 2\n"
                       "delegate: DataRow { DataCell { text: \"a\" } }\n"
                       "DataColumn { label: \"A\" }\n"
                       "Repeater { model: all.tableItem.height > 300 ? 1 : 0;"
                       " DataColumn { label: \"B\" } } } }");
    QVERIFY(scene.isValid());
    draw(scene);
    QCOMPARE(stateOf(scene)->indicators().size(), 1);
    tableOf(scene)->setProperty("rowsPerPage", 8);
    draw(scene);
    QCOMPARE(layoutOf(scene)->columns().size(), 2);
    QCOMPARE(stateOf(scene)->indicators().size(), 2);
    tableOf(scene)->setProperty("rowsPerPage", 2);
    draw(scene);
    QCOMPARE(layoutOf(scene)->columns().size(), 1);
    QCOMPARE(stateOf(scene)->indicators().size(), 1);
}

// What an app may do in every signal and in every function it gives: take the table away. A
// Loader ends the functions of its item at once and deletes it later, destroy() only deletes it
// later.
void tst_PaginatedDataTable::goesWithASignal_data()
{
    struct Signal
    {
        const char *name;
        // what stands in the table, or for a DataTable all of it
        QByteArray qml;
        const char *target;
        const char *act;
    };
    static constexpr char next[] = "table.footerItem.nextPageButton";
    static constexpr char choice[] = "table.footerItem.rowsPerPageButton";
    // a table with one column and two rows, of which the first is the part
    const auto plain = [](const QByteArray &row, const QByteArray &table = {}) {
        return "DataTable { width: 400\n" + table
                + "\nDataColumn { label: \"A\" }\n"
                  "DataRow { id: row; selectable: true; Component.onCompleted: root.part = row\n"
                + row
                + "\n    DataCell { text: \"a\" } }\n"
                  "DataRow { selectable: true; DataCell { text: \"b\" } } }";
    };
    const auto cell = [](const QByteArray &handlers) {
        return "DataTable { width: 400\nDataColumn { label: \"A\" }\nDataRow { DataCell {"
               " id: cell; text: \"a\"; Component.onCompleted: root.part = cell\n"
                + handlers + " } } }";
    };
    const Signal all[] = {
        { "pageChanged", "onPageChanged: root.go()", next, "click" },
        { "firstRowIndexChanged", "onFirstRowIndexChanged: root.go()", next, "click" },
        { "rowsPerPageSelected, its menu is open", "onRowsPerPageSelected: root.go()", choice,
          "choose" },
        { "rowsPerPageChanged, its menu is open", "onRowsPerPageChanged: root.go()", choice,
          "choose" },
        { "selectAll of the pages", "onSelectAll: root.go()",
          "table.tableItem.headingCheckBoxItem", "click" },
        { "an action of the header", "actions: IconButton { id: act; icon.name: \"add\"\n"
          "onClicked: root.go(); Component.onCompleted: root.part = act }", "root.part", "click" },
        { "rowAvailable, another page",
          "rowAvailable: index => { if (root.armed) root.go(); return true }", next, "click" },
        { "rowAvailable, refresh()",
          "rowAvailable: index => { if (root.armed) root.go(); return true }", next, "refresh" },
        { "a row is made", "delegate: DataRow { required property int index; selectable: true\n"
          "    Component.onCompleted: { if (root.armed) root.go() }\n"
          "    DataCell { text: \"a\" } }", next, "click" },
        { "toggled in a page",
          "delegate: DataRow { id: made; required property int index; selectable: true\n"
          "    Component.onCompleted: root.part = made; onToggled: root.go()\n"
          "    DataCell { text: \"a\" } }", "root.part", "click" },
        { "selectAll", plain({}, "onSelectAll: root.go()"), "table.headingCheckBoxItem", "click" },
        { "toggled, by the heading", plain("onToggled: root.go()"), "table.headingCheckBoxItem",
          "click" },
        { "toggled, by the row", plain("onToggled: root.go()"), "root.part", "click" },
        { "toggled, by the check box", plain("onToggled: root.go()"), "root.part.checkBoxItem",
          "click" },
        { "toggled, by the keyboard", plain("onToggled: root.go()"), "root.part", "key" },
        { "selectedChanged", plain("onSelectedChanged: root.go()"), "root.part", "click" },
        { "hoveredChanged of a row", plain("onHoveredChanged: root.go()"), "root.part", "hover" },
        { "longPressed of a row", plain("onLongPressed: root.go()"), "root.part", "hold" },
        { "sort", "DataTable { width: 400\n"
          "DataColumn { id: column; label: \"A\"; sortable: true; onSort: root.go()\n"
          "    Component.onCompleted: root.part = column }\n"
          "DataRow { DataCell { text: \"a\" } } }", "root.part", "click" },
        { "tapped", cell("onTapped: root.go()"), "root.part", "click" },
        { "tapped, by the keyboard", cell("onTapped: root.go()"), "root.part", "key" },
        { "pressed", cell("onPressed: root.go()"), "root.part", "click" },
        { "pressed, held", cell("onPressed: root.go(); onLongPressed: {}"), "root.part", "hold" },
        { "longPressed", cell("onLongPressed: root.go()"), "root.part", "hold" },
        { "canceled by a long press", cell("onCanceled: root.go(); onLongPressed: {}"),
          "root.part", "hold" },
        { "canceled, the finger leaves", cell("onCanceled: root.go()"), "root.part", "leave" },
        { "doubleTapped", cell("onDoubleTapped: root.go()"), "root.part", "double" },
        { "tapped, no second one came", cell("onTapped: root.go(); onDoubleTapped: {}"),
          "root.part", "click" },
        { "canceled, the second press leaves",
          cell("onCanceled: root.go(); onTapped: {} onDoubleTapped: {}"), "root.part",
          "second leaves" },
        { "tapped, the second press leaves", cell("onTapped: root.go(); onDoubleTapped: {}"),
          "root.part", "second leaves" },
        { "canceled, the second press is held",
          cell("onCanceled: root.go(); onTapped: {} onDoubleTapped: {} onLongPressed: {}"),
          "root.part", "second is held" },
        { "tapped, the second press is held",
          cell("onTapped: root.go(); onDoubleTapped: {} onLongPressed: {}"), "root.part",
          "second is held" },
    };
    QTest::addColumn<QByteArray>("qml");
    QTest::addColumn<QByteArray>("target");
    QTest::addColumn<QByteArray>("act");
    QTest::addColumn<QByteArray>("way");
    QTest::addColumn<QByteArray>("platform");
    for (const Signal &signal : all) {
        QByteArray qml = signal.qml;
        if (!qml.startsWith("DataTable")) {
            qml = "PaginatedDataTable { width: 600; rowCount: 40; rowsPerPage: 5\n"
                  "availableRowsPerPage: [5, 10]; rowsPerPageSelectable: true\n"
                  "DataColumn { label: \"A\" }\n" + qml
                    + (qml.contains("delegate:")
                               ? "\n}"
                               : "\ndelegate: DataRow { required property int index\n"
                                 "selectable: true; DataCell { text: \"a\" } } }");
        }
        for (const char *way : { "Loader", "destroy" }) {
            for (const char *platform : { "MacOS", "Android" })
                QTest::addRow("%s, %s, %s", signal.name, way, platform)
                        << qml << QByteArray(signal.target) << QByteArray(signal.act)
                        << QByteArray(way) << QByteArray(platform);
        }
    }
}

void tst_PaginatedDataTable::goesWithASignal()
{
    QFETCH(QByteArray, qml);
    QFETCH(QByteArray, target);
    QFETCH(QByteArray, act);
    QFETCH(QByteArray, way);
    QFETCH(QByteArray, platform);
    SteppedScene scene("Item { id: root; width: 600; height: 800; Theme.platform: Theme."
                       + platform
                       + "\nproperty Item table: null; property Item part: null\n"
                         "property bool armed: false; property int told: 0\n"
                         "readonly property bool loads: \"" + way + "\" === \"Loader\"\n"
                         "function targetOf(table) { return " + target + " }\n"
                         "function go() {\n"
                         "    if (!root.armed) return\n"
                         "    root.told += 1\n"
                         "    if (root.told > 1) return\n"
                         "    if (root.loads) loader.sourceComponent = other\n"
                         "    else root.table.destroy() }\n"
                         "Component { id: other; Item {} }\n"
                         "Component { id: form\n" + qml + " }\n"
                         "Loader { id: loader }\n"
                         "Component.onCompleted: {\n"
                         "    if (root.loads) loader.sourceComponent = form\n"
                         "    root.table = root.loads ? loader.item : form.createObject(root) } }");
    QVERIFY(scene.isValid());
    draw(scene);
    QQuickWindow *window = scene.root()->window();
    const QPointer<QQuickItem> table = scene.root()->property("table").value<QQuickItem *>();
    QVERIFY(table);
    QVariant found;
    QVERIFY(QMetaObject::invokeMethod(scene.root(), "targetOf", qReturnArg(found),
                                      QVariant::fromValue(table.get())));
    const auto *item = found.value<QQuickItem *>();
    QVERIFY(item);
    const QPoint at = item->mapToScene({ item->width() / 2, item->height() / 2 }).toPoint();
    const QPoint outside(590, 790);
    if (act == "key") {
        window->requestActivate();
        QVERIFY(QTest::qWaitForWindowActive(window));
        itemOf(item, "buttonItem")->forceActiveFocus(Qt::TabFocusReason);
    }
    QTest::mouseMove(window, outside);
    // Not before: Qt warns of the machine's fonts with the first text
    QTest::failOnWarning(QRegularExpression(QStringLiteral(".*")));

    const auto told = [&scene] { return scene.root()->property("told").toInt(); };
    if (act == "choose") {
        QTest::mouseClick(window, Qt::LeftButton, {}, at);
        letTheMenuMove(scene);
        auto *menu = item->property("menu").value<QObject *>();
        QVERIFY(menu && menu->property("opened").toBool());
        QQuickItem *ten = nullptr;
        QVERIFY(QMetaObject::invokeMethod(menu, "itemAt", qReturnArg(ten), 1));
        QVERIFY(ten);
        scene.root()->setProperty("armed", true);
        click(ten);
        QCOMPARE(told(), 1);
    }
    scene.root()->setProperty("armed", true);
    if (act == "click" || act == "double" || act.startsWith("second"))
        QTest::mouseClick(window, Qt::LeftButton, {}, at);
    if (act == "hover")
        QTest::mouseMove(window, at);
    if (act == "key")
        QTest::keyClick(window, Qt::Key_Return);
    if (act == "refresh")
        QVERIFY(QMetaObject::invokeMethod(table, "refresh"));
    if (act == "double") {
        scene.step(50);
        QTest::mouseClick(window, Qt::LeftButton, {}, at);
    }
    if (act.startsWith("second"))
        scene.step(50);
    if (act == "hold" || act == "leave" || act.startsWith("second"))
        QTest::mousePress(window, Qt::LeftButton, {}, at);
    if (act.endsWith("leave") || act.endsWith("leaves")) {
        QTest::mouseMove(window, outside);
        QTest::mouseRelease(window, Qt::LeftButton, {}, outside);
    }
    if (act.endsWith("hold") || act.endsWith("held")) {
        scene.step(510);
        QTest::mouseRelease(window, Qt::LeftButton, {}, at);
    }
    // the rows of a page are made with the frame, and a tap waits 300 ms for a second one
    draw(scene);
    if (told() == 0)
        scene.step(310);
    QVERIFY(told() > 0);
    // first the clocks alone, then with what Qt deletes later
    for (const int step : { 8, 8, 16, 1000 })
        scene.step(step);
    scene.grab();
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    scene.step(200);
    QTRY_VERIFY(!table);
    draw(scene);
}

void tst_PaginatedDataTable::told()
{
    QAccessible::setActive(true);
    SteppedScene scene(::scene("rowsPerPageSelectable: true; showFirstLastButtons: true;"
                               " firstRowIndex: 20"));
    draw(scene);
    const auto name = [](QQuickItem *item) {
        return QAccessible::queryAccessibleInterface(item)->text(QAccessible::Name);
    };
    const QQuickItem *footer = footerOf(scene);
    QCOMPARE(name(itemOf(footer, "firstPageButton")), QStringLiteral("First page"));
    QCOMPARE(name(itemOf(footer, "previousPageButton")), QStringLiteral("Previous page"));
    QCOMPARE(name(itemOf(footer, "nextPageButton")), QStringLiteral("Next page"));
    QCOMPARE(name(itemOf(footer, "lastPageButton")), QStringLiteral("Last page"));
    const QAccessibleInterface *choice =
            QAccessible::queryAccessibleInterface(itemOf(footer, "rowsPerPageButton"));
    QCOMPARE(choice->role(), QAccessible::ButtonMenu);
    QCOMPARE(choice->text(QAccessible::Name), QStringLiteral("5"));
    QCOMPARE(choice->text(QAccessible::Description), QStringLiteral("Rows per page:"));
    // three rows with data; the empty ones are not told
    QAccessibleInterface *table = QAccessible::queryAccessibleInterface(layoutOf(scene));
    QCOMPARE(table->role(), QAccessible::Table);
    int rows = 0;
    for (int i = 0; i < table->childCount(); ++i)
        rows += table->child(i)->role() == QAccessible::Row;
    QCOMPARE(rows, 3);
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_PaginatedDataTable>(argc, argv);
}

#include "tst_paginateddatatable.moc"
