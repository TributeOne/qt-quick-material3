// SPDX-License-Identifier: BSD-3-Clause
// Derived from the Flutter framework 3.47.9 (https://github.com/flutter/flutter) and Flutter's
// Material library (the package material_ui 1.14.0, https://github.com/flutter/packages): see
// sliverpersistentheader.h.
// Copyright 2014 The Flutter Authors, Copyright 2013 The Flutter Authors. Used under the BSD
// 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of
// this project (BSD-3-Clause, see LICENSE).

#include "sliverpersistentheader.h"

#include "motion/easings.h"
#include "reveal/reveal.h"
#include "spring/springs.h"

#include <QtCore/QScopedValueRollback>
#include <QtGui/QPointerEvent>
#include <QtQml/qqmlinfo.h>

#include <algorithm>
#include <cmath>
#include <iterator>
#include <utility>

namespace Material3 {

// Curves.easeOut and Curves.fastOutSlowIn (flutter: animation/curves.dart)
static constexpr Cubic easeOut { 0.0, 0.0, 0.58, 1.0 };
static constexpr Cubic fastOutSlowIn { 0.4, 0.0, 0.2, 1.0 };

SliverPersistentHeader::Geometry SliverPersistentHeader::geometry(double offset,
                                                                  double effectiveOffset,
                                                                  double minExtent,
                                                                  double maxExtent, bool pinned,
                                                                  bool stretch)
{
    Geometry g;
    // constraints.scrollOffset is never below 0, what is beyond is the overlap (flutter:
    // rendering/viewport.dart:1833-1834)
    const double scrollOffset = std::max(0.0, offset);
    const double effective = std::max(0.0, effectiveOffset);
    g.shrinkOffset = std::min(effective, maxExtent); // PH:221
    g.overlapsContent = effective < scrollOffset; // PH:684
    g.stretchOffset = stretch && scrollOffset == 0.0 ? std::max(0.0, -offset) : 0.0; // PH:243-246
    g.currentExtent = std::max(minExtent, maxExtent - g.shrinkOffset); // PH:250
    // Pinned it stays (PH:448, 834). Otherwise it goes up with what is left of it (PH:382, 596),
    // and no further than out of sight, where the source paints nothing (PH:313)
    if (!pinned && g.stretchOffset == 0.0) {
        g.position = std::clamp(maxExtent - effective - g.currentExtent, -g.currentExtent, 0.0);
    }
    return g;
}

double SliverPersistentHeader::floated(double effectiveOffset, double lastOffset, double offset,
                                       double maxExtent, bool allowExpansion)
{
    if (!(offset < lastOffset || effectiveOffset < maxExtent))
        return offset; // PH:682
    double delta = lastOffset - offset;
    if (allowExpansion)
        effectiveOffset = std::min(effectiveOffset, maxExtent);
    else
        delta = std::min(delta, 0.0);
    return std::clamp(effectiveOffset - delta, 0.0, offset);
}

qreal SliverPersistentHeader::contentOpacity(qreal toolbarOpacity)
{
    // toolbarOpacity 1.0 changes nothing (AB:1013)
    const double t = std::clamp((toolbarOpacity - 0.25) / 0.75, 0.0, 1.0);
    return t <= 0.0 || t >= 1.0 ? t : fastOutSlowIn.transform(t);
}

// The bars that belong to a list, in the order they came to it
static QList<SliverPersistentHeader *> &attachedBars()
{
    static QList<SliverPersistentHeader *> list;
    return list;
}

SliverPersistentHeader::SliverPersistentHeader(QObject *parent) : QObject(parent)
{
    // the bar rests on the end itself: out of sight, or whole
    m_spring.snapToEnd = true;
}

SliverPersistentHeader::~SliverPersistentHeader()
{
    // An app that takes the bar away has its list back as it was
    detach();
}

void SliverPersistentHeader::setScrollTarget(QQuickItem *target)
{
    // a list that has been destroyed is null by now, and the bar still belongs to it
    if (m_target == target && (target || !m_attached))
        return;
    detach();
    m_target = target;
    if (target && target->metaObject()->indexOfProperty("contentY") < 0) {
        qmlWarning(this) << "scrollTarget is no Flickable: nothing is followed";
        m_target = nullptr;
    }
    attach();
    // without a list it is expanded
    layout();
    emit scrollTargetChanged();
}

void SliverPersistentHeader::setHeader(QQuickItem *header)
{
    if (m_header == header)
        return;
    detach();
    m_header = header;
    attach();
    layout();
    emit headerChanged();
}

void SliverPersistentHeader::componentComplete()
{
    m_complete = true;
    attach();
    layout();
}

void SliverPersistentHeader::attach()
{
    if (!m_complete || m_attached || !m_target || !m_header)
        return;
    m_attached = true;
    attachedBars().append(this);
    m_marginBefore = m_target->property("topMargin").toReal();
    m_parentBefore = m_header->parentItem();
    m_box = new QQuickItem(m_target);
    m_header->setParentItem(m_box);
    // Above the content and below what else lies on the Flickable: its scroll bar, which the
    // source paints over all slivers. The order of the children is also that of Tab and of
    // assistive technology, so there the rows come before the bar. Before the content and above it
    // by its z the bar would lie over the scroll bar too, and a content below 0 would get its
    // presses after the Flickable (Qt 6.11.3: qquickdeliveryagent.cpp:2205-2209)
    if (auto *content = qvariant_cast<QQuickItem *>(m_target->property("contentItem"));
        content && content->parentItem() == m_target) {
        m_box->stackAfter(content);
    }
    connect(m_target, &QQuickItem::widthChanged, this, &SliverPersistentHeader::placeBox);
    connect(m_target, &QQuickItem::heightChanged, this, &SliverPersistentHeader::placeBox);
    m_rawOffset = rawOffset();
    m_laidOut = false;
    placeMargin();
    // by name: Flickable's class is private
    connect(m_target, SIGNAL(contentYChanged()), this, SLOT(readPlace()));
    connect(m_target, SIGNAL(originYChanged()), this, SLOT(readOrigin()));
    connect(m_target, SIGNAL(movingVerticallyChanged()), this, SLOT(readMovement()));
    connect(m_target, SIGNAL(topMarginChanged()), this, SLOT(readMargin()));
    m_target->installEventFilter(this);
    connect(m_target, &QQuickItem::windowChanged, this, &SliverPersistentHeader::watchWindow);
    watchWindow();
    readMovement();
    layout();
}

void SliverPersistentHeader::detach()
{
    if (!m_attached)
        return;
    m_attached = false;
    watchWindow();
    stopSnap();
    if (m_target) {
        disconnect(m_target, nullptr, this, nullptr);
        m_target->removeEventFilter(this);
        // A bar that came to the list after this one, before it went, as when a Loader exchanges
        // them, took this one's margin for the app's. The margin is that bar's now, and it gives
        // back the app's
        const auto ofTheList = [this](const auto *bar) { return bar->m_target == m_target; };
        const auto self = attachedBars().cbegin() + attachedBars().indexOf(this);
        const auto next = std::find_if(self + 1, attachedBars().cend(), ofTheList);
        const auto before = std::find_if(std::make_reverse_iterator(self), attachedBars().crend(),
                                         ofTheList);
        if (next != attachedBars().cend()) {
            (*next)->m_marginBefore = m_marginBefore;
        } else if (before != attachedBars().crend()) {
            // one that came earlier and stays: its height may be another by now
            (*before)->placeMargin();
        } else {
            const double offset = m_rawOffset;
            Reveal::resetCovered(m_target);
            m_target->setProperty("topMargin", m_marginBefore);
            m_target->setProperty("contentY", Reveal::ends(m_target).first + offset);
        }
    }
    attachedBars().removeOne(this);
    // without its list the bar has no parent any more. One that an app has taken elsewhere stays
    if (m_header && m_parentBefore && m_header->parentItem() == m_box)
        m_header->setParentItem(m_parentBefore);
    delete m_box;
    m_rawOffset = 0.0;
    m_inRange = 0.0;
    m_direction = Idle;
    m_laidOut = false;
}

bool SliverPersistentHeader::holdsTheList() const
{
    // one that is about to leave is still among the bars, and no longer attached
    const auto last = std::find_if(attachedBars().crbegin(), attachedBars().crend(),
                                   [this](const auto *bar) {
        return bar->m_attached && bar->m_target == m_target;
    });
    return m_target && last != attachedBars().crend() && *last == this;
}

double SliverPersistentHeader::rawOffset() const
{
    return m_target ? m_target->property("contentY").toReal() - Reveal::ends(m_target).first : 0.0;
}

double SliverPersistentHeader::offsetInRange() const
{
    if (!m_target)
        return 0.0;
    const auto [first, last] = Reveal::ends(m_target);
    return std::clamp(m_rawOffset, 0.0, std::max(0.0, double(last - first)));
}

void SliverPersistentHeader::placeMargin()
{
    {
        const QScopedValueRollback placing(m_placing, true);
        const double offset = m_rawOffset;
        m_target->setProperty("topMargin", m_maxExtent);
        const double place = Reveal::ends(m_target).first + offset;
        if (m_target->property("contentY").toReal() != place)
            m_target->setProperty("contentY", place);
        m_start = Reveal::ends(m_target).first;
    }
    m_rawOffset = rawOffset();
    m_inRange = offsetInRange();
    tellCovered();
}

void SliverPersistentHeader::tellCovered()
{
    if (holdsTheList())
        Reveal::setCovered(m_target, m_pinned ? m_minExtent : 0.0);
}

void SliverPersistentHeader::readPlace()
{
    if (m_placing || !m_attached)
        return;
    m_rawOffset = rawOffset();
    const double inRange = offsetInRange();
    // At the end of a movement Flickable puts its content on a whole pixel. From a quarter of a
    // pixel on it takes the one that its last speed points to, but its place is -contentY there,
    // so that is the one against the way of the finger, by up to 0.75 (Qt 6.11.3:
    // qquickflickable.cpp:517-529). That is no way the user went: a snap would go where the finger
    // did not. A wheel or a touch pad that goes by pixels goes by a whole one at least
    const double place = m_target->property("contentY").toReal();
    const bool settles = !m_told && std::abs(inRange - m_inRange) < 1.0
            && place == std::round(place) && !m_target->property("dragging").toBool();
    if (m_scrolling && inRange != m_inRange && !settles)
        m_direction = inRange < m_inRange ? Forward : Reverse;
    m_inRange = inRange;
    layout();
}

void SliverPersistentHeader::readMargin()
{
    if (m_placing || !m_attached || m_marginWarned)
        return;
    // not by something else, but by another bar of the list, as while a Loader exchanges them
    if (std::any_of(attachedBars().cbegin(), attachedBars().cend(), [this](const auto *bar) {
            return bar != this && bar->m_target == m_target;
        })) {
        return;
    }
    m_marginWarned = true;
    qmlWarning(this) << "the topMargin of the scrollTarget is the bar's: "
                        "it was set by something else";
}

// The Flickable counts its content from elsewhere (a ListView whose rows are not all as high as
// it took them to be): the offset is another number for the same place, and nothing has moved. A
// ListView tells it from within a step of its content, before the step itself (Qt 6.11.3:
// qquickflickable.cpp:333-343, 601-607; qquickitemview.cpp:1971-1973), so contentY is that of the
// step already, which stays for readPlace()
void SliverPersistentHeader::readOrigin()
{
    if (m_placing || !m_attached)
        return;
    const double before = std::max(0.0, m_rawOffset);
    const double start = Reveal::ends(m_target).first;
    m_rawOffset -= start - std::exchange(m_start, start);
    m_inRange = offsetInRange();
    const double correction = std::max(0.0, m_rawOffset) - before;
    m_lastOffset += correction;
    // A floating bar that is away stays so, however far the content is counted back: layout() takes
    // the offset for it (floated())
    if (!m_floating)
        m_effectiveOffset += correction;
    layout();
}

bool SliverPersistentHeader::eventFilter(QObject *watched, QEvent *event)
{
    switch (event->type()) {
    case QEvent::TouchBegin:
    case QEvent::TouchUpdate:
    case QEvent::TouchEnd:
    case QEvent::MouseButtonPress:
    case QEvent::MouseMove:
    case QEvent::MouseButtonRelease:
        break;
    default:
        return QObject::eventFilter(watched, event);
    }
    auto *pointer = static_cast<QPointerEvent *>(event);
    // The window hears of every movement at its own time, before the moves of a frame are made one
    // and before a row that the finger was pressed on does. The Flickable has the finger only once
    // it drags
    if (watched == m_window) {
        followFingers(pointer);
        return QObject::eventFilter(watched, event);
    }
    // The lift is taken at the Flickable: the window hears of it before the last move of a touch
    // has been delivered (Qt 6.11.3: qquickdeliveryagent.cpp, compressTouchEvent()), which would
    // give the Flickable a speed again. A finger that the Flickable does not have yet at its lift
    // flings nothing (qquickflickable.cpp:1527-1537). The point is the one that Flickable goes by
    // (1646)
    const QEventPoint &point = pointer->points().first();
    if (point.state() == QEventPoint::Released) {
        // flick() without a velocity begins none and forgets those of the drag, which the Flickable
        // would go on with (Qt 6.11.3: qquickflickable.cpp:1480-1514, 2220-2238). It then ends the
        // drag without a fling: it goes back from beyond an edge. What the app flicks as the drag
        // ends goes its way from a whole pixel. From between two Qt ends that too, when the finger
        // has rested for 100 ms or more, by its step onto one (1499, 1557, 517-529), with a bar or
        // without. `moving` does not change by it: a content that is dragged moves
        // already (3397-3408). After a long rest Qt itself still has that speed, though it flings
        // nothing, and with SnapOneItem a ListView leans to the next item by it
        // (qquicklistview.cpp:1695-1706). Without it the list goes to the closer one.
        // The speed sideways of a Flickable that scrolls both ways goes too. It is that of the same
        // finger, which rested in both: one that still moves in either has not (as in the source,
        // which has one tracker for a finger: gestures/monodrag.dart, _velocityTrackers).
        if (fingerRested(point, pointer->timestamp()))
            QMetaObject::invokeMethod(m_target, "flick", Q_ARG(double, 0.0), Q_ARG(double, 0.0));
    }
    return QObject::eventFilter(watched, event);
}

void SliverPersistentHeader::watchWindow()
{
    QQuickWindow *window = m_attached && m_target ? m_target->window() : nullptr;
    if (m_window == window)
        return;
    if (m_window)
        m_window->removeEventFilter(this);
    m_window = window;
    m_fingers.clear();
    if (window)
        window->installEventFilter(this);
}

void SliverPersistentHeader::followFingers(QPointerEvent *event)
{
    // At a TouchBegin no other finger of the device is down, also when the last one was taken away
    // without a lift. A device may count its ids on, and the list would grow with every touch
    const bool begins = event->type() == QEvent::TouchBegin;
    for (const QEventPoint &point : event->points()) {
        const auto *device = point.device();
        // an id may be used again while another finger stays down
        if (point.state() == QEventPoint::Pressed) {
            m_fingers.removeIf([&](const Finger &f) {
                return f.device == device && (begins || f.id == point.id());
            });
        }
        if (point.state() != QEventPoint::Updated)
            continue;
        auto finger = std::find_if(m_fingers.begin(), m_fingers.end(), [&](const Finger &f) {
            return f.id == point.id() && f.device == device;
        });
        if (finger == m_fingers.end())
            finger = m_fingers.insert(finger, Finger { device, point.id(), {}, {} });
        else if (finger->at == point.globalPosition())
            continue;
        finger->at = point.globalPosition();
        finger->release.moved(event->timestamp());
    }
}

bool SliverPersistentHeader::fingerRested(const QEventPoint &point, quint64 time) const
{
    if (!m_snap || !m_floating || m_told || !m_target->property("dragging").toBool())
        return false;
    // One that never moved has no entry, though it rested: another one drags the content then, and
    // the lift is left to the Flickable
    const auto finger = std::find_if(m_fingers.cbegin(), m_fingers.cend(), [&](const Finger &f) {
        return f.device == point.device() && f.id == point.id();
    });
    return finger != m_fingers.cend() && finger->release.hasRested(time);
}

void SliverPersistentHeader::readMovement()
{
    if (!m_told)
        changeScrolling(m_target && m_target->property("movingVertically").toBool());
}

void SliverPersistentHeader::setScrolling(bool scrolling)
{
    m_told = true;
    changeScrolling(scrolling);
}

void SliverPersistentHeader::resetScrolling()
{
    m_told = false;
    readMovement();
}

// _isScrollingListener() (WPH:229-244)
void SliverPersistentHeader::changeScrolling(bool scrolling)
{
    if (m_scrolling == scrolling)
        return;
    m_scrolling = scrolling;
    if (scrolling) {
        m_direction = Idle;
        stopSnap();
    } else {
        startSnap();
    }
    emit scrollingChanged();
}

// performLayout() (PH:387, 424, 650-689)
void SliverPersistentHeader::layout()
{
    if (!m_complete)
        return;
    const double offset = std::max(0.0, m_rawOffset);
    if (m_floating && m_laidOut) {
        m_effectiveOffset = floated(m_effectiveOffset, m_lastOffset, offset, m_maxExtent,
                                    m_scrolling && m_direction == Forward);
    } else {
        m_effectiveOffset = offset;
    }
    m_lastOffset = offset;
    m_laidOut = true;

    const Geometry now = geometry(m_rawOffset, m_effectiveOffset, m_minExtent, m_maxExtent,
                                  m_pinned, m_stretch);
    const bool triggers = now.stretchOffset >= m_stretchTriggerOffset
            && m_lastStretch <= m_stretchTriggerOffset; // PH:255-261
    m_lastStretch = now.stretchOffset;
    if (!(now == m_geometry)) {
        m_geometry = now;
        // seen again before the bar hears of it: what it begins now is seen
        if (m_box && now.position > -now.currentExtent)
            m_box->setVisible(true);
        emit moved();
    }
    placeBox();
    if (triggers)
        emit stretchTriggered();
}

void SliverPersistentHeader::placeBox()
{
    if (!m_box || !m_target)
        return;
    m_box->setSize(m_target->size());
    const double top = m_geometry.position;
    const double bottom = top + m_geometry.currentExtent + m_geometry.stretchOffset;
    m_box->setClip(top < 0.0 || bottom > m_box->height());
    // PH:313. A bar without a height is where it is
    m_box->setVisible(bottom > 0.0 || top == 0.0);
}

// maybeStartSnapAnimation() (PH:623-641)
void SliverPersistentHeader::startSnap()
{
    if (!m_snap || !m_floating || !m_attached || m_direction == Idle)
        return;
    if (m_direction == Forward ? m_effectiveOffset <= 0.0 : m_effectiveOffset >= m_maxExtent)
        return;
    m_snapping = true;
    m_elapsed = 0.0;
    m_snapFrom = m_effectiveOffset;
    m_snapTo = m_direction == Forward ? 0.0 : m_maxExtent;
    if (const auto spring = Springs::expressiveSpring(this, Springs::DefaultEffects)) {
        m_spring.spring = *spring;
        m_spring.setValue(m_snapFrom);
        m_spring.animateTo(m_snapTo);
    }
    MotionClock::run(this);
}

void SliverPersistentHeader::stopSnap()
{
    m_snapping = false;
    m_spring.stop();
}

bool SliverPersistentHeader::isRunning() const
{
    return m_snapping;
}

void SliverPersistentHeader::advance(double milliseconds)
{
    // stopped since the last frame
    if (!m_snapping)
        return;
    if (m_spring.isRunning()) {
        m_spring.advance(milliseconds);
        m_effectiveOffset = m_spring.value();
        m_snapping = m_spring.isRunning();
    } else {
        m_elapsed += milliseconds;
        const double t = std::min(m_elapsed / snapDuration, 1.0);
        m_effectiveOffset =
                t < 1.0 ? m_snapFrom + (m_snapTo - m_snapFrom) * easeOut.transform(t) : m_snapTo;
        m_snapping = t < 1.0;
    }
    layout();
}

void SliverPersistentHeader::setMinExtent(qreal extent)
{
    if (m_minExtent == extent)
        return;
    m_minExtent = extent;
    tellCovered();
    emit minExtentChanged();
    layout();
}

void SliverPersistentHeader::setMaxExtent(qreal extent)
{
    if (m_maxExtent == extent)
        return;
    m_maxExtent = extent;
    if (holdsTheList())
        placeMargin();
    emit maxExtentChanged();
    layout();
}

void SliverPersistentHeader::setPinned(bool pinned)
{
    if (m_pinned == pinned)
        return;
    m_pinned = pinned;
    tellCovered();
    emit modeChanged();
    layout();
}

void SliverPersistentHeader::setFloating(bool floating)
{
    if (m_floating == floating)
        return;
    m_floating = floating;
    // a header of another kind, which is laid out for the first time (WPH:165-174)
    m_laidOut = false;
    stopSnap();
    emit modeChanged();
    layout();
}

void SliverPersistentHeader::setSnap(bool snap)
{
    if (m_snap == snap)
        return;
    m_snap = snap;
    emit modeChanged();
}

void SliverPersistentHeader::setStretch(bool stretch)
{
    if (m_stretch == stretch)
        return;
    m_stretch = stretch;
    emit modeChanged();
    layout();
}

} // namespace Material3
