// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library, see datacellframe.h.
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#include "datacellframe.h"

#include "datarowframe.h"
#include "ink/moduleitem_p.h"

#include <QtCore/QMetaMethod>

#include <algorithm>

namespace Material3 {

DataCellFrame::DataCellFrame(QQuickItem *parent) : DataTablePart(parent) { }

DataRowFrame *DataCellFrame::row() const
{
    return qobject_cast<DataRowFrame *>(parentItem());
}

void DataCellFrame::watch(QQuickItem *item)
{
    connect(item, &QQuickItem::implicitWidthChanged, this, &DataCellFrame::layoutChanged);
    connect(item, &QQuickItem::widthChanged, this, &DataCellFrame::layoutChanged);
    connect(item, &QQuickItem::heightChanged, this, &DataCellFrame::layoutChanged);
}

void DataCellFrame::setLabelItem(QQuickItem *label)
{
    if (m_label.text() == label)
        return;
    m_label.setText(label);
    if (label)
        watch(label);
    emit labelItemChanged();
}

void DataCellFrame::setContent(QQuickItem *content)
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
            emit contentChanged();
        });
    }
    layoutChanged();
    emit contentChanged();
}

void DataCellFrame::setShowEditIcon(bool show)
{
    if (m_showEditIcon == show)
        return;
    m_showEditIcon = show;
    makeEditIcon();
    layoutChanged();
    emit showEditIconChanged();
}

void DataCellFrame::makeEditIcon()
{
    if (m_showEditIcon && !m_editIcon && isComponentComplete()) {
        m_editIcon = createModuleItem("Icon", this,
                                      { { QStringLiteral("name"), QStringLiteral("edit") },
                                        { QStringLiteral("size"), editIconSize } });
        if (m_editIcon) {
            m_editIcon->setParentItem(this);
            emit editIconItemChanged();
        }
    }
    if (m_editIcon)
        m_editIcon->setVisible(m_showEditIcon);
}

void DataCellFrame::componentComplete()
{
    DataTablePart::componentComplete();
    makeEditIcon();
    layoutChanged();
}

// Whether somebody listens is what the source asks its callbacks (data_table.dart:1057-1061)
void DataCellFrame::connectNotify(const QMetaMethod &signal)
{
    DataTablePart::connectNotify(signal);
    const bool longPress = signal == QMetaMethod::fromSignal(&DataCellFrame::longPressed);
    const bool doubleTap = signal == QMetaMethod::fromSignal(&DataCellFrame::doubleTapped);
    if (!longPress && !doubleTap && signal != QMetaMethod::fromSignal(&DataCellFrame::tapped)
        && signal != QMetaMethod::fromSignal(&DataCellFrame::pressed)
        && signal != QMetaMethod::fromSignal(&DataCellFrame::canceled))
        return;
    m_tellsLongPress = m_tellsLongPress || longPress;
    m_tellsDoubleTap = m_tellsDoubleTap || doubleTap;
    m_interactive = true;
    emit interactiveChanged();
}

void DataCellFrame::setHovered(bool hovered)
{
    DataTablePart::setHovered(hovered);
    if (DataRowFrame *around = row())
        around->setCellHovered(this, hovered);
}

void DataCellFrame::setPlaced(bool placed)
{
    if (m_placed == placed)
        return;
    m_placed = placed;
    setVisible(placed);
    emit placedChanged();
}

StateColors *DataCellFrame::stateColors() const
{
    const DataRowFrame *around = row();
    return around ? around->stateColors() : nullptr;
}

QQuickItem *DataCellFrame::inkPlace()
{
    return parentItem();
}

// data_table.dart:1019-1056
qreal DataCellFrame::layOut(qreal width, qreal left, qreal right, qreal minHeight,
                            qreal maxHeight, bool numeric, bool mirrored)
{
    const qreal inner = std::max<qreal>(0, width - left - right);
    const qreal room = std::max<qreal>(0, inner - iconWidth());
    QQuickItem *shown = m_label.item();
    // beside the icon it has all the room (Expanded, :1021), alone only what it wants of it
    const qreal labelWidth =
            m_showEditIcon ? room : std::min(room, m_label.wantedWidth());
    qreal height = 0;
    bool reachesOut = false;
    if (shown) {
        m_label.giveWidth(labelWidth);
        height = shown->height();
    }
    const qreal cellHeight = std::max(minHeight,
                                      std::min(maxHeight, std::max(height, iconWidth())));
    // From the right in a numeric cell, whatever the direction of the layout (:1023, 1049)
    const bool fromRight = numeric || mirrored;
    if (shown) {
        const qreal x = fromRight ? width - right - shown->width() : left;
        // a text that is higher than the cell begins at its top and is cut off
        shown->setPosition({ x, std::max<qreal>(0, (cellHeight - height) / 2) });
        // an item that keeps the width the app gave it
        reachesOut = x < 0 || x + shown->width() > width;
    }
    setClip(height > cellHeight || reachesOut);
    if (m_editIcon && m_showEditIcon) {
        const qreal x = fromRight ? left : width - right - editIconSize;
        m_editIcon->setPosition({ x, (cellHeight - editIconSize) / 2 });
    }
    return cellHeight;
}

} // namespace Material3
