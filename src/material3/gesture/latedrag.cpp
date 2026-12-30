// SPDX-License-Identifier: BSD-3-Clause
// Derived from the Flutter framework 3.47.9 (https://github.com/flutter/flutter): see latedrag.h.
// Copyright 2014 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#include "latedrag.h"

#include <QtGui/QEventPoint>
#include <QtGui/QTouchEvent>

namespace Material3 {

void LateDrag::setView(QQuickItem *view, Qt::Orientation orientation)
{
    m_view = view;
    m_orientation = orientation;
}

// The finger pulls at the content where there is no more of it
bool LateDrag::isAgainstTheEnd(const FingerWay &way) const
{
    const bool vertical = m_orientation == Qt::Vertical;
    const double along = vertical ? way.whole().y() : way.whole().x();
    return (along > 0.0 && m_view->property(vertical ? "atYBeginning" : "atXBeginning").toBool())
            || (along < 0.0 && m_view->property(vertical ? "atYEnd" : "atXEnd").toBool());
}

bool LateDrag::endsWith(QQuickItem *receiver, const QEvent *event, const FingerRivals &rivals,
                        const FingerWay &way, bool alone)
{
    if (!m_view)
        return false;
    // The events of a mouse that Qt makes of a finger's come beside those
    switch (event->type()) {
    case QEvent::TouchBegin:
    case QEvent::TouchUpdate:
    case QEvent::TouchEnd:
        break;
    default:
        return false;
    }
    const QEventPoint &point = static_cast<const QTouchEvent *>(event)->points().first();
    switch (point.state()) {
    case QEventPoint::Pressed:
        m_decided = false;
        return false;
    case QEventPoint::Updated:
        // The filter of the Flickable, which is nearer to the receiver, comes before this one: for
        // a move it has made up its mind by now, and at the lift it has forgotten. Of a finger that
        // has left it before it drags it hears nothing more, also when that comes back (Qt 6.11.3:
        // qquickflickable.cpp:3110-3112, 1439).
        m_decided |= m_view->keepTouchGrab()
                || !m_view->contains(m_view->mapFromScene(point.scenePosition()));
        return false;
    case QEventPoint::Released:
        break;
    default:
        return false;
    }
    if (!alone || !way.began() || m_view->property("dragging").toBool()
        || !scrolls(m_view, m_orientation))
        return false;
    const bool own = receiver == m_view;
    // Something in it has taken the finger for itself: a slider, or a DragHandler, which says so
    // for its item
    if (!own && (receiver->keepTouchGrab() || receiver->keepMouseGrab()))
        return false;
    // Or by this same lift the pages in one of these have it. A handler that has the finger and
    // does not say so, a TapHandler, gives it up to a Flickable too.
    const auto *touch = static_cast<const QTouchEvent *>(event);
    const auto *grabber = qobject_cast<const QQuickItem *>(touch->exclusiveGrabber(point));
    if (!own && grabber && grabber != receiver)
        return false;
    // Where the finger is on the Flickable itself nothing is filtered, and it forgets later than
    // this. There is nothing to keep from a tap there.
    return (m_decided || (own ? m_view->keepTouchGrab() : isAgainstTheEnd(way)))
            && isDragOf(m_orientation, rivals, way);
}

} // namespace Material3
