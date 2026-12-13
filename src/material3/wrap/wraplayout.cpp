// SPDX-License-Identifier: BSD-3-Clause
// Derived from the Flutter framework, see wraplayout.h.
// Copyright 2014 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#include "wraplayout.h"

#include <QtCore/QPointF>

#include <algorithm>
#include <utility>

namespace Material3 {

// precisionErrorTolerance (flutter: foundation/constants.dart)
static constexpr qreal tolerance = 1e-10;

WrapLayout::WrapLayout(QQuickItem *parent) : ChildLayout(parent) { }

void WrapLayout::setSpacing(qreal spacing)
{
    if (m_spacing == spacing)
        return;
    m_spacing = spacing;
    emit spacingChanged();
    changed();
}

void WrapLayout::setRunSpacing(qreal spacing)
{
    if (m_runSpacing == spacing)
        return;
    m_runSpacing = spacing;
    emit runSpacingChanged();
    changed();
}

void WrapLayout::setMirrored(bool mirrored)
{
    if (m_mirrored == mirrored)
        return;
    m_mirrored = mirrored;
    emit mirroredChanged();
    changed();
}

void WrapLayout::arrange(const QList<QQuickItem *> &children)
{
    QList<std::pair<QQuickItem *, QPointF>> places;
    places.reserve(children.size());
    qreal oneLine = 0;
    qreal x = 0; // the end of the last child in the line
    qreal y = 0;
    qreal lineHeight = 0;
    bool lineBegun = false;
    for (QQuickItem *child : children) {
        // a Repeater, or nothing yet: no place and no spacing, as in Qt's positioners
        if (child->width() <= 0 || child->height() <= 0)
            continue;
        oneLine += (places.isEmpty() ? 0 : m_spacing) + child->width();
        // wrap.dart:178-190: the first child of a line stays, however wide it is
        if (lineBegun && widthValid() && x + child->width() + m_spacing - width() > tolerance) {
            y += lineHeight + m_runSpacing; // wrap.dart:765-768
            lineBegun = false;
            lineHeight = 0;
        }
        x = lineBegun ? x + m_spacing : 0;
        places.append({ child, QPointF(x, y) });
        x += child->width();
        lineHeight = std::max(lineHeight, child->height());
        lineBegun = true;
    }
    // the width is this one unless somebody set another
    setImplicitSize(oneLine, y + lineHeight);
    for (const auto &[child, place] : std::as_const(places)) {
        child->setPosition(m_mirrored ? QPointF(width() - place.x() - child->width(), place.y())
                                      : place);
    }
}

} // namespace Material3
