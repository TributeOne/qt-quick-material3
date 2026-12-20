// SPDX-License-Identifier: BSD-3-Clause
// Derived from the Flutter framework 3.47.9, see tooltipcoordinator.h.
// Copyright 2014 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#include "tooltipcoordinator.h"

#include "gesture/pressreplay.h"

#include <QtQuick/QQuickWindow>
#include <QtGui/QEventPoint>
#include <QtGui/QKeyEvent>
#include <QtGui/QKeySequence>
#include <QtGui/QPointingDevice>
#include <QtGui/QTouchEvent>
#include <QtCore/QCoreApplication>
#include <QtCore/QEvent>
#include <QtCore/QList>

namespace Material3 {

namespace {

// Every coordinator there is: the source's tooltips are known to each other through
// statics of RawTooltip (raw_tooltip.dart:475)
QList<TooltipCoordinator *> &coordinators()
{
    static QList<TooltipCoordinator *> list;
    return list;
}

QList<QPointer<TooltipCoordinator>> snapshot()
{
    QList<QPointer<TooltipCoordinator>> copy;
    copy.reserve(coordinators().size());
    for (TooltipCoordinator *coordinator : coordinators())
        copy.append(coordinator);
    return copy;
}

// The item that held the exclusive grab of the last point of a touch screen or a stylus
// that was released
QPointer<QQuickItem> &lastReleaseGrabber()
{
    static QPointer<QQuickItem> grabber;
    return grabber;
}

// Where a mouse was seen last, in the scene of its window
struct MousePlace
{
    QPointer<QQuickWindow> window;
    QPointF scenePosition;
};

MousePlace &lastMousePlace()
{
    static MousePlace place;
    return place;
}

// The window whose last pointer event came from a finger or a stylus
QPointer<QQuickWindow> &lastTouchWindow()
{
    static QPointer<QQuickWindow> window;
    return window;
}

// A mouse or a touch pad: the pointers that hover, which the source's tooltip follows by
// its mouse region and not by its trigger gestures (raw_tooltip.dart:633-641). The rest,
// a touch screen, a stylus or what cannot be told, is the source's trigger devices.
bool hovers(const QPointerEvent *event)
{
    const QPointingDevice *device = event->pointingDevice();
    if (!device)
        return false;
    return device->type() == QInputDevice::DeviceType::Mouse
            || device->type() == QInputDevice::DeviceType::TouchPad;
}

} // namespace

// Watches the windows of active tooltips: their pointer events before Qt Quick delivers
// them, and the key presses that reach their root item because no item with the focus
// took them. A window stays watched once it was; the filter does nothing while no
// tooltip in it is active.
class TooltipWindowWatcher : public QObject
{
public:
    static TooltipWindowWatcher *instance()
    {
        static TooltipWindowWatcher watcher;
        return &watcher;
    }

    void watch(QQuickWindow *window)
    {
        m_windows.removeAll(nullptr);
        for (const QPointer<QQuickWindow> &watched : std::as_const(m_windows)) {
            if (watched == window)
                return;
        }
        m_windows.append(window);
        window->installEventFilter(this);
        window->contentItem()->installEventFilter(this);
    }

protected:
    bool eventFilter(QObject *watched, QEvent *event) override
    {
        if (event->type() == QEvent::KeyPress) {
            // Only the root item has the filter among the items: the press came up to it
            const auto *key = static_cast<QKeyEvent *>(event);
            if (qobject_cast<QQuickItem *>(watched) && key->matches(QKeySequence::Cancel)
                && TooltipCoordinator::dismissAll()) {
                event->accept();
                return true;
            }
            return false;
        }
        if (!event->isPointerEvent())
            return false;
        auto *window = qobject_cast<QQuickWindow *>(watched);
        if (!window)
            return false;
        auto *pointerEvent = static_cast<QPointerEvent *>(event);
        const bool mouse = hovers(pointerEvent);
        const QList<QPointer<TooltipCoordinator>> all = snapshot();
        // position() is the place in the window; before the window has handled a touch, its
        // scenePosition() is the one on the screen (Qt 6.11.3: qguiapplication.cpp,
        // processTouchEvent())
        for (const QEventPoint &point : pointerEvent->points()) {
            if (mouse) {
                lastMousePlace() = { window, point.position() };
                if (lastTouchWindow() == window)
                    lastTouchWindow() = nullptr;
            } else {
                lastTouchWindow() = window;
                auto *grabber = qobject_cast<QQuickItem *>(pointerEvent->exclusiveGrabber(point));
                if (grabber && point.state() == QEventPoint::Released && claims(all, point.id())) {
                    cancel(grabber, pointerEvent, point);
                    grabber = nullptr;
                }
                if (point.state() == QEventPoint::Released)
                    lastReleaseGrabber() = grabber;
            }
            if (point.state() != QEventPoint::Pressed)
                continue;
            for (const QPointer<TooltipCoordinator> &coordinator : all) {
                if (coordinator && coordinator->isActive() && coordinator->target()
                    && coordinator->target()->window() == window)
                    emit coordinator->pressed(point.position(), mouse);
            }
        }
        return false;
    }

private:
    // Tells the item that grabs the released point that its press is canceled, and takes
    // the grab from it, so that the release reaches the handlers only. It is told as Qt
    // tells a canceled touch: an item that takes touch events gets a TouchCancel, one that
    // takes the touch as a mouse (a MouseArea) the ungrab of the mouse. Taking the grab
    // earlier, while the finger is still down, would cancel the passive grabs of the
    // handlers on the target with it (Qt 6.11.3).
    static void cancel(QQuickItem *grabber, QPointerEvent *event, const QEventPoint &point)
    {
        if (grabber->acceptTouchEvents()) {
            QTouchEvent canceled(QEvent::TouchCancel, event->pointingDevice(),
                                 event->modifiers(), { point });
            QCoreApplication::sendEvent(grabber, &canceled);
        } else {
            QEvent ungrab(QEvent::UngrabMouse);
            QCoreApplication::sendEvent(grabber, &ungrab);
        }
        event->setExclusiveGrabber(point, nullptr);
    }

