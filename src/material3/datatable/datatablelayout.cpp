// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library, see datatablelayout.h.
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#include "datatablelayout.h"

#include "datacellframe.h"
#include "datacolumnframe.h"
#include "ink/moduleitem_p.h"
#include "motion/itemseen.h"

#include <algorithm>
#include <limits>
#include <numeric>
#include <utility>

namespace Material3 {

static constexpr qreal checkBoxWidth = 18; // checkbox.dart:438

DataTableLayout::DataTableLayout(QQuickItem *parent) : ChildLayout(parent) { }

DataTableLayout::~DataTableLayout()
{
    m_keepsCheckState = true;
    // the columns and the rows ask it for its colors, which go before them
    const auto allRows = rows();
    for (DataRowFrame *row : allRows)
        row->setTable(nullptr);
    const auto allColumns = columns();
    for (DataColumnFrame *column : allColumns)
        column->setTable(nullptr);
}

QList<DataColumnFrame *> DataTableLayout::columns() const
{
    QList<DataColumnFrame *> found;
    const auto children = childItems();
    for (QQuickItem *child : children) {
        if (auto *column = qobject_cast<DataColumnFrame *>(child))
            found.append(column);
    }
    return found;
}

QList<DataRowFrame *> DataTableLayout::rows() const
{
    QList<DataRowFrame *> found;
    const auto children = childItems();
    for (QQuickItem *child : children) {
        if (auto *row = qobject_cast<DataRowFrame *>(child))
            found.append(row);
    }
    return found;
}

void DataTableLayout::setSortColumnIndex(int index)
{
    if (m_sortColumnIndex == index)
        return;
    m_sortColumnIndex = index;
    changed();
    emit sortColumnIndexChanged();
}

void DataTableLayout::setSortAscending(bool ascending)
{
    if (m_sortAscending == ascending)
        return;
    m_sortAscending = ascending;
    changed();
    emit sortAscendingChanged();
}

void DataTableLayout::setSelectsAllRows(bool selects)
{
    if (m_selectsAllRows == selects)
        return;
    m_selectsAllRows = selects;
    emit selectsAllRowsChanged();
}

void DataTableLayout::setShowCheckboxColumn(bool show)
{
    if (m_showCheckboxColumn == show)
        return;
    m_showCheckboxColumn = show;
    changed();
    emit showCheckboxColumnChanged();
}

void DataTableLayout::setMeasure(qreal &measure, qreal value)
{
    if (measure == value)
        return;
    measure = value;
    changed();
    emit measuresChanged();
}

void DataTableLayout::setMirrored(bool mirrored)
{
    if (m_mirrored == mirrored)
        return;
    m_mirrored = mirrored;
    changed();
    emit mirroredChanged();
}

qreal DataTableLayout::checkBoxStart() const
{
    return m_checkboxHorizontalMargin >= 0 ? m_checkboxHorizontalMargin : m_horizontalMargin;
}

qreal DataTableLayout::checkBoxEnd() const
{
    return m_checkboxHorizontalMargin >= 0 ? m_checkboxHorizontalMargin : m_horizontalMargin / 2;
}

void DataTableLayout::partChanged()
{
    m_partsChanged = true;
    changed();
}

void DataTableLayout::countSelection(int selectable, int selected)
{
    m_selectable += selectable;
    m_selected += selected;
    updateCheckState();
}

// DT:1103-1111, 1187
void DataTableLayout::updateCheckState()
{
    if (m_keepsCheckState)
        return;
    const int state = m_selected == 0        ? Qt::Unchecked
            : m_selected == m_selectable ? Qt::Checked
                                         : Qt::PartiallyChecked;
    if (m_headingCheckState == state)
        return;
    m_headingCheckState = state;
    emit headingCheckStateChanged();
}

// DT:1247-1250
void DataTableLayout::tapHeading(DataColumnFrame *column)
{
    const int index = int(columns().indexOf(column));
    if (index >= 0)
        emit column->sort(index, m_sortColumnIndex != index || !m_sortAscending);
}

void DataTableLayout::tapHeadingCheckBox()
{
    // the box goes from checked to partially checked to unchecked (flutter:
    // widgets/toggleable.dart:241-248), and the source takes the step in the middle for one to
    // unchecked (DT:841): only a table of which every row is selected loses the selection
    const bool checked = m_headingCheckState != Qt::Checked;
    const QPointer<DataTableLayout> table(this);
    if (m_selectsAllRows) {
        // a handler may remove rows, or the table
        QList<QPointer<DataRowFrame>> all;
        const auto found = rows();
        for (DataRowFrame *row : found)
            all.append(row);
        m_keepsCheckState = true;
        for (const QPointer<DataRowFrame> &row : std::as_const(all)) {
            if (row && row->isPlaced() && row->isSelectable() && row->isSelected() != checked)
                row->select(checked);
            if (!table)
                return;
        }
        m_keepsCheckState = false;
        updateCheckState();
    }
    emit selectAll(checked);
}

void DataTableLayout::showHeadingCheckBox(bool show)
{
    if (show && !m_headingCheckBox) {
        m_headingCheckBox =
                createModuleItem("DataTableCheckBox", this,
                                 { { QStringLiteral("table"), QVariant::fromValue(this) } });
        if (m_headingCheckBox)
            m_headingCheckBox->setParentItem(this);
        emit headingCheckBoxItemChanged();
    }
    if (!m_headingCheckBox)
        return;
    m_headingCheckBox->setVisible(show);
    if (show)
        putFirst(m_headingCheckBox);
}

void DataTableLayout::putFirst(QQuickItem *checkBox)
{
    const auto siblings = checkBox->parentItem()->childItems();
    for (const QQuickItem *sibling : siblings) {
        if (sibling == checkBox)
            return;
        if (qobject_cast<const DataTablePart *>(sibling)) {
            checkBox->stackBefore(sibling);
            return;
        }
    }
}

// Center in the room between the margins, which is as wide as the box (DT:899-910): its area
// for a tap is no wider either, and no higher than the row
void DataTableLayout::placeCheckBox(QQuickItem *checkBox, const DataTableColumns &columns,
                                    qreal rowHeight)
{
    checkBox->setSize({ columns.checkBoxWidth, std::min(checkBox->implicitHeight(), rowHeight) });
    checkBox->setPosition({ columns.checkBoxX, (rowHeight - checkBox->height()) / 2 });
}

void DataTableLayout::geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry)
{
    // the answer to the implicit width is read right after it
    if (m_tellsWidth)
        QQuickItem::geometryChange(newGeometry, oldGeometry);
    else
        ChildLayout::geometryChange(newGeometry, oldGeometry);
}

