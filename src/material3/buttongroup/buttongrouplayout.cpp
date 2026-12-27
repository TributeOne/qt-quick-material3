// SPDX-License-Identifier: BSD-3-Clause
// Derived from Material's library for Jetpack Compose, Compose Material 3 1.5.0, see
// buttongrouplayout.h.
// Copyright 2024 The Android Open Source Project. Copyright 2025 The Android Open Source
// Project. Used under the Apache License, Version 2.0, see THIRD_PARTY_NOTICES.md. The Qt
// integration and all changes are part of this project (BSD-3-Clause, see LICENSE).
//
// Short references: as in buttongrouplayout.h.

#include "buttongrouplayout.h"

#include "motion/itemseen.h"
#include "spring/springs.h"

#include <QtCore/QMetaMethod>
#include <QtCore/QMetaProperty>
#include <QtCore/QVariant>

#include <algorithm>

namespace Material3 {

// The property that says whether a child is pressed: down, which a button of Qt Quick
// Controls has (a press that has left the button is none), else pressed
static int pressProperty(const QObject *child)
{
    const QMetaObject *meta = child->metaObject();
    const int down = meta->indexOfProperty("down");
    return down >= 0 ? down : meta->indexOfProperty("pressed");
}

static bool readBool(const QObject *child, int property)
{
    return property >= 0 && child->metaObject()->property(property).read(child).toBool();
}

static ButtonGroupItem *attachedTo(const QQuickItem *child)
{
    return qobject_cast<ButtonGroupItem *>(
            qmlAttachedPropertiesObject<ButtonGroupItem>(child, false));
}

ButtonGroupLayout *ButtonGroupItem::group() const
{
    const auto *item = qobject_cast<const QQuickItem *>(parent());
    return item ? qobject_cast<ButtonGroupLayout *>(item->parentItem()) : nullptr;
}

void ButtonGroupItem::tellGroup() const
{
    if (ButtonGroupLayout *layout = group())
        layout->itemChanged(qobject_cast<QQuickItem *>(parent()));
}

void ButtonGroupItem::setWeight(qreal weight)
{
    if (m_weight == weight)
        return;
    m_weight = weight;
    emit weightChanged();
    tellGroup();
}

bool ButtonGroupItem::animateWidth() const
{
    if (m_animateWidth)
        return *m_animateWidth;
    const ButtonGroupLayout *layout = group();
    return !layout || !layout->isConnected();
}

void ButtonGroupItem::setAnimateWidth(bool animateWidth)
{
    if (m_animateWidth == animateWidth)
        return;
    m_animateWidth = animateWidth;
    defaultsChanged();
    tellGroup();
}

void ButtonGroupItem::resetAnimateWidth()
{
    if (!m_animateWidth)
        return;
    m_animateWidth.reset();
    defaultsChanged();
    tellGroup();
}

void ButtonGroupItem::defaultsChanged()
{
    emit animateWidthChanged();
    if (!m_compressionLimit)
        emit compressionLimitChanged();
}

// ButtonGroupParentData.compressionLimit is 0 (BG:920) until animateWidth gives the child one
// (BG:1046-1057)
qreal ButtonGroupItem::compressionLimit() const
{
    if (m_compressionLimit)
        return *m_compressionLimit;
    return animateWidth() ? defaultCompressionLimit : 0.0;
}

void ButtonGroupItem::setCompressionLimit(qreal compressionLimit)
{
    if (m_compressionLimit == compressionLimit)
        return;
    m_compressionLimit = compressionLimit;
    emit compressionLimitChanged();
    tellGroup();
}

void ButtonGroupItem::resetCompressionLimit()
{
    if (!m_compressionLimit)
        return;
    m_compressionLimit.reset();
    emit compressionLimitChanged();
    tellGroup();
}

void ButtonGroupItem::setAlignment(int alignment)
{
    if (m_alignment == alignment)
        return;
    m_alignment = alignment;
    emit alignmentChanged();
    tellGroup();
}

CornerShape ButtonGroupLayout::connectedShape(Place place, bool pressed, bool checked)
{
    // TB:1705-1712
    if (!pressed && checked)
        return CornerShape::all(CornerSize::full()); // connectedButtonCheckedShape, BG:240
    const CornerSize inner = CornerSize::dp(pressed ? pressedInnerCorner : innerCorner);
    const CornerSize outer = CornerSize::full(); // ShapeDefaults.CornerFull
    switch (place) {
    case Leading: // BG:196-215
        return { outer, inner, inner, outer };
    case Trailing: // BG:218-237
        return { inner, outer, outer, inner };
    case Middle: // ShapeDefaults.Small, and BG:243-245
        break;
    }
    return CornerShape::all(inner);
}

ButtonGroupLayout::ButtonGroupLayout(QQuickItem *parent) : ChildLayout(parent) { }

ButtonGroupLayout::~ButtonGroupLayout() = default;

void ButtonGroupLayout::setSpacing(qreal spacing)
{
    if (m_spacing == spacing)
        return;
    m_spacing = spacing;
    emit spacingChanged();
    changed();
}

void ButtonGroupLayout::setExpandedRatio(qreal expandedRatio)
{
    if (m_expandedRatio == expandedRatio)
        return;
    m_expandedRatio = expandedRatio;
    emit expandedRatioChanged();
    changed();
}

void ButtonGroupLayout::setConnected(bool connected)
{
    if (m_connected == connected)
        return;
    m_connected = connected;
    emit connectedChanged();
    // the default of animateWidth follows
    const QList<QQuickItem *> children = childItems();
    for (QQuickItem *child : children) {
        const ButtonGroupItem *attached = attachedTo(child);
        if (attached && !attached->animateWidthSet())
            const_cast<ButtonGroupItem *>(attached)->defaultsChanged();
        itemChanged(child);
    }
    changed();
}

void ButtonGroupLayout::setVerticalAlignment(int alignment)
{
    if (m_verticalAlignment == alignment)
        return;
    m_verticalAlignment = alignment;
    emit verticalAlignmentChanged();
    changed();
}

void ButtonGroupLayout::setMirrored(bool mirrored)
{
    if (m_mirrored == mirrored)
        return;
    m_mirrored = mirrored;
    emit mirroredChanged();
    changed();
}

QQmlListProperty<QQuickItem> ButtonGroupLayout::overflowedItems()
{
    return QQmlListProperty<QQuickItem>(
            this, nullptr,
            [](QQmlListProperty<QQuickItem> *list) {
                return static_cast<ButtonGroupLayout *>(list->object)->m_overflowed.size();
            },
            [](QQmlListProperty<QQuickItem> *list, qsizetype index) {
                return static_cast<ButtonGroupLayout *>(list->object)->m_overflowed.at(index);
            });
}

void ButtonGroupLayout::setOverflowItem(QQuickItem *item)
{
    if (m_overflowItem == item)
        return;
    if (m_overflowItem)
        disconnect(m_overflowItem, nullptr, this, nullptr);
    m_overflowItem = item;
    if (item) {
        forget(item);
        if (item->parentItem() != this)
            item->setParentItem(this);
    }
    emit overflowItemChanged();
    changed();
}

// A child that no longer grows when it is pressed is at rest at once
void ButtonGroupLayout::itemChanged(QQuickItem *child)
{
    const auto found = m_members.find(child);
    if (found != m_members.end() && found->second.press && !animatesWidth(child))
        found->second.press->jumpTo(false);
    tellMoving();
    changed();
}

bool ButtonGroupLayout::animatesWidth(const QQuickItem *child) const
{
    const ButtonGroupItem *attached = attachedTo(child);
    if (attached && attached->animateWidthSet())
        return *attached->animateWidthSet();
    return !m_connected;
}

// MotionSchemeKeyTokens.FastSpatial (BG:138, TB:176)
SpringDescription ButtonGroupLayout::spring() const
{
    return Springs::spring(Springs::motionScheme(this), Springs::FastSpatial);
}

void ButtonGroupLayout::watch(QQuickItem *child)
{
    if (child == m_overflowItem || m_members.count(child))
        return;
    Member &member = m_members[child];
    const QMetaObject *meta = child->metaObject();
    member.pressProperty = pressProperty(child);
    member.checkedProperty = meta->indexOfProperty("checked");
    member.backgroundProperty = meta->indexOfProperty("background");
    const QMetaObject *own = metaObject();
    const QMetaMethod changed = own->method(own->indexOfSlot("memberChanged()"));
    for (int property : { member.pressProperty, member.checkedProperty }) {
        if (property < 0)
            continue;
        const QMetaProperty metaProperty = meta->property(property);
        if (metaProperty.hasNotifySignal())
            connect(child, metaProperty.notifySignal(), this, changed);
    }
    if (member.backgroundProperty >= 0) {
        const QMetaProperty background = meta->property(member.backgroundProperty);
        if (background.hasNotifySignal()) {
            connect(child, background.notifySignal(), this,
                    own->method(own->indexOfSlot("memberBackgroundChanged()")));
        }
    }
    member.down = readBool(child, member.pressProperty);
    member.checked = readBool(child, member.checkedProperty);
}

void ButtonGroupLayout::memberBackgroundChanged()
{
    const auto found = m_members.find(qobject_cast<QQuickItem *>(sender()));
    if (found == m_members.end())
        return;
    found->second.backgroundChanged = true;
    changed();
}

void ButtonGroupLayout::forget(QQuickItem *child)
{
    const auto found = m_members.find(child);
    if (found == m_members.end())
        return;
    letGo(found->second);
    m_members.erase(found);
    if (m_overflowed.removeAll(child) > 0)
        emit overflowedItemsChanged();
    tellMoving();
}

void ButtonGroupLayout::itemChange(ItemChange change, const ItemChangeData &value)
{
    if (change == ItemChildAddedChange)
        watch(value.item);
    else if (change == ItemChildRemovedChange)
        forget(value.item);
    ChildLayout::itemChange(change, value);
}

bool ButtonGroupLayout::isHiddenByLayout(const QQuickItem *child) const
{
    return m_overflowed.contains(const_cast<QQuickItem *>(child));
}

void ButtonGroupLayout::memberChanged()
{
    auto *child = qobject_cast<QQuickItem *>(sender());
    const auto found = m_members.find(child);
    if (found == m_members.end())
        return;
    follow(child, found->second, true);
}

// Takes what a child says of itself; what follows from it moves, unless nobody sees it
void ButtonGroupLayout::follow(QQuickItem *child, Member &member, bool moves)
{
    const bool down = readBool(child, member.pressProperty);
    const bool checked = readBool(child, member.checkedProperty);
    const bool seen = moves && isSeen(child);
    bool widthChanges = false;
    if (down != member.down) {
        member.down = down;
        if (animatesWidth(child) || member.press) {
            if (!member.press)
                member.press = std::make_unique<ButtonGroupPress>();
            if (seen && animatesWidth(child))
                member.press->setPressed(down, spring());
            else
                member.press->jumpTo(down && animatesWidth(child));
            widthChanges = true;
        }
    }
    member.checked = checked;
    if (member.shape) {
        const CornerShape target = connectedShape(member.place, member.down, member.checked);
        if (seen)
            member.shape->animateTo(target, spring());
        else
            member.shape->jumpTo(target);
        draw(member);
    }
    if (isRunning())
        MotionClock::run(this);
    tellMoving();
    if (widthChanges)
        forceLayout();
}

// The container of a child that is shown in a connected group has the shape of its place
void ButtonGroupLayout::shape(QQuickItem *child, Member &member, Place place)
{
    if (member.backgroundChanged) {
        member.backgroundChanged = false;
        QQuickItem *container = member.backgroundProperty < 0
                ? nullptr
                : child->metaObject()
                          ->property(member.backgroundProperty)
                          .read(child)
                          .value<QQuickItem *>();
        if (container && container->metaObject()->indexOfProperty("topLeftRadius") < 0)
            container = nullptr;
        if (member.container != container) {
            letGo(member);
            member.container = container;
            if (container) {
                const QMetaObject *meta = container->metaObject();
                static constexpr const char *names[] = { "topLeftRadius", "topRightRadius",
                                                         "bottomRightRadius",
                                                         "bottomLeftRadius" };
                for (size_t i = 0; i < 4; ++i)
                    member.corners[i] = meta->property(meta->indexOfProperty(names[i]));
            }
        }
    }
    if (!member.container)
        return;
    const CornerShape target = connectedShape(place, member.down, member.checked);
    if (!member.shape) {
        member.shape = std::make_unique<CornerShapeMotion>(target);
    } else if (member.place != place) {
        // other shapes: the state of the way is made anew (TB:1715)
        member.shape->jumpTo(target);
    }
    member.place = place;
    draw(member);
}

// The corners are the container's own again
void ButtonGroupLayout::letGo(Member &member)
{
    member.shape.reset();
    member.written = { -1.0, -1.0, -1.0, -1.0 };
    member.backgroundChanged = true;
    QQuickItem *container = member.container;
    member.container = nullptr;
    if (!container)
        return;
    for (const QMetaProperty &corner : member.corners) {
        if (corner.isValid())
            corner.reset(container);
    }
    if (container->metaObject()->indexOfMethod("retakeShape()") >= 0)
        QMetaObject::invokeMethod(container, "retakeShape");
}

// Writes the corners of the shape that is shown, those that are other than the ones written
// last
void ButtonGroupLayout::draw(Member &member) const
{
    QQuickItem *container = member.container;
    if (!container || !member.shape)
        return;
    // top start, top end, bottom end, bottom start; the start is the right edge when mirrored
    const std::array<double, 4> radii =
            member.shape->shown().radiiIn(container->width(), container->height());
    const std::array<double, 4> corners = m_mirrored
            ? std::array<double, 4> { radii[1], radii[0], radii[3], radii[2] }
            : std::array<double, 4> { radii[0], radii[1], radii[2], radii[3] };
    for (size_t i = 0; i < 4; ++i) {
        if (corners[i] == member.written[i])
            continue;
        member.written[i] = corners[i];
        member.corners[i].write(container, corners[i]);
    }
}

void ButtonGroupLayout::arrange(const QList<QQuickItem *> &children)
{
    // the children that have a place: not the indicator, and not what asks for nothing
    QList<QQuickItem *> placed;
    QList<ButtonGroupMeasure::Child> asked;
    placed.reserve(children.size());
    asked.reserve(children.size());
    ++m_arrangement;
    // what all the children ask for in one row: those without a weight and the spacing
    double implicitWidth = 0.0;
    for (QQuickItem *child : children) {
        if (child == m_overflowItem)
            continue;
        const ButtonGroupItem *attached = attachedTo(child);
        const double weight = attached ? attached->weight() : 0.0;
        if (child->implicitWidth() <= 0 && !(weight > 0.0))
            continue;
        const auto found = m_members.find(child);
        if (found != m_members.end())
            found->second.placedIn = m_arrangement;
        const double pressed = found != m_members.end() && found->second.press
                ? found->second.press->value()
                : 0.0;
        // a child that does not grow gives its neighbors nothing unless it says so (BG:920,
        // 1046-1057)
        const double limit = attached && attached->compressionLimitSet()
                ? *attached->compressionLimitSet()
                : animatesWidth(child) ? ButtonGroupItem::defaultCompressionLimit : 0.0;
        if (!placed.isEmpty())
            implicitWidth += m_spacing;
        if (!(weight > 0.0))
            implicitWidth += child->implicitWidth();
        placed.append(child);
        asked.append({ child->implicitWidth(), weight, pressed, limit });
    }

    const double overflowWidth = m_overflowItem ? m_overflowItem->implicitWidth() : 0.0;
    const ButtonGroupMeasure measure =
            ButtonGroupMeasure::of(asked, m_spacing, m_expandedRatio,
                                   widthValid() ? width() : ButtonGroupMeasure::unbounded,
                                   overflowWidth);

    // what does not fit is hidden, and is shown again when it fits
    QList<QQuickItem *> overflowed;
    for (qsizetype i = measure.shown; i < placed.size(); ++i)
        overflowed.append(placed.at(i));
    const bool overflowedChanged = overflowed != m_overflowed;
    const QList<QQuickItem *> before = m_overflowed;
    m_overflowed = overflowed;
    for (QQuickItem *child : before) {
        if (!overflowed.contains(child))
            child->setVisible(true);
    }
    for (QQuickItem *child : std::as_const(overflowed))
        child->setVisible(false);

    // the highest child that is shown (BG:795)
    double height = 0.0;
    for (int i = 0; i < measure.shown; ++i)
        height = std::max(height, placed.at(i)->height());
    const bool overflowing = !overflowed.isEmpty();
    if (measure.shown == 0 && overflowing && m_overflowItem)
        height = m_overflowItem->height();
    setImplicitSize(implicitWidth, height);

    const double groupWidth = widthValid() ? width() : measure.space;
    const QList<double> positions = measure.positions(m_spacing, groupWidth, m_mirrored);
    const auto aligned = [height](int alignment, double itemHeight) {
        if (alignment & Qt::AlignBottom)
            return height - itemHeight;
        if (alignment & Qt::AlignVCenter)
            return (height - itemHeight) / 2.0;
        return 0.0;
    };
    for (int i = 0; i < measure.shown; ++i) {
        QQuickItem *child = placed.at(i);
        const ButtonGroupItem *attached = attachedTo(child);
        // the child's own alignment before the group's (BG:799-803)
        const int alignment = attached && attached->alignment() != 0 ? attached->alignment()
                                                                     : m_verticalAlignment;
        child->setWidth(measure.widths.at(i));
        child->setPosition(QPointF(positions.at(i), aligned(alignment, child->height())));
    }
    if (m_overflowItem) {
        m_overflowItem->setVisible(overflowing);
        // as wide as it asks to be, and no wider than what is left for it (BG:711-713)
        if (overflowing && measure.overflowRoom < m_overflowItem->implicitWidth())
            m_overflowItem->setWidth(measure.overflowRoom);
        else
            m_overflowItem->resetWidth();
        // after the children that are shown and their spacing (BG:805-808)
        const double x = m_mirrored ? groupWidth - measure.shownSpace - m_overflowItem->width()
                                    : measure.shownSpace;
        m_overflowItem->setPosition(
                QPointF(x, aligned(m_verticalAlignment, m_overflowItem->height())));
    }

    // the shapes of a connected group, by the place among the children that are shown
    for (int i = 0; i < placed.size(); ++i) {
        const auto found = m_members.find(placed.at(i));
        if (found == m_members.end())
            continue;
        if (!m_connected || i >= measure.shown) {
            letGo(found->second);
            continue;
        }
        const Place place = i == 0 ? Leading : i == measure.shown - 1 ? Trailing : Middle;
        shape(placed.at(i), found->second, place);
    }
    // and none for a child that has no place any more
    for (auto &[child, member] : m_members) {
        if (member.container && member.placedIn != m_arrangement)
            letGo(member);
    }

    if (m_visibleCount != measure.shown) {
        m_visibleCount = measure.shown;
        emit visibleCountChanged();
    }
    if (overflowedChanged)
        emit overflowedItemsChanged();
    if (m_overflowing != overflowing) {
        m_overflowing = overflowing;
        emit overflowingChanged();
    }
}

void ButtonGroupLayout::advance(double milliseconds)
{
    // what moves is what costs: the children are placed anew only when a width moved, and
    // corners are written only for a shape that moved
    bool widthMoved = false;
    for (auto &[child, member] : m_members) {
        if (member.press && member.press->isRunning()) {
            member.press->advance(milliseconds);
            widthMoved = true;
        }
        if (member.shape && member.shape->isRunning()) {
            member.shape->advance(milliseconds);
            draw(member);
        }
    }
    if (widthMoved)
        forceLayout();
    tellMoving();
}

bool ButtonGroupLayout::isRunning() const
{
    for (const auto &[child, member] : m_members) {
        if ((member.press && member.press->isRunning())
            || (member.shape && member.shape->isRunning())) {
            return true;
        }
    }
    return false;
}

void ButtonGroupLayout::tellMoving()
{
    const bool moving = isRunning();
    if (m_moving == moving)
        return;
    m_moving = moving;
    emit movingChanged();
}

} // namespace Material3