    // Whether a coordinator claimed the point
    static bool claims(const QList<QPointer<TooltipCoordinator>> &all, int pointId)
    {
        for (const QPointer<TooltipCoordinator> &coordinator : all) {
            if (coordinator && coordinator->m_claimedPoint >= 0
                && coordinator->m_claimedPoint == pointId)
                return true;
        }
        return false;
    }

    QList<QPointer<QQuickWindow>> m_windows;
};

TooltipCoordinator::TooltipCoordinator(QObject *parent) : QObject(parent)
{
    coordinators().append(this);
}

TooltipCoordinator::~TooltipCoordinator()
{
    coordinators().removeAll(this);
}

void TooltipCoordinator::setTarget(QQuickItem *target)
{
    if (m_target == target)
        return;
    if (m_target)
        disconnect(m_target, &QQuickItem::windowChanged, this, nullptr);
    m_target = target;
    if (m_target) {
        connect(m_target, &QQuickItem::windowChanged, this, [this] {
            if (m_active)
                watchWindow();
        });
    }
    if (m_active)
        watchWindow();
    emit targetChanged();
}

void TooltipCoordinator::setActive(bool active)
{
    if (m_active == active)
        return;
    m_active = active;
    if (m_active)
        watchWindow();
    emit activeChanged();
}

void TooltipCoordinator::watchWindow()
{
    if (m_target && m_target->window())
        TooltipWindowWatcher::instance()->watch(m_target->window());
}

bool TooltipCoordinator::dismissAll()
{
    bool any = false;
    for (const QPointer<TooltipCoordinator> &coordinator : snapshot()) {
        if (coordinator && coordinator->m_shown) {
            any = true;
            emit coordinator->dismissRequested();
        }
    }
    return any;
}

bool TooltipCoordinator::dismissOthers()
{
    bool any = false;
    for (const QPointer<TooltipCoordinator> &coordinator : snapshot()) {
        if (coordinator && coordinator != this && coordinator->m_shown
            && !coordinator->keptByMouse()) {
            any = true;
            emit coordinator->dismissRequested();
        }
    }
    return any;
}

bool TooltipCoordinator::keptByMouse() const
{
    if (!m_hovering || !m_target)
        return false;
    const MousePlace &place = lastMousePlace();
    if (!place.window || place.window != m_target->window())
        return true;
    return m_target->contains(m_target->mapFromScene(place.scenePosition));
}

bool TooltipCoordinator::touchWasLast() const
{
    return m_target && m_target->window() && lastTouchWindow() == m_target->window();
}

bool TooltipCoordinator::pressGivenAgain()
{
    return PressReplay::isRunning();
}

bool TooltipCoordinator::releaseTaken() const
{
    QQuickItem *grabber = lastReleaseGrabber();
    return grabber && m_target && (grabber == m_target || m_target->isAncestorOf(grabber));
}

} // namespace Material3
