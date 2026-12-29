// SPDX-License-Identifier: BSD-3-Clause
// Derived from the Flutter framework 3.47.9 (https://github.com/flutter/flutter), see
// reveal.h.
// Copyright 2014 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#include "reveal.h"
#include "viewinsets/keyboardroom.h"
#include "viewinsets/viewinsets.h"

#include <QtQml/QQmlEngine>
#include <QtQuick/QQuickItem>
#include <QtQuick/QQuickWindow>

namespace Material3 {

// setCovered(): a dynamic property goes with its Flickable, and QML does not see it
static constexpr char coveredHeight[] = "_material3_coveredHeight";

Reveal::Reveal(ViewInsets *insets) : m_insets(insets) { }

Reveal *Reveal::create(QQmlEngine *engine, QJSEngine *)
{
    return new Reveal(engine->singletonInstance<ViewInsets *>("Material3", "ViewInsets"));
}

qreal Reveal::offset(QQuickItem *flickable, qreal top, qreal bottom) const
{
    return offset(flickable, top, bottom, m_insets ? m_insets->bottom() : 0);
}

qreal Reveal::offset(QQuickItem *flickable, qreal top, qreal bottom, qreal inset)
{
    if (!flickable)
        return 0;
    const qreal contentY = flickable->property("contentY").toReal();
    if (!flickable->inherits("QQuickFlickable"))
        return contentY;
    const qreal topMargin = flickable->property("topMargin").toReal();
    const qreal bottomMargin = flickable->property("bottomMargin").toReal();
    const auto [first, last] = ends(flickable);
    const qreal shown = shownHeight(flickable->height(), bottomMargin,
                                    keyboardPart(flickable, inset));
    // The part shows below what covers the begin of the view, as below the pinned slivers of
    // the source (flutter: rendering/viewport.dart:1193-1216). A cover that leaves nothing
    // counts as none, where the source takes it off in any case.
    const QVariant told = flickable->property(coveredHeight);
    const qreal cover = told.isValid() ? told.toReal() : topMargin;
    const qreal covered = cover < shown ? qMax(0.0, cover) : 0.0;
    return nearest(contentY, shown, top - covered, bottom, first, last);
}

std::pair<qreal, qreal> Reveal::ends(const QQuickItem *flickable, Qt::Orientation orientation)
{
    const bool vertical = orientation == Qt::Vertical;
    const auto value = [flickable, vertical](const char *down, const char *sideways) {
        return flickable->property(vertical ? down : sideways).toReal();
    };
    const qreal origin = value("originY", "originX");
    const qreal first = origin - value("topMargin", "leftMargin");
    const qreal last = origin + value("contentHeight", "contentWidth")
            + value("bottomMargin", "rightMargin")
            - (vertical ? flickable->height() : flickable->width());
    // a content that fits stays at its begin
    return { first, qMax(first, last) };
}

void Reveal::setCovered(QQuickItem *flickable, qreal height)
{
    if (flickable)
        flickable->setProperty(coveredHeight, height);
}

void Reveal::resetCovered(QQuickItem *flickable)
{
    if (flickable)
        flickable->setProperty(coveredHeight, QVariant());
}

qreal Reveal::nearest(qreal contentY, qreal shown, qreal top, qreal bottom, qreal first,
                      qreal last)
{
    // The two places at which the part lies at an edge of what shows: the lower one first
    // unless the part is higher than that (flutter: rendering/viewport.dart:345-381)
    const qreal smaller = qMin(bottom - shown, top);
    const qreal larger = qMax(bottom - shown, top);
    if (contentY >= smaller && contentY <= larger)
        return contentY;
    // flutter: widgets/scroll_position.dart:962-965. A content that fits stays at its begin
    return qMax(first, qMin(contentY > larger ? larger : smaller, last));
}

qreal Reveal::shownHeight(qreal height, qreal bottomMargin, qreal keyboardPart)
{
    const qreal shown = height - qMax(0.0, qMax(bottomMargin, keyboardPart));
    return shown > 0 ? shown : height;
}

qreal Reveal::keyboardPart(const QQuickItem *item, qreal inset)
{
    const QQuickWindow *window = item->window();
    if (inset <= 0 || !window || KeyboardRoom::madeFor(item))
        return 0;
    const qreal keyboardTop = item->mapFromScene(QPointF(0, window->height() - inset)).y();
    return qBound(0.0, item->height() - keyboardTop, item->height());
}

} // namespace Material3