void DataTableLayout::itemChange(ItemChange change, const ItemChangeData &value)
{
    ChildLayout::itemChange(change, value);
    if (change != ItemChildAddedChange && change != ItemChildRemovedChange)
        return;
    m_partsChanged = true;
    const bool added = change == ItemChildAddedChange;
    if (auto *part = qobject_cast<DataTablePart *>(value.item))
        part->setTable(added ? this : nullptr);
    else if (added && value.item != m_headingCheckBox)
        disconnect(value.item, nullptr, this, nullptr); // the lines, which have no place
}

void DataTableLayout::updatePolish()
{
    ChildLayout::updatePolish();
    m_new = false;
}

void DataTableLayout::arrange(const QList<QQuickItem *> &children)
{
    // the sizes of the columns and the rows are set here
    setArrangesOnce(true);
    QList<DataColumnFrame *> shownColumns;
    QList<DataRowFrame *> shownRows;
    for (QQuickItem *child : children) {
        if (auto *row = qobject_cast<DataRowFrame *>(child))
            shownRows.append(row);
        else if (auto *column = qobject_cast<DataColumnFrame *>(child))
            shownColumns.append(column);
    }
    const qsizetype count = shownColumns.size();
    // a column keeps its number and its cells when one before it is hidden
    const QList<DataColumnFrame *> allColumns = columns();
    QList<qsizetype> numbers;
    for (qsizetype i = 0; i < allColumns.size(); ++i) {
        if (numbers.size() < count && allColumns.at(i) == shownColumns.at(numbers.size()))
            numbers.append(i);
        else
            allColumns.at(i)->showSorted(i == m_sortColumnIndex, m_sortAscending, true);
    }
    const bool kept = std::exchange(m_keepsCheckState, true);
    const QList<DataRowFrame *> allRows = rows();
    qsizetype next = 0;
    for (DataRowFrame *row : allRows) {
        const bool shown = next < shownRows.size() && shownRows.at(next) == row;
        next += shown;
        row->setPlaced(shown);
    }
    m_keepsCheckState = kept;
    updateCheckState();
    const bool anySelectable = m_selectable > 0;
    const bool checkBoxes = m_showCheckboxColumn && anySelectable; // DT:1104
    const qsizetype first = checkBoxes ? 1 : 0;

    QList<QList<DataCellFrame *>> cells;
    cells.reserve(shownRows.size());
    for (const DataRowFrame *row : std::as_const(shownRows))
        cells.append(row->cells());

    // the only column that is not numeric gets the room that is left (DT:817-829, 1233-1237)
    int texts = 0;
    for (const DataColumnFrame *column : std::as_const(shownColumns))
        texts += !column->isNumeric();

    QList<TableColumn> wanted(first + count);
    QList<qreal> starts(count);
    QList<qreal> ends(count);
    if (checkBoxes) {
        wanted[0].width = { TableColumnWidth::Fixed,
                            checkBoxStart() + checkBoxWidth + checkBoxEnd() };
    }
    for (qsizetype i = 0; i < count; ++i) {
        const DataColumnFrame *column = shownColumns.at(i);
        // DT:1216-1228
        starts[i] = i > 0 ? m_columnSpacing / 2
                : checkBoxes && m_checkboxHorizontalMargin < 0 ? m_horizontalMargin / 2
                                                               : m_horizontalMargin;
        ends[i] = i == count - 1 ? m_horizontalMargin : m_columnSpacing / 2;
        qreal content = column->wantedWidth();
        for (const QList<DataCellFrame *> &row : std::as_const(cells)) {
            if (numbers.at(i) < row.size())
                content = std::max(content, row.at(numbers.at(i))->wantedWidth());
        }
        TableColumn &own = wanted[first + i];
        own.content = starts.at(i) + content + ends.at(i);
        own.width = column->columnWidth();
        if (!own.width.isSet())
            own.width = { TableColumnWidth::Intrinsic, qreal(texts == 1 && !column->isNumeric()) };
    }
    const auto least = [&](int at) {
        const qsizetype i = at - first;
        if (i < 0)
            return wanted.at(at).content;
        qreal content = shownColumns.at(i)->leastWidth();
        for (const QList<DataCellFrame *> &row : std::as_const(cells)) {
            if (numbers.at(i) < row.size())
                content = std::max(content, row.at(numbers.at(i))->leastWidth());
        }
        return starts.at(i) + content + ends.at(i);
    };

    const QList<qreal> natural =
            tableColumnWidths(wanted, 0, std::numeric_limits<qreal>::infinity(), least);
    const qreal naturalWidth = std::accumulate(natural.cbegin(), natural.cend(), qreal(0));
    // Told before the width is read, which may be bound to it. Whatever else the app answers, now
    // and to the height below, asks for another arrangement.
    m_partsChanged = false;
    m_tellsWidth = true;
    setArrangesOnce(false);
    setImplicitWidth(naturalWidth);
    m_tellsWidth = false;
    if (m_partsChanged)
        return; // a column or a row that is asked for below may be gone
    setArrangesOnce(true);
    // a width of the app is the table's, a table without one is as wide as it wants
    const bool given = widthValid();
    const QList<qreal> widths =
            given ? tableColumnWidths(wanted, width(), width(), least) : natural;
    const qreal tableWidth = given ? width() : naturalWidth;

    DataTableColumns places;
    places.minHeight = m_dataRowMinHeight;
    places.maxHeight = m_dataRowMaxHeight;
    places.mirrored = m_mirrored;
    QList<qreal> columnEdges;
    qreal at = 0;
    for (qsizetype i = 0; i < widths.size(); ++i) {
        const qreal width = widths.at(i);
        const qreal x = m_mirrored ? tableWidth - at - width : at;
        if (i < first) {
            places.checkBoxWidth = checkBoxWidth;
            places.checkBoxFrom = x;
            places.checkBoxTo = x + width;
            // a column that gets more room, in a table without a flexible one, has the box in the
            // middle of it (Center, DT:906)
            const qreal room = width - checkBoxStart() - checkBoxEnd() - checkBoxWidth;
            places.checkBoxX =
                    x + (m_mirrored ? checkBoxEnd() : checkBoxStart()) + room / 2;
        } else {
            const qreal start = starts.at(i - first);
            const qreal end = ends.at(i - first);
            places.columns.append({ x, width, m_mirrored ? end : start, m_mirrored ? start : end,
                                    shownColumns.at(i - first)->isNumeric(),
                                    numbers.at(i - first) });
        }
        at += width;
        if (i < widths.size() - 1)
            columnEdges.append(m_mirrored ? tableWidth - at : at);
    }

    const bool atOnce = m_new || !isInSight(this);
    for (qsizetype i = 0; i < count; ++i) {
        DataColumnFrame *column = shownColumns.at(i);
        const DataTableColumns::Column &place = places.columns.at(i);
        column->setPosition({ place.x, 0 });
        column->setSize({ place.width, m_headingRowHeight });
        column->layOut(place.left, place.right, m_mirrored);
        column->showSorted(numbers.at(i) == m_sortColumnIndex, m_sortAscending, atOnce);
    }
    showHeadingCheckBox(checkBoxes);
    if (checkBoxes && m_headingCheckBox)
        placeCheckBox(m_headingCheckBox, places, m_headingRowHeight);

    QList<qreal> rowEdges;
    qreal y = m_headingRowHeight;
    for (DataRowFrame *row : std::as_const(shownRows)) {
        rowEdges.append(y);
        row->setUnselectable(anySelectable && !row->isSelectable());
        row->showCheckBox(checkBoxes);
        const qreal height = row->layOut(places);
        row->setPosition({ 0, y });
        row->setSize({ tableWidth, height });
        y += height;
    }
    if (m_columnEdges != columnEdges || m_rowEdges != rowEdges) {
        m_columnEdges = columnEdges;
        m_rowEdges = rowEdges;
        emit edgesChanged();
    }
    setArrangesOnce(false);
    setImplicitHeight(y);
}

} // namespace Material3
