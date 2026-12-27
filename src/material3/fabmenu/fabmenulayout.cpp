// SPDX-License-Identifier: BSD-3-Clause
// Derived from Material's library for Jetpack Compose, Compose Material 3 1.5.0, see
// fabmenulayout.h. Copyright 2024 The Android Open Source Project. Used under the Apache
// License, Version 2.0, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are
// part of this project (BSD-3-Clause, see LICENSE).
//
// Short references: FM is compose material3: FloatingActionButtonMenu.kt.

#include "fabmenulayout.h"

#include "motion/itemseen.h"
#include "spring/springs.h"

#include <QtGui/QKeyEvent>

#include <algorithm>

namespace Material3 {

FabMenuLayout::FabMenuLayout(QQuickItem *parent) : ChildLayout(parent) { }

FabMenuLayout::~FabMenuLayout() = default;

void FabMenuLayout::setExpanded(bool expanded)
{
    if (m_expanded == expanded)
        return;
    m_expanded = expanded;
    // what an app did with the visible of the items the menu keeps unseen (see the header)
    if (expanded && isComponentComplete())
        look();
    emit expandedChanged();
    forceLayout();
}

void FabMenuLayout::setButton(QQuickItem *button)
{
    if (m_button == button)
        return;
    if (m_button) {
        m_button->removeEventFilter(this);
        // no item of the menu, and no longer in it
        if (m_button->parentItem() == this) {
            QQuickItem *before = m_button;
            m_button = nullptr;
            before->setParentItem(nullptr);
        }
    }
    m_button = button;
    if (button) {
        button->setParentItem(this);
        // the keys that lead from the button into the items (FM:138-152)
        button->installEventFilter(this);
    }
    emit buttonChanged();
    forceLayout();
}

void FabMenuLayout::setHorizontalAlignment(int alignment)
{
    if (m_horizontalAlignment == alignment)
        return;
    const int before = effectiveHorizontalAlignment();
    m_horizontalAlignment = alignment;
    emit horizontalAlignmentChanged();
    if (before != effectiveHorizontalAlignment())
        emit effectiveHorizontalAlignmentChanged();
    forceLayout();
}

void FabMenuLayout::setMirrored(bool mirrored)
{
    if (m_mirrored == mirrored)
        return;
    const int before = effectiveHorizontalAlignment();
    m_mirrored = mirrored;
    emit mirroredChanged();
    if (before != effectiveHorizontalAlignment())
        emit effectiveHorizontalAlignmentChanged();
    forceLayout();
}

int FabMenuLayout::effectiveHorizontalAlignment() const
{
    // Alignment.Horizontal.align with the layout direction (FM:181, 186, 299)
    if (m_horizontalAlignment & Qt::AlignHCenter)
        return Qt::AlignHCenter;
    const bool start = m_horizontalAlignment & Qt::AlignLeft;
    return start != m_mirrored ? Qt::AlignLeft : Qt::AlignRight;
}

QQuickItem *FabMenuLayout::itemAt(int index) const
{
    return index >= 0 && index < m_items.size() ? m_items.at(index) : nullptr;
}

bool FabMenuLayout::moves() const
{
    return m_staggerMade && isSeen(this);
}

// Another end for the two springs of an item: on the way there from where each is, with the
// velocity it has (see the header), or there at once
void FabMenuLayout::follow(Member &member, bool shown, bool moves)
{
    if (member.shown == shown)
        return;
    member.shown = shown;
    const double target = shown ? 1.0 : 0.0; // FM:355-356
    if (!moves) {
        if (member.widthSpring)
            member.widthSpring->setValue(target);
        if (member.alphaSpring)
            member.alphaSpring->setValue(target);
        member.width = target;
        member.alpha = target;
        return;
    }
    const Theme::MotionScheme scheme = Springs::motionScheme(this);
    if (!member.widthSpring) {
        member.widthSpring.emplace(SpringDescription(), member.width);
        member.widthSpring->snapToEnd = true;
    }
    if (!member.alphaSpring) {
        member.alphaSpring.emplace(SpringDescription(), member.alpha);
        member.alphaSpring->snapToEnd = true;
    }
    // MotionSchemeKeyTokens.FastSpatial and FastEffects (FM:342-343, 361, 368)
    member.widthSpring->spring = Springs::spring(scheme, Springs::FastSpatial);
    member.widthSpring->animateTo(target);
    member.alphaSpring->spring = Springs::spring(scheme, Springs::FastEffects);
    member.alphaSpring->animateTo(target);
}

// Whether a child may be an item: not the button, not what holds the held items, and not what
// has no width of its own or no height, a Repeater (see the header)
static bool mayBeItem(const QQuickItem *child)
{
    return child->implicitWidth() > 0.0 && child->height() > 0.0;
}

// What Qt makes beside an item that is drawn into a layer, as a child of the item's parent
// (Qt 6.11.3: qquickitem.cpp, QQuickItemLayer::activate()): no child of an app's, and none
// that has a place in the order of the items
static bool isLayerSource(const QQuickItem *child)
{
    return child->inherits("QQuickShaderEffectSource");
}

void FabMenuLayout::order()
{
    // what is gone
    m_order.removeIf([](const QPointer<QQuickItem> &item) { return item.isNull(); });
    // The children of the moment in their order take the places of those that were children
    // before, one after the other; a new one stands after the child before it. The held
    // items stay where they are.
    QList<QQuickItem *> present;
    const QList<QQuickItem *> children = childItems();
    for (QQuickItem *child : children) {
        if (child != m_button && child != m_holder && !isLayerSource(child))
            present.append(child);
    }
    QList<QPointer<QQuickItem>> ordered;
    qsizetype next = 0;
    const auto takePresent = [&](qsizetype until) {
        for (; next < until; ++next)
            ordered.append(present.at(next));
    };
    for (const QPointer<QQuickItem> &item : std::as_const(m_order)) {
        if (item->parentItem() == m_holder && m_holder) {
            ordered.append(item);
            continue;
        }
        // one that was there before: all present ones up to it come here
        const qsizetype at = present.indexOf(item.data(), next);
        if (at >= 0)
            takePresent(at + 1);
    }
    takePresent(present.size());
    m_order = ordered;
}

void FabMenuLayout::hold(QQuickItem *item, Member &member)
{
    if (!m_holder) {
        m_moves = true;
        m_holder = new QQuickItem(this);
        m_holder->setVisible(false);
        m_moves = false;
    }
    m_moves = true;
    item->setParentItem(m_holder);
    m_moves = false;
    member.held = true;
    // the menu is not told when a child of another item goes
    connect(item, &QObject::destroyed, this, &FabMenuLayout::changed);
}

void FabMenuLayout::release(QQuickItem *item, Member &member)
{
    disconnect(item, &QObject::destroyed, this, &FabMenuLayout::changed);
    m_moves = true;
    item->setParentItem(this);
    // where it stands among the children, for the Tab key: before the next one that is a
    // child, or before the button
    QQuickItem *following = m_button && m_button->parentItem() == this ? m_button.data() : nullptr;
    const qsizetype at = m_order.indexOf(item);
    for (qsizetype i = at + 1; at >= 0 && i < m_order.size(); ++i) {
        if (m_order.at(i) && m_order.at(i)->parentItem() == this) {
            following = m_order.at(i);
            break;
        }
    }
    if (following)
        item->stackBefore(following);
    m_moves = false;
    member.held = false;
}

// The focus of a scope that is not the active one, on an item that goes or on what is in it:
// it would be the active focus once the scope is, and the item would get the keys unseen. As
// a FloatingToolbarLayout does for its contents (floatingtoolbar/floatingtoolbarlayout.cpp).
void FabMenuLayout::leaveScopedFocus(QQuickItem *item)
{
    QQuickItem *scope = parentItem();
    while (scope && !scope->isFocusScope() && scope->parentItem())
        scope = scope->parentItem();
    QQuickItem *held = scope ? scope->scopedFocusItem() : nullptr;
    while (held && held != item && !item->isAncestorOf(held))
        held = held->isFocusScope() ? held->scopedFocusItem() : nullptr;
    if (held)
        held->setFocus(false);
}

void FabMenuLayout::look()
{
    if (!m_holder || !isVisible())
        return;
    const QList<QQuickItem *> held = m_holder->childItems();
    for (QQuickItem *item : held) {
        const auto member = m_members.find(item);
        if (member == m_members.end())
            continue;
        release(item, member->second);
        if (item->isVisible())
            hold(item, member->second);
        else
            m_members.erase(member); // the app has hidden it: no item
    }
}

void FabMenuLayout::arrange(const QList<QQuickItem *> &children)
{
    // while an item is moved to where nothing sees it or back, nothing is placed
    if (m_moves)
        return;
    // the menu sets the sizes itself and reads its own after it has set it
    setArrangesOnce(true);
    const int countBefore = int(m_items.size());
    const int shownBefore = m_stagger.value();

    // a button that is not visible has no place, as no button (FM:164-174)
    QQuickItem *button = m_button && children.contains(m_button.data()) ? m_button.data() : nullptr;
    // the last of the children, also after an item that came later (see the header)
    if (m_button && m_button->parentItem() == this) {
        const QList<QQuickItem *> all = childItems();
        if (all.constLast() != m_button)
            m_button->stackAfter(all.constLast());
    }
    order();
    m_items.clear();
    for (const QPointer<QQuickItem> &item : std::as_const(m_order)) {
        const auto member = m_members.find(item.data());
        const bool held = member != m_members.end() && member->second.held;
        // a child that an app has hidden is none, nor is a Repeater (see the header)
        if (held || (children.contains(item.data()) && mayBeItem(item)))
            m_items.append(item);
    }
    // an item that is none any more is one anew when it comes back
    for (auto member = m_members.begin(); member != m_members.end();) {
        if (m_items.contains(const_cast<QQuickItem *>(member->first)))
            ++member;
        else
            member = m_members.erase(member);
    }
    const int count = int(m_items.size());

    // The stagger: made with its end, then on its way to another one (FM:253-261)
    const bool moving = moves();
    const int target = m_expanded ? count : 0;
    if (!m_staggerMade) {
        m_stagger.setValue(target);
        m_staggerMade = true;
    } else if (m_stagger.target() != target) {
        if (moving) {
            // MotionSchemeKeyTokens.SlowEffects (FM:208)
            m_stagger.animateTo(target,
                                Springs::spring(Springs::motionScheme(this), Springs::SlowEffects));
        } else {
            m_stagger.setValue(target);
        }
    }

    double columnWidth = 0.0;
    double itemsHeight = 0.0;
    bool anyPlaced = false;
    bool focusGoes = false;
    bool again = false;
    for (int i = 0; i < count; ++i) {
        QQuickItem *item = m_items.at(i);
        const auto [entry, isNew] = m_members.try_emplace(item);
        Member &member = entry->second;
        // itemVisible (FM:283), which the ruler tells the item (FM:296, 356)
        const bool shown = i >= count - m_stagger.value();
        if (isNew) {
            // made with its end (FM:363, 370)
            member.shown = shown;
            member.width = member.alpha = shown ? 1.0 : 0.0;
        } else {
            follow(member, shown, moving);
        }
        // not placed while its opacity is none (FM:372-375): held where nothing sees it
        const double alpha = member.alphaNow();
        const bool placed = alpha != 0.0;
        if (!placed && !member.held) {
            if (item->hasActiveFocus())
                focusGoes = true;
            else
                leaveScopedFocus(item);
            hold(item, member);
        } else if (placed && member.held) {
            release(item, member);
            // hidden by an app meanwhile: no item, with the next arrangement
            again = again || (isVisible() && !item->isVisible());
        }
        item->setOpacity(std::clamp(alpha, 0.0, 1.0));
        // FM:386-387, not rounded
        item->setWidth(item->implicitWidth() * std::max(0.0, member.widthNow()));
        columnWidth = std::max(columnWidth, item->width()); // FM:264
        itemsHeight += item->height();
        anyPlaced = anyPlaced || placed;
    }
    // see the header: Qt would leave the focus on what is no longer seen
    if (focusGoes && m_button)
        m_button->forceActiveFocus(Qt::TabFocusReason);

    const double buttonWidth = button ? button->width() : 0.0;
    const double buttonHeight = button ? button->height() : 0.0;
    // FM:266-280
    const double gaps = count > 0 ? itemSpacing * (count - 1) : 0.0;
    const double bottomPadding =
            buttonHeight > 0.0 ? buttonHeight + buttonPaddingBottom + paddingBottom : 0.0;
    const double fullHeight = itemsHeight + gaps + bottomPadding;
    const double columnHeight = anyPlaced ? fullHeight : 0.0; // FM:292
    // FM:162-177
    const double contentWidth = button ? std::max(buttonWidth, columnWidth) : columnWidth;
    const double contentHeight =
            button ? std::max(buttonHeight + buttonPaddingBottom, columnHeight) : columnHeight;
    setImplicitSize(contentWidth + 2.0 * paddingHorizontal, contentHeight); // FM:127

    // In an item that is larger: at the bottom, and at the side of the alignment
    const int alignment = effectiveHorizontalAlignment();
    const auto align = [alignment](double size, double room) {
        return alignment == Qt::AlignLeft ? 0.0
                : alignment == Qt::AlignHCenter ? (room - size) / 2.0 : room - size;
    };
    const double left = align(contentWidth + 2.0 * paddingHorizontal, width()) + paddingHorizontal;
    const double bottom = height();
    // FM:297-305, from the top of all items, whether one is placed or not
    double y = bottom - std::max(contentHeight, fullHeight);
    for (QQuickItem *item : std::as_const(m_items)) {
        item->setPosition(QPointF(left + align(item->width(), contentWidth), y));
        y += item->height() + itemSpacing;
    }
    if (button) {
        // FM:185-188
        button->setPosition(QPointF(left + align(buttonWidth, contentWidth),
                                    bottom - buttonHeight - buttonPaddingBottom));
    }

    if (isRunning())
        MotionClock::run(this);
    const bool running = isRunning();
    const bool tellsMoving = running != m_moving;
    m_moving = running;
    if (again)
        polish();
    if (countBefore != count)
        emit countChanged();
    if (shownBefore != m_stagger.value())
        emit shownCountChanged();
    if (tellsMoving)
        emit movingChanged();
}

void FabMenuLayout::geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry)
{
    ChildLayout::geometryChange(newGeometry, oldGeometry);
    // the menu stands at the bottom; without effect while it is placing
    if (newGeometry.height() != oldGeometry.height())
        forceLayout();
}

