// SPDX-License-Identifier: BSD-3-Clause
// Derived from the Flutter framework and Flutter's Material and Cupertino libraries, see
// scrollbarlook.h.
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the
// BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are
// part of this project (BSD-3-Clause, see LICENSE).

#include "scrollbarlook.h"

#include "ink/moduleitem_p.h"
#include "motion/easings.h"
#include "scrollbarinput.h"

#include <algorithm>
#include <cmath>

namespace Material3 {

// Curves.fastOutSlowIn, in both directions (SB:1417-1420; flutter: animation/curves.dart:1867)
static constexpr Cubic fadeCurve { 0.4, 0.0, 0.2, 1.0 };

ScrollbarLook::ScrollbarLook(QQuickItem *parent) : QQuickItem(parent)
{
    setOpacity(0.0);
}

ScrollbarLook::~ScrollbarLook() = default;

void ScrollbarLook::setBar(QQuickItem *bar)
{
    if (m_bar == bar)
        return;
    if (m_bar)
        disconnect(m_bar, nullptr, this, nullptr);
    if (m_theme)
        disconnect(m_theme, nullptr, this, nullptr);
    m_bar = bar;
    m_theme = bar ? qobject_cast<Theme *>(qmlAttachedPropertiesObject<Theme>(bar)) : nullptr;
    if (bar) {
        // Qt's classes of the two controls are private: by their properties and signals
        connect(bar, SIGNAL(activeChanged()), this, SLOT(activeChange()));
        connect(bar, SIGNAL(positionChanged()), this, SLOT(positionChange()));
        connect(bar, SIGNAL(sizeChanged()), this, SLOT(sizeChange()));
        connect(bar, SIGNAL(orientationChanged()), this, SLOT(sizeChange()));
        connect(bar, SIGNAL(mirroredChanged()), this, SLOT(mirroredChange()));
        if (bar->metaObject()->indexOfProperty("policy") >= 0) {
            connect(bar, SIGNAL(policyChanged()), this, SLOT(policyChange()));
            connect(bar, SIGNAL(interactiveChanged()), this, SLOT(interactiveChange()));
        }
    }
    if (m_theme) {
        connect(m_theme, &Theme::platformChanged, this, &ScrollbarLook::platformChange);
        connect(m_theme, &Theme::colorSchemeChanged, this, &ScrollbarLook::colorsChange);
        platformChange();
    }
    emit barChanged();
}

void ScrollbarLook::componentComplete()
{
    QQuickItem::componentComplete();
    activeChange();
    policyChange();
    interactiveChange();
    polish();
}

void ScrollbarLook::geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry)
{
    QQuickItem::geometryChange(newGeometry, oldGeometry);
    if (newGeometry.size() != oldGeometry.size())
        sizeChange();
}

void ScrollbarLook::activeChange()
{
    const bool active = m_bar && m_bar->property("active").toBool();
    if (!isComponentComplete() || m_active == active)
        return;
    const bool wasHeld = isHeld();
    m_active = active;
    holdChange(wasHeld);
}

// What keeps the bar has begun or is over
void ScrollbarLook::holdChange(bool wasHeld)
{
    if (isHeld())
        show();
    else if (wasHeld)
        hideLater();
}

// SB:1596-1609, 1918-1920
void ScrollbarLook::policyChange()
{
    if (!m_bar || !isComponentComplete())
        return;
    // QQuickScrollBar::Policy has the values of this enum
    const int policy = m_bar->property("policy").toInt();
    const bool wasAlwaysOn = m_alwaysOn;
    m_alwaysOn = policy == Qt::ScrollBarAlwaysOn;
    m_alwaysOff = policy == Qt::ScrollBarAlwaysOff;
    if (m_alwaysOff) {
        m_fade.setValue(0.0);
        showOpacity();
    } else if (m_alwaysOn) {
        show();
    } else if (wasAlwaysOn && !isHeld()) {
        hide(); // without the wait
    }
    if (isSeen())
        polish();
}

bool ScrollbarLook::isInteractive() const
{
    return m_bar->property("interactive").toBool();
}

bool ScrollbarLook::hasOwnContent() const
{
    return m_bar->property("contentItem").value<QQuickItem *>() != nullptr;
}

