// SPDX-License-Identifier: BSD-3-Clause
// Derived from material-components-android 1.14.0, AndroidX customview 1.2.0, the Android
// framework and the Flutter framework, see swipearea.h.
// The copyright lines of the files it is derived from:
// Copyright 2025 The Android Open Source Project (mdc-android: listitem/ListItemLayout.java)
// Copyright 2018 The Android Open Source Project (androidx customview: ViewDragHelper.java)
// Copyright (C) 2006 The Android Open Source Project (android frameworks/base:
//     ViewConfiguration.java, View.java, ViewGroup.java, FrameLayout.java)
// Used under the Apache License 2.0, see THIRD_PARTY_NOTICES.md. Copyright 2014 The Flutter
// Authors. Used under the BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt integration and
// all changes are part of this project (BSD-3-Clause, see LICENSE).

#include "swipearea.h"
#include "swipemotion.h"
#include "gesture/pressreplay.h"

#include <QtQuick/QQuickWindow>
#include <QtGui/QMouseEvent>
#include <QtGui/QPointingDevice>
#include <QtGui/QPointerEvent>
#include <QtCore/QCoreApplication>
#include <QtCore/QList>

#include <algorithm>

namespace Material3 {

// What a window was given of the fingers, as the window had it, before its items did: the last
// press and lift, and the moves since the press. A held press goes to the window again as it
// came (SwipeInput::replay()). An item has its events in its own coordinates and the window
// takes the position of a touch point as the place in the scene; Qt has no public way to give a
// point another position, and a copy (QEvent::clone()) of the window's own event keeps the one
// it needs. One for each window, as long as the window exists, made by its first row.
//
// A press that is itself given again (not spontaneous: sent by a program, as an outer
// scroller's held press or this row's own) is not held: a second 100 ms would add up with the
// first, and the content would show pressed only after both.
//
// The moves are here because Qt Quick gives an item one move a frame, the last (its touch
// compression, Qt 6.11.3: QQuickDeliveryAgentPrivate::compressTouchEvent()): after a frame of
// more than 40 ms the two moves the item knows are further apart than a pointer may rest, and
// the fling would count as stopped. Android gives a view the moves that came during a frame
// together, each with its own time (android frameworks/native android-16.0.0_r1: libs/input/
// InputConsumer.cpp:278-313), and its tracker has them all (VelocityTracker.cpp:344-356).
//
// Most fingers never touch a row, and nothing takes their moves; on iOS each stroke has an id of
// its own (Qt 6.11.3: quiview.mm, nextTouchId). So a press drops what is not newer than itself of
// its own id and of every finger that is not down any more, which the event does not have. Its
// time says what is newer, not QEvent::spontaneous(): every touch in a QQuickWidget is sent, and
// a held press that is given again keeps the moves since the finger's press. Not at the lift: the
// row has the move that Qt Quick held back only after the window had the lift.
class TouchRecord : public QObject
{
public:
    static TouchRecord *of(QQuickWindow *window, bool make)
    {
        if (!window)
            return nullptr;
        for (QObject *child : window->children()) {
            if (auto *record = dynamic_cast<TouchRecord *>(child))
                return record;
        }
        if (!make)
            return nullptr;
        auto *record = new TouchRecord(window);
        window->installEventFilter(record);
        return record;
    }

    // The window's press of one finger alone that began the given one, once
    std::unique_ptr<QTouchEvent> takePress(int pointId, quint64 timestamp)
    {
        if (!m_press || !m_pressSpontaneous || m_press->pointCount() != 1
            || m_press->point(0).id() != pointId || m_press->timestamp() != timestamp)
            return {};
        return std::move(m_press);
    }
    // The window's event that lifted the given finger, once
    std::unique_ptr<QTouchEvent> takeLift(int pointId)
    {
        const QEventPoint *point = m_lift ? m_lift->pointById(pointId) : nullptr;
        if (!point || point->state() != QEventPoint::Released)
            return {};
        return std::move(m_lift);
    }

