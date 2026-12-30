// SPDX-License-Identifier: BSD-3-Clause
#include "draggedplace.h"

#include "pointervelocity.h"

#include <QtCore/QEvent>
#include <QtCore/QVariant>
#include <QtQuick/QQuickWindow>

#include <algorithm>
#include <cmath>
#include <utility>

namespace Material3 {

// Less than that is no other place
static constexpr double nothing = 0.001;

struct Axis
{
    const char *place, *content, *size, *start, *margin, *dragging;
};
static const Axis &axisOf(Qt::Orientation orientation)
{
    static constexpr Axis across { "contentX",   "contentWidth", "width",
                                   "leftMargin", "rightMargin",  "draggingHorizontally" };
    static constexpr Axis down { "contentY",  "contentHeight", "height",
                                 "topMargin", "bottomMargin",  "draggingVertically" };
    return orientation == Qt::Horizontal ? across : down;
}

DraggedPlace::DraggedPlace(QObject *parent) : QObject(parent) { }

void DraggedPlace::follow(QQuickItem *flickable, Qt::Orientation orientation,
                          ReleaseVelocity *fingers)
{
    if (m_flickable)
        disconnect(m_flickable, nullptr, this, nullptr);
    if (m_fingers)
        disconnect(m_fingers, nullptr, this, nullptr);
    m_flickable = flickable;
    m_fingers = fingers;
    m_orientation = orientation;
    m_pressed.reset();
    m_steppedBack = false;
    if (!flickable || !fingers)
        return;
    m_last = m_dragBegan = place();
    if (orientation == Qt::Horizontal) {
        connect(flickable, SIGNAL(contentXChanged()), this, SLOT(read()));
        connect(flickable, SIGNAL(draggingHorizontallyChanged()), this, SLOT(begin()));
    } else {
        connect(flickable, SIGNAL(contentYChanged()), this, SLOT(read()));
        connect(flickable, SIGNAL(draggingVerticallyChanged()), this, SLOT(begin()));
    }
    connect(fingers, &ReleaseVelocity::pressed, this, &DraggedPlace::press);
    connect(fingers, &ReleaseVelocity::lifted, this, &DraggedPlace::lift);
}

double DraggedPlace::value(const char *name) const
{
    return m_flickable->property(name).toDouble();
}

double DraggedPlace::place() const
{
    return value(axisOf(m_orientation).place);
}

// The farthest place (maxXExtent(), qquickflickable.cpp:2097-2101, with vWidth(), :2852-2859)
double DraggedPlace::end() const
{
    const Axis &axis = axisOf(m_orientation);
    const double size = value(axis.size);
    const double content = value(axis.content);
    return std::max(-value(axis.start),
                    (content < 0.0 ? size : content) + value(axis.margin) - size);
}

void DraggedPlace::press()
{
    if (!m_flickable)
        return;
    // A Flickable takes its place with the first finger, and none while it drags
    if ((m_pressed && !m_fingers->wasAlone())
        || m_flickable->property(axisOf(m_orientation).dragging).toBool()) {
        return;
    }
    ++m_presses;
    m_pressed = place();
    m_pressedEnd = end();
    m_pressedMargin = value(axisOf(m_orientation).margin);
    giveUp();
}

void DraggedPlace::lift()
{
    // The window holds back a move until the frame, and hands it on with the lift, after this: the
    // drag may begin with it (qquickdeliveryagent.cpp:1778-1784)
    QMetaObject::invokeMethod(this, [this, press = m_presses] {
        if (press == m_presses)
            m_pressed.reset();
    }, Qt::QueuedConnection);
}

void DraggedPlace::read()
{
    if (m_writing || !m_flickable)
        return;
    const double now = place();
    // The first step of a drag goes there exactly: the way up to it is taken off
    // (dragStartOffset, qquickflickable.cpp:1330-1331, 1384-1385). If this is one, begin() is
    // called before anything else.
    if (m_pressed && std::abs(now - *m_pressed) < nothing
        && std::abs(m_last - *m_pressed) >= nothing) {
        m_steppedBack = true;
        QMetaObject::invokeMethod(this, &DraggedPlace::giveUp, Qt::QueuedConnection);
        if (QQuickWindow *window = m_flickable->window())
            window->installEventFilter(this);
        return;
    }
    m_steppedBack = false;
    m_last = now;
    emit moved();
}

// A frame or an event of a finger may come before the turn of the event loop does, and the drag
// begins in one of them
bool DraggedPlace::eventFilter(QObject *window, QEvent *event)
{
    if (event->type() == QEvent::UpdateRequest || event->isPointerEvent()) {
        window->removeEventFilter(this);
        giveUp();
    }
    return false;
}

// It was no first step
void DraggedPlace::giveUp()
{
    if (!std::exchange(m_steppedBack, false) || !m_flickable)
        return;
    m_last = place();
    emit moved();
}

bool DraggedPlace::canGoBack() const
{
    // The margins are read anew in the drag, the content's size is that of the press
    // (qquickflickable.cpp:1332-1339)
    const Axis &axis = axisOf(m_orientation);
    const double farthest = m_pressedEnd + value(axis.margin) - m_pressedMargin;
    const double nearest = -value(axis.start);
    if (m_last < nearest - nothing || m_last > farthest + nothing)
        return false;
    // at the new end of a shorter content the finger would go past it
    const double now = end();
    return now >= farthest - nothing || m_last < now - nothing;
}

void DraggedPlace::begin()
{
    if (!m_flickable || !m_flickable->property(axisOf(m_orientation).dragging).toBool())
        return;
    m_pressed.reset();
    const bool steppedBack = std::exchange(m_steppedBack, false);
    const bool goesBack = steppedBack && canGoBack();
    if (goesBack) {
        const double seen = m_last;
        const QPointer<DraggedPlace> self(this);
        m_writing = true;
        m_flickable->setProperty(axisOf(m_orientation).place, seen);
        // who listens to the Flickable itself may have deleted either
        if (!self)
            return;
        m_writing = false;
        if (!m_flickable)
            return;
    }
    const double before = std::exchange(m_last, place());
    m_dragBegan = m_last;
    if (steppedBack && std::abs(m_last - before) >= nothing)
        emit moved();
}

} // namespace Material3
