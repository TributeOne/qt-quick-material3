// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library, see datacolumnframe.h.
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#include "datacolumnframe.h"

#include "datatablelayout.h"
#include "ink/moduleitem_p.h"
#include "motion/easings.h"

#include <algorithm>
#include <array>

namespace Material3 {

// Curves.easeIn (flutter: animation/curves.dart:1529)
static constexpr Cubic easeIn { 0.42, 0.0, 1.0, 1.0 };

DataColumnFrame::DataColumnFrame(QQuickItem *parent) : DataTablePart(parent) { }

void DataColumnFrame::watch(QQuickItem *item)
{
    connect(item, &QQuickItem::implicitWidthChanged, this, &DataColumnFrame::layoutChanged);
    connect(item, &QQuickItem::widthChanged, this, &DataColumnFrame::layoutChanged);
    connect(item, &QQuickItem::heightChanged, this, &DataColumnFrame::layoutChanged);
}

void DataColumnFrame::setLabelItem(QQuickItem *label)
{
    if (m_label.text() == label)
        return;
    m_label.setText(label);
    if (label)
        watch(label);
    emit labelItemChanged();
}

void DataColumnFrame::setLabelContent(QQuickItem *content)
{
    if (m_label.content() == content)
        return;
    if (QQuickItem *before = m_label.content()) {
        disconnect(before, nullptr, this, nullptr);
        if (before->parentItem() == this)
            before->setParentItem(nullptr);
    }
    m_label.setContent(content);
    if (content) {
        content->setParentItem(this);
        watch(content);
        // an item that is deleted leaves the text in its place
        connect(content, &QObject::destroyed, this, [this] {
            layoutChanged();
            emit labelContentChanged();
        });
    }
    layoutChanged();
    emit labelContentChanged();
}

void DataColumnFrame::setNumeric(bool numeric)
{
    if (m_numeric == numeric)
        return;
    m_numeric = numeric;
    layoutChanged();
    emit numericChanged();
}

void DataColumnFrame::setColumnWidth(const TableColumnWidth &width)
{
    if (m_columnWidth == width)
        return;
    m_columnWidth = width;
    layoutChanged();
    emit columnWidthChanged();
}

void DataColumnFrame::setSortable(bool sortable)
{
    if (m_sortable == sortable)
        return;
    m_sortable = sortable;
    makeArrow();
    layoutChanged();
    emit sortableChanged();
    emit interactiveChanged();
}

void DataColumnFrame::setHeadingRowAlignment(MainAxisAlignment alignment)
{
    if (m_alignment == alignment)
        return;
    m_alignment = alignment;
    layoutChanged();
    emit headingRowAlignmentChanged();
}

void DataColumnFrame::setMouseCursor(Qt::CursorShape shape)
{
    const bool same = mouseCursor() == shape;
    // also an arrow, which wins over the cursor of what the table lies in
    setCursor(shape);
    if (!same)
        emit mouseCursorChanged();
}

void DataColumnFrame::resetMouseCursor()
{
    unsetCursor();
    emit mouseCursorChanged();
}

StateColors *DataColumnFrame::stateColors() const
{
    return table() ? table()->headingRowColor() : nullptr;
}

void DataColumnFrame::tap()
{
    if (table() && m_sortable)
        table()->tapHeading(this);
}

void DataColumnFrame::componentComplete()
{
    DataTablePart::componentComplete();
    makeArrow();
    layoutChanged();
}

void DataColumnFrame::makeArrow()
{
    if (m_sortable && !m_arrow && isComponentComplete()) {
        m_arrow = createModuleItem("SortArrow", this, {});
        if (m_arrow) {
            m_arrow->setParentItem(this);
            drawArrow();
            emit arrowItemChanged();
        }
    }
    if (m_arrow)
        m_arrow->setVisible(m_sortable);
}

qreal DataColumnFrame::besideLabel() const
{
    if (!m_sortable)
        return 0;
    return (arrowSize + arrowPadding) * (m_alignment == Center ? 2 : 1);
}

// The Row of data_table.dart:943-961: as wide as the cell, from the right in a numeric column
// (:944). Nothing in it shrinks (softWrap false, :981).
void DataColumnFrame::layOut(qreal left, qreal right, bool mirrored)
{
    // what stands in it, null for the room before a label in the middle and for the gap after
    // the arrow (:947-959)
    std::array<QQuickItem *, 4> items {};
    std::array<qreal, 4> widths {};
    int count = 0;
    if (m_alignment == Center && m_sortable)
        widths[count++] = arrowSize + arrowPadding;
    items[count] = m_label.item();
    widths[count] = m_label.wantedWidth();
    m_label.giveWidth(widths[count++]);
    if (m_sortable) {
        items[count] = m_arrow;
        widths[count++] = arrowSize;
        widths[count++] = arrowPadding;
    }

    qreal free = width() - left - right;
    for (int i = 0; i < count; ++i)
        free -= widths[i];
    free = std::max<qreal>(0, free);
    // MainAxisAlignment._distributeSpace (flutter: rendering/flex.dart:228-265)
    qreal leading = 0;
    qreal between = 0;
    switch (m_alignment) {
    case Start:
        break;
    case End:
        leading = free;
        break;
    case Center:
        leading = free / 2;
        break;
    case SpaceBetween:
        between = count > 1 ? free / (count - 1) : 0;
        break;
    case SpaceAround:
        between = free / count;
        leading = between / 2;
        break;
    case SpaceEvenly:
        between = free / (count + 1);
        leading = between;
        break;
    }

    const bool fromRight = m_numeric || mirrored;
    qreal at = leading;
    for (int i = 0; i < count; ++i) {
        if (QQuickItem *item = items[i]) {
            item->setPosition({ fromRight ? width() - right - at - item->width() : left + at,
                                (height() - item->height()) / 2 });
        }
        at += widths[i] + between;
    }
}

// didUpdateWidget() (data_table.dart:1468-1493), and initState() (:1436-1451) where it is there at
// once
void DataColumnFrame::showSorted(bool sorted, bool ascending, bool atOnce)
{
    // the source has no direction for the others (:956): the arrow keeps the one it had
    const bool up = sorted ? ascending : m_up;
    // every layout of the table comes here, most without a change
    if (m_shown && sorted == m_sorted && up == m_up)
        return;
    // a column that has just come is there with its arrow (initState())
    if (atOnce || !m_shown) {
        m_opacity.setValue(sorted ? 1.0 : 0.0);
        m_orientation.setValue(0.0);
        m_halfTurns = up ? 0 : 1;
    } else {
        bool skipArrow = !m_hasUp;
        if (sorted != m_sorted) {
            if (sorted && m_opacity.status == AnimationController::Dismissed) {
                // nobody sees it turn
                m_orientation.setValue(0.0);
                m_halfTurns = up ? 0 : 1;
                skipArrow = true;
            }
            m_opacity.run(sorted);
        }
        if (up != m_up && !skipArrow)
            m_orientation.run(m_orientation.status == AnimationController::Dismissed);
    }
    m_shown = true;
    m_hasUp = m_hasUp || sorted;
    m_sorted = sorted;
    m_up = up;
    drawArrow();
    if (isRunning())
        MotionClock::run(this);
}

void DataColumnFrame::advance(double milliseconds)
{
    m_opacity.advance(milliseconds);
    m_orientation.advance(milliseconds);
    // _resetOrientationAnimation() (data_table.dart:1459-1465)
    if (m_orientation.status == AnimationController::Completed) {
        m_halfTurns = (m_halfTurns + 1) % 2;
        m_orientation.setValue(0.0);
    }
    drawArrow();
}

bool DataColumnFrame::isRunning() const
{
    return m_opacity.running || m_orientation.running;
}

void DataColumnFrame::drawArrow()
{
    if (!m_arrow)
        return;
    // Curves.fastOutSlowIn (flutter: animation/curves.dart:1867; data_table.dart:1441)
    m_arrow->setOpacity(Easings::legacy.transform(m_opacity.value));
    m_arrow->setProperty("halfTurns", m_halfTurns + easeIn.transform(m_orientation.value));
}

} // namespace Material3