// The template takes every press in its place, also while nothing is seen there, and shows the
// arrow there; it begins both again whenever it becomes interactive
void ScrollbarLook::interactiveChange()
{
    if (!m_bar || !isComponentComplete())
        return;
    if (isInteractive() && !hasOwnContent()) {
        m_bar->setAcceptedMouseButtons(Qt::NoButton);
        m_bar->setAcceptTouchEvents(false);
#if QT_CONFIG(cursor)
        m_bar->unsetCursor();
#endif
    }
    updateHover();
    if (isSeen())
        polish();
}

void ScrollbarLook::setTrackVisibility(bool visible)
{
    if (m_trackVisibility == visible)
        return;
    m_trackVisibility = visible;
    colorsChange();
    if (isSeen())
        polish();
    emit trackVisibilityChanged();
}

void ScrollbarLook::setPointerHovers(bool hovers)
{
    if (m_pointerHovers == hovers)
        return;
    m_pointerHovers = hovers;
    updateHover();
    emit pointerChanged();
}

void ScrollbarLook::setPointerPlace(const QPointF &place)
{
    if (m_pointerPlace == place)
        return;
    m_pointerPlace = place;
    updateHover();
    emit pointerChanged();
}

// handleHover and handleHoverExit (SB:2126-2151; MS:407-433). A mouse brings a bar back that
// has gone; while it has the thumb, it hovers it wherever it is.
void ScrollbarLook::updateHover()
{
    if (!m_bar || !isComponentComplete() || m_dragged)
        return;
    bool hovered = false;
    if (m_pointerHovers && isInteractive() && m_bar->parentItem()) {
        const Scrollbar::Geometry geometry = barGeometry();
        const QRectF area = m_fade.value > 0.0 ? geometry.track : Scrollbar::hoverArea(geometry);
        hovered = geometry.shown
                && area.contains(mapFromItem(m_bar->parentItem(), m_pointerPlace));
    }
    if (m_hovered == hovered)
        return;
    const bool wasHeld = isHeld();
    m_hovered = hovered;
    m_hover.run(hovered);
    MotionClock::run(this);
    holdChange(wasHeld);
    if (isSeen())
        polish();
}

void ScrollbarLook::setGrabbed(bool grabbed)
{
    if (m_grabbed == grabbed)
        return;
    const bool wasHeld = isHeld();
    m_grabbed = grabbed;
    if (isCupertino()) {
        m_growth.run(grabbed);
        MotionClock::run(this);
    }
    holdChange(wasHeld);
}

void ScrollbarLook::setDragged(bool dragged)
{
    if (m_dragged == dragged)
        return;
    const bool wasHeld = isHeld();
    m_dragged = dragged;
    colorsChange();
    updateHover();
    holdChange(wasHeld);
}

// A Flickable tells its new position before its new size, so whether the list moved shows
// only when both are there: in the next polish
void ScrollbarLook::positionChange()
{
    m_moved = true;
    polish();
}

void ScrollbarLook::sizeChange()
{
    // a bar that is not seen needs no frame for it, but has to know where the list is now
    if (isSeen() || isHeld() || m_moved || !m_known) {
        polish();
        return;
    }
    const Scrollbar::Metrics now = metrics();
    m_place = now.place;
    m_scrollable = now.isScrollable();
}

// Qt's ScrollIndicator stays where it is when the direction of the text changes (Qt 6.11.3:
// QQuickScrollIndicatorAttachedPrivate::layoutVertical()), while its ScrollBar goes to the
// other side; one that an app has put elsewhere is left alone
void ScrollbarLook::mirroredChange()
{
    const QQuickItem *flickable = m_bar->parentItem();
    if (flickable && flickable->inherits("QQuickFlickable")
        && (edge() == Qt::LeftEdge || edge() == Qt::RightEdge)) {
        const double right = flickable->width() - m_bar->width();
        if (m_bar->x() == 0.0 || m_bar->x() == right)
            m_bar->setX(edge() == Qt::LeftEdge ? 0.0 : right);
    }
    sizeChange();
}

void ScrollbarLook::platformChange()
{
    const Theme::Platform platform = m_theme->platform();
    m_shape = Scrollbar::shape(platform);
    m_fade.duration = platform == Theme::IOS ? cupertinoFadeDuration : fadeDuration;
    // the whole bar with its margins; the thumb may become thicker without a new layout
    const double thickness = m_shape.thickness + 2.0 * m_shape.crossAxisMargin;
    setImplicitSize(thickness, thickness);
    colorsChange();
    sizeChange();
}

