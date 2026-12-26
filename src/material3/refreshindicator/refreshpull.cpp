// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): see refreshpull.h.
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#include "refreshpull.h"

#include "reveal/reveal.h"

#include <algorithm>

namespace Material3 {

static constexpr double armedShare = 1.0 / RefreshPull::limit;

RefreshPull::RefreshPull(QQuickItem *parent) : QQuickItem(parent) { }

RefreshPull::~RefreshPull() = default;

void RefreshPull::setTarget(QQuickItem *target)
{
    if (m_target == target)
        return;
    if (m_target)
        disconnect(m_target, nullptr, this, nullptr);
    m_target = target;
    if (target) {
        // by name: Flickable's class is private
        connect(target, SIGNAL(draggingVerticallyChanged()), this, SLOT(readMovement()));
        connect(target, SIGNAL(movingVerticallyChanged()), this, SLOT(readMovement()));
        connect(target, SIGNAL(contentYChanged()), this, SLOT(readPlace()));
    }
    readMovement();
    emit targetChanged();
}

qreal RefreshPull::contentY() const
{
    return m_target ? m_target->property("contentY").toReal() : 0.0;
}

qreal RefreshPull::start() const
{
    return m_target ? Reveal::ends(m_target).first : 0.0;
}

void RefreshPull::readMovement()
{
    if (m_told)
        return;
    const bool scrolling = m_target && m_target->property("movingVertically").toBool();
    const bool dragging = m_target && m_target->property("draggingVertically").toBool();
    // The end of the drag before the end of the movement
    if (scrolling)
        changeScrolling(true);
    changeDragging(dragging);
    changeScrolling(scrolling);
}

void RefreshPull::readPlace()
{
    if (m_told)
        return;
    if (m_status == Drag || m_status == Armed)
        changeDistance(start() - contentY());
}

void RefreshPull::setDragging(bool dragging)
{
    m_told = true;
    changeDragging(dragging);
}

void RefreshPull::setDragDistance(qreal distance)
{
    m_told = true;
    changeDistance(distance);
}

void RefreshPull::setScrolling(bool scrolling)
{
    m_told = true;
    changeScrolling(scrolling);
}

void RefreshPull::changeDragging(bool dragging)
{
    if (m_dragging == dragging)
        return;
    m_dragging = dragging;
    emit draggingChanged();
    if (dragging)
        begin();
    else
        letGo();
}

void RefreshPull::changeDistance(qreal distance)
{
    if (m_distance == distance)
        return;
    m_distance = distance;
    emit dragDistanceChanged();
    pull();
}

void RefreshPull::changeScrolling(bool scrolling)
{
    if (m_scrolling == scrolling)
        return;
    m_scrolling = scrolling;
    emit scrollingChanged();
    letGo();
}

// _shouldStart() (:459-473): a drag that begins with the list at its start, while nothing is
// shown. One that begins further down and reaches the start brings no circle. A Flickable too is
// still where it was as it says that it is dragged: its first step is none (Qt 6.11.3:
// qquickflickable.cpp, QQuickFlickablePrivate::drag(), dragStartOffset).
void RefreshPull::begin()
{
    if (m_status != None || !m_target)
        return;
    if (contentY() > start() + 0.001)
        return;
    place(0.0, 1.0);
    setStatus(Drag);
    if (!m_told)
        changeDistance(start() - contentY());
}

// _handleScrollNotification() (:496-512) and _checkDragOffset() (:573-589)
void RefreshPull::pull()
{
    if (m_status != Drag && m_status != Armed)
        return;
    const qreal height = m_target ? m_target->height() : 0.0;
    if (height <= 0.0)
        return;
    qreal share = m_distance / (height * extent);
    if (m_status == Armed && !m_dragging)
        share = std::max(share, armedShare);
    place(std::clamp(share, 0.0, 1.0), m_scale);
    setStatus(share >= armedShare ? Armed : Drag);
    // The list bounces back, or goes on from a fling: what has armed refreshes with its first
    // movement (:506-512)
    if (m_status == Armed && !m_dragging)
        run(Snap);
}

// ScrollEndNotification (:524-540)
void RefreshPull::letGo()
{
    if (m_dragging || m_scrolling)
        return;
    if (m_status == Armed)
        run(Snap);
    else if (m_status == Drag)
        run(Canceled);
}

void RefreshPull::show()
{
    if (m_status == Refresh || m_status == Snap)
        return;
    // The circle that shrinks comes back whole; the source's goes on shrinking, and refreshes
    // unseen
    place(m_status == None ? 0.0 : m_share, 1.0);
    run(Snap);
}

void RefreshPull::finish()
{
    if (m_status == Refresh)
        run(Done);
}

void RefreshPull::run(Status status)
{
    m_elapsed = 0.0;
    m_from = m_share;
    setStatus(status);
    MotionClock::run(this);
}

bool RefreshPull::isRunning() const
{
    return m_status == Snap || m_status == Done || m_status == Canceled;
}

void RefreshPull::advance(double milliseconds)
{
    m_elapsed += milliseconds;
    const double way = std::min(m_elapsed / (m_status == Snap ? snapDuration : goneDuration), 1.0);
    switch (m_status) {
    case Snap: // _show() (:621-646)
        place(way < 1.0 ? m_from + (armedShare - m_from) * way : armedShare, m_scale);
        if (way < 1.0)
            return;
        setStatus(Refresh);
        emit refresh();
        return;
    case Done: // _dismiss() (:602-603)
        place(m_share, 1.0 - way);
        break;
    case Canceled: // :604-605
        place(m_from * (1.0 - way), m_scale);
        break;
    case None:
    case Drag:
    case Armed:
    case Refresh:
        return;
    }
    if (way >= 1.0)
        setStatus(None);
}

void RefreshPull::setStatus(Status status)
{
    if (m_status == status)
        return;
    m_status = status;
    emit statusChanged();
}

void RefreshPull::place(qreal share, qreal scale)
{
    if (m_share == share && m_scale == scale)
        return;
    m_share = share;
    m_scale = scale;
    emit moved();
}

} // namespace Material3
