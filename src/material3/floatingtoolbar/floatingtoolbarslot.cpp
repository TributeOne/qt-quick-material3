// SPDX-License-Identifier: BSD-3-Clause
// Derived from Material's library for Jetpack Compose, Compose Material 3 1.5.0, see
// floatingtoolbarslot.h. Copyright 2024 The Android Open Source Project. Used under the
// Apache License, Version 2.0, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes
// are part of this project (BSD-3-Clause, see LICENSE).

#include "floatingtoolbarslot.h"

#include <algorithm>

namespace Material3 {

FloatingToolbarSlot::FloatingToolbarSlot(QQuickItem *parent) : ChildLayout(parent) { }

void FloatingToolbarSlot::setVertical(bool vertical)
{
    if (m_vertical == vertical)
        return;
    m_vertical = vertical;
    forceLayout();
}

void FloatingToolbarSlot::setMirrored(bool mirrored)
{
    if (m_mirrored == mirrored)
        return;
    m_mirrored = mirrored;
    forceLayout();
}

void FloatingToolbarSlot::setCentered(bool centered)
{
    if (m_centered == centered)
        return;
    m_centered = centered;
    forceLayout();
}

void FloatingToolbarSlot::arrange(const QList<QQuickItem *> &children)
{
    // the slot sets its own size and nothing of its children's
    setArrangesOnce(true);
    QList<QQuickItem *> placed;
    double length = 0.0;
    double cross = 0.0;
    for (QQuickItem *child : children) {
        // a Repeater, and what else has no size (see the header)
        if (child->width() <= 0.0 || child->height() <= 0.0)
            continue;
        placed.append(child);
        length += m_vertical ? child->height() : child->width();
        cross = std::max(cross, m_vertical ? child->width() : child->height());
    }
    setImplicitSize(m_vertical ? cross : length, m_vertical ? length : cross);
    setSize(QSizeF(implicitWidth(), implicitHeight()));
    double at = 0.0;
    for (QQuickItem *child : std::as_const(placed)) {
        if (m_vertical) {
            const double room = cross - child->width();
            const double x = m_centered ? room / 2.0 : m_mirrored ? room : 0.0;
            child->setPosition(QPointF(x, at));
            at += child->height();
        } else {
            const double y = m_centered ? (cross - child->height()) / 2.0 : 0.0;
            child->setPosition(QPointF(m_mirrored ? length - at - child->width() : at, y));
            at += child->width();
        }
    }
    emit arranged();
}

} // namespace Material3
