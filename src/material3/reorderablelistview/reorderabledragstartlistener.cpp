// SPDX-License-Identifier: BSD-3-Clause
// Derived from the Flutter framework 3.47.9, see reorderabledragstartlistener.h.
// Copyright 2014 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#include "reorderabledragstartlistener.h"
#include "reorderarea.h"

#include <QtGui/QMouseEvent>

#include <algorithm>

namespace Material3 {

ReorderableDragStartListener::ReorderableDragStartListener(QQuickItem *parent)
    : ReorderableDragStartListener(false, parent)
{
}

ReorderableDragStartListener::ReorderableDragStartListener(bool delayed, QQuickItem *parent)
    : QQuickItem(parent)
    , m_delayed(delayed)
{
    setAcceptedMouseButtons(Qt::LeftButton);
    setAcceptTouchEvents(true);
    setFiltersChildMouseEvents(true);
}

ReorderableDragStartListener::~ReorderableDragStartListener() = default;

ReorderableDelayedDragStartListener::ReorderableDelayedDragStartListener(QQuickItem *parent)
    : ReorderableDragStartListener(true, parent)
{
}

// As large as what is in it: the source's is no box of its own
void ReorderableDragStartListener::itemChange(ItemChange change, const ItemChangeData &value)
{
    QQuickItem::itemChange(change, value);
    if (change == ItemChildAddedChange) {
        connect(value.item, &QQuickItem::implicitWidthChanged, this,
                &ReorderableDragStartListener::fit);
        connect(value.item, &QQuickItem::implicitHeightChanged, this,
                &ReorderableDragStartListener::fit);
        fit();
    } else if (change == ItemChildRemovedChange) {
        disconnect(value.item, &QQuickItem::implicitWidthChanged, this,
                   &ReorderableDragStartListener::fit);
        disconnect(value.item, &QQuickItem::implicitHeightChanged, this,
                   &ReorderableDragStartListener::fit);
        fit();
    }
}

void ReorderableDragStartListener::fit()
{
    qreal width = 0.0;
    qreal height = 0.0;
    const QList<QQuickItem *> children = childItems();
    for (const QQuickItem *child : children) {
        width = std::max(width, child->implicitWidth());
        height = std::max(height, child->implicitHeight());
    }
    setImplicitSize(width, height);
}

// A press on the listener itself, or on an item in it that may want it too
void ReorderableDragStartListener::pressed(const QPointerEvent *event, bool own)
{
    QQuickItem *row = m_row;
    ReorderArea *area =
            row ? ReorderArea::around(row, nullptr) : ReorderArea::around(this, &row);
    if (!area || !row)
        return;
    for (const QEventPoint &point : event->points()) {
        if (point.state() != QEventPoint::Pressed)
            continue;
        area->press(event, point, row, m_delayed, own && !m_delayed ? this : nullptr);
        break;
    }
}

void ReorderableDragStartListener::grabLost()
{
    ReorderArea *area = ReorderArea::around(m_row ? m_row.data() : this, nullptr);
    if (area && area->keepsGrab(this))
        return;
    setKeepMouseGrab(false);
    setKeepTouchGrab(false);
    if (area)
        area->grabLost(this);
}

bool ReorderableDragStartListener::childMouseEventFilter(QQuickItem *item, QEvent *event)
{
    switch (event->type()) {
    case QEvent::MouseButtonPress:
        if (static_cast<QMouseEvent *>(event)->buttons() != Qt::LeftButton)
            break;
        [[fallthrough]];
    case QEvent::TouchBegin:
    case QEvent::TouchUpdate:
        pressed(static_cast<QPointerEvent *>(event), false);
        break;
    default:
        break;
    }
    return QQuickItem::childMouseEventFilter(item, event);
}

// What waits for a long press leaves the press to the list, which scrolls by it
void ReorderableDragStartListener::mousePressEvent(QMouseEvent *event)
{
    // The left button and no other with it (flutter: gestures/multidrag.dart:231). Qt gives an item
    // with a pointer handler, as the handle has one for its cursor, every button, whatever it
    // accepts (Qt 6.11.3: qquickitem.cpp:8344, 9709). While the row is held another one is for
    // nobody.
    if (event->buttons() != Qt::LeftButton) {
        event->setAccepted(keepMouseGrab());
        return;
    }
    if (!m_delayed)
        setKeepMouseGrab(true);
    pressed(event, true);
    event->setAccepted(!m_delayed);
}

void ReorderableDragStartListener::mouseMoveEvent(QMouseEvent *event)
{
    event->accept();
}

void ReorderableDragStartListener::mouseReleaseEvent(QMouseEvent *event)
{
    event->accept();
}

void ReorderableDragStartListener::mouseUngrabEvent()
{
    grabLost();
}

void ReorderableDragStartListener::touchEvent(QTouchEvent *event)
{
    if (event->type() == QEvent::TouchCancel) {
        grabLost();
        return;
    }
    if (event->touchPointStates().testFlag(QEventPoint::Pressed)) {
        if (!m_delayed)
            setKeepTouchGrab(true);
        pressed(event, true);
    }
    event->setAccepted(!m_delayed);
}

void ReorderableDragStartListener::touchUngrabEvent()
{
    grabLost();
}

} // namespace Material3
