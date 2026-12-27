// SPDX-License-Identifier: BSD-3-Clause
// Derived from Material's library for Jetpack Compose, Compose Material 3 1.5.0, and from
// Compose Animation 1.12.0, see floatingtoolbarlayout.h. Copyright 2024, Copyright 2021 and
// Copyright 2020 The Android Open Source Project. Used under the Apache License, Version 2.0, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).
//
// Short references: FT is compose material3: FloatingToolbar.kt, AV compose animation 1.12.0:
// AnimatedVisibility.kt, EE compose animation 1.12.0: EnterExitTransition.kt.

#include "floatingtoolbarlayout.h"

#include "motion/itemseen.h"
#include "spring/springs.h"

#include <QtQuick/QQuickWindow>

#include <algorithm>

namespace Material3 {

// DefaultSizeAnimationSpec: spring(stiffness = Spring.StiffnessMediumLow), 400, with the
// damping ratio 1 (EE:1442-1443)
static constexpr SpringDescription interruptedSpring { 1.0, 400.0, 40.0 };
// DefaultOffsetAnimationSpec, the same numbers (EE:1257-1261)
static constexpr SpringDescription offsetSpring { 1.0, 400.0, 40.0 };

FloatingToolbarLayout::FloatingToolbarLayout(QQuickItem *parent) : QQuickItem(parent) { }

FloatingToolbarLayout::~FloatingToolbarLayout()
{
    // the contents are let go by ~QQuickItem(), and each row tells then that it placed anew
    for (const Part &part : m_parts) {
        if (part.slot)
            disconnect(part.slot, nullptr, this, nullptr);
    }
    if (m_fab)
        disconnect(m_fab, nullptr, this, nullptr);
}

void FloatingToolbarLayout::setOrientation(Qt::Orientation orientation)
{
    const bool vertical = orientation == Qt::Vertical;
    if (m_vertical == vertical)
        return;
    m_vertical = vertical;
    for (Part &part : m_parts) {
        if (part.slot)
            part.slot->setVertical(vertical);
    }
    emit orientationChanged();
    arrange();
}

void FloatingToolbarLayout::setExpanded(bool expanded)
{
    if (m_expanded == expanded)
        return;
    m_expanded = expanded;
    emit expandedChanged();
    if (!isComponentComplete())
        return;
    const bool moves = isSeen(this);
    if (m_fab) {
        const double target = expanded ? 1.0 : 0.0;
        if (moves) {
            if (!m_progress) {
                m_progress.emplace(SpringDescription(), 1.0 - target);
                m_progress->snapToEnd = true;
            }
            // updateTransition().animateFloat by FloatingToolbarDefaults.animationSpec(),
            // MotionSchemeKeyTokens.FastSpatial (FT:288, 695-699, 1580-1581), which goes on
            // with the velocity it has
            m_progress->spring = Springs::spring(Springs::motionScheme(this),
                                                 Springs::FastSpatial);
            m_progress->animateTo(target);
        } else if (m_progress) {
            m_progress->setValue(target);
        }
    } else {
        turn(Leading, moves);
        turn(Trailing, moves);
    }
    arrange();
    if (isRunning())
        MotionClock::run(this);
    tellMoving();
}

void FloatingToolbarLayout::setColors(int colors)
{
    if (m_colors == colors)
        return;
    m_colors = colors;
    emit colorsChanged();
}

void FloatingToolbarLayout::setBackground(QQuickItem *background)
{
    if (m_background == background)
        return;
    if (m_background && m_background->parentItem() == this)
        m_background->setParentItem(nullptr);
    m_background = background;
    if (background) {
        background->setParentItem(this);
        // behind the contents
        background->setZ(-1.0);
    }
    emit backgroundChanged();
    arrange();
}

void FloatingToolbarLayout::setMirrored(bool mirrored)
{
    if (m_mirrored == mirrored)
        return;
    m_mirrored = mirrored;
    for (Part &part : m_parts) {
        if (part.slot)
            part.slot->setMirrored(mirrored);
    }
    emit mirroredChanged();
    arrange();
}

void FloatingToolbarLayout::setFloatingActionButton(QQuickItem *button)
{
    if (m_fab == button && m_hasFab == (button != nullptr))
        return;
    const bool had = m_hasFab;
    if (QQuickItem *before = m_fab.data()) {
        disconnect(before, &QObject::destroyed, this, &FloatingToolbarLayout::buttonDestroyed);
        // let go: no longer a child, and no longer sized or placed
        if (before->parentItem() == this) {
            m_fab = nullptr;
            before->setParentItem(nullptr);
        }
    }
    m_fab = button;
    m_hasFab = button != nullptr;
    if (button) {
        // after the contents, where the Tab key comes to it last (FT:1586-1618)
        button->setParentItem(this);
        connect(button, &QObject::destroyed, this, &FloatingToolbarLayout::buttonDestroyed);
    }
    emit floatingActionButtonChanged();
    // the other form: at rest where expanded says
    if (isComponentComplete() && had != m_hasFab)
        restAll();
    arrange();
    tellMoving();
}

// A button that is destroyed is a button that is set to none
void FloatingToolbarLayout::buttonDestroyed()
{
    if (!m_hasFab || m_fab)
        return;
    setFloatingActionButton(nullptr);
}

void FloatingToolbarLayout::setFloatingActionButtonPosition(int position)
{
    if (m_fabPosition == position)
        return;
    m_fabPosition = position;
    emit floatingActionButtonPositionChanged();
    arrange();
}

qreal FloatingToolbarLayout::expandedProgress() const
{
    if (m_fab && m_progress)
        return m_progress->value();
    return m_expanded ? 1.0 : 0.0;
}

qreal FloatingToolbarLayout::containerElevation() const
{
    if (!m_fab)
        return 0.0; // ContainerExpandedElevation and ContainerCollapsedElevation (FT:640, 646)
    return fabGeometry(expandedProgress(), 0.0, true).elevation;
}

FloatingToolbarLayout::FabGeometry FloatingToolbarLayout::fabGeometry(double progress,
                                                                    double contentLength,
                                                                    bool atEnd)
{
    FabGeometry geometry;
    // The FAB is in its smallest size when the expanded progress is 1 (FT:1628-1630)
    geometry.fabSide = fabSizeExpanded + (fabSizeCollapsed - fabSizeExpanded) * (1.0 - progress);
    // the toolbar's own length (FT:1643-1646), and its length of the moment, which the
    // origin's row cannot have beyond its own (FT:1647-1656)
    const double intrinsic = contentLength + 2.0 * contentPadding;
    geometry.toolbar = std::clamp(intrinsic * progress, 0.0, intrinsic);
    // FT:1658-1662
    geometry.whole = intrinsic + toolbarToFabGap + fabSizeExpanded;
    // FT:1667-1678
    geometry.fabAt = atEnd ? geometry.whole - geometry.fabSide : 0.0;
    geometry.toolbarAt = atEnd ? intrinsic - geometry.toolbar : geometry.whole - intrinsic;
    // lerp(collapsed, expanded, progress.coerceAtMost(1f)) (FT:1681-1686), and not below none
    geometry.elevation = collapsedElevationWithFab
            + (expandedElevationWithFab - collapsedElevationWithFab)
                    * std::clamp(progress, 0.0, 1.0);
    return geometry;
}

void FloatingToolbarLayout::restAll()
{
    m_progress.reset();
    for (Which which : { Leading, Trailing }) {
        Part &part = m_parts[which];
        if (!part.box)
            continue;
        if (m_fab)
            dispose(part);
        else
            rest(part);
    }
    if (Part &content = m_parts[Content]; content.box) {
        content.slot->setCentered(m_fab != nullptr);
        if (!m_fab) {
            content.box->setVisible(true);
            content.box->setClip(false);
            content.slot->setPosition(QPointF(0.0, 0.0));
        }
    }
}

QQmlListProperty<QObject> FloatingToolbarLayout::content()
{
    return list(Content);
}

QQmlListProperty<QObject> FloatingToolbarLayout::leadingContent()
{
    return list(Leading);
}

QQmlListProperty<QObject> FloatingToolbarLayout::trailingContent()
{
    return list(Trailing);
}

QQmlListProperty<QObject> FloatingToolbarLayout::list(Which which)
{
    return QQmlListProperty<QObject>(this, &m_parts[which], appendObject, objectCount, objectAt,
                                     clearObjects);
}

FloatingToolbarLayout::Part &FloatingToolbarLayout::ensure(Which which)
{
    Part &part = m_parts[which];
    if (part.box)
        return part;
    part.box = new QQuickItem(this);
    part.slot = new FloatingToolbarSlot(part.box);
    part.slot->setVertical(m_vertical);
    part.slot->setMirrored(m_mirrored);
    connect(part.slot, &FloatingToolbarSlot::arranged, this,
            &FloatingToolbarLayout::slotArranged);
    // the three in their order, for the Tab key, whenever each was made
    for (int after = which + 1; after <= Trailing; ++after) {
        if (m_parts[after].box) {
            part.box->stackBefore(m_parts[after].box);
            break;
        }
    }
    if (which == Content)
        part.slot->setCentered(m_fab != nullptr);
    else if (isComponentComplete() && m_fab)
        dispose(part);
    else if (isComponentComplete())
        rest(part);
    switch (which) {
    case Leading:
        emit leadingItemChanged();
        break;
    case Content:
        emit contentItemChanged();
        break;
    case Trailing:
        emit trailingItemChanged();
        break;
    }
    return part;
}

// What a list still has: an object that was destroyed is none of it
static void prune(QList<QPointer<QObject>> &objects)
{
    objects.removeIf([](const QPointer<QObject> &object) { return object.isNull(); });
}

void FloatingToolbarLayout::appendObject(QQmlListProperty<QObject> *list, QObject *object)
{
    if (!object)
        return;
    auto *self = static_cast<FloatingToolbarLayout *>(list->object);
    const auto which = Which(static_cast<Part *>(list->data) - self->m_parts);
    Part &part = self->ensure(which);
    prune(part.objects);
    part.objects.append(object);
    if (auto *item = qobject_cast<QQuickItem *>(object))
        item->setParentItem(part.slot);
    else
        object->setParent(part.slot);
}

qsizetype FloatingToolbarLayout::objectCount(QQmlListProperty<QObject> *list)
{
    auto *part = static_cast<Part *>(list->data);
    prune(part->objects);
    return part->objects.size();
}

QObject *FloatingToolbarLayout::objectAt(QQmlListProperty<QObject> *list, qsizetype index)
{
    auto *part = static_cast<Part *>(list->data);
    prune(part->objects);
    return part->objects.value(index).data();
}

void FloatingToolbarLayout::clearObjects(QQmlListProperty<QObject> *list)
{
    auto *part = static_cast<Part *>(list->data);
    prune(part->objects);
    for (const QPointer<QObject> &object : std::as_const(part->objects)) {
        auto *item = qobject_cast<QQuickItem *>(object.data());
        if (item && item->parentItem() == part->slot)
            item->setParentItem(nullptr);
        else if (!item && object->parent() == part->slot)
            object->setParent(list->object);
    }
    part->objects.clear();
}

void FloatingToolbarLayout::rest(Part &part)
{
    part.composed = m_expanded;
    part.length.reset();
    part.offset.reset();
    part.entering = part.aligned = part.shifts = false;
    if (!m_expanded)
        leaveFocus(part.box);
    // read anew: a handler of the focus that left may have expanded the toolbar
    part.box->setVisible(part.composed);
}

void FloatingToolbarLayout::dispose(Part &part)
{
    part.composed = false;
    part.length.reset();
    part.offset.reset();
    part.entering = part.aligned = part.shifts = false;
    leaveFocus(part.box);
    // read anew, as in rest()
    if (!part.composed)
        part.box->setVisible(false);
}

// Another target for the origin's transitions of a leading or a trailing content. A
// transition that is given another target is at the one it gave up (compose animation core
// 1.12.0: Transition.kt:1318-1337), so every way to "post exit" begins at "visible" and is
// the way out, and a way to "visible" is the way in only where the content was not composed
void FloatingToolbarLayout::turn(Which which, bool moves)
{
    Part &part = m_parts[which];
    if (!part.box)
        return;
    if (!moves) {
        rest(part);
        return;
    }
    const double full = part.slot->length();
    // MotionSchemeKeyTokens.FastSpatial (FT:695-699, 739-755)
    const SpringDescription fast = Springs::spring(Springs::motionScheme(this),
                                                   Springs::FastSpatial);
    if (m_expanded) {
        if (!part.composed) {
            // a new way in, from nothing and from rest (AV:811-822; EE:615-628, 1304)
            part.composed = true;
            part.length.emplace(fast, 0.0);
            part.length->snapToEnd = true;
            part.length->animateTo(full);
            part.offset.reset();
            // expandFrom: Alignment.Start and Alignment.End, Alignment.Bottom and
            // Alignment.Top (FT:1517, 1552, 1741, 1776); the node keeps it for the whole way
            // (EE:1352-1356)
            part.aligned = true;
            part.atEnd = m_vertical ? which == Leading : which == Trailing;
            // the way out of a row has the other alignment (FT:1518, 1553)
            part.shifts = !m_vertical;
            part.entering = true;
            // shown once its length is none, so that the toolbar's size does not step
            part.box->setVisible(true);
        } else if (part.isRunning()) {
            // From "post exit" to "visible": the default spring, with the velocity it has
            // (EE:1299-1307), and the offset back to none (EE:1334-1335)
            part.length->spring = interruptedSpring;
            part.length->animateTo(full);
            if (part.offset) {
                part.offset->spring = offsetSpring;
                part.offset->animateTo(0.0);
            }
            part.entering = true;
        }
    } else if (part.composed) {
        if (!part.isRunning()) {
            // from rest: shrinkTowards: Alignment.End and Alignment.Start, Alignment.Bottom
            // and Alignment.Top (FT:1518, 1553, 1742, 1777)
            part.length.emplace(fast, full);
            part.length->snapToEnd = true;
            part.offset.reset();
            part.aligned = true;
            part.atEnd = which == Leading;
            part.shifts = false;
        }
        // from "visible" to "post exit", also on a way in: the way out, velocity kept
        // (EE:1304-1305)
        part.length->spring = fast;
        part.length->animateTo(0.0);
        if (part.shifts) {
            // The node still has the alignment of the way in, and this segment's is the way
            // out's: the offset goes to what the two differ by at the end (EE:1327-1346,
            // 1377-1380)
            if (!part.offset) {
                part.offset.emplace(offsetSpring, 0.0);
                part.offset->snapToEnd = true;
            }
            part.offset->spring = offsetSpring;
            part.offset->animateTo(shiftAtTheEnd(which, full));
        }
        part.entering = false;
    }
}

// alignment.align(fullSize, endSize) - currentAlignment.align(fullSize, endSize) for an end
// of no length (EE:1337-1343): from the start to the end for the leading content, the
// other way for the trailing one
double FloatingToolbarLayout::shiftAtTheEnd(Which which, double full)
{
    return which == Leading ? -full : full;
}

void FloatingToolbarLayout::leaveFocus(QQuickItem *box)
{
    QQuickItem *focused = window() ? window()->activeFocusItem() : nullptr;
    if (focused && box->isAncestorOf(focused)) {
        QQuickItem *next = focused;
        for (int i = 0; i < 1000; ++i) {
            next = next->nextItemInFocusChain(true);
            if (!next || next == focused || !box->isAncestorOf(next))
                break;
        }
        if (next && next != focused && !box->isAncestorOf(next))
            next->forceActiveFocus(Qt::TabFocusReason);
        else
            focused->setFocus(false);
        return;
    }
    // The focus of a scope that is not the active one: it would be the active focus once the
    // scope is
    QQuickItem *scope = box->parentItem();
    while (scope && !scope->isFocusScope() && scope->parentItem())
        scope = scope->parentItem();
    QQuickItem *held = scope ? scope->scopedFocusItem() : nullptr;
    while (held && !box->isAncestorOf(held))
        held = held->isFocusScope() ? held->scopedFocusItem() : nullptr;
    if (held)
        held->setFocus(false);
}

void FloatingToolbarLayout::forceLayout()
{
    m_quiet = true;
    for (Part &part : m_parts) {
        if (part.slot)
            part.slot->forceLayout();
    }
    m_quiet = false;
    arrange();
}

void FloatingToolbarLayout::slotArranged()
{
    if (m_arranging)
        m_again = true;
    else if (!m_quiet)
        arrange();
}

// The length of a content that changed on its way is the end of that way
void FloatingToolbarLayout::retarget()
{
    for (Which which : { Leading, Trailing }) {
        Part &part = m_parts[which];
        if (!part.box || !part.composed || !part.isRunning())
            continue;
        const double full = part.slot->length();
        if (part.entering && part.length->isRunning() && part.length->target() != full)
            part.length->animateTo(full);
        if (!part.entering && part.offset && part.offset->isRunning()
            && part.offset->target() != shiftAtTheEnd(which, full))
            part.offset->animateTo(shiftAtTheEnd(which, full));
    }
}

void FloatingToolbarLayout::arrange()
{
    if (!isComponentComplete() || m_arranging)
        return;
    // again where a content placed its items anew meanwhile, because its box was shown
    for (int pass = 0; pass < 3; ++pass) {
        m_again = false;
        m_arranging = true;
        if (m_fab)
            arrangeWithFab();
        else
            arrangeAlone();
        m_arranging = false;
        if (!m_again)
            break;
    }
}

void FloatingToolbarLayout::arrangeAlone()
{
    retarget();
    double lengths[3] = { 0.0, 0.0, 0.0 };
    double fulls[3] = { 0.0, 0.0, 0.0 };
    double cross = 0.0;
    for (int which = Leading; which <= Trailing; ++which) {
        Part &part = m_parts[which];
        if (!part.box || !part.composed)
            continue;
        const double full = part.slot->length();
        fulls[which] = full;
        if (!part.isRunning()) {
            lengths[which] = full;
        } else if (part.length->isRunning()) {
            // never below none (EE:1376), and beyond the content where the spring is
            lengths[which] = std::max(0.0, part.length->value());
        } else {
            // only the offset still moves: the length is where it went
            lengths[which] = part.entering ? full : 0.0;
        }
        cross = std::max(cross, part.slot->cross());
    }

    // heightIn(min = ContainerSize) around the padding (FT:1507-1509, 1731-1733)
    const double implicitMain = lengths[Leading] + lengths[Content] + lengths[Trailing]
            + 2.0 * contentPadding;
    const double implicitCross = std::max(containerSize, cross + 2.0 * contentPadding);
    if (m_vertical)
        setImplicitSize(implicitCross, implicitMain);
    else
        setImplicitSize(implicitMain, implicitCross);

    const double main = m_vertical ? height() : width();
    const double across = m_vertical ? width() : height();
    // Arrangement.Center, and each content in the middle across (FT:1510-1511, 1734-1735)
    double at = (main - (implicitMain - 2.0 * contentPadding)) / 2.0;
    for (int which = Leading; which <= Trailing; ++which) {
        Part &part = m_parts[which];
        if (!part.box)
            continue;
        const double length = lengths[which];
        const double thickness = part.slot->cross();
        // a row goes from the right in a mirrored layout
        const double place = !m_vertical && m_mirrored ? main - at - length : at;
        const double side = (across - thickness) / 2.0;
        // where the content stands in its box (EE:1402-1404)
        // (EE:1402-1408)
        const double inside = (part.aligned && part.atEnd ? length - fulls[which] : 0.0)
                + (part.offset ? part.offset->value() : 0.0);
        if (m_vertical) {
            part.box->setPosition(QPointF(side, place));
            part.box->setSize(QSizeF(thickness, length));
            part.slot->setPosition(QPointF(0.0, inside));
        } else {
            part.box->setPosition(QPointF(place, side));
            part.box->setSize(QSizeF(length, thickness));
            part.slot->setPosition(QPointF(inside, 0.0));
        }
        // clip = true of expandHorizontally() and its like (EE:615-628), while it matters
        part.box->setClip(part.isRunning());
        at += length;
    }
    if (m_background) {
        m_background->setPosition(QPointF(0.0, 0.0));
        m_background->setSize(QSizeF(width(), height()));
    }
    if (const double progress = expandedProgress(); m_toldProgress != progress) {
        m_toldProgress = progress;
        emit expandedProgressChanged();
    }
    if (m_toldElevation != 0.0) {
        m_toldElevation = 0.0;
        emit containerElevationChanged();
    }
}

// HorizontalFloatingToolbarWithFabLayout and VerticalFloatingToolbarWithFabLayout
// (FT:1624-1694, 1848-1918), along the toolbar and across it
void FloatingToolbarLayout::arrangeWithFab()
{
    const double progress = expandedProgress();
    Part &content = m_parts[Content];
    const double contentLength = content.slot ? content.slot->length() : 0.0;
    const double contentCross = content.slot ? content.slot->cross() : 0.0;
    const FabGeometry geometry = fabGeometry(progress, contentLength, m_fabPosition != Start);
    const double main = geometry.whole;
    if (m_vertical)
        setImplicitSize(fabSizeCollapsed, main);
    else
        setImplicitSize(main, fabSizeCollapsed);
    const double across = m_vertical ? width() : height();
    // minHeight = ContainerSize (FT:1648, 1654)
    const double thickness = std::max(containerSize, contentCross + 2.0 * contentPadding);

    // placeRelative (FT:1687, 1692): a row is turned round in a mirrored layout
    const bool turned = !m_vertical && m_mirrored;
    const auto place = [&](QQuickItem *item, double at, double length, double sideAt,
                           double sideLength) {
        const double along = turned ? main - at - length : at;
        if (m_vertical) {
            item->setPosition(QPointF(sideAt, along));
            item->setSize(QSizeF(sideLength, length));
        } else {
            item->setPosition(QPointF(along, sideAt));
            item->setSize(QSizeF(length, sideLength));
        }
    };
    if (m_background) {
        place(m_background, geometry.toolbarAt, geometry.toolbar, (across - thickness) / 2.0,
              thickness);
    }
    // only while it is the toolbar's (see the header)
    if (m_fab->parentItem() == this) {
        place(m_fab, geometry.fabAt, geometry.fabSide, (across - geometry.fabSide) / 2.0,
              geometry.fabSide);
        // the last of the children, also after a content that was made later
        const QList<QQuickItem *> all = childItems();
        if (all.constLast() != m_fab)
            m_fab->stackAfter(all.constLast());
    }
    if (content.box) {
        // the room inside the padding (FT:1589-1591), which cuts the content
        const double room = std::max(0.0, geometry.toolbar - 2.0 * contentPadding);
        place(content.box, geometry.toolbarAt + contentPadding, room,
              (across - contentCross) / 2.0, contentCross);
        // from the start of the toolbar
        const double inside = turned ? room - contentLength : 0.0;
        content.slot->setPosition(m_vertical ? QPointF(0.0, inside) : QPointF(inside, 0.0));
        content.box->setClip(room < contentLength);
        // no room, and at rest: not there (see the header)
        const auto isShown = [this]() {
            return expandedProgress() != 0.0 || (m_progress && m_progress->isRunning());
        };
        if (!isShown() && content.box->isVisible())
            leaveFocus(content.box);
        // read anew: a handler of the focus that left may have expanded the toolbar
        content.box->setVisible(isShown());
    }
    if (m_toldProgress != progress) {
        m_toldProgress = progress;
        emit expandedProgressChanged();
    }
    if (const double elevation = containerElevation(); m_toldElevation != elevation) {
        m_toldElevation = elevation;
        emit containerElevationChanged();
    }
}

void FloatingToolbarLayout::componentComplete()
{
    QQuickItem::componentComplete();
    // what it is made with is there at once
    restAll();
    forceLayout();
    // whatever was read before: expanded may have been set after the button
    m_toldProgress = expandedProgress();
    m_toldElevation = containerElevation();
    emit expandedProgressChanged();
    emit containerElevationChanged();
}

void FloatingToolbarLayout::geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry)
{
    QQuickItem::geometryChange(newGeometry, oldGeometry);
    if (newGeometry.size() != oldGeometry.size())
        arrange();
}