    struct Move
    {
        int pointId;
        qint64 time;
        // in the scene
        QPointF position;
    };
    // The moves of the given finger that were not taken yet, the oldest first, up to the time of
    // the event the row has. A later one waits for its own: an event in which another finger is
    // pressed or lifted is here before Qt Quick delivers the move it held back until then
    // (handleTouchEvent()).
    QList<Move> takeMoves(int pointId, qint64 until)
    {
        QList<Move> taken;
        m_moves.removeIf([&](const Move &move) {
            if (move.pointId != pointId || move.time > until)
                return false;
            taken.append(move);
            return true;
        });
        return taken;
    }

    qsizetype keptMoves() const { return m_moves.size(); }

protected:
    bool eventFilter(QObject *, QEvent *event) override
    {
        switch (event->type()) {
        case QEvent::TouchBegin:
        case QEvent::TouchUpdate:
        case QEvent::TouchEnd: {
            auto *touch = static_cast<QTouchEvent *>(event);
            if (event->type() == QEvent::TouchBegin) {
                m_press.reset(touch->clone());
                m_pressSpontaneous = event->spontaneous();
            }
            if (touch->touchPointStates().testFlag(QEventPoint::Released))
                m_lift.reset(touch->clone());
            for (const QEventPoint &point : touch->points())
                addMove(point, touch);
            break;
        }
        default:
            break;
        }
        return false;
    }

private:
    using QObject::QObject;

    void addMove(const QEventPoint &point, QTouchEvent *touch)
    {
        if (point.state() == QEventPoint::Pressed) {
            m_moves.removeIf([&](const Move &move) {
                return move.time <= qint64(point.timestamp())
                        && (move.pointId == point.id() || !touch->pointById(move.pointId));
            });
        }
        if (point.state() != QEventPoint::Updated)
            return;
        // the tracker looks at no more than its last ones; no row may be there to take them
        const auto same = [&](const Move &move) { return move.pointId == point.id(); };
        if (std::count_if(m_moves.cbegin(), m_moves.cend(), same) >= PointerVelocity::historySize)
            m_moves.erase(std::find_if(m_moves.cbegin(), m_moves.cend(), same));
        // its place in the window is the scene's (SwipeInput::replay())
        m_moves.append({ point.id(), qint64(point.timestamp()), point.position() });
    }