void FabMenuLayout::itemChange(ItemChange change, const ItemChangeData &value)
{
    // not what the menu itself moves to where nothing sees it and back
    if (!m_moves) {
        if (change == ItemChildAddedChange && value.item != m_button && value.item != m_holder
            && !isLayerSource(value.item) && !m_order.contains(value.item)) {
            m_order.append(value.item);
        } else if (change == ItemChildRemovedChange) {
            // An item that is given another parent is what it was before the menu had it:
            // opaque and at its own width. Not now: it may be going for good, and is then no
            // longer what its handlers expect; one that is still there is given them back
            // when the events are next handled.
            if (m_members.count(value.item) > 0) {
                const QPointer<QQuickItem> gone(value.item);
                const QPointer<FabMenuLayout> menu(this);
                QMetaObject::invokeMethod(
                        value.item,
                        [gone, menu] {
                            if (!gone || (menu && (gone->parentItem() == menu
                                                   || gone->parentItem() == menu->m_holder)))
                                return;
                            gone->setOpacity(1.0);
                            gone->resetWidth();
                        },
                        Qt::QueuedConnection);
            }
            m_members.erase(value.item);
            m_items.removeAll(value.item);
            m_order.removeAll(value.item);
            if (value.item == m_button)
                value.item->removeEventFilter(this);
        }
    }
    ChildLayout::itemChange(change, value);
}

