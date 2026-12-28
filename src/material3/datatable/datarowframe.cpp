// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library, see datarowframe.h.
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#include "datarowframe.h"

#include "datacellframe.h"
#include "datatablelayout.h"
#include "ink/moduleitem_p.h"

#include <QtCore/QMetaMethod>

#include <algorithm>

namespace Material3 {

DataRowFrame::DataRowFrame(QQuickItem *parent) : DataTablePart(parent)
{
    connect(this, &DataTablePart::tableChanged, this, &DataRowFrame::giveTable);
}

DataRowFrame::~DataRowFrame()
{
    // the table does not know it as a row any more when it goes
    m_placed = false;
    count();
}

QList<DataCellFrame *> DataRowFrame::cells() const
{
    QList<DataCellFrame *> found;
    const auto children = childItems();
    for (QQuickItem *child : children) {
        if (auto *cell = qobject_cast<DataCellFrame *>(child))
            found.append(cell);
    }
    return found;
}

void DataRowFrame::setSelected(bool selected)
{
    if (m_selected == selected)
        return;
    m_selected = selected;
    emit selectedChanged();
    emit ownFillChanged();
    count();
}

void DataRowFrame::setSelectable(bool selectable)
{
    if (m_selectable == selectable)
        return;
    m_selectable = selectable;
    emit selectableChanged();
    emit interactiveChanged();
    count();
    // the column of the check boxes may come or go
    layoutChanged();
}

void DataRowFrame::setPlaced(bool placed)
{
    if (m_placed == placed)
        return;
    m_placed = placed;
    count();
}

// Its share in the numbers of the table, which would otherwise ask all of its rows with each
void DataRowFrame::count()
{
    const bool selectable = m_placed && m_selectable;
    const bool selected = selectable && m_selected;
    const int moreSelectable = int(selectable) - int(m_countedSelectable);
    const int moreSelected = int(selected) - int(m_countedSelected);
    m_countedSelectable = selectable;
    m_countedSelected = selected;
    if (table() && (moreSelectable != 0 || moreSelected != 0))
        table()->countSelection(moreSelectable, moreSelected);
}

void DataRowFrame::setCellHovered(DataCellFrame *cell, bool hovered)
{
    if (hovered)
        m_hoveredCell = cell;
    else if (m_hoveredCell == cell)
        m_hoveredCell = nullptr;
    setHoverTaken(!m_hoveredCell.isNull());
}

// The cell of the check box takes a tap for the row and nothing else (data_table.dart:911-919)
bool DataRowFrame::takesLongPress(qreal x) const
{
    return m_tellsLongPress && (x < m_checkBoxFrom || x >= m_checkBoxTo);
}

void DataRowFrame::select(bool selected)
{
    setSelected(selected);
    emit toggled(selected);
}

void DataRowFrame::tap()
{
    if (m_selectable)
        select(!m_selected);
}

StateColors *DataRowFrame::color()
{
    if (!m_color) {
        m_color = new StateColors(this);
        connect(m_color, &StateColors::changed, this, &DataRowFrame::colorsChanged);
    }
    return m_color;
}

// Of the two the one of the row holds for every state (data_table.dart:1148)
StateColors *DataRowFrame::stateColors() const
{
    if (m_color && m_color->isSet())
        return m_color;
    return table() ? table()->dataRowColor() : nullptr;
}

QColor DataRowFrame::ownFill() const
{
    const StateColors *colors = stateColors();
    return colors ? colors->fill(m_selected, m_unselectable) : QColor();
}

void DataRowFrame::colorsChanged()
{
    emit stateColorsChanged();
    emit ownFillChanged();
    const auto all = cells();
    for (DataCellFrame *cell : all)
        emit cell->stateColorsChanged();
}

void DataRowFrame::setUnselectable(bool unselectable)
{
    if (m_unselectable == unselectable)
        return;
    m_unselectable = unselectable;
    emit ownFillChanged();
}

void DataRowFrame::setMouseCursor(Qt::CursorShape shape)
{
    const bool same = mouseCursor() == shape;
    // also an arrow, which wins over the cursor of what the table lies in
    setCursor(shape);
    if (!same)
        emit mouseCursorChanged();
}

void DataRowFrame::resetMouseCursor()
{
    unsetCursor();
    emit mouseCursorChanged();
}

void DataRowFrame::tableWillChange()
{
    setPlaced(false);
    if (table())
        disconnect(table()->dataRowColor(), nullptr, this, nullptr);
}

void DataRowFrame::giveTable()
{
    if (table()) {
        connect(table()->dataRowColor(), &StateColors::changed, this,
                &DataRowFrame::colorsChanged);
    }
    const auto all = cells();
    for (DataCellFrame *cell : all)
        cell->setTable(table());
    emit ownFillChanged();
}

void DataRowFrame::connectNotify(const QMetaMethod &signal)
{
    DataTablePart::connectNotify(signal);
    if (m_tellsLongPress || signal != QMetaMethod::fromSignal(&DataRowFrame::longPressed))
        return;
    m_tellsLongPress = true;
    emit interactiveChanged();
}

void DataRowFrame::itemChange(ItemChange change, const ItemChangeData &value)
{
    DataTablePart::itemChange(change, value);
    if (change != ItemChildAddedChange && change != ItemChildRemovedChange)
        return;
    auto *cell = qobject_cast<DataCellFrame *>(value.item);
    if (cell)
        cell->setTable(change == ItemChildAddedChange ? table() : nullptr);
    if (change == ItemChildRemovedChange && m_hoveredCell == value.item) {
        m_hoveredCell = nullptr;
        setHoverTaken(false);
    }
    // a cell that is deleted is none any more when it goes
    if (cell || change == ItemChildRemovedChange)
        layoutChanged();
}

void DataRowFrame::showCheckBox(bool show)
{
    if (show && !m_checkBox) {
        m_checkBox = createModuleItem("DataTableCheckBox", this,
                                      { { QStringLiteral("table"), QVariant::fromValue(table()) },
                                        { QStringLiteral("row"), QVariant::fromValue(this) } });
        if (m_checkBox)
            m_checkBox->setParentItem(this);
        emit checkBoxItemChanged();
    }
    if (!m_checkBox)
        return;
    m_checkBox->setVisible(show);
    if (show)
        DataTableLayout::putFirst(m_checkBox);
}

qreal DataRowFrame::layOut(const DataTableColumns &columns)
{
    m_checkBoxFrom = columns.checkBoxFrom;
    m_checkBoxTo = columns.checkBoxTo;
    const auto all = cells();
    const qsizetype count = columns.columns.size();
    // the source asserts one for each column (data_table.dart:517-520): one that lacks leaves its
    // place empty, one too many has none, nor has that of a column that is hidden
    QList<DataCellFrame *> placed(count, nullptr);
    for (qsizetype i = 0; i < count; ++i) {
        if (const qsizetype cell = columns.columns.at(i).cell; cell < all.size())
            placed[i] = all.at(cell);
    }
    for (DataCellFrame *cell : all)
        cell->setPlaced(placed.contains(cell));
    QList<qreal> heights(count);
    // the check box is as high as the row is for the others (TableCellVerticalAlignment.fill,
    // data_table.dart:920)
    qreal height = 0;
    for (qsizetype i = 0; i < count; ++i) {
        if (!placed.at(i))
            continue;
        const DataTableColumns::Column &column = columns.columns.at(i);
        heights[i] = placed.at(i)->layOut(column.width, column.left, column.right,
                                          columns.minHeight, columns.maxHeight, column.numeric,
                                          columns.mirrored);
        height = std::max(height, heights.at(i));
    }
    for (qsizetype i = 0; i < count; ++i) {
        if (!placed.at(i))
            continue;
        const DataTableColumns::Column &column = columns.columns.at(i);
        // TableCellVerticalAlignment.middle (:1301)
        placed.at(i)->setPosition({ column.x, (height - heights.at(i)) / 2 });
        placed.at(i)->setSize({ column.width, heights.at(i) });
    }
    if (m_checkBox && columns.checkBoxWidth > 0)
        DataTableLayout::placeCheckBox(m_checkBox, columns, height);
    return height;
}

} // namespace Material3