void ScrollbarLook::colorsChange()
{
    if (!m_thumb)
        return;
    m_thumb->setProperty("color",
                         Scrollbar::thumbColor(m_theme->platform(), m_theme->colorScheme(),
                                               m_theme->isDark(), m_hover.value, m_dragged,
                                               hasTrack()));
    if (m_track) {
        m_track->setProperty("color",
                             Scrollbar::trackColor(m_theme->colorScheme(), m_theme->isDark()));
        m_track->setProperty("borderColor", Scrollbar::trackBorderColor(m_theme->colorScheme(),
                                                                        m_theme->isDark()));
    }
}

bool ScrollbarLook::isVertical() const
{
    return m_bar->property("orientation").toInt() == Qt::Vertical;
}

// _thickness and _radius (MS:326-338; CS:151-162)
Scrollbar::Shape ScrollbarLook::currentShape() const
{
    Scrollbar::Shape shape = m_shape;
    if (isCupertino()) {
        // CS:120, 127
        shape.thickness += m_growth.value * (8.0 - shape.thickness);
        shape.radius += m_growth.value * (4.0 - shape.radius);
    } else if (m_hovered && hasTrack()) {
        shape.thickness = 12.0; // MS:13
    }
    return shape;
}

void ScrollbarLook::setIgnoresInsets(bool ignores)
{
    if (m_ignoresInsets == ignores)
        return;
    m_ignoresInsets = ignores;
    insetsChange();
    emit ignoresInsetsChanged();
}

void ScrollbarLook::insetsChange()
{
    if (isSeen())
        polish();
}

Qt::Edge ScrollbarLook::edge() const
{
    // SB:492-502
    if (!isVertical())
        return Qt::BottomEdge;
    return m_bar->property("mirrored").toBool() ? Qt::LeftEdge : Qt::RightEdge;
}

// The bar is as long as the view, so its size, the share of the content that is seen, gives
// the length of the content
Scrollbar::Metrics ScrollbarLook::metrics() const
{
    Scrollbar::Metrics metrics;
    if (!m_bar)
        return metrics;
    metrics.viewport = isVertical() ? height() : width();
    const double size = m_bar->property("size").toDouble();
    if (size <= 0.0)
        return metrics;
    metrics.content = metrics.viewport / size;
    metrics.place = m_bar->property("position").toDouble() * metrics.content;
    return metrics;
}

Scrollbar::Geometry ScrollbarLook::barGeometry() const
{
    return Scrollbar::geometry(size(), edge(), insets(), metrics(), currentShape());
}

// The part of the window's insets that lies over the bar. The source takes all of them
// wherever the bar is (MS:386; CS:185).
QMarginsF ScrollbarLook::insets() const
{
    if (!m_thumb || m_ignoresInsets)
        return {};
    const auto margins = m_thumb->property("safeMargins").value<QMarginsF>();
    if (margins.isNull())
        return {};
    // of the Flickable or of the bar itself (ScrollbarThumb.qml)
    const auto *room = m_thumb->property("room").value<QQuickItem *>();
    if (!room)
        return {};
    const QRectF place = mapRectToItem(room, QRectF(0.0, 0.0, width(), height()));
    // While a page comes in from the side or from below, the distance to the window's inset
    // is larger than the inset itself: it counts as the inset, so that the bar comes in with
    // the page
    const auto window = m_thumb->property("windowMargins").value<QMarginsF>();
    const auto inset = [](double margin, double distance, double ofWindow) {
        return std::max(0.0, std::min(margin - distance, ofWindow));
    };
    return { inset(margins.left(), place.left(), window.left()),
             inset(margins.top(), place.top(), window.top()),
             inset(margins.right(), room->width() - place.right(), window.right()),
             inset(margins.bottom(), room->height() - place.bottom(), window.bottom()) };
}

void ScrollbarLook::updatePolish()
{
    if (!m_bar)
        return;
    const Scrollbar::Metrics now = metrics();
    const bool wasScrollable = m_scrollable;
    m_scrollable = now.isScrollable();
    const bool moved = m_known && m_moved && std::abs(now.place - m_place) > 1e-3;
    m_place = now.place;
    m_known = true;
    m_moved = false;

    if (!m_scrollable) {
        // nothing is painted from here on (SB:560-563, 655)
        if (isSeen()) {
            m_fade.setValue(0.0);
            showOpacity();
        }
        return;
    }
    if (isHeld()) {
        if (moved || !wasScrollable)
            show();
    } else if (moved) {
        show();
        hideLater();
    }
    if (isSeen())
        layOut();
}

