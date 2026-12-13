// SPDX-License-Identifier: BSD-3-Clause
// Derived from the Flutter framework, see scrollbarinput.h.
// Copyright 2014 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#include "scrollbarinput.h"

#include "ink/moduleitem_p.h"
#include "motion/easings.h"
#include "scrollbarlook.h"

#include <QtGui/QMouseEvent>
#include <QtGui/QTouchEvent>

#include <cmath>

namespace Material3 {

// Curves.easeInOut (SB:1886; flutter: animation/curves.dart)
static constexpr Cubic pageCurve { 0.42, 0.0, 0.58, 1.0 };

// QQuickScrollBar::SnapMode of Qt's templates, whose class is private
enum SnapMode { NoSnap, SnapAlways, SnapOnRelease };

ScrollbarInput::ScrollbarInput(ScrollbarLook *look, QQuickItem *bar)
    : QQuickItem(bar), m_look(look), m_bar(bar)
{
    setAcceptedMouseButtons(Qt::LeftButton);
    setAcceptTouchEvents(true);
    // no Flickable takes a press of the bar, as with Qt's own one
    setKeepMouseGrab(true);
    setKeepTouchGrab(true);

    m_finger = createModuleItem("ScrollbarFinger", look, {});
    if (!m_finger)
        return;
    // its handler would have it take every button
    m_finger->setAcceptedMouseButtons(Qt::NoButton);
    m_finger->setParentItem(bar);
    m_finger->stackBefore(this);
    connect(m_finger, SIGNAL(pressed(QPointF)), this, SLOT(fingerPressed(QPointF)));
    connect(m_finger, SIGNAL(dragged(QPointF)), this, SLOT(fingerDragged(QPointF)));
    connect(m_finger, SIGNAL(released()), this, SLOT(fingerReleased()));
}

void ScrollbarInput::setAreas(const QRectF &track, const QRectF &thumb)
{
    setPosition(track.topLeft() + m_look->position());
    setSize(track.size());
    if (!m_finger)
        return;
    const QRectF finger = Scrollbar::touchArea(thumb);
    m_finger->setPosition(finger.topLeft() + m_look->position());
    m_finger->setSize(finger.size());
    m_finger->setProperty("vertical", m_look->isVertical());
}

void ScrollbarInput::itemChange(ItemChange change, const ItemChangeData &value)
{
    if (change == ItemVisibleHasChanged) {
        if (m_finger)
            m_finger->setVisible(value.boolValue);
        if (!value.boolValue)
            letGo();
    }
    QQuickItem::itemChange(change, value);
}

QPointF ScrollbarInput::inLook(const QPointF &point) const
{
    return point + position() - m_look->position();
}

double ScrollbarInput::along(const QPointF &place) const
{
    return m_look->isVertical() ? inLook(place).y() : inLook(place).x();
}

// Returns whether the press is the bar's
bool ScrollbarInput::press(const QPointF &place, bool touch)
{
    const QPointF at = inLook(place);
    const Scrollbar::Geometry geometry = m_look->barGeometry();
    if (!geometry.track.contains(at))
        return false;
    m_page.running = false;
    m_pressed = along(place);
    if ((touch ? Scrollbar::touchArea(geometry.thumb) : geometry.thumb).contains(at)) {
        // the thumb of iOS grows from the press on (SB:1977-1979; cupertino_ui:
        // scrollbar.dart:210-216)
        m_look->setGrabbed(true);
        beginDrag();
        return true;
    }
    m_state = OnTrack;
    m_bar->setProperty("pressed", true);
    if (!m_look->isCupertino()) // cupertino_ui: scrollbar.dart:236-241
        page(m_pressed);
    return true;
}

void ScrollbarInput::fingerPressed(const QPointF &place)
{
    // one on the track is here already
    if (m_state != Idle)
        return;
    m_page.running = false;
    m_state = Beside;
    m_pressed = along(mapFromScene(place));
    m_look->setGrabbed(true);
}

void ScrollbarInput::fingerDragged(const QPointF &place)
{
    if (m_state == Beside)
        beginDrag();
    if (m_state == Dragging && m_pointId < 0)
        dragTo(along(mapFromScene(place)));
}

void ScrollbarInput::fingerReleased()
{
    if (m_state == Beside || (m_state == Dragging && m_pointId < 0))
        release();
}

// handleThumbPressStart (SB:1727-1750)
void ScrollbarInput::beginDrag()
{
    m_state = Dragging;
    m_drag = { m_pressed, m_pressed, m_look->barGeometry().offset };
    m_bar->setProperty("pressed", true);
    m_look->setDragged(true);

    // position.hold() (SB:1719). A list past its end is left to its spring until the thumb moves
    const Scrollbar::Metrics metrics = m_look->metrics();
    if (metrics.place < 0.0 || metrics.place > metrics.extent())
        return;
    constexpr double hardly = 1.0 / 128;
    write(metrics.place + (metrics.place + hardly <= metrics.extent() ? hardly : -hardly), false);
    write(metrics.place, false);
}

void ScrollbarInput::dragTo(double pointer)
{
    if (pointer == m_drag.last)
        return;
    // while it snaps the list is seldom where the thumb would be
    const bool snaps = m_bar->property("snapMode").toInt() == SnapAlways;
    write(Scrollbar::draggedPlace(m_look->barGeometry(), m_look->metrics(), m_drag, pointer,
                                  !snaps),
          snaps);
    m_drag.last = pointer;
}

void ScrollbarInput::release()
{
    if (m_state == Dragging && m_bar->property("snapMode").toInt() != NoSnap)
        write(m_look->metrics().place, true);
    letGo();
}

void ScrollbarInput::letGo()
{
    if (m_state == Idle)
        return;
    m_state = Idle;
    m_pointId = -1;
    m_look->setGrabbed(false);
    m_look->setDragged(false);
    m_bar->setProperty("pressed", false);
}

void ScrollbarInput::write(double place, bool snap)
{
    const Scrollbar::Metrics metrics = m_look->metrics();
    double position = place / metrics.content;
    // QQuickScrollBarPrivate::snapPosition() of Qt's template
    const double step = m_bar->property("stepSize").toDouble() * metrics.extent() / metrics.content;
    if (snap && step > 0.0)
        position = std::round(position / step) * step;
    m_bar->setProperty("position", position);
    m_written = m_look->metrics().place;
}

// handleTrackTapDown (SB:1850-1888)
void ScrollbarInput::page(double pointer)
{
    const Scrollbar::Geometry geometry = m_look->barGeometry();
    const double start = m_look->isVertical() ? geometry.thumb.top() : geometry.thumb.left();
    const Scrollbar::Metrics metrics = m_look->metrics();
    m_pageFrom = metrics.place;
    m_pageTo = Scrollbar::pagedPlace(metrics, pointer > start);
    if (m_pageTo == m_pageFrom)
        return;
    m_written = m_pageFrom;
    m_page.setValue(0.0);
    m_page.run(true);
    MotionClock::run(this);
}

void ScrollbarInput::advance(double milliseconds)
{
    if (!m_page.running)
        return;
    // Somebody else has the list now. A Flickable puts its content on a whole pixel at times
    if (std::abs(m_look->metrics().place - m_written) >= 1.0) {
        m_page.running = false;
        return;
    }
    m_page.advance(milliseconds);
    const double way = pageCurve.transform(m_page.value);
    write(m_pageFrom + (m_pageTo - m_pageFrom) * way,
          !m_page.running && m_bar->property("snapMode").toInt() != NoSnap);
}

void ScrollbarInput::mousePressEvent(QMouseEvent *event)
{
    event->setAccepted(m_state == Idle && press(event->position(), false));
    m_pointId = event->isAccepted() ? event->point(0).id() : -1;
}

void ScrollbarInput::mouseMoveEvent(QMouseEvent *event)
{
    if (m_state == Dragging)
        dragTo(along(event->position()));
}

void ScrollbarInput::mouseReleaseEvent(QMouseEvent *)
{
    if (m_pointId >= 0)
        release();
}

// The second press was one already
void ScrollbarInput::mouseDoubleClickEvent(QMouseEvent *event)
{
    event->accept();
}

void ScrollbarInput::mouseUngrabEvent()
{
    if (m_pointId >= 0)
        letGo();
}

void ScrollbarInput::touchUngrabEvent()
{
    if (m_pointId >= 0)
        letGo();
}

void ScrollbarInput::touchEvent(QTouchEvent *event)
{
    if (event->type() == QEvent::TouchCancel) {
        letGo();
        return;
    }
    if (m_state != Idle) {
        // of a second finger the bar takes nothing
        const QEventPoint *point = m_pointId >= 0 ? event->pointById(m_pointId) : nullptr;
        event->setAccepted(point);
        if (!point)
            return;
        if (point->state() == QEventPoint::Released)
            release();
        else if (m_state == Dragging)
            dragTo(along(point->position()));
        return;
    }
    event->ignore();
    for (const QEventPoint &point : event->points()) {
        if (point.state() == QEventPoint::Pressed && press(point.position(), true)) {
            m_pointId = point.id();
            event->accept();
            return;
        }
    }
}

} // namespace Material3
