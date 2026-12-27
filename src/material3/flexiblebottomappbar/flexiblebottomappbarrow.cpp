// SPDX-License-Identifier: BSD-3-Clause
// Derived from Material's library for Jetpack Compose, Compose Material 3 1.5.0, see
// flexiblebottomappbarrow.h. Copyright 2021 and Copyright 2025 The Android Open Source
// Project. Used under the Apache License, Version 2.0, see THIRD_PARTY_NOTICES.md. The Qt
// integration and all changes are part of this project (BSD-3-Clause, see LICENSE).
//
// Short references: AB is compose material3: AppBar.kt.

#include "flexiblebottomappbarrow.h"

#include <algorithm>

namespace Material3 {

FlexibleBottomAppBarRow::FlexibleBottomAppBarRow(QQuickItem *parent) : ChildLayout(parent) { }

void FlexibleBottomAppBarRow::setArrangement(int arrangement)
{
    if (m_arrangement == arrangement)
        return;
    m_arrangement = arrangement;
    emit arrangementChanged();
    forceLayout();
}

void FlexibleBottomAppBarRow::setMirrored(bool mirrored)
{
    if (m_mirrored == mirrored)
        return;
    m_mirrored = mirrored;
    emit mirroredChanged();
    forceLayout();
}

void FlexibleBottomAppBarRow::arrange(const QList<QQuickItem *> &children)
{
    QList<QQuickItem *> placed;
    double consumed = 0.0;
    double highest = 0.0;
    for (QQuickItem *child : children) {
        // a Repeater, and what else has no size (see the header)
        if (child->width() <= 0.0 || child->height() <= 0.0)
            continue;
        placed.append(child);
        consumed += child->width();
        highest = std::max(highest, child->height());
    }
    const qsizetype count = placed.size();
    const bool fixed = m_arrangement == Fixed;
    const double fixedGaps = count > 1 ? fixedSpacing * (count - 1) : 0.0;
    setImplicitSize(consumed + (fixed ? fixedGaps : 0.0), highest);

    const double room = width();
    double gap = 0.0;
    double at = 0.0;
    if (fixed) {
        // spacedBy(ContainerMaxSpacing, Alignment.CenterHorizontally) (AB:2360-2361)
        gap = fixedSpacing;
        at = std::max(0.0, (room - consumed - fixedGaps) / 2.0);
    } else if (count > 1) {
        // Arrangement.SpaceBetween (AB:2355)
        gap = std::max(0.0, (room - consumed) / (count - 1));
    }
    for (qsizetype i = 0; i < count; ++i) {
        QQuickItem *child = placed.at(i);
        // the last one from the end, so that the shares sum exactly
        const bool fromEnd = !fixed && count > 1 && i == count - 1 && consumed <= room;
        const double start = fromEnd ? room - child->width() : at;
        // verticalAlignment = Alignment.CenterVertically (AB:1385)
        child->setPosition(QPointF(m_mirrored ? room - start - child->width() : start,
                                   (height() - child->height()) / 2.0));
        at += child->width() + gap;
    }
}

void FlexibleBottomAppBarRow::geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry)
{
    ChildLayout::geometryChange(newGeometry, oldGeometry);
    // each child stands in the middle of the height
    if (newGeometry.height() != oldGeometry.height())
        forceLayout();
}

} // namespace Material3