void FloatingToolbarLayout::advance(double milliseconds)
{
    // What a content would place before the next frame, so that a length that changed is the
    // end of this step already; the toolbar itself is placed once, at the end
    m_quiet = true;
    for (Part &part : m_parts) {
        if (part.slot)
            part.slot->forceLayout();
    }
    m_quiet = false;
    retarget();
    if (m_progress)
        m_progress->advance(milliseconds);
    for (Which which : { Leading, Trailing }) {
        Part &part = m_parts[which];
        if (!part.isRunning())
            continue;
        part.length->advance(milliseconds);
        if (part.offset)
            part.offset->advance(milliseconds);
        if (part.isRunning())
            continue;
        // The way is over: the origin's transition is where it went (AV:854, 889), its
        // animations, the offset among them, all at their ends
        if (part.entering) {
            part.aligned = part.shifts = false;
            part.offset.reset();
        } else {
            dispose(part);
        }
    }
    arrange();
    tellMoving();
}

bool FloatingToolbarLayout::isRunning() const
{
    return (m_progress && m_progress->isRunning()) || m_parts[Leading].isRunning()
            || m_parts[Trailing].isRunning();
}

void FloatingToolbarLayout::tellMoving()
{
    const bool running = isRunning();
    if (m_moving == running)
        return;
    m_moving = running;
    emit movingChanged();
}

} // namespace Material3
