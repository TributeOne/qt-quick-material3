// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library, see datatablepages.h.
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#include "datatablepages.h"

#include "datacolumnframe.h"

#include <QtCore/QMetaProperty>
#include <QtQml/QQmlContext>
#include <QtQml/QQmlEngine>
#include <QtQml/QQmlError>
#include <QtQml/QQmlInfo>

#include <algorithm>
#include <limits>
#include <utility>

namespace Material3 {

DataTablePages::DataTablePages(QQuickItem *parent) : QQuickItem(parent) { }

void DataTablePages::setTable(DataTableLayout *table)
{
    if (m_table == table)
        return;
    if (m_table)
        disconnect(m_table, nullptr, this, nullptr);
    for (const Row &row : std::as_const(m_rows))
        dropRow(row);
    m_rows.clear();
    m_table = table;
    if (table) {
        connect(table, &QQuickItem::childrenChanged, this, &DataTablePages::columnsChanged);
        updateIndicators();
    }
    updateRows();
    emit tableChanged();
}

void DataTablePages::setDelegate(QQmlComponent *delegate)
{
    if (m_delegate == delegate)
        return;
    m_delegate = delegate;
    updateRowsLater();
    emit delegateChanged();
}

void DataTablePages::setRowCount(int count)
{
    if (m_rowCount == count)
        return;
    m_rowCount = count;
    changed();
    emit rowCountChanged();
}

void DataTablePages::setRowCountApproximate(bool approximate)
{
    if (m_approximate == approximate)
        return;
    m_approximate = approximate;
    changed();
    emit rowCountApproximateChanged();
}

void DataTablePages::setRowAvailable(const QJSValue &available)
{
    m_available = available;
    updateRowsLater();
    emit rowAvailableChanged();
}

void DataTablePages::setRowsPerPage(int rows)
{
    if (rows < 1) {
        qmlWarning(this) << "rowsPerPage must be above 0"; // paginated_data_table.dart:161
        return;
    }
    if (m_rowsPerPage == rows)
        return;
    // the first row stays the first one, as in the source (didUpdateWidget(),
    // paginated_data_table.dart:408-415)
    m_rowsPerPage = rows;
    changed();
    emit rowsPerPageChanged();
}

void DataTablePages::setFirstRowIndex(int index)
{
    index = std::max(0, index);
    if (m_first == index)
        return;
    m_first = index;
    changed();
    emit firstRowIndexChanged();
}

void DataTablePages::setShowEmptyRows(bool show)
{
    if (m_showEmptyRows == show)
        return;
    m_showEmptyRows = show;
    changed();
    emit showEmptyRowsChanged();
}

// paginated_data_table.dart:704-712
int DataTablePages::missingRows() const
{
    return m_showEmptyRows ? 0
                           : int(std::clamp<qint64>(qint64(m_rowsPerPage) - m_rowCount + m_first, 0,
                                                    m_rowsPerPage));
}

// paginated_data_table.dart:454-463
void DataTablePages::pageTo(int rowIndex)
{
    const int first = std::max(0, rowIndex) / m_rowsPerPage * m_rowsPerPage;
    if (first == m_first)
        return;
    setFirstRowIndex(first);
    emit pageChanged(first);
}

void DataTablePages::toFirstPage()
{
    pageTo(0);
}

void DataTablePages::toPreviousPage()
{
    pageTo(std::max(m_first - m_rowsPerPage, 0));
}

void DataTablePages::toNextPage()
{
    pageTo(int(std::min<qint64>(qint64(m_first) + m_rowsPerPage, std::numeric_limits<int>::max())));
}

void DataTablePages::toLastPage()
{
    pageTo(std::max(m_rowCount - 1, 0));
}

void DataTablePages::selectRowsPerPage(int rows)
{
    setRowsPerPage(rows);
    // one that is refused is not told
    if (m_rowsPerPage == rows)
        emit rowsPerPageSelected(rows);
}

void DataTablePages::componentComplete()
{
    QQuickItem::componentComplete();
    m_complete = true;
    updateIndicators();
    updateRows();
}

void DataTablePages::changed()
{
    updateRowsLater();
    emit placeChanged();
}

void DataTablePages::updateRowsLater()
{
    if (m_updating) {
        m_again = true;
        return;
    }
    if (!m_complete)
        return;
    m_due = true;
    holdRows();
    polish();
}

// A row that is still there but not on the page any more takes no input until the frame: its index
// may lie outside of the data. One that comes back before that has kept its state and the focus.
void DataTablePages::holdRows()
{
    for (Row &row : m_rows) {
        if (row.kind != Data || !row.item || row.held)
            continue;
        const bool stays = row.index >= m_first && row.index < qint64(m_first) + m_rowsPerPage
                && (row.index < m_rowCount || m_approximate);
        if (stays || !row.item->isEnabled())
            continue;
        row.held = true;
        row.item->setEnabled(false);
        // for the check box in the heading
        row.item->setPlaced(false);
    }
}

void DataTablePages::updatePolish()
{
    if (!m_due)
        return;
    if (m_refreshes)
        refresh();
    else
        updateRows();
}

// A function of the app that was asked for a row, or a row that was made, has changed something:
// once more in the same frame. Where that changes something again it goes on with the next turn of
// the event loop, so that one that never comes to an end leaves the app its events and its frames.
void DataTablePages::repeat()
{
    m_due = true;
    m_refreshes = true;
    holdRows();
    if (!m_repeated)
        polish();
    else
        QMetaObject::invokeMethod(this, &QQuickItem::polish, Qt::QueuedConnection);
    m_repeated = !m_repeated;
}

bool DataTablePages::isAvailable(int index)
{
    if (!m_available.isCallable())
        return true;
    const QJSValue answer = m_available.call({ QJSValue(index) });
    if (answer.isError()) {
        qmlWarning(this) << "rowAvailable: " << answer.toString();
        return false;
    }
    return answer.toBool();
}

// _getRows(), paginated_data_table.dart:488-511
QList<DataTablePages::Row> DataTablePages::wantedRows()
{
    QList<Row> wanted;
    bool waits = false;
    // the numbers of the rows end where int does
    const qint64 end = std::min<qint64>(qint64(m_first) + m_rowsPerPage,
                                        std::numeric_limits<int>::max());
    for (int index = m_first; index < end; ++index) {
        if (index < m_rowCount || m_approximate) {
            if (isAvailable(index)) {
                wanted.append({ index, Data, nullptr, nullptr, false });
                continue;
            }
            // one row says it for all that are not there yet
            if (!waits) {
                waits = true;
                wanted.append({ index, Waiting, nullptr, nullptr, false });
                continue;
            }
        }
        if (m_showEmptyRows)
            wanted.append({ index, Blank, nullptr, nullptr, false });
    }
    return wanted;
}

QQmlComponent *DataTablePages::formOf(Kind kind) const
{
    return kind == Data ? m_delegate.data() : kind == Waiting ? m_waitingRow : m_blankRow;
}

// Whether the app has done away with the table while it was asked for a row, or while one was made.
// A Loader ends the context at once and deletes the table later, and nothing can be made in
// between.
bool DataTablePages::isGone() const
{
    const QQmlContext *context = qmlContext(this);
    return context && !context->isValid();
}

DataRowFrame *DataTablePages::makeRow(const Row &row)
{
    QQmlComponent *form = row.form;
    if (!form)
        return nullptr;
    QQmlContext *context = form->creationContext();
    QObject *object = form->beginCreate(context ? context : qmlContext(this));
    auto *item = qobject_cast<DataRowFrame *>(object);
    if (!item) {
        if (object) {
            form->completeCreate();
            delete object;
        }
        qmlWarning(this) << "the delegate is no DataRow. " << form->errorString();
        return nullptr;
    }
    QQmlEngine::setObjectOwnership(item, QQmlEngine::CppOwnership);
    // in the table before its bindings are run, which take the theme from there
    item->setParent(m_table);
    item->setParentItem(m_table);
    if (row.kind == Data)
        form->setInitialProperties(item, { { QStringLiteral("index"), row.index } });
    form->completeCreate();
    // a required property that nobody has set
    if (const QList<QQmlError> errors = form->errors(); !errors.isEmpty())
        qmlWarning(this, errors);
    return item;
}

void DataTablePages::dropRow(const Row &row)
{
    if (!row.item)
        return;
    // a press on it is given up: it is still there when the release comes at once
    row.item->setEnabled(false);
    row.item->setParentItem(nullptr);
    // it may be the one whose tap changed the page
    row.item->deleteLater();
}

bool DataTablePages::hasNextPage() const
{
    return m_approximate || qint64(m_first) + m_rowsPerPage < m_rowCount;
}

void DataTablePages::warnNotOffered()
{
    qmlWarning(this) << "rowsPerPage " << m_rowsPerPage
                     << " is not in availableRowsPerPage"; // paginated_data_table.dart:163-168
}

void DataTablePages::refresh()
{
    const QList<Row> before = m_rows;
    updateRows();
    for (const Row &row : before) {
        if (row.kind != Data || !row.item || !row.item->parentItem())
            continue;
        const QMetaObject *type = row.item->metaObject();
        if (const int index = type->indexOfProperty("index"); index >= 0)
            type->property(index).notifySignal().invoke(row.item);
    }
}

void DataTablePages::updateRows()
{
    if (!m_complete || !m_table)
        return;
    if (m_updating) {
        m_again = true;
        return;
    }
    m_due = false;
    m_refreshes = false;
    m_again = false;
    m_updating = true;
    QList<Row> wanted = wantedRows();
    QList<Row> before = std::exchange(m_rows, {});
    for (Row &row : wanted) {
        row.form = formOf(row.kind);
        const auto found = std::find_if(before.begin(), before.end(), [&row](const Row &other) {
            return other.index == row.index && other.kind == row.kind && other.item
                    && other.form == row.form;
        });
        if (found != before.end()) {
            row.item = found->item;
            if (found->held)
                row.item->setEnabled(true);
            before.erase(found);
        }
    }
    for (const Row &row : std::as_const(before))
        dropRow(row);
    QQuickItem *last = nullptr;
    for (Row &row : wanted) {
        if (!row.item && !isGone())
            row.item = makeRow(row);
        if (row.item && last)
            row.item->stackAfter(last);
        if (row.item)
            last = row.item;
    }
    m_rows = wanted;
    // before the table is laid out, with the cells of a row that waits
    if (m_columnsDue)
        updateIndicators();
    m_table->forceLayout();
    m_updating = false;
    if (m_again)
        repeat();
    else
        m_repeated = false;
    // a column that came with the new size of the table
    if (m_columnsDue)
        updateIndicators();
}

// The table tells of every child that comes or goes. While the rows are made that is each of them,
// and the columns are looked through once, when all are there.
void DataTablePages::columnsChanged()
{
    if (m_updating)
        m_columnsDue = true;
    else
        updateIndicators();
}

// _getProgressIndicatorRowFor(), paginated_data_table.dart:472-486: in every column that is not
// numeric, or in the first one where all are
void DataTablePages::updateIndicators()
{
    m_columnsDue = false;
    QVariantList indicators;
    bool any = false;
    const auto columns = m_table ? m_table->columns() : QList<DataColumnFrame *>();
    for (const DataColumnFrame *column : columns) {
        connect(column, &DataColumnFrame::numericChanged, this, &DataTablePages::columnsChanged,
                Qt::UniqueConnection);
        indicators.append(!column->isNumeric());
        any = any || !column->isNumeric();
    }
    if (!any && !indicators.isEmpty())
        indicators[0] = true;
    if (m_indicators == indicators)
        return;
    m_indicators = indicators;
    emit indicatorsChanged();
}

} // namespace Material3
