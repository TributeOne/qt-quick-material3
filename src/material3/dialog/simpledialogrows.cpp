// SPDX-License-Identifier: BSD-3-Clause
// Derived from the Flutter framework, see simpledialogrows.h.
// Copyright 2014 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#include "simpledialogrows.h"

#include <algorithm>

namespace Material3 {

SimpleDialogRows::SimpleDialogRows(QQuickItem *parent) : ChildLayout(parent) { }

void SimpleDialogRows::setMask(QObject *mask)
{
    if (m_mask == mask)
        return;
    m_mask = mask;
    if (mask)
        m_pointerMask.put(this);
    else
        m_pointerMask.take();
    emit maskChanged();
}

void SimpleDialogRows::arrange(const QList<QQuickItem *> &children)
{
    // the width first: it is this item's own one unless somebody set another
    qreal widest = 0;
    for (const QQuickItem *child : children)
        widest = std::max(widest, child->implicitWidth());
    setImplicitWidth(widest);
    // list_body.dart: every child has the width of the body, and is as high as it wants to be
    qreal y = 0;
    for (QQuickItem *child : children) {
        child->setWidth(width());
        child->setPosition({ 0, y });
        y += child->height();
    }
    setImplicitHeight(y);
}

} // namespace Material3
