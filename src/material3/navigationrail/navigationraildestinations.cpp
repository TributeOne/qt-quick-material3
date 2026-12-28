// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library, see navigationraildestinations.h.
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#include "navigationraildestinations.h"

#include "motion/easings.h"

#include <QtCore/QMetaObject>
#include <QtCore/QScopedValueRollback>

namespace Material3 {

double NavigationRailDestinations::extendedProgressAt(double value)
{
    // flutter: animation/curves.dart:1735
    static constexpr Cubic easeInOut { 0.42, 0.0, 0.58, 1.0 };
    return easeInOut.transform(value);
}

NavigationRailDestinations::NavigationRailDestinations(QQuickItem *parent) : ChildLayout(parent) { }

void NavigationRailDestinations::setRail(QQuickItem *rail)
{
    if (m_rail == rail)
        return;
    m_rail = rail;
    emit railChanged();
}

void NavigationRailDestinations::setCurrentIndex(int index)
{
    if (m_currentIndex == index)
        return;
    m_currentIndex = index;
    checkCurrent();
    emit currentIndexChanged();
    emit currentItemChanged();
}

// didUpdateWidget (navigation_rail.dart:435-441)
void NavigationRailDestinations::setExtended(bool extended)
{
    if (m_extended == extended)
        return;
    m_extended = extended;
    if (m_ready) {
        m_extension.run(extended);
        if (m_extension.running)
            MotionClock::run(this);
    } else {
        m_extension.setValue(extended ? 1.0 : 0.0);
    }
    emit extendedChanged();
    emit extendedProgressChanged();
}

qreal NavigationRailDestinations::extendedProgress() const
{
    return extendedProgressAt(m_extension.value);
}

QQuickItem *NavigationRailDestinations::itemAt(int index) const
{
    return m_destinations.value(index);
}

int NavigationRailDestinations::indexOf(QQuickItem *item) const
{
    return int(m_destinations.indexOf(item));
}

void NavigationRailDestinations::completed()
{
    ++m_moments;
    QMetaObject::invokeMethod(this, [this] { m_ready = --m_moments == 0; },
                              Qt::QueuedConnection);
}

void NavigationRailDestinations::componentComplete()
{
    ChildLayout::componentComplete();
    refresh();
    checkCurrent();
}

void NavigationRailDestinations::itemChange(ItemChange change, const ItemChangeData &value)
{
    // a NavigationRailDestination, not a Repeater
    if (change == ItemChildAddedChange && value.item->inherits("QQuickTabButton")) {
        connect(value.item, SIGNAL(checkedChanged()), this, SLOT(checkedChanged()));
        refresh();
        // a Repeater puts it into its place after this
        QMetaObject::invokeMethod(this, &NavigationRailDestinations::refresh,
                                  Qt::QueuedConnection);
    } else if (change == ItemChildRemovedChange) {
        disconnect(value.item, nullptr, this, nullptr);
        refresh();
    }
    ChildLayout::itemChange(change, value);
}

// The destinations as they are now
void NavigationRailDestinations::refresh()
{
    QList<QQuickItem *> destinations;
    const QList<QQuickItem *> children = childItems();
    for (QQuickItem *child : children) {
        if (child->inherits("QQuickTabButton"))
            destinations.append(child);
    }
    if (destinations == m_destinations)
        return;
    const bool another = destinations.size() != m_destinations.size();
    m_destinations = destinations;
    ++m_order;
    // Others in the same number are the same ones in another order. The source's controllers
    // belong to the places (navigation_rail.dart:614-625), so that shows no motion there; here
    // a destination takes its motion along, and what it has ends. The order of one that a
    // Repeater has put in comes in a moment of its own, after its number.
    if (another)
        settle();
    else
        emit settled();
    if (isComponentComplete())
        checkCurrent();
    emit orderChanged();
    emit currentItemChanged();
}

// _resetState (navigation_rail.dart:443-447, 638-641)
void NavigationRailDestinations::settle()
{
    // one that is still being made has no way yet
    if (!m_ready && m_moments == 0)
        return;
    m_ready = false;
    m_extension.setValue(m_extended ? 1.0 : 0.0);
    completed();
    emit settled();
    emit extendedProgressChanged();
}

void NavigationRailDestinations::checkCurrent()
{
    const QScopedValueRollback checking(m_checking, true);
    const QList<QQuickItem *> destinations = m_destinations;
    for (int i = 0; i < destinations.size(); ++i)
        destinations.at(i)->setProperty("checked", i == m_currentIndex);
}

// The user chose one. The one that was chosen says so too, unchecked by the template
// (autoExclusive)
void NavigationRailDestinations::checkedChanged()
{
    auto *destination = qobject_cast<QQuickItem *>(sender());
    if (m_checking || !destination || !destination->property("checked").toBool())
        return;
    const int index = indexOf(destination);
    if (index >= 0)
        setCurrentIndex(index);
}

// The Column (navigation_rail.dart:527-564), which has its children in the middle of its width
void NavigationRailDestinations::arrange(const QList<QQuickItem *> &children)
{
    refresh();
    qreal widest = 0.0;
    for (const QQuickItem *child : children)
        widest = qMax(widest, child->implicitWidth());
    const qreal room = width() > 0.0 ? width() : widest;
    qreal y = 0.0;
    for (QQuickItem *child : children) {
        child->setWidth(qMin(child->implicitWidth(), room));
        child->setPosition(QPointF((room - child->width()) / 2.0, y));
        y += child->height();
    }
    setImplicitSize(widest, y);
}

void NavigationRailDestinations::advance(double milliseconds)
{
    m_extension.advance(milliseconds);
    emit extendedProgressChanged();
}

} // namespace Material3