// SB:1958-1964
void ScrollbarLook::show()
{
    if (m_wait)
        m_wait->stop();
    if (m_alwaysOff)
        return;
    if (!m_scrollable) {
        // it may be known only now
        if (metrics().isScrollable())
            polish();
        return;
    }
    if (m_fade.status == AnimationController::Forward
        || m_fade.status == AnimationController::Completed) {
        return;
    }
    makeParts();
    m_fade.run(true);
    MotionClock::run(this);
    polish();
}

// _maybeStartFadeoutTimer (SB:1611-1619)
void ScrollbarLook::hideLater()
{
    if (!isSeen())
        return;
    if (!m_wait) {
        m_wait = std::make_unique<QPauseAnimation>();
        connect(m_wait.get(), &QAbstractAnimation::finished, this, &ScrollbarLook::hide);
    }
    m_wait->stop();
    m_wait->setDuration(m_theme->platform() == Theme::IOS ? cupertinoTimeToFade : timeToFade);
    m_wait->start();
}

void ScrollbarLook::hide()
{
    if (!isSeen())
        return;
    m_fade.run(false);
    MotionClock::run(this);
}

void ScrollbarLook::advance(double milliseconds)
{
    if (m_fade.running) {
        m_fade.advance(milliseconds);
        showOpacity();
    }
    if (m_hover.running) {
        m_hover.advance(milliseconds);
        colorsChange();
    }
    if (m_growth.running) {
        m_growth.advance(milliseconds);
        if (isSeen())
            polish();
    }
}

bool ScrollbarLook::isRunning() const
{
    return m_fade.running || m_hover.running || m_growth.running;
}

void ScrollbarLook::showOpacity()
{
    setOpacity(fadeCurve.transform(m_fade.value));
    // a bar that is not seen takes no press (SB:719-735)
    if (m_input && m_fade.value == 0.0)
        m_input->setVisible(false);
}

void ScrollbarLook::makeParts()
{
    if (m_thumb || hasOwnContent())
        return;
    m_thumb = createModuleItem("ScrollbarThumb", this,
                               { { QStringLiteral("bar"), QVariant::fromValue(m_bar.get()) } });
    if (!m_thumb)
        return;
    m_thumb->setParentItem(this);
    connect(m_thumb, SIGNAL(safeMarginsChanged()), this, SLOT(insetsChange()));
    colorsChange();
    emit partsChanged();
}

void ScrollbarLook::layOut()
{
    if (!m_thumb)
        return;
    const Scrollbar::Geometry geometry = barGeometry();
    m_thumb->setVisible(geometry.shown);
    const bool trackShown = geometry.shown && m_alwaysOn && hasTrack(); // MS:300, 315
    if (m_track)
        m_track->setVisible(trackShown);
    const bool takesPresses = geometry.shown && isInteractive();
    if (m_input)
        m_input->setVisible(takesPresses);
    if (!geometry.shown)
        return;

    m_thumb->setPosition(geometry.thumb.topLeft());
    m_thumb->setSize(geometry.thumb.size());
    m_thumb->setProperty("radius", currentShape().radius);

    if (trackShown) {
        if (!m_track) {
            m_track = createModuleItem("ScrollbarTrack", this, {});
            if (!m_track)
                return;
            m_track->setParentItem(this);
            m_track->stackBefore(m_thumb);
            colorsChange();
            emit partsChanged();
        }
        m_track->setPosition(geometry.track.topLeft());
        m_track->setSize(geometry.track.size());
        // a stroke of 1 around the line at the inner side (SB:588-626)
        auto *line = m_track->property("borderItem").value<QQuickItem *>();
        line->setPosition(geometry.border.p1() - geometry.track.topLeft()
                          - (isVertical() ? QPointF(0.5, 0.0) : QPointF(0.0, 0.5)));
        line->setSize(isVertical() ? QSizeF(1.0, geometry.border.length())
                                   : QSizeF(geometry.border.length(), 1.0));
    }
    if (takesPresses) {
        if (!m_input) {
            m_input = new ScrollbarInput(this, m_bar);
            m_input->setParent(this);
        }
        m_input->setAreas(geometry.track, geometry.thumb);
    }
}

} // namespace Material3
