// SPDX-License-Identifier: BSD-3-Clause
// Derived from the Flutter framework 3.47.9, see reorderarea.h.
// Copyright 2014 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#include "reorderarea.h"
#include "reorderabledragstartlistener.h"
#include "motion/itemseen.h"

#include <QtCore/QAbstractItemModel>
#include <QtCore/QScopeGuard>
#include <QtCore/QScopedValueRollback>
#include <QtGui/QGuiApplication>
#include <QtGui/QMouseEvent>
#include <QtGui/QStyleHints>
#include <QtQml/QQmlContext>
#include <QtQml/QQmlInfo>
#include <QtQml/qqml.h>
#include <QtQuick/QQuickRenderControl>
#include <QtQuick/QQuickWindow>

#include <algorithm>
#include <cmath>
#include <utility>

namespace Material3 {

// Curves.easeOut (flutter: animation/curves.dart:1632)
static constexpr Cubic easeOut { 0.0, 0.0, 0.58, 1.0 };

// ListView.Contain
static constexpr int containMode = 4;

namespace {

// The areas that wait whether a press begins a drag. In a list that lies in a row of another
// one both wait for the same press, and the inner one gets it, as in the source's arena, where
// the recognizers that are deeper in the tree are first.
QList<ReorderArea *> &waitingAreas()
{
    static QList<ReorderArea *> areas;
    return areas;
}

// The classes of the views are private, so their attached object is found by the view's meta
// object (as motion/itemseen.cpp does)
QObject *attachedToRow(QQuickItem *list, QQuickItem *row)
{
    if (!list || !row)
        return nullptr;
    for (const QMetaObject *type = list->metaObject(); type; type = type->superClass()) {
        const QQmlAttachedPropertiesFunc function = qmlAttachedPropertiesFunction(list, type);
        QObject *attached = function ? qmlAttachedPropertiesObject(row, function, false) : nullptr;
        if (attached && attached->metaObject()->indexOfProperty("delayRemove") >= 0)
            return attached;
    }
    return nullptr;
}

// False for a list that its app has given up. A Loader that is turned off clears the context of its
// item at once and deletes the item later (6.11.3: qquickloader.cpp, setActive()). A list of this
// type that was scrolled between the two crashed in ~QQuickItemView() when it was deleted.
bool isInUse(const QQuickItem *list)
{
    const QQmlContext *context = list ? qmlContext(list) : nullptr;
    return list && (!context || context->isValid());
}

// The window a person has before them: that of the widget for a QQuickWidget, whose own window is
// never shown and never the active one (as motion/itemseen.cpp asks)
QWindow *shownWindow(QQuickWindow *window)
{
    QWindow *shownIn = QQuickRenderControl::renderWindowFor(window);
    return shownIn ? shownIn : window;
}

// Whether the list has the transition and runs it (6.11.3: qquickitemviewtransition.cpp:135-163)
bool runsTransition(const QQuickItem *list, const char *name)
{
    const QObject *transition = list->property(name).value<QObject *>();
    return transition && transition->property("enabled").toBool();
}

// The classes of the pointer handlers are private; no other type has this property
bool isPointerHandler(const QObject *object)
{
    return object && object->metaObject()->indexOfProperty("grabPermissions") >= 0;
}

} // namespace

ReorderSlot::ReorderSlot(ReorderArea *area) : m_area(area) { }

// Qt gives an item in the row that knows a mouse only the finger as one, and takes the grab as that
// of a mouse then
void ReorderSlot::mouseUngrabEvent()
{
    touchUngrabEvent();
}

void ReorderSlot::touchUngrabEvent()
{
    if (m_area && !m_area->keepsGrab(this))
        m_area->grabLost(nullptr);
}

ReorderArea::ReorderArea(QQuickItem *parent) : QQuickItem(parent), m_motion(this)
{
    setAcceptedMouseButtons(Qt::LeftButton);
    setAcceptTouchEvents(true);
    m_timer.duration = longPressTimeout;
}

ReorderArea::~ReorderArea()
{
    waitingAreas().removeOne(this);
    unwatch();
    // the rows outlive the area, or go with the list after it
    for (auto parts = m_parts.cbegin(); parts != m_parts.cend(); ++parts)
        disconnect(parts.key(), nullptr, this, nullptr);
    if (parentItem())
        disconnect(parentItem(), nullptr, this, nullptr);
    if (m_popup)
        delete m_popup.data();
}

// ---- The list ----

QQuickItem *ReorderArea::content() const
{
    return list() ? list()->property("contentItem").value<QQuickItem *>() : nullptr;
}

int ReorderArea::count() const
{
    return list() ? list()->property("count").toInt() : 0;
}

double ReorderArea::position() const
{
    return list() ? list()->property(m_horizontal ? "contentX" : "contentY").toDouble() : 0.0;
}

QQuickItem *ReorderArea::rowAt(int index) const
{
    QQuickItem *row = nullptr;
    if (list() && index >= 0)
        QMetaObject::invokeMethod(list(), "itemAtIndex", Q_RETURN_ARG(QQuickItem *, row),
                                  Q_ARG(int, index));
    return row;
}

int ReorderArea::indexOf(QQuickItem *row) const
{
    if (!list() || !row)
        return -1;
    if (m_reordering && row == m_row)
        return m_index;
    int index = -1;
    QMetaObject::invokeMethod(list(), "indexAt", Q_RETURN_ARG(int, index),
                              Q_ARG(qreal, row->x() + row->width() / 2.0),
                              Q_ARG(qreal, row->y() + row->height() / 2.0));
    if (index >= 0 && rowAt(index) == row)
        return index;
    // a row on its way in a transition of the list, or one without a size
    for (int i = 0, end = count(); i < end; ++i) {
        if (rowAt(i) == row)
            return i;
    }
    return -1;
}

// Asked at every frame of a scrolling, so by the places: a list that is asked for the index of an
// item it does not show as a row, its current one beyond the view or one it keeps for later, would
// be asked for every index of the model.
ReorderArea::NearRows ReorderArea::rows() const
{
    NearRows found;
    const QQuickItem *lies = content();
    if (!lies)
        return found;
    const double view = m_horizontal ? width() : height();
    const double from = position() - view;
    const double to = position() + 2.0 * view;
    const auto isNear = [this, from, to](const QQuickItem *row) {
        return startOf(row) + extentOf(row) >= from && startOf(row) <= to;
    };
    int known = -1;
    const QList<QQuickItem *> children = lies->childItems();
    // The newest first: during a drag the list keeps all rows between the dragged one and the view
    for (auto at = children.crbegin(); at != children.crend(); ++at) {
        QQuickItem *child = *at;
        // the handles lie there too, and the header and the sections, which the index tells apart
        if (!isNear(child) || !attachedToRow(list(), child))
            continue;
        int index = -1;
        QMetaObject::invokeMethod(list(), "indexAt", Q_RETURN_ARG(int, index),
                                  Q_ARG(qreal, child->x() + child->width() / 2.0),
                                  Q_ARG(qreal, child->y() + child->height() / 2.0));
        if (index >= 0 && rowAt(index) == child) {
            known = index;
            break;
        }
        if ((m_horizontal ? child->height() : child->width()) <= 0.0)
            found.withoutSize.append(child);
    }
    found.first = known;
    if (known < 0)
        return found;
    for (int index = known; QQuickItem *row = rowAt(index); ++index) {
        if (!isNear(row))
            break;
        found.rows.append(row);
    }
    for (int index = known - 1; index >= 0; --index) {
        QQuickItem *row = rowAt(index);
        if (!row || !isNear(row))
            break;
        found.rows.prepend(row);
        found.first = index;
    }
    return found;
}

// What lies over a row has the press, as in the source, whose listener is the row (R:477): a
// header that stays (ListView.OverlayHeader), the label of a section at the edge
QQuickItem *ReorderArea::pressedRow(const QPointF &place) const
{
    const QQuickItem *lies = content();
    if (!lies)
        return nullptr;
    const QPointF at = mapToItem(lies, place);
    const auto rowAround = [this](const QPointF &point) {
        int index = -1;
        QMetaObject::invokeMethod(list(), "indexAt", Q_RETURN_ARG(int, index),
                                  Q_ARG(qreal, point.x()), Q_ARG(qreal, point.y()));
        return rowAt(index);
    };
    QQuickItem *row = rowAround(at);
    if (!row)
        return nullptr;
    const QList<QQuickItem *> children = lies->childItems();
    const qsizetype below = children.indexOf(row);
    for (qsizetype i = 0; i < children.size(); ++i) {
        QQuickItem *child = children.at(i);
        const bool isAbove = child->z() > row->z() || (child->z() == row->z() && i > below);
        // not another row that reaches over this one; the headers and labels have the attached
        // object of a row too
        if (isAbove && child->isVisible() && child->contains(child->mapFromItem(lies, at))
            && rowAround(child->position() + child->boundingRect().center()) != child)
            return nullptr;
    }
    return row;
}

std::pair<double, double> ReorderArea::bounds() const
{
    const auto number = [this](const char *name) { return list()->property(name).toDouble(); };
    const double origin = number(m_horizontal ? "originX" : "originY");
    return { origin - number(m_horizontal ? "leftMargin" : "topMargin"),
             origin + number(m_horizontal ? "contentWidth" : "contentHeight")
                     + number(m_horizontal ? "rightMargin" : "bottomMargin")
                     - (m_horizontal ? width() : height()) };
}

// Where a ListView goes by itself when all its rows are made anew
bool ReorderArea::isAtTheBeginning() const
{
    const auto [minimum, maximum] = bounds();
    return maximum > minimum
            && std::abs(position() - (m_reversed ? maximum : minimum)) <= 0.01;
}

ReorderArea *ReorderArea::around(const QQuickItem *item, QQuickItem **row)
{
    for (; item && item->parentItem(); item = item->parentItem()) {
        QQuickItem *parent = item->parentItem();
        ReorderArea *found = nullptr;
        if (const auto *slot = qobject_cast<const ReorderSlot *>(parent)) {
            found = slot->area();
        } else if (const QQuickItem *view = parent->parentItem()) {
            const QList<QQuickItem *> children = view->childItems();
            for (QQuickItem *child : children) {
                auto *area = qobject_cast<ReorderArea *>(child);
                if (area && area->content() == parent) {
                    found = area;
                    break;
                }
            }
        }
        if (found) {
            if (row)
                *row = const_cast<QQuickItem *>(item);
            return found;
        }
    }
    return nullptr;
}

void ReorderArea::setHorizontal(bool horizontal)
{
    if (m_horizontal == horizontal)
        return;
    cancel();
    m_horizontal = horizontal;
    for (const RowParts &parts : std::as_const(m_parts)) {
        if (parts.shift)
            parts.shift->setHorizontal(horizontal);
    }
    polish();
    emit horizontalChanged();
}

void ReorderArea::setReversed(bool reversed)
{
    if (m_reversed == reversed)
        return;
    cancel();
    m_reversed = reversed;
    emit reversedChanged();
}

void ReorderArea::setMirrored(bool mirrored)
{
    if (m_mirrored == mirrored)
        return;
    m_mirrored = mirrored;
    polish();
    emit mirroredChanged();
}

void ReorderArea::setLongPress(bool longPress)
{
    if (m_longPress == longPress)
        return;
    m_longPress = longPress;
    emit longPressChanged();
}

void ReorderArea::setHandle(QQmlComponent *handle)
{
    if (m_handleComponent == handle)
        return;
    cancel();
    m_handleComponent = handle;
    for (RowParts &parts : m_parts) {
        if (parts.handle)
            parts.handle->deleteLater();
        parts.handle.clear();
    }
    polish();
    emit handleChanged();
}

void ReorderArea::componentComplete()
{
    QQuickItem::componentComplete();
    m_complete = true;
    if (QQuickItem *view = list()) {
        connect(view, SIGNAL(contentXChanged()), this, SLOT(listMoved()));
        connect(view, SIGNAL(contentYChanged()), this, SLOT(listMoved()));
        connect(view, SIGNAL(countChanged()), this, SLOT(listCounted()));
        connect(view, SIGNAL(modelChanged()), this, SLOT(listCounted()));
        connect(view, SIGNAL(modelChanged()), this, SLOT(listMadeAnew()));
        connect(view, &QQuickItem::widthChanged, this, &QQuickItem::polish);
        connect(view, &QQuickItem::heightChanged, this, &QQuickItem::polish);
    }
    // a row was made, or went
    if (const QQuickItem *lies = content())
        connect(lies, &QQuickItem::childrenChanged, this, [this] {
            if (!m_makesHandle)
                polish();
        });
    polish();
}

void ReorderArea::itemChange(ItemChange change, const ItemChangeData &value)
{
    QQuickItem::itemChange(change, value);
    if (change == ItemSceneChange
        || ((change == ItemVisibleHasChanged || change == ItemEnabledHasChanged)
            && !value.boolValue)) {
        losePress();
        cancel();
    }
}

void ReorderArea::listMoved()
{
    // the press scrolls the list, or something else does: the row is no longer below it
    losePress();
    syncPicture();
    if (m_reordering || m_handleComponent)
        polish();
}

void ReorderArea::listCounted()
{
    // looked at when the list has its rows again
    losePress();
    polish();
}

void ReorderArea::rowGone(QObject *row)
{
    const RowParts parts = m_parts.take(row);
    m_near.remove(row);
    if (parts.handle)
        parts.handle->deleteLater();
    polish();
}

// ---- The press ----

void ReorderArea::press(const QPointerEvent *event, const QEventPoint &point, QQuickItem *row,
                        bool delayed, ReorderableDragStartListener *holder)
{
    const bool touch = event->type() != QEvent::MouseButtonPress;
    const bool again = (m_press.active || m_followed) && m_press.touch == touch
            && m_press.id == point.id() && m_press.timestamp == event->timestamp();
    if (again) {
        // The same press once more: given again by what held it back for a moment, or passed on
        // to the listener by an item in it. A listener that does not wait is before one that
        // does.
        if (m_followed || (delayed && !m_press.delayed))
            return;
        if (delayed == m_press.delayed) {
            m_press.row = row;
            m_press.holder = holder;
            if (holder && !touch)
                startByPress();
            return;
        }
    }
    // another press ends the drag, and is one itself (RL:838-845)
    cancel();
    losePress();

    m_press.active = true;
    m_press.touch = touch;
    m_press.delayed = delayed;
    m_press.id = point.id();
    m_press.timestamp = event->timestamp();
    m_press.device = event->pointingDevice();
    m_press.row = row;
    m_press.holder = holder;
    m_press.from = m_press.at = point.scenePosition();
    waitingAreas().append(this);
    watch(event->pointingDevice());
    if (delayed) {
        m_timer.start();
        runClock();
    } else if (holder && !touch) {
        // nobody else wants it (flutter: gestures/arena.dart:251-256)
        startByPress();
    }
}

void ReorderArea::watch(const QPointingDevice *device)
{
    unwatch();
    m_watched = window();
    if (m_watched) {
        // not on the window (reorderarea.h)
        qGuiApp->installEventFilter(this);
        m_watching = true;
        // a window that goes away hears of no release
        m_shown = connect(m_watched, &QWindow::visibleChanged, this, [this](bool visible) {
            if (!visible) {
                losePress();
                cancel();
            }
        });
        // once for a picture, after the layouts and before it is drawn
        m_pictures = connect(m_watched, &QQuickWindow::afterAnimating, this,
                             &ReorderArea::listShifted);
    }
    if (device)
        m_grabs = connect(device, &QPointingDevice::grabChanged, this, &ReorderArea::grabbed);
}

void ReorderArea::unwatch()
{
    if (std::exchange(m_watching, false) && qGuiApp)
        qGuiApp->removeEventFilter(this);
    m_watched.clear();
    disconnect(m_grabs);
    disconnect(m_shown);
    disconnect(m_pictures);
}

void ReorderArea::losePress()
{
    if (!m_press.active)
        return;
    m_press.active = false;
    m_timer.stop();
    waitingAreas().removeOne(this);
    unwatch();
}

// Somebody takes the pointer after the press: a Flickable around the list, a swipe of the row, a
// pointer handler in the row or around the list, which has won it then as in the source
// (MD:128-137). What takes it with the press is what a tap would click, or the list itself, which
// waits. A PinchHandler takes the press of its second finger, when the first one went far enough
// before.
void ReorderArea::grabbed(QObject *grabber, QPointingDevice::GrabTransition transition,
                          const QPointerEvent *, const QEventPoint &point)
{
    if (!m_press.active || transition != QPointingDevice::GrabExclusive
        || (m_press.touch && point.id() != m_press.id))
        return;
    const bool isPress = point.state() == QEventPoint::Pressed;
    const auto *item = qobject_cast<QQuickItem *>(grabber);
    if (!item) {
        // only a TapHandler has a gesturePolicy
        if (isPointerHandler(grabber)
            && !(isPress && grabber->metaObject()->indexOfProperty("gesturePolicy") >= 0))
            losePress();
        return;
    }
    if (isPress || item == this || item == m_press.holder.data())
        return;
    // an item in the row keeps it for the row, until the row is dragged
    if (m_press.delayed && m_press.row
        && (m_press.row == item || m_press.row->isAncestorOf(item)))
        return;
    losePress();
}

bool ReorderArea::eventFilter(QObject *watched, QEvent *event)
{
    // The button of the drag let go over another window: Qt takes the grab in every window then
    // (6.11.3: qquickdeliveryagent.cpp:342-350), as it does in a window that is no longer the
    // active one, where keepsGrab() has it back. The row goes back to its place.
    if (watched != m_watched && watched->isWindowType() && !m_press.touch
        && (m_press.active || m_followed) && event->type() == QEvent::MouseButtonRelease) {
        const auto *mouse = static_cast<const QMouseEvent *>(event);
        if (mouse->button() != Qt::LeftButton || mouse->pointingDevice() != m_press.device)
            return false;
        if (watched != shownWindow(m_watched)) {
            losePress();
            cancel();
            return false;
        }
        // A widget gives it on to the scene's window at once, unless a popup is open, which gets
        // it then (6.11.3: qwidgetwindow.cpp:515-651): what still waits for it after that waits in
        // vain
        QMetaObject::invokeMethod(
                this,
                [this, press = m_press.timestamp] {
                    if (m_press.timestamp != press || !(m_press.active || m_followed))
                        return;
                    losePress();
                    cancel();
                },
                Qt::QueuedConnection);
        return false;
    }
    // Every event of the application comes by meanwhile, those of other windows too
    if (watched != m_watched || !(m_press.active || m_followed) || !event->isPointerEvent())
        return QQuickItem::eventFilter(watched, event);
    const auto *pointer = static_cast<const QPointerEvent *>(event);
    if (pointer->pointingDevice() != m_press.device)
        return false;
    // The places are in the window, which are the scene's: scenePosition() of an event that has
    // not reached the scene yet is not
    switch (event->type()) {
    case QEvent::TouchBegin:
    case QEvent::TouchUpdate:
    case QEvent::TouchEnd: {
        if (!m_press.touch)
            break;
        const auto *touch = static_cast<const QTouchEvent *>(event);
        for (const QEventPoint &point : touch->points()) {
            if (point.id() != m_press.id)
                continue;
            if (point.state() == QEventPoint::Released)
                pointerReleased(point.position());
            else if (point.state() == QEventPoint::Updated)
                pointerMoved(point.position());
            break;
        }
        break;
    }
    case QEvent::TouchCancel:
        if (m_press.touch) {
            losePress();
            cancel();
        }
        break;
    case QEvent::MouseMove: {
        if (m_press.touch)
            break;
        const auto *mouse = static_cast<const QMouseEvent *>(event);
        if (mouse->buttons().testFlag(Qt::LeftButton)) {
            pointerMoved(mouse->position());
        } else {
            // the release went elsewhere
            losePress();
            cancel();
        }
        break;
    }
    case QEvent::MouseButtonRelease:
        if (!m_press.touch
            && static_cast<const QMouseEvent *>(event)->button() == Qt::LeftButton)
            pointerReleased(static_cast<const QMouseEvent *>(event)->position());
        break;
    default:
        break;
    }
    return false;
}

void ReorderArea::pointerMoved(const QPointF &place)
{
    m_press.at = place;
    if (m_press.active) {
        const QPointF way = place - m_press.from;
        const double distance = std::hypot(way.x(), way.y());
        const double slop = m_press.touch ? touchSlop : mouseSlop;
        if (m_press.delayed) {
            // a long press that moves is none (MD:532-548)
            if (distance > slop)
                losePress();
            return;
        }
        // An item in the listener has the press, and a list around it takes the pointer from it
        // at Qt's distance: this is asked before that one
        const double limit = m_press.touch && !m_press.holder
                ? std::min(slop, double(QGuiApplication::styleHints()->startDragDistance()))
                : slop;
        // which holds the row where the pointer is
        if (distance > limit)
            startByPress();
        return;
    }
    if (!m_followed || !m_held)
        return;
    // With the press or the release of another finger a DragHandler in the row waits for this one
    // again, and the item that has it then does not keep it (leaveTheList())
    const QPointer<ReorderArea> self(this);
    takeFromRow();
    if (self && m_held)
        follow();
}

// The row stays under the pointer wherever the list goes meanwhile, as the source's does, whose
// places are those of the overlay (RL:1519, 1572, 1615)
void ReorderArea::follow()
{
    m_way = mapFromScene(m_press.at) - m_press.picked;
    hold();
}

// A page around the list that is scrolled with the wheel, a layout that gives the list another
// place: the pointer rests, and is over another row
void ReorderArea::listShifted()
{
    if (m_followed && m_held && mapFromScene(m_press.at) - m_press.picked != m_way)
        follow();
}

void ReorderArea::pointerReleased(const QPointF &place)
{
    if (m_press.active) {
        losePress();
        return;
    }
    if (!m_followed || !m_held)
        return;
    const QPointer<ReorderArea> self(this);
    // one that has not moved since moves nothing (MD:155-169)
    if (place != m_press.at)
        pointerMoved(place);
    if (self && m_held)
        release();
}

bool ReorderArea::startByPress()
{
    if (!m_press.active)
        return false;
    QQuickItem *row = m_press.row;
    // a list in the row waits for the same press
    for (const ReorderArea *other : std::as_const(waitingAreas())) {
        if (other != this && row && row->isAncestorOf(other)
            && other->m_press.touch == m_press.touch && other->m_press.id == m_press.id) {
            losePress();
            return false;
        }
    }
    const QPointer<ReorderArea> self(this);
    const int index = isVisible() && isEnabled() ? indexOf(row) : -1;
    if (index < 0 || !takeGrab()) {
        if (self)
            losePress();
        return false;
    }
    if (!self)
        return false;
    m_press.active = false;
    m_timer.stop();
    waitingAreas().removeOne(this);
    m_followed = true;
    m_press.picked = mapFromScene(m_press.from);
    if (!m_press.row || !lift(m_press.row, index)) {
        if (self) {
            m_followed = false;
            giveGrabBack();
            unwatch();
        }
        return false;
    }
    if (!self || !m_held)
        return false;
    follow();
    return self && m_held;
}

// The pointer as it is, for asking and changing who has it: Qt keeps the grabs with the device,
// by the id of the point, whichever event asks
std::unique_ptr<QPointerEvent> ReorderArea::pointerNow() const
{
    if (!m_press.device)
        return {};
    // none while the list is taken out of its window
    const QQuickWindow *shown = window();
    const QPointF global = shown ? shown->mapToGlobal(m_press.at) : m_press.at;
    const Qt::KeyboardModifiers modifiers = QGuiApplication::keyboardModifiers();
    if (!m_press.touch) {
        return std::make_unique<QMouseEvent>(QEvent::MouseMove, m_press.at, m_press.at, global,
                                             Qt::NoButton, Qt::LeftButton, modifiers,
                                             m_press.device);
    }
    return std::make_unique<QTouchEvent>(
            QEvent::TouchUpdate, m_press.device, modifiers,
            QList<QEventPoint> { QEventPoint(m_press.id, QEventPoint::Stationary, m_press.at,
                                             global) });
}

bool ReorderArea::takeGrab()
{
    // the listener has it, or gets it with the press it is just told of
    if (m_press.holder)
        return true;
    const std::unique_ptr<QPointerEvent> pointer = pointerNow();
    if (!pointer)
        return false;
    const QEventPoint &point = pointer->point(0);
    const auto *grabber = qobject_cast<QQuickItem *>(pointer->exclusiveGrabber(point));
    // What keeps its grab itself keeps it, as a Flickable leaves it to it: a slider in the row, or
    // a MouseArea with preventStealing, which gets a finger as a mouse and keeps that
    if (grabber && grabber != this
        && (grabber->keepMouseGrab() || (m_press.touch && grabber->keepTouchGrab())))
        return false;
    if (m_press.touch)
        setKeepTouchGrab(true);
    else
        setKeepMouseGrab(true);
    const QPointer<ReorderArea> self(this);
    takeFromRow();
    if (!self || !m_press.active)
        return false;
    pointer->setExclusiveGrabber(point, this);
    if (!self)
        return false;
    m_grabbing = pointer->exclusiveGrabber(point) == this;
    return m_grabbing;
}

// The pointer handlers in the row that wait beside others, as a TapHandler does, have lost the
// pointer once it drags the row (gestures/arena.dart:278-289). They hear nothing of the grab the
// area takes. (One below a handle has no part in the press at all, since Qt gives a handler no
// point that an item has, 6.11.3: qquicksinglepointhandler.cpp:94.)
void ReorderArea::takeFromRow()
{
    const std::unique_ptr<QPointerEvent> pointer = pointerNow();
    if (!pointer || !m_press.row)
        return;
    const QEventPoint &point = pointer->point(0);
    const QPointer<const QPointingDevice> device = m_press.device;
    const QPointer<QQuickItem> row = m_press.row;
    const QList<QPointer<QObject>> watching = pointer->passiveGrabbers(point);
    for (const QPointer<QObject> &handler : watching) {
        const auto *item = handler ? handler->property("parent").value<QQuickItem *>() : nullptr;
        if (!item || !row || (row != item && !row->isAncestorOf(item)))
            continue;
        // To be taken off the pointer alone, which is UngrabPassive, leaves a TapHandler pressed,
        // and it taps at the release; only CancelGrabPassive ends its press (qquicktaphandler.cpp,
        // onGrabChanged()). No public function cancels a grab, so the device's own signal says it.
        // Qt gives that to the handler it names and to no other
        // (qquickdeliveryagent.cpp:1913-1948), and whoever else listens hears that a handler in
        // this row lost its grab, which is so.
        if (device && handler->property("pressed").toBool())
            emit device->grabChanged(handler, QPointingDevice::CancelGrabPassive, pointer.get(),
                                     point);
        if (handler && device)
            pointer->removePassiveGrabber(point, handler);
    }
}

void ReorderArea::giveGrabBack()
{
    setKeepTouchGrab(false);
    setKeepMouseGrab(false);
    if (!std::exchange(m_grabbing, false))
        return;
    const std::unique_ptr<QPointerEvent> pointer = pointerNow();
    const QObject *grabber = pointer ? pointer->exclusiveGrabber(pointer->point(0)) : nullptr;
    if (grabber && (grabber == this || grabber == m_slot))
        pointer->setExclusiveGrabber(pointer->point(0), nullptr);
}

// The grab of the finger that has the row goes to the item the row lies in. The list gives up a
// drag of its own with every event that goes to an item in it that keeps its grab (Qt 6.11.3:
// qquickflickable.cpp, filterPointerEvent()), and the area and the handles are such items: a
// second finger could not scroll it, as it does in the source, where each pointer has an arena of
// its own.
void ReorderArea::leaveTheList()
{
    const std::unique_ptr<QPointerEvent> pointer = pointerNow();
    if (!pointer || !m_slot)
        return;
    const QEventPoint &point = pointer->point(0);
    const QObject *grabber = pointer->exclusiveGrabber(point);
    if (!grabber || (grabber != this && grabber != m_press.holder.data()))
        return;
    // neither of them is to end the drag when it hears that its grab is gone
    m_press.holder.clear();
    m_grabbing = false;
    setKeepTouchGrab(false);
    pointer->setExclusiveGrabber(point, m_slot);
    m_grabbing = m_slot && pointer->exclusiveGrabber(point) == m_slot;
}

// A window that is no longer the active one, or whose application is not, has all its grabs taken
// by Qt (6.11.3: qquickdeliveryagent.cpp:1439-1475). The source hears of no such thing: its drag
// ends with the pointer, or when that is cancelled (MD:258-274), and nothing cancels it there. So
// the item takes the grab back at once, unless somebody else has the pointer.
bool ReorderArea::keepsGrab(QQuickItem *item)
{
    const QWindow *shown = shownWindow(window());
    if (!shown || !(m_press.active || (m_followed && m_held)))
        return false;
    if (shown->isActive() && QGuiApplication::applicationState() == Qt::ApplicationActive)
        return false;
    if ((item != this && item != m_slot && item != m_press.holder.data()) || !item->isVisible()
        || !item->isEnabled())
        return false;
    const std::unique_ptr<QPointerEvent> pointer = pointerNow();
    if (!pointer)
        return false;
    const QEventPoint &point = pointer->point(0);
    if (!pointer->exclusiveGrabber(point))
        pointer->setExclusiveGrabber(point, item);
    return pointer->exclusiveGrabber(point) == item;
}

void ReorderArea::grabLost(const ReorderableDragStartListener *holder)
{
    if (m_press.holder != holder)
        return;
    if (m_press.active)
        losePress();
    else if (m_followed && m_held)
        cancel();
}

void ReorderArea::mousePressEvent(QMouseEvent *event)
{
    if (m_longPress && event->buttons() == Qt::LeftButton) {
        if (QQuickItem *row = pressedRow(event->position()))
            press(event, event->point(0), row, true, nullptr);
    }
    event->ignore();
}

void ReorderArea::mouseMoveEvent(QMouseEvent *event)
{
    event->setAccepted(m_grabbing);
}

void ReorderArea::mouseReleaseEvent(QMouseEvent *event)
{
    event->accept();
}

void ReorderArea::mouseUngrabEvent()
{
    if (m_grabbing && keepsGrab(this))
        return;
    if (std::exchange(m_grabbing, false) && m_held)
        cancel();
}

void ReorderArea::touchEvent(QTouchEvent *event)
{
    if (event->type() == QEvent::TouchCancel) {
        touchUngrabEvent();
        return;
    }
    bool isPress = false;
    for (const QEventPoint &point : event->points()) {
        if (point.state() != QEventPoint::Pressed)
            continue;
        isPress = true;
        if (QQuickItem *row = m_longPress ? pressedRow(point.position()) : nullptr) {
            press(event, point, row, true, nullptr);
            break;
        }
    }
    if (isPress && m_followed && m_held && m_press.touch)
        leaveTheList();
    // The finger that has the row is the area's, and no other: a second one beside the rows
    // scrolls the list. Qt gives an item that accepts a press every point of the event.
    event->setAccepted(m_grabbing && !isPress);
}

void ReorderArea::touchUngrabEvent()
{
    if (m_grabbing && keepsGrab(this))
        return;
    if (std::exchange(m_grabbing, false) && m_held)
        cancel();
}

// ---- The drag ----

bool ReorderArea::makeOverlay(QQuickItem *row, int index)
{
    if (!window() || !m_overlayComponent)
        return false;
    if (!m_popup) {
        QQmlContext *context = m_overlayComponent->creationContext();
        QObject *popup = m_overlayComponent->createWithInitialProperties(
                { { QStringLiteral("parent"), QVariant::fromValue(list()) } },
                context ? context : qmlContext(this));
        if (!popup) {
            qmlWarning(this, m_overlayComponent->errors());
            return false;
        }
        popup->setParent(this);
        m_popup = popup;
    }
    m_popup->setProperty("visible", true);
    auto *room = m_popup->property("contentItem").value<QQuickItem *>();
    if (!room || !m_popup->property("visible").toBool()) {
        m_popup->setProperty("visible", false);
        return false;
    }

    QObject *object = nullptr;
    if (m_decoratorComponent) {
        QQmlContext *context = m_decoratorComponent->creationContext();
        object = m_decoratorComponent->beginCreate(context ? context : qmlContext(list()));
        if (!object)
            qmlWarning(list(), m_decoratorComponent->errors());
    }
    auto *proxy = qobject_cast<QQuickItem *>(object);
    if (object) {
        QVariantMap properties;
        const auto offer = [object, &properties](const char *name, const QVariant &value) {
            if (object->metaObject()->indexOfProperty(name) >= 0)
                properties.insert(QString::fromLatin1(name), value);
        };
        offer("index", index);
        offer("animation", 0.0);
        offer("motion", QVariant::fromValue(&m_motion));
        if (!properties.isEmpty())
            m_decoratorComponent->setInitialProperties(object, properties);
        if (proxy) {
            proxy->setParent(this);
            proxy->setParentItem(room);
            proxy->setSize(row->size());
        }
        m_decoratorComponent->completeCreate();
        if (!proxy) {
            qmlWarning(list()) << "the proxyDecorator of a ReorderableListView has to be an Item";
            delete object;
        }
    }
    if (!proxy) {
        proxy = new QQuickItem(room);
        proxy->setParent(this);
    }
    auto *slot = new ReorderSlot(this);
    slot->setParent(proxy);
    slot->setParentItem(proxy);
    m_proxy = proxy;
    m_slot = slot;
    return true;
}

void ReorderArea::keepRow(bool keep)
{
    QObject *attached = attachedToRow(list(), m_row);
    if (!attached)
        return;
    if (keep)
        m_delayedRemove = attached->property("delayRemove").toBool();
    attached->setProperty("delayRemove", keep || m_delayedRemove);
}

bool ReorderArea::lift(QQuickItem *row, int index)
{
    QQuickItem *lies = content();
    if (!lies || row->parentItem() != lies || !makeOverlay(row, index))
        return false;
    m_row = row;
    m_index = m_insertIndex = index;
    m_count = count();
    m_way = {};
    m_start = m_place = mapFromItem(lies, row->position());
    keepRow(true);

    const QList<QQuickItem *> siblings = lies->childItems();
    const qsizetype place = siblings.indexOf(row);
    m_next = place + 1 < siblings.size() ? siblings.at(place + 1) : nullptr;

    m_reordering = m_held = true;
    const bool animate = isSeen(this);
    m_motion.lift(list(), animate);
    if (animate) {
        m_proxyWay.setValue(0.0);
        m_proxyWay.run(true);
    } else {
        m_proxyWay.setValue(1.0);
    }
    // the slot has its place first, so that nothing the row is bound to changes on the way
    this->place();
    const QPointer<QQuickItem> slot = m_slot;
    const QPointer<QQuickItem> next = m_next;
    if (slot)
        row->setParentItem(slot);
    // The app's decorator or row may have ended the drag by now, hidden the list or given it
    // another model
    if (!isDragValid() || !isVisible() || !isEnabled()) {
        // One that ends it when the keyboard leaves the row does so before the row has its new
        // parent (6.11.3: qquickitem.cpp:2797-2821), and putBack() had nothing to put back
        if (!m_row && slot && row->parentItem() == slot) {
            row->setParentItem(lies);
            if (next && next->parentItem() == lies)
                row->stackBefore(next);
        }
        cancel();
        return false;
    }
    syncRows(false);
    const RowParts parts = m_parts.value(row);
    if (parts.handle) {
        parts.handle->setParentItem(m_slot);
        parts.handle->setProperty("motion", QVariant::fromValue(&m_motion));
    }
    runClock();
    const QPointer<ReorderArea> self(this);
    tellOfTheDrag();
    if (self)
        emit heldChanged();
    if (self && m_reordering)
        emit started(index);
    return self && m_reordering;
}

ReorderMath::Drag ReorderArea::heldRow() const
{
    return { m_index, along(m_place) + position(), m_row ? extentOf(m_row) : 0.0 };
}

QList<ReorderMath::Row> ReorderArea::targets(const NearRows &existing) const
{
    // by the gap that is and not by what the rows were told: one that comes near again by a jump
    // of the list hears of it with the next picture only
    QList<ReorderMath::Row> found;
    const double gap = gapExtent();
    int index = existing.first;
    for (const QQuickItem *row : existing.rows) {
        const double target =
                ReorderMath::gapOffset(index, m_index, m_insertIndex, gap, m_reversed);
        found.append({ index++, startOf(row) + target, extentOf(row) });
    }
    return found;
}

double ReorderArea::gapExtent() const
{
    return m_row && list() ? extentOf(m_row) + list()->property("spacing").toDouble() : 0.0;
}

void ReorderArea::hold()
{
    if (!m_held || !m_row)
        return;
    // along the list only (RL:1571, 1724-1729), and inside the boundary (RL:1590-1599)
    m_place = m_start + onAxis(along(m_way));
    if (m_boundary) {
        const QRectF room = m_boundary->mapRectToItem(
                this, QRectF(0.0, 0.0, m_boundary->width(), m_boundary->height()));
        m_place.setX(std::max(room.left(), std::min(m_place.x(), room.right() - m_row->width())));
        m_place.setY(std::max(room.top(), std::min(m_place.y(), room.bottom() - m_row->height())));
    }
    place();
    findGap();
    scrollIfNeeded();
}

// Asked once for each move of the pointer and each step of the scrolling, as in the source
// (RL:927-934, 1032-1039), and at no other time: with the edge of the row right on the middle of
// another one the rule has two answers, each the way out of the other (RL:1094-1113), and the rows
// would go to and fro beneath a pointer that rests.
void ReorderArea::findGap()
{
    // the list is asked for its rows once, whether the gap moves or not
    const NearRows existing = rows();
    const int found =
            ReorderMath::insertIndex(targets(existing), heldRow(), m_insertIndex, m_reversed);
    if (found == m_insertIndex)
        return;
    // A row that comes near again between the old place and the gap has its shift at once, before
    // the gap moves: the others there have theirs already, and on its way it would lie over them.
    // One that is made anew lies beside the rows that are shifted, and goes with the others now.
    syncRows(existing, false);
    m_insertIndex = found;
    syncRows(existing, isSeen(this));
}

void ReorderArea::scrollIfNeeded()
{
    if (m_scrolling || !m_held || !list())
        return;
    const double view = m_horizontal ? width() : height();
    const ReorderMath::Drag drag = heldRow();
    // both ends of a row that is longer than the list are beyond its edges; the source asserts
    // that there is none (SH:249-253)
    if (drag.extent > view || !(ReorderMath::scrollDuration(m_velocityScalar) > 0.0))
        return;
    // (The source asks the physics too whether the person may scroll, SH:216-221. A list whose
    // app has replaced its scrolling has interactive: false, docs/decisions/0020, and scrolls.)
    const auto [minimum, maximum] = bounds();
    if (maximum <= minimum)
        return;
    const double from = position();
    const double to =
            ReorderMath::scrollTarget(from, minimum, maximum, view, drag, m_reversed);
    if (to == from)
        return;
    m_scrolling = true;
    m_scrollFrom = from;
    m_scrollTo = to;
    m_scrollTime = 0.0;
    runClock();
}

void ReorderArea::place()
{
    if (!m_reordering || !m_proxy || !m_slot || !m_row || !content())
        return;
    QPointF place = m_place;
    if (!m_held) {
        // from where it was let go to its new place (RL:1662-1670)
        const double left = easeOut.transform(m_proxyWay.value);
        const double start = m_isGapGone ? m_dropStart : m_dropStart - position();
        const QPointF drop =
                m_horizontal ? QPointF(start, m_start.y()) : QPointF(m_start.x(), start);
        place = drop + (m_place - drop) * left;
    }
    // Each of these can run a handler of the app's decorator, which may cancel the drag or hide the
    // list: nothing of the drag is left then
    m_proxy->setPosition(mapToItem(m_proxy->parentItem(), place));
    if (m_row)
        m_proxy->setSize(m_row->size());
    if (m_row)
        m_slot->setPosition(-m_row->position());
    if (m_row)
        m_slot->setSize(content()->size());
    syncPicture();
}

// The list draws no row that is out of its view, and goes by the place the row has in the
// content, not by where it is dragged to. There a picture of the row is drawn in its stead, which
// needs a texture, and nowhere else. The row itself is hidden while there is one, so it does not
// matter that this looks a pixel earlier than the list does.
void ReorderArea::syncPicture()
{
    if (!m_reordering || !m_row || !m_slot || !m_pictureComponent)
        return;
    const double view = m_horizontal ? width() : height();
    const double start = startOf(m_row) - position();
    const QObject *layer = m_row->property("layer").value<QObject *>();
    // the texture of a layer is an item of its own, which the list does not hide
    const bool isNeeded = (start + extentOf(m_row) < 1.0 || start > view - 1.0)
            && !(layer && layer->property("enabled").toBool());
    if (!m_picture) {
        if (!isNeeded)
            return;
        QQmlContext *context = m_pictureComponent->creationContext();
        QObject *object = m_pictureComponent->createWithInitialProperties(
                { { QStringLiteral("row"), QVariant::fromValue(m_row.data()) } },
                context ? context : qmlContext(list()));
        m_picture = qobject_cast<QQuickItem *>(object);
        if (!m_picture) {
            qmlWarning(this, m_pictureComponent->errors());
            delete object;
            return;
        }
        m_picture->setParent(m_slot);
        m_picture->setParentItem(m_slot);
        // the app's row may end the drag when the picture comes to lie beside it
        if (!m_picture)
            return;
    }
    m_picture->setProperty("shown", isNeeded);
    // or when it is shown
    if (!isNeeded || !m_row || !window())
        return;
    // Between two pixels of the screen a texture would be blurred, where text and edges are not
    const double ratio = window()->effectiveDevicePixelRatio();
    const QPointF at = m_slot->mapToScene(m_row->position());
    QPointF off;
    if (m_slot->mapToScene(m_row->position() + QPointF(1.0, 1.0)) - at == QPointF(1.0, 1.0))
        off = QPointF(std::round(at.x() * ratio), std::round(at.y() * ratio)) / ratio - at;
    m_picture->setProperty("off", off);
}

void ReorderArea::scrollTo(const QQuickItem *row, double place)
{
    const auto [minimum, maximum] = bounds();
    // All rows are in sight: the bounds of a list that begins at the bottom or on the right, and is
    // shorter than its view, are the wrong way round
    if (maximum <= minimum)
        return;
    const double from = position();
    const double to = std::max(minimum, std::min(startOf(row) - place, maximum));
    if (std::abs(to - from) > 0.01)
        list()->setProperty(m_horizontal ? "contentX" : "contentY", to);
}

void ReorderArea::release()
{
    // Another model takes the rows from the list at once, and they may be gone before the next
    // picture; a row that is taken out goes with the list's layout. A drag that is over by that
    // ends here as it does with the next picture (updatePolish()), without a word.
    const QPointer<ReorderArea> self(this);
    QMetaObject::invokeMethod(list(), "forceLayout");
    if (!self || !m_held)
        return;
    if (!isDragValid()) {
        cancel();
        return;
    }
    // Asked for themselves and not looked for near the view: the gap moves with the pointer and the
    // list's own scrolling only, and an app or another finger may have scrolled the list since
    NearRows beside;
    for (const int index : { m_insertIndex - 1, m_insertIndex }) {
        QQuickItem *row = rowAt(index);
        if (!row)
            continue;
        if (beside.rows.isEmpty())
            beside.first = index;
        beside.rows.append(row);
    }
    m_dropStart = ReorderMath::dropStart(targets(beside), heldRow(), startOf(m_row), m_insertIndex,
                                         list()->property("spacing").toDouble(), m_reversed);
    // The list has let go of both: the row leaves the view on the side of the gap. (The source has
    // no answer there, it asks for a row that has to exist, RL:1131-1133.)
    m_isGapGone = beside.rows.isEmpty() && ReorderMath::newIndex(m_index, m_insertIndex) != m_index;
    if (m_isGapGone) {
        // The gap is on the side of the old place on which the index is, wherever the view is: the
        // list has all rows between the dragged one and the view, so the gap is not among those
        const bool isBehind = (m_insertIndex > m_index) != m_reversed;
        // of the view: the list may be scrolled until the row is there
        m_dropStart = isBehind ? (m_horizontal ? width() : height()) : -extentOf(m_row);
    }
    m_held = false;
    m_scrolling = false;
    m_followed = false;
    // Qt ends the grab with the release itself
    m_grabbing = false;
    setKeepTouchGrab(false);
    setKeepMouseGrab(false);
    unwatch();
    const bool animate = isSeen(this);
    if (animate)
        m_proxyWay.run(false);
    else
        m_proxyWay.setValue(0.0);
    m_motion.drop(animate);
    runClock();
    emit heldChanged();
    if (self && m_reordering && !m_held)
        emit ended(m_insertIndex);
    if (self && m_reordering && !m_held && !m_proxyWay.running)
        complete();
}

bool ReorderArea::isDragValid() const
{
    return m_row && m_slot && m_row->parentItem() == m_slot && m_popup
            && m_popup->property("visible").toBool() && count() == m_count
            && rowAt(m_index) == m_row;
}

void ReorderArea::complete()
{
    // The list may not have taken a change of the model to its rows yet
    const QPointer<ReorderArea> self(this);
    QMetaObject::invokeMethod(list(), "forceLayout");
    if (!self || !m_reordering)
        return;
    const auto handles = qScopeGuard([self] {
        if (self)
            self->showHandles();
    });
    if (!isDragValid()) {
        cancel();
        return;
    }
    const int index = m_index;
    const int insertIndex = m_insertIndex;
    const int newIndex = ReorderMath::newIndex(index, insertIndex);
    const QPointer<QQuickItem> row = m_row;
    const double place = m_dropStart - position();
    const QPointer<QObject> attached = attachedToRow(list(), row);
    const bool delayed = m_delayedRemove;
    const bool isGapGone = m_isGapGone;
    // An app may act on the end of the drag, and change the model then, so it is told of the move
    // before: the indexes are those of the drop. One that drags a row in its handler goes on.
    const bool tells = std::exchange(m_tells, true);
    const auto ends = qScopeGuard([self, tells] {
        if (!self)
            return;
        self->m_tells = tells;
        self->tellOfTheDrag();
    });
    putBack();
    if (!self || newIndex == index)
        return;
    // Kept until it is known where the row is now
    if (attached)
        attached->setProperty("delayRemove", true);
    KeptRow kept = keptRow(index, insertIndex);
    if (!kept.isInSight) {
        if (const KeptRow end = keptEnd(); end.row)
            kept = end;
    }
    m_isTakenOut = false;
    if (attached)
        connect(attached, SIGNAL(remove()), this, SLOT(rowTakenOut()));
    requestMove(index, insertIndex);
    if (self && isInUse(list()))
        QMetaObject::invokeMethod(list(), "forceLayout");
    if (self && attached)
        disconnect(attached, SIGNAL(remove()), this, SLOT(rowTakenOut()));
    // A ListView that moves a row over the edge of its view keeps the first row in sight where it
    // was, and all others jump by the row; the source has them where the drop left them. Only a
    // row that is known to be the one the app moved is asked, not one that was made anew.
    // A person who scrolls meanwhile has the list. Where the app has a transition for the row that
    // moves, that row is still where it comes from.
    if (self && isInUse(list()) && !m_reordering && !m_isScrolledByApp
        && !list()->property("moving").toBool() && !runsTransition(list(), "move")) {
        const bool isMoved = !row || rowAt(index) != row;
        // A footer stays the same item when all rows are made anew; requestMove() has asked it then
        const bool isKept = kept.row
                && (kept.index < 0 ? !m_isMadeAnew : rowAt(kept.index) == kept.row);
        if (!isGapGone && row && isMoved && rowAt(newIndex) == row) {
            scrollTo(row, place);
        } else if (isMoved && !m_isTakenOut && !runsTransition(list(), "moveDisplaced")
                   && !runsTransition(list(), "displaced") && isKept) {
            // A ListView does not keep a row that it moves behind its last one, nor one before the
            // first in sight unless it has its rows from the beginning on (6.11.3:
            // qquicklistview.cpp:3833-3843, 3866-3921), and makes it anew when it is needed.
            // Another row in sight tells the same, unless the app has a transition for those that
            // make room: it is on its way then.
            scrollTo(kept.row, kept.place);
        }
    }
    if (self && m_reordering && m_row == row)
        m_delayedRemove = delayed; // the app drags it on already
    else if (attached)
        attached->setProperty("delayRemove", delayed);
}

ReorderArea::KeptRow ReorderArea::keptRow(int index, int insertIndex) const
{
    KeptRow kept;
    const NearRows existing = rows();
    const QQuickItem *own = rowAt(index);
    const double gap = own ? extentOf(own) + list()->property("spacing").toDouble() : 0.0;
    const double view = m_horizontal ? width() : height();
    for (int i = 0; i < existing.rows.size(); ++i) {
        const int at = existing.first + i;
        if (at == index)
            continue;
        const double start = startOf(existing.rows.at(i)) - position();
        const bool isInView = start + extentOf(existing.rows.at(i)) > 0.0 && start < view;
        if (kept.row && !isInView)
            continue;
        const int before = at > index ? at - 1 : at;
        kept.row = existing.rows.at(i);
        kept.index = before >= ReorderMath::newIndex(index, insertIndex) ? before + 1 : before;
        kept.place = start + ReorderMath::gapOffset(at, index, insertIndex, gap, m_reversed);
        kept.isInSight = isInView;
        if (isInView)
            break;
    }
    return kept;
}

ReorderArea::KeptRow ReorderArea::keptEnd() const
{
    const double view = m_horizontal ? width() : height();
    // the header first: where it is does not depend on the rows
    for (const char *name : { "header", "footer" }) {
        const QByteArray end(name);
        auto *item = list()->property((end + "Item").constData()).value<QQuickItem *>();
        // one that is not ListView.InlineHeader or InlineFooter goes with the view
        if (!item || list()->property((end + "Positioning").constData()).toInt() != 0)
            continue;
        const double start = startOf(item) - position();
        if (start < view && start + extentOf(item) > 0.0)
            return { item, -1, start, true };
    }
    return {};
}

void ReorderArea::requestMove(int index, int insertIndex)
{
    const int all = count();
    if (index < 0 || index >= all || insertIndex < 0 || insertIndex > all)
        return;
    const int newIndex = ReorderMath::newIndex(index, insertIndex);
    if (newIndex == index)
        return;

    // A ListView goes to its beginning when all its rows are made anew, for a JavaScript array that
    // is replaced or a model that is reset; the source's list stays where it was scrolled to. So a
    // row in sight that stays goes to the place it is to have.
    KeptRow kept = keptRow(index, insertIndex);
    if (!kept.row)
        kept = keptEnd();

    m_isMadeAnew = m_isScrolledByApp = false;
    const double from = position();
    // the model may be in a DelegateModel, a view of an app's own model
    QObject *model = list()->property("model").value<QObject *>();
    while (model && !qobject_cast<QAbstractItemModel *>(model))
        model = model->property("model").value<QObject *>();
    QMetaObject::Connection resets;
    QMetaObject::Connection layouts;
    if (const auto *known = qobject_cast<QAbstractItemModel *>(model)) {
        resets = connect(known, &QAbstractItemModel::modelReset, this,
                         [this] { m_isMadeAnew = true; });
        // The view takes that for a reset too (6.11.3: qqmldelegatemodel.cpp:2157-2177)
        layouts = connect(known, &QAbstractItemModel::layoutChanged, this,
                          [this](const QList<QPersistentModelIndex> &,
                                 QAbstractItemModel::LayoutChangeHint hint) {
                              if (hint == QAbstractItemModel::NoLayoutChangeHint)
                                  m_isMadeAnew = true;
                          });
    }
    const QPointer<ReorderArea> self(this);
    emit moved(index, newIndex);
    if (!self)
        return;
    disconnect(resets);
    disconnect(layouts);
    m_isScrolledByApp = !m_isMadeAnew && std::abs(position() - from) > 0.01;
    if (!isInUse(list()) || (kept.index < 0 && !kept.row) || !m_isMadeAnew || m_reordering
        || list()->property("moving").toBool())
        return;
    QMetaObject::invokeMethod(list(), "forceLayout");
    if (!self || !isInUse(list()))
        return;
    // one that is elsewhere was scrolled there by the app
    if (!isAtTheBeginning())
        return;
    const QQuickItem *row = kept.row;
    if (kept.index >= 0) {
        QMetaObject::invokeMethod(list(), "positionViewAtIndex", Q_ARG(int, kept.index),
                                  Q_ARG(int, containMode));
        // where the app has a transition for new rows, they are still where that begins
        const bool isThere =
                self && isInUse(list()) && !runsTransition(list(), "populate");
        row = isThere ? rowAt(kept.index) : nullptr;
    }
    if (row)
        scrollTo(row, kept.place);
}

void ReorderArea::cancel()
{
    if (!m_reordering)
        return;
    const QPointer<ReorderArea> self(this);
    putBack();
    if (self)
        showHandles();
}

// After a drag, where their rows are now, and not with the next picture only: a press that comes
// before that one is not lost
void ReorderArea::showHandles()
{
    if (list() && window() && isVisible() && m_handleComponent && !m_reordering)
        syncRows(false);
}

void ReorderArea::putBack()
{
    const bool wasHeld = std::exchange(m_held, false);
    m_reordering = false;
    m_scrolling = false;
    m_followed = false;
    unwatch();
    giveGrabBack();

    QQuickItem *lies = content();
    QQuickItem *row = m_row;
    const RowParts own = m_parts.value(row);
    if (own.handle) {
        own.handle->setProperty("motion", QVariant::fromValue<ReorderProxyMotion *>(nullptr));
        // shown again with the other rows, when the list has the row in its view
        own.handle->setVisible(false);
        if (lies)
            own.handle->setParentItem(lies);
    }
    // the row draws itself again
    if (m_picture)
        m_picture->setProperty("shown", false);
    // One that had the keyboard gets it back with its parent, unless something else took it
    // meanwhile (6.11.3: qquickitem.cpp:2855-2883)
    if (row && lies && m_slot && row->parentItem() == m_slot) {
        row->setParentItem(lies);
        if (m_next && m_next->parentItem() == lies)
            row->stackBefore(m_next);
    }
    keepRow(false);
    for (RowParts &parts : m_parts) {
        // nothing is left on the app's row: a transformation takes itself off
        delete parts.shift.data();
    }
    if (m_popup)
        m_popup->setProperty("visible", false);
    if (m_proxy) {
        m_proxy->setVisible(false);
        m_proxy->deleteLater();
    }
    m_proxy.clear();
    m_slot.clear();
    m_picture.clear();
    m_row.clear();
    m_next.clear();
    m_index = m_insertIndex = -1;
    m_proxyWay.setValue(0.0);
    m_motion.reset();

    const QPointer<ReorderArea> self(this);
    polish();
    if (wasHeld)
        emit heldChanged();
    // complete() says it later
    if (self && !m_tells)
        tellOfTheDrag();
}

void ReorderArea::tellOfTheDrag()
{
    const QPointer<ReorderArea> self(this);
    QQuickItem *proxy = m_proxy;
    if (std::exchange(m_toldProxy, proxy) != proxy)
        emit proxyItemChanged();
    if (self && std::exchange(m_isReorderingTold, isReordering()) != isReordering())
        emit reorderingChanged();
}

bool ReorderArea::dragBy(int index, const QPointF &way)
{
    if (!m_reordering) {
        QQuickItem *row = rowAt(index);
        losePress();
        if (!row || !lift(row, index))
            return false;
    }
    if (!m_held || m_index != index)
        return false;
    m_way = way;
    hold();
    return true;
}

void ReorderArea::letGo()
{
    if (m_held)
        release();
}

// ---- The rows ----

ReorderArea::RowParts &ReorderArea::partsOf(QQuickItem *row)
{
    const auto known = m_parts.find(row);
    if (known != m_parts.end())
        return known.value();
    connect(row, &QObject::destroyed, this, &ReorderArea::rowGone);
    for (const auto signal : { &QQuickItem::xChanged, &QQuickItem::yChanged,
                               &QQuickItem::widthChanged, &QQuickItem::heightChanged,
                               &QQuickItem::visibleChanged, &QQuickItem::zChanged })
        connect(row, signal, this, &QQuickItem::polish);
    return m_parts[row];
}

void ReorderArea::syncRows(const NearRows &existing, bool animate)
{
    int index = existing.first;
    QSet<QObject *> near;
    const double gap = gapExtent();
    const QRectF view(m_horizontal ? position() : list()->property("contentX").toDouble(),
                      m_horizontal ? list()->property("contentY").toDouble() : position(), width(),
                      height());
    for (QQuickItem *row : existing.rows) {
        near.insert(row);
        RowParts &parts = partsOf(row);
        // One that the list uses again (reuseItems) for another index has nothing of the way of the
        // old one, also where both go to the same place
        if (std::exchange(parts.index, index) != index && parts.shift)
            parts.shift->reset();
        if (m_reordering) {
            const double offset = row == m_row
                    ? 0.0
                    : ReorderMath::gapOffset(index, m_index, m_insertIndex, gap, m_reversed);
            if (!parts.shift && offset != 0.0) {
                parts.shift = new ReorderShift(row);
                parts.shift->setHorizontal(m_horizontal);
                parts.shift->appendToItem(row);
                if (parts.handle)
                    parts.shift->appendToItem(parts.handle);
            }
            // A row that is made while the list scrolls has the gap at once. (The source gives a
            // new one no gap until the gap moves, RL:875-884, so that it lies under the next one.)
            if (parts.shift)
                parts.shift->moveTo(offset, animate);
        }
        if (m_handleComponent)
            placeHandle(row, parts, view);
        ++index;
    }
    if (m_reordering)
        runClock();
    // The others are far from the view, or what the list keeps for later or lets fade. The
    // dragged row has its handle with it.
    for (QObject *row : std::as_const(m_near)) {
        const auto parts = m_parts.find(row);
        if (near.contains(row) || parts == m_parts.end() || (m_reordering && row == m_row))
            continue;
        if (parts->shift)
            parts->shift->reset();
        if (parts->handle)
            parts->handle->setVisible(false);
    }
    m_near = near;
}

void ReorderArea::placeHandle(QQuickItem *row, RowParts &parts, const QRectF &view)
{
    if (!parts.handle) {
        const QScopedValueRollback<bool> makes(m_makesHandle, true);
        QQmlContext *context = m_handleComponent->creationContext();
        QObject *object =
                m_handleComponent->beginCreate(context ? context : qmlContext(list()));
        auto *made = qobject_cast<ReorderableDragStartListener *>(object);
        if (made) {
            made->setParent(this);
            made->setRow(row);
            made->setParentItem(content());
        }
        if (object)
            m_handleComponent->completeCreate();
        if (!made) {
            delete object;
            return;
        }
        parts.handle = made;
        if (parts.shift)
            parts.shift->appendToItem(made);
    }
    QQuickItem *handle = parts.handle;
    const bool ofDragged = m_reordering && row == m_row;
    const QRectF room(row->position(), row->size());
    if (m_horizontal) {
        // reorderable_list.dart:443-452
        handle->setX(room.x() + (room.width() - handle->width()) / 2.0);
        handle->setY(room.bottom() - handleMargin - handle->height());
    } else {
        // reorderable_list.dart:460-469
        handle->setX(m_mirrored ? room.left() + handleMargin
                                : room.right() - handleMargin - handle->width());
        handle->setY(room.y() + (room.height() - handle->height()) / 2.0);
    }
    // over its row and below what the list has over its rows, a header that stays
    handle->setZ(row->z() + 0.5);
    // The list draws no row whose own place is out of its view, also where it does not clip and
    // where the row is shifted into the view: a handle goes with its row
    const double shift = parts.shift ? parts.shift->value() : 0.0;
    handle->setVisible(row->isVisible()
                       && (ofDragged
                           || (room.intersects(view)
                               && room.translated(onAxis(shift)).intersects(view))));
}

QQuickItem *ReorderArea::handleAt(int index) const
{
    return m_parts.value(rowAt(index)).handle;
}

void ReorderArea::updatePolish()
{
    if (!m_complete || !list())
        return;
    if (m_reordering && !isDragValid())
        cancel();
    if (!m_reordering && !m_handleComponent)
        return;
    const NearRows existing = rows();
    // Heard of when they get their size, with which their handles come
    for (QQuickItem *row : existing.withoutSize)
        partsOf(row);
    syncRows(existing, false);
    place();
}

// ---- The clock ----

void ReorderArea::advance(double milliseconds)
{
    if (m_timer.isRunning()) {
        double excess = 0.0;
        if (m_timer.advance(milliseconds, &excess))
            startByPress();
        return;
    }
    if (!m_reordering)
        return;
    if (!isDragValid()) {
        cancel();
        return;
    }
    for (QObject *row : std::as_const(m_near)) {
        const RowParts parts = m_parts.value(row);
        if (parts.shift)
            parts.shift->advance(milliseconds);
    }
    m_proxyWay.advance(milliseconds);
    m_motion.advance(milliseconds, m_proxyWay.value);
    if (m_proxy && m_proxy->metaObject()->indexOfProperty("animation") >= 0)
        m_proxy->setProperty("animation", m_proxyWay.value);
    if (m_scrolling) {
        // A step ends with the frame that is past its end, and not with one right on it, and the
        // next one begins there, as the source's animations do (flutter:
        // animation/animation_controller.dart:993, widgets/scroll_activity.dart:707-718)
        const double duration = ReorderMath::scrollDuration(m_velocityScalar);
        m_scrollTime += milliseconds;
        const double share = duration > 0.0 ? std::min(1.0, m_scrollTime / duration) : 1.0;
        list()->setProperty(m_horizontal ? "contentX" : "contentY",
                            m_scrollFrom + (m_scrollTo - m_scrollFrom) * share);
        if (m_scrollTime > duration) {
            m_scrolling = false;
            findGap();
            scrollIfNeeded();
        }
    }
    place();
    if (!m_held && !m_proxyWay.running)
        complete();
}

bool ReorderArea::isRunning() const
{
    if (m_timer.isRunning())
        return true;
    if (!m_reordering)
        return false;
    if (m_proxyWay.running || m_motion.isRunning() || m_scrolling)
        return true;
    return std::any_of(m_near.cbegin(), m_near.cend(), [this](QObject *row) {
        const RowParts parts = m_parts.value(row);
        return parts.shift && parts.shift->isRunning();
    });
}

} // namespace Material3