    QList<Move> m_moves;
    std::unique_ptr<QTouchEvent> m_press;
    bool m_pressSpontaneous = false;
    std::unique_ptr<QTouchEvent> m_lift;
};

qsizetype keptMoves(QQuickWindow *window)
{
    const TouchRecord *record = TouchRecord::of(window, false);
    return record ? record->keptMoves() : 0;
}

static bool isTouchEvent(const QEvent *event)
{
    switch (event->type()) {
    case QEvent::TouchBegin:
    case QEvent::TouchUpdate:
    case QEvent::TouchEnd:
    case QEvent::TouchCancel:
        return true;
    default:
        return false;
    }
}

static bool isMouseEvent(const QEvent *event)
{
    switch (event->type()) {
    case QEvent::MouseButtonPress:
    case QEvent::MouseMove:
    case QEvent::MouseButtonRelease:
        return true;
    default:
        return false;
    }
}

SwipeInput::SwipeInput(SwipeArea *area) : m_area(area)
{
    // No grab before the drag: in a list the row keeps the touch only once it went 18 pixels
    // sideways, and a slanted move or one that turns up or down before that is the list's, as
    // on Android, where the list around the row checks its own slop first on each event (the
    // order of Android's views, not a rule of the library). Kept early, as Switch and Slider do,
    // a slanted move went to the row, and a touch that began sideways and turned vertical
    // stayed with it and moved neither.
    setKeepsEarly(false);
    // A mouse's press becomes a drag after the origin's touch slop of 8 (android frameworks/base
    // 1cdfff555f4a: core/java/android/view/ViewConfiguration.java:191), and only one that went
    // more sideways than up or down by then: a click that wobbles a pixel or two stays a click,
    // and a mouse's drag of a list that wobbles stays the list's. A finger's stays the style's 18
    // (DragFilter), the distance of the scrollers around the row.
    setPreciseDrag(8.0, true);
}

SwipeInput::~SwipeInput() = default;

bool SwipeInput::eventFilter(QObject *, QEvent *)
{
    // DragFilter watches its control with an event filter. The area has its own events in its
    // handlers (filterOwn()) and those of the items inside it in childMouseEventFilter()
    // (filterChild()), so the filter lets every event pass.
    return false;
}

bool SwipeInput::filterChild(QQuickItem *item, QPointerEvent *event)
{
    // the held press and its lift go to the item now; a press handed on goes past the items in
    // the row (handOn()): kept from them, not taken, so that Qt goes on to what lies behind
    if (m_replaying) {
        if (m_handingOn && event->type() == QEvent::TouchBegin) {
            event->setAccepted(false);
            return true;
        }
        return false;
    }
    if (event->type() == QEvent::TouchCancel) {
        lose();
        return false;
    }
    if (isBusy()) {
        const QEventPoint *point =
                isTouch() ? event->pointById(pointId()) : &event->point(0);
        const auto *grabber = point ? qobject_cast<QQuickItem *>(event->exclusiveGrabber(*point))
                                    : nullptr;
        // what keeps its grab itself keeps it, as a Flickable leaves it to it
        if (grabber && grabber != m_area
            && (isTouch() ? grabber->keepTouchGrab() : grabber->keepMouseGrab())) {
            abort();
            return false;
        }
    }
    const bool followed = isBusy();
    if (handle(event))
        return true;
    if (!followed && hold(item, event)) {
        // kept from the item: the area takes the grab (QQuickItem::childMouseEventFilter())
        event->accept();
        return true;
    }
    return false;
}

void SwipeInput::filterOwn(QPointerEvent *event)
{
    if (event->type() == QEvent::TouchCancel) {
        lose();
        return;
    }
    const QEventPoint *point = m_held ? event->pointById(pointId()) : nullptr;
    if (point && point->state() == QEventPoint::Released) {
        // A lift before the timeout: the press, then the lift, as a tap (View.java's
        // ACTION_UP of a prepressed view sets the pressed state and clicks). Without the
        // window's lift the item would stay pressed: then it has neither.
        // A finger that went past a tap's 18 first (Strayed) taps nothing: the press is dropped.
        TouchRecord *record = TouchRecord::of(m_area->window(), false);
        const std::unique_ptr<QTouchEvent> lift = record ? record->takeLift(pointId()) : nullptr;
        const bool tap = state() == Pressed;
        handle(event);
        // a handler of the tap may delete the row: nothing of it is touched then
        const QPointer<SwipeArea> area = m_area;
        if (lift && tap)
            replay(lift.get());
        if (area)
            drop();
        return;
    }
    handle(event);
}

bool SwipeInput::hold(QQuickItem *item, QPointerEvent *event)
{
    if (event->type() != QEvent::TouchBegin || !isBusy() || !isTouch() || state() != Pressed)
        return false;
    const QEventPoint *point = event->pointById(pointId());
    if (!point || point->state() != QEventPoint::Pressed || !item
        || DragFilter::followsItsDrag(item, m_area, point->scenePosition()))
        return false;
    TouchRecord *record = TouchRecord::of(m_area->window(), true);
    std::unique_ptr<QTouchEvent> press = record->takePress(pointId(), event->timestamp());
    if (!press)
        return false;
    m_held = std::move(press);
    m_heldFor = item;
    m_tapTimer.start();
    MotionClock::run(this);
    return true;
}

void SwipeInput::advance(double milliseconds)
{
    double excess = 0.0;
    // still pressed: no drag began, no stray past the slop, no one took the touch
    if (m_tapTimer.advance(milliseconds, &excess) && m_held && state() == Pressed)
        replay();
}

// Two decisions with the same way from the press. The tap is lost by its length, in any
// direction (DragFilter's Strayed, flutter: gestures/recognizer.dart:721-737; Android's view
// drops a prepressed tap as the finger leaves it, View.java's ACTION_MOVE, pointInView() with
// the touch slop, removeTapCallback()): the press is never the content's then. Whether the
// touch is handed on is the drag's direction (handle(), DragFilter::mayDragAlong()), checked on
// each move from that one on: a way that goes more up or down than sideways, or any way on a
// row that cannot be swiped, is not the row's. A way at least as sideways as up or down may
// still become the row's drag a move later, more than 18 sideways (a slow swipe that drifts a
// little at the slop), and stays held until then or until it turns.
//
// Handed on, the press is not lost to what lies behind the row. Held with the area's grab, no
// handler behind the row and no one around it had it (Qt ends a press's delivery where a
// filtering parent takes it): a drag handler of a bottom sheet or of the app around the row,
// which a finger that moves at once is meant for. The press goes to the window again, passing
// the row's items, and the moves after it go on as Qt delivers them. A list around the row that
// scrolls takes the touch before this, at its own distance, as ever (lose()).
void SwipeInput::tapLost()
{
    if (!m_held || !isTouch())
        drop();
}

void SwipeInput::handOn()
{
    m_handingOn = true;
    const QPointer<SwipeArea> area = m_area;
    replay();
    if (!area)
        return;
    m_handingOn = false;
    // the touch is not the row's any more
    abort();
}

void SwipeInput::replay(QTouchEvent *lift)
{
    std::unique_ptr<QTouchEvent> press = std::move(m_held);
    m_tapTimer.stop();
    const QPointer<QQuickWindow> window = m_area->window();
    // the item it was for may have gone, or have been hidden or disabled, meanwhile: the area
    // keeps the touch then, as it would have kept a press nothing took. A press handed on is
    // for what lies behind the row, whatever became of the item.
    if (!press || !window)
        return;
    if (!m_handingOn
        && (!m_heldFor || !m_area->isAncestorOf(m_heldFor) || !m_heldFor->isVisible()
            || !m_heldFor->isEnabled()))
        return;
    m_replaying = true;
    QEventPoint &point = press->point(0);
    // The area lets go of the grab it took with the press, which goes to the window as a fresh
    // one, and the window finds the item for it as ever. The copy is sent, not posted by the
    // system: QEvent::spontaneous() is false, the mark by which an event filter of the window
    // or of the application tells it from a finger's press; its timestamp is the original
    // press's. Sent to the window, it first delivers a move that Qt Quick kept back for the
    // next frame, which no item has the grab for then (a lost sample, no more: places are
    // absolute). A handler of the press or the tap may delete the row: nothing of it is
    // touched then.
    //
    // The grabs of the point are let go of first, through an event of their own: the device
    // keeps them by the point's id, whichever event asks. Qt takes the passive grabs of a
    // pressed point from the pointer handlers that have them at every press (Qt 6.11.3:
    // QQuickWindow::event()), so a handler that had the finger's press before the row held it
    // (a tooltip's PointHandler on a button) loses its grab here or with the press, and has it
    // again as the press reaches it. Where Qt takes it, it moves the place of the point it
    // tells the handler with to the handler's item (QQuickDeliveryAgentPrivate::
    // onGrabChanged(), a copy of the point that shares its data); on the copy of the window's
    // event that place is the one the window reads the press at, before it has its scene place
    // (translateTouchEvent()), and the press would land beside the item. Taken here, through
    // the event of its own, nothing of the copy is moved, and the press finds no passive grab
    // left to take. The handler is inactive for that moment and active again in the same
    // turn: PressReplay marks the moment, and a tooltip keeps the time of its long press from
    // the finger's press through it (gesture/pressreplay.h, Tooltip.qml).
    const QPointer<SwipeArea> area = m_area;
    {
        const PressReplay replaying;
        // the place in the window is the scene's: the copy's scenePosition() is still the
        // screen's here (QGuiApplicationPrivate::processTouchEvent())
        QTouchEvent grabs(QEvent::TouchUpdate, press->pointingDevice(), press->modifiers(),
                          { QEventPoint(point.id(), QEventPoint::Stationary, point.position(),
                                        point.globalPosition()) });
        QEventPoint &held = grabs.point(0);
        if (grabs.exclusiveGrabber(held) == m_area)
            grabs.setExclusiveGrabber(held, nullptr);
        grabs.clearPassiveGrabbers(held);
        // what the grabs told may have taken the row or the window away
        if (window && area)
            QCoreApplication::sendEvent(window, press.get());
    }
    if (!area)
        return;
    if (lift && window) {
        QCoreApplication::sendEvent(window, lift);
        if (!area)
            return;
    }
    m_replaying = false;
    // The row follows the press on only while the area, or an item inside it, has its grab: a
    // press that went to an item outside the row (a popup opened meanwhile, another item under
    // the place now) or to no one (a row that cannot be swiped, whose item ignored it) is over
    // for the row, which the muted grab watch did not tell it
    const auto *grabber = qobject_cast<QQuickItem *>(press->exclusiveGrabber(point));
    if (isBusy() && !(grabber && (grabber == m_area || m_area->isAncestorOf(grabber))))
        abort();
}

void SwipeInput::drop()
{
    m_held.reset();
    m_heldFor.clear();
    m_tapTimer.stop();
}

void SwipeInput::abort()
{
    drop();
    DragFilter::abort();
}

bool SwipeInput::handle(QPointerEvent *event)
{
    const bool touch = isTouchEvent(event);
    if (!touch && !isMouseEvent(event))
        return false;
    const bool begins = touch ? event->type() == QEvent::TouchBegin
                              : event->type() == QEvent::MouseButtonPress;
    if (!touch && static_cast<QMouseEvent *>(event)->button() != Qt::LeftButton
        && event->type() != QEvent::MouseMove) {
        // another button says nothing about this press
        return false;
    }
    if (begins) {
        // One pointer at a time: a second finger, or a mouse during a finger, is no new press
        // of the row. A press is followed until it ends, wherever it goes (watch()).
        if (isBusy())
            return false;
        for (const QEventPoint &point : event->points()) {
            if (point.state() != QEventPoint::Pressed)
                continue;
            const QPointF place = m_area->mapFromScene(point.scenePosition());
            press(event, point, touch, place);
            m_tracker.press(qint64(point.timestamp()), place.x());
            watch(event->pointingDevice());
            break;
        }
        return false;
    }
    if (!isBusy() || isTouch() != touch)
        return false;
    const QEventPoint *point = touch ? event->pointById(pointId()) : &event->point(0);
    if (!point)
        return false;
    const QPointF place = m_area->mapFromScene(point->scenePosition());
    m_event = event;
    if (point->state() == QEventPoint::Released) {
        // Android's VelocityTracker from the events' times and the places along the row, also
        // in a turned parent (SwipeVelocity), not Qt's estimate (QEventPoint::velocity()), which
        // jumps from event to event on a phone
        m_velocity = m_tracker.release(qint64(point->timestamp()));
        releaseAt(place);
    } else if (point->state() == QEventPoint::Updated) {
        // a finger's moves since the last one the row had, then this one, which is the last of
        // them (one at the same time replaces it)
        TouchRecord *record = touch ? TouchRecord::of(m_area->window(), false) : nullptr;
        if (record) {
            const qint64 until = qint64(point->timestamp());
            for (const TouchRecord::Move &move : record->takeMoves(pointId(), until))
                m_tracker.move(move.time, m_area->mapFromScene(move.position).x());
        }
        m_tracker.move(qint64(point->timestamp()), place.x());
        moveTo(place);
        // past a tap's slop on a way that the row's drag does not go: handed on (tapLost())
        if (m_held && state() == Strayed && !mayDragAlong(place)) {
            m_event = nullptr;
            handOn();
            return false;
        }
    }
    m_event = nullptr;
    return event->exclusiveGrabber(*point) == m_area;
}

void SwipeInput::grabKept()
{
    // The drag, or a finger that goes sideways, is the row's: the area takes the grab from
    // the item inside it that has it, which tells canceled() (QQuickAbstractButton)
    if (!m_event)
        return;
    const QEventPoint *point = isTouch() ? m_event->pointById(pointId()) : &m_event->point(0);
    if (point && m_event->exclusiveGrabber(*point) != m_area)
        m_event->setExclusiveGrabber(*point, m_area);
}

// The press may go to another item than the row and its content without an event of the row:
// a Flickable takes it from the content, the system cancels it, it ends on an item that took it.
// The device says so (QPointingDevice::grabChanged()): the row lets the press go then, as it
// would have at its end.
void SwipeInput::watch(const QPointingDevice *device)
{
    QObject::disconnect(m_watch);
    if (!device)
        return;
    m_watch = QObject::connect(device, &QPointingDevice::grabChanged, this,
                               [this](QObject *grabber, QPointingDevice::GrabTransition transition,
                                      const QPointerEvent *, const QEventPoint &point) {
                                   if (m_replaying || !isBusy() || point.id() != pointId())
                                       return;
                                   if (transition == QPointingDevice::UngrabExclusive) {
                                       lose();
                                       return;
                                   }
                                   if (transition != QPointingDevice::GrabExclusive)
                                       return;
                                   const auto *item = qobject_cast<QQuickItem *>(grabber);
                                   if (grabber != m_area && !(item && m_area->isAncestorOf(item)))
                                       lose();
                               });
}

void SwipeInput::lose()
{
    // the area lets go of the held press itself
    if (m_replaying || !isBusy())
        return;
    const bool dragging = state() == Dragging;
    abort();
    if (dragging) {
        // This project's choice where the source is silent: a release without a velocity,
        // which decides by the place alone (swipearea.h)
        m_area->setDragging(false);
        emit m_area->dragEnded(0.0);
    }
}

bool SwipeInput::pressBegan(const QPointF &)
{
    return m_area->isInteractive();
}

bool SwipeInput::dragBegan(const QPointF &place)
{
    // the held press was never the item's
    drop();
    // the way up to here does not count (ViewDragHelper.java:1151-1173)
    m_lastX = place.x();
    m_area->setDragging(true);
    emit m_area->dragStarted();
    return false;
}

bool SwipeInput::dragMoved(const QPointF &place)
{
    const double delta = place.x() - m_lastX;
    m_lastX = place.x();
    if (delta != 0.0)
        emit m_area->dragMoved(delta);
    return false;
}

bool SwipeInput::dragEnded(const QPointF &place)
{
    dragMoved(place);
    m_area->setDragging(false);
    emit m_area->dragEnded(SwipeMotion::flingVelocity(m_velocity));
    return false;
}

SwipeArea::SwipeArea(QQuickItem *parent) : QQuickItem(parent), m_input(this)
{
    setAcceptTouchEvents(true);
    setAcceptedMouseButtons(Qt::LeftButton);
    setFiltersChildMouseEvents(true);
    m_input.setControl(this);
}

SwipeArea::~SwipeArea()
{
    m_input.setControl(nullptr);
}

void SwipeArea::setInteractive(bool interactive)
{
    if (m_interactive == interactive)
        return;
    m_interactive = interactive;
    emit interactiveChanged();
}

void SwipeArea::setTapTimeout(int milliseconds)
{
    if (tapTimeout() == milliseconds)
        return;
    m_input.setTapTimeout(milliseconds);
    emit tapTimeoutChanged();
}

void SwipeArea::setDragging(bool dragging)
{
    if (m_dragging == dragging)
        return;
    m_dragging = dragging;
    emit draggingChanged();
}

// The window's record of the touches is there before the first press
void SwipeArea::itemChange(ItemChange change, const ItemChangeData &value)
{
    if (change == ItemSceneChange)
        TouchRecord::of(value.window, true);
    QQuickItem::itemChange(change, value);
}

bool SwipeArea::childMouseEventFilter(QQuickItem *item, QEvent *event)
{
    if (!isTouchEvent(event) && !isMouseEvent(event))
        return false;
    return m_input.filterChild(item, static_cast<QPointerEvent *>(event));
}

// A press that nothing in the row takes comes to the area, which may drag it
void SwipeArea::touchEvent(QTouchEvent *event)
{
    if (event->type() == QEvent::TouchBegin && !m_interactive) {
        event->ignore();
        return;
    }
    m_input.filterOwn(event);
    event->accept();
}

void SwipeArea::mousePressEvent(QMouseEvent *event)
{
    if (!m_interactive || event->button() != Qt::LeftButton) {
        event->ignore();
        return;
    }
    m_input.filterOwn(event);
    event->accept();
}

void SwipeArea::mouseMoveEvent(QMouseEvent *event)
{
    m_input.filterOwn(event);
    event->accept();
}

void SwipeArea::mouseReleaseEvent(QMouseEvent *event)
{
    m_input.filterOwn(event);
    event->accept();
}

void SwipeArea::touchUngrabEvent()
{
    m_input.lose();
}

void SwipeArea::mouseUngrabEvent()
{
    m_input.lose();
}

} // namespace Material3