bool FabMenuLayout::eventFilter(QObject *watched, QEvent *event)
{
    // From the button to the first item at the top, while the menu is expanded: Tab without
    // Shift, and Down, also that of the number pad (FM:138-152)
    if (watched == m_button && m_expanded && event->type() == QEvent::KeyPress) {
        const auto *key = static_cast<const QKeyEvent *>(event);
        const bool tab = key->key() == Qt::Key_Tab && !(key->modifiers() & Qt::ShiftModifier);
        if (tab || key->key() == Qt::Key_Down) {
            focusFirstItem();
            event->accept();
            return true;
        }
    }
    return ChildLayout::eventFilter(watched, event);
}

void FabMenuLayout::focusFirstItem()
{
    for (QQuickItem *item : std::as_const(m_items)) {
        if (item->isVisible() && item->isEnabled()) {
            item->forceActiveFocus(Qt::TabFocusReason);
            return;
        }
    }
}

void FabMenuLayout::advance(double milliseconds)
{
    m_stagger.advance(milliseconds);
    for (auto &entry : m_members) {
        Member &member = entry.second;
        if (member.widthSpring)
            member.widthSpring->advance(milliseconds);
        if (member.alphaSpring)
            member.alphaSpring->advance(milliseconds);
    }
    // places the items anew, and lets those begin that the stagger has reached
    forceLayout();
}

bool FabMenuLayout::isRunning() const
{
    if (m_stagger.isRunning())
        return true;
    return std::any_of(m_members.begin(), m_members.end(),
                       [](const auto &entry) { return entry.second.isRunning(); });
}

} // namespace Material3
