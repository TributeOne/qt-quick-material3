// SPDX-License-Identifier: BSD-3-Clause
#include "overflowbarlayout.h"

#include "overflowrow.h"

namespace Material3 {

OverflowBarLayout::OverflowBarLayout(QQuickItem *parent) : ChildLayout(parent) { }

void OverflowBarLayout::setSpacing(qreal spacing)
{
    if (m_spacing == spacing)
        return;
    m_spacing = spacing;
    emit spacingChanged();
    changed();
}

void OverflowBarLayout::setMirrored(bool mirrored)
{
    if (m_mirrored == mirrored)
        return;
    m_mirrored = mirrored;
    emit mirroredChanged();
    changed();
}

void OverflowBarLayout::arrange(const QList<QQuickItem *> &children)
{
    QList<QQuickItem *> placed;
    QList<QSizeF> sizes;
    for (QQuickItem *child : children) {
        if (child->width() <= 0 || child->height() <= 0)
            continue;
        placed.append(child);
        sizes.append(child->size());
    }
    if (m_shownCount != placed.size()) {
        m_shownCount = int(placed.size());
        // the width may answer, and the children are placed for the new one
        emit shownCountChanged();
    }
    OverflowRow row = OverflowRow::of(sizes, width(), m_spacing, m_mirrored);
    // without a width of its own the bar is as wide as the row
    if (!widthValid() && row.rowWidth != width())
        row = OverflowRow::of(sizes, row.rowWidth, m_spacing, m_mirrored);
    setImplicitSize(row.rowWidth, row.overflowing ? row.columnHeight : row.rowHeight);
    for (qsizetype i = 0; i < placed.size(); ++i)
        placed.at(i)->setPosition(row.places.at(i));
}

} // namespace Material3
