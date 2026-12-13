// SPDX-License-Identifier: BSD-3-Clause
// Derived from the Flutter framework and Flutter's Material and Cupertino libraries, see
// scrollbarlook.h.
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the
// BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are
// part of this project (BSD-3-Clause, see LICENSE).

#include "scrollbarlook.h"

#include "ink/moduleitem_p.h"
#include "motion/easings.h"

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
    m_active = active;
    if (active)
        show();
    else if (!isHeld())
        hideLater();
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
    m_thumb->setProperty("color", Scrollbar::thumbColor(m_theme->platform(),
                                                        m_theme->colorScheme(), m_theme->isDark(),
                                                        0.0, false, false));
}

void ScrollbarLook::insetsChange()
{
    if (isSeen())
        polish();
}

Qt::Edge ScrollbarLook::edge() const
{
    // SB:492-502
    if (m_bar->property("orientation").toInt() == Qt::Horizontal)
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
    const bool vertical = m_bar->property("orientation").toInt() == Qt::Vertical;
    metrics.viewport = vertical ? height() : width();
    const double size = m_bar->property("size").toDouble();
    if (size <= 0.0)
        return metrics;
    metrics.content = metrics.viewport / size;
    metrics.place = m_bar->property("position").toDouble() * metrics.content;
    return metrics;
}

Scrollbar::Geometry ScrollbarLook::barGeometry() const
{
    return Scrollbar::geometry(size(), edge(), insets(), metrics(), m_shape);
}

// The part of the window's insets that lies over the bar. The source takes all of them
// wherever the bar is (MS:386; CS:185).
QMarginsF ScrollbarLook::insets() const
{
    if (!m_thumb)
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
}

bool ScrollbarLook::isRunning() const
{
    return m_fade.running;
}

void ScrollbarLook::showOpacity()
{
    setOpacity(fadeCurve.transform(m_fade.value));
}

void ScrollbarLook::makeParts()
{
    if (m_thumb || m_bar->property("contentItem").value<QQuickItem *>())
        return; // an app has its own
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
    if (!geometry.shown)
        return;
    m_thumb->setPosition(geometry.thumb.topLeft());
    m_thumb->setSize(geometry.thumb.size());
    m_thumb->setProperty("radius", m_shape.radius);
}

} // namespace Material3
