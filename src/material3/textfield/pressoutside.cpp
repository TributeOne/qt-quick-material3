// SPDX-License-Identifier: BSD-3-Clause
// Derived from the Flutter framework 3.47.9 (https://github.com/flutter/flutter), see
// pressoutside.h.
// Copyright 2014 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#include "textfield/pressoutside.h"

#include "textfield/composedtext.h"

#include <QtQuick/QQuickItem>
#include <QtQuick/QQuickWindow>
#include <QtGui/QGuiApplication>
#include <QtGui/QInputMethod>
#include <QtGui/QMouseEvent>
#include <QtGui/QPointingDevice>
#include <QtGui/QTabletEvent>
#include <QtCore/QCoreApplication>

#include <algorithm>
#include <utility>

namespace Material3 {

bool (*PressOutside::keyboardClosesFirst)() = [] {
#ifdef Q_OS_IOS
    return QGuiApplication::inputMethod()->isVisible();
#else
    return false;
#endif
};
void (*PressOutside::hideKeyboard)() = [] { QGuiApplication::inputMethod()->hide(); };

PressOutside::PressOutside(QObject *parent) : QObject(parent) { }

void PressOutside::setField(QQuickItem *field)
{
    if (m_field == field)
        return;
    m_field = field;
    QCoreApplication *application = QCoreApplication::instance();
    if (m_field)
        application->installEventFilter(this);
    else
        application->removeEventFilter(this);
    emit fieldChanged();
}

bool PressOutside::isWindow(const QObject *watched) const
{
    return m_field && m_field->window() && watched == m_field->window();
}

void PressOutside::setSparesFingers(bool spares)
{
    if (m_sparesFingers == spares)
        return;
    m_sparesFingers = spares;
    emit sparesFingersChanged();
}

bool PressOutside::eventFilter(QObject *watched, QEvent *event)
{
    // Every event of the application comes by while the field has the focus: the type is asked
    // first, and a mouse that moves is none of these
    switch (event->type()) {
    case QEvent::MouseButtonPress: {
        auto *mouse = static_cast<QMouseEvent *>(event);
        // made from a touch, which has come by itself
        if (isWindow(watched) && mouse->source() == Qt::MouseEventNotSynthesized)
            pressed(mouse->position());
        break;
    }
    case QEvent::TabletPress:
        if (isWindow(watched))
            pressed(static_cast<QTabletEvent *>(event)->position());
        break;
    case QEvent::TouchBegin:
    case QEvent::TouchUpdate: {
        auto *touch = static_cast<QTouchEvent *>(event);
        // most are fingers that move; one that comes down beside another is an update too
        if (!touch->touchPointStates().testFlag(QEventPoint::State::Pressed) || !isWindow(watched))
            break;
        // a touch pad that tells of its touches presses nothing with them, and a stylus may come
        // as a touch (iOS)
        if (touch->deviceType() != QInputDevice::DeviceType::TouchScreen
            && touch->pointerType() != QPointingDevice::PointerType::Pen) {
            break;
        }
        if (m_sparesFingers && touch->pointerType() != QPointingDevice::PointerType::Pen)
            break;
        for (const QEventPoint &point : touch->points()) {
            if (point.state() == QEventPoint::Pressed)
                pressed(point.position());
        }
        break;
    }
    // With a busy event loop the release may follow at once
    case QEvent::MouseButtonRelease:
    case QEvent::TabletRelease:
    case QEvent::TouchEnd:
        if (isWindow(watched))
            letGo();
        break;
    default:
        break;
    }
    return false;
}

void PressOutside::pressed(const QPointF &position)
{
    m_letsGo = !isInside(position);
    if (m_letsGo)
        QMetaObject::invokeMethod(this, &PressOutside::letGo, Qt::QueuedConnection);
}

void PressOutside::letGo()
{
    if (!std::exchange(m_letsGo, false) || !m_field || !m_field->hasActiveFocus())
        return;
    // of a combo box's input to nobody either, and not to the combo box
    const QPointer<QQuickItem> owner = this->owner();
    QQuickItem *root = owner->window()->contentItem();
    QPointer<QQuickItem> outermost;
    if (keyboardClosesFirst()) {
        // what is being composed is not in the text yet, and hiding alone would lose it
        if (owner->window()->activeFocusItem()->property("inputMethodComposing").toBool())
            ComposedText::commitOnPlatform();
        outermost = root->scopedFocusItem();
        // the field has no active focus after this, and lets go of this object
        hideKeyboard();
    }
    if (!owner)
        return;
    owner->setFocus(false, Qt::MouseFocusReason);
    if (outermost && outermost != owner && outermost->isFocusScope() && !root->scopedFocusItem())
        outermost->setFocus(true, Qt::OtherFocusReason);
}

static bool isAt(const QQuickItem *item, const QPointF &position)
{
    return item->isVisible() && item->contains(item->mapFromScene(position));
}

// The uppermost item at the place that takes a press
static const QQuickItem *pressedItem(const QQuickItem *item, const QPointF &position)
{
    if (!item->isVisible() || !item->isEnabled())
        return nullptr;
    const bool contains = item->contains(item->mapFromScene(position));
    if (item->clip() && !contains)
        return nullptr;
    QList<QQuickItem *> children = item->childItems();
    std::stable_sort(children.begin(), children.end(),
                     [](const QQuickItem *a, const QQuickItem *b) { return a->z() < b->z(); });
    for (auto child = children.crbegin(); child != children.crend(); ++child) {
        if (const QQuickItem *found = pressedItem(*child, position))
            return found;
    }
    return contains && item->acceptedMouseButtons() != Qt::NoButton ? item : nullptr;
}

// A handle or the toolbar of the field's selection (TextSelectionHandle.qml,
// TextSelectionToolbar.qml), which lies in the overlay or in the item of a popup there, and names
// the editor it belongs to
static bool isHandleAt(const QQuickItem *item, const QQuickItem *owner, const QPointF &position)
{
    if (!item->isVisible())
        return false;
    const auto *editor = item->property("selectionOf").value<QQuickItem *>();
    if (editor && (editor == owner || owner->isAncestorOf(editor)) && isAt(item, position))
        return true;
    const auto children = item->childItems();
    return std::any_of(children.cbegin(), children.cend(),
                       [owner, &position](const QQuickItem *child) {
                           return isHandleAt(child, owner, position);
                       });
}

QQuickItem *PressOutside::owner() const
{
    for (QQuickItem *item = m_field->parentItem(); item; item = item->parentItem()) {
        if (item->inherits("QQuickComboBox")
            && item->property("contentItem").value<QQuickItem *>() == m_field) {
            return item;
        }
    }
    return m_field;
}

bool PressOutside::isInside(const QPointF &position) const
{
    const QQuickItem *owner = this->owner();
    if (isAt(owner, position))
        return true;
    const QQuickItem *pressed = pressedItem(m_field->window()->contentItem(), position);
    if (pressed && pressed->flags().testFlag(QQuickItem::ItemAcceptsInputMethod))
        return true;

    // The popups lie in the window's overlay, each an item whose QObject parent is the popup
    const auto layers = m_field->window()->contentItem()->childItems();
    for (const QQuickItem *layer : layers) {
        if (!layer->inherits("QQuickOverlay"))
            continue;
        if (isHandleAt(layer, owner, position))
            return true;
        const auto items = layer->childItems();
        for (const QQuickItem *item : items) {
            const QObject *popup = item->parent();
            if (!popup || !popup->inherits("QQuickPopup") || !isAt(item, position))
                continue;
            const auto *parent = popup->property("parent").value<QQuickItem *>();
            if (parent && (parent == owner || owner->isAncestorOf(parent)))
                return true;
        }
    }
    return false;
}

} // namespace Material3
