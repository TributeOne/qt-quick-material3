// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.13.0,
// https://github.com/flutter/packages), see inkfeatures.h.
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#include "inkfeatures.h"

#include <algorithm>
#include <cmath>

namespace Material3 {

InkFeatures::InkFeatures(QObject *parent) : QObject(parent) { }

void InkFeatures::setEnabled(bool enabled)
{
    if (m_enabled == enabled)
        return;
    m_enabled = enabled;
    if (!m_enabled) {
        // Nothing is drawn on a disabled item, at once. The source takes the pressed state
        // and the hover highlight away at once (ink_well.dart:1001-1012) and lets the rest
        // fade.
        m_ripples.clear();
        for (Highlight &highlight : m_highlights)
            highlight = Highlight();
    } else {
        // what still holds shows again (ink_well.dart:1015, 1017); a press does not
        m_highlights[Hover].active = m_hovered;
        m_highlights[Focus].active = m_focused;
    }
    emit inputsChanged();
    update();
}

void InkFeatures::setHovered(bool hovered)
{
    if (m_hovered == hovered)
        return;
    m_hovered = hovered;
    // handleHoverChange (ink_well.dart:1393-1395)
    setHighlightActive(Hover, hovered);
    emit inputsChanged();
    update();
}

void InkFeatures::setFocused(bool focused)
{
    if (m_focused == focused)
        return;
    m_focused = focused;
    // updateFocusHighlights (ink_well.dart:1185-1191). Whether the focus is to be shown at
    // all, the source's FocusHighlightMode, is the control's visualFocus.
    setHighlightActive(Focus, focused);
    emit inputsChanged();
    update();
}

void InkFeatures::setPressed(bool pressed)
{
    if (m_pressed == pressed)
        return;
    m_pressed = pressed;
    if (m_enabled) {
        if (pressed) {
            // _startNewSplash (ink_well.dart:1263-1270): the new ripple in the overlay
            // color of the states with pressed among them (ink_well.dart:1132-1135), a
            // ripple that is still held is canceled, and the pressed highlight begins.
            endCurrentRipple(InkRipple::Canceled);
            Ripple ripple;
            ripple.pressedAt = m_now;
            ripple.position = m_pressPoint;
            ripple.targetRadius = InkRipple::targetRadius(effectiveRippleRect().size());
            ripple.colorAlpha = rippleAlpha();
            if (m_ripples.size() >= maxRipples)
                m_ripples.removeFirst();
            m_ripples.append(ripple);
            setHighlightActive(Pressed, true);
        } else {
            // handleTap (ink_well.dart:1273-1276)
            endCurrentRipple(InkRipple::Confirmed);
            setHighlightActive(Pressed, false);
        }
    }
    emit inputsChanged();
    update();
}

void InkFeatures::cancel()
{
    // handleTapCancel (ink_well.dart:1285-1290). Whether a press ended as a tap is known only
    // in the moment after Qt's buttons say that they are no longer pressed: the last word of
    // the moment counts (see confirm())
    turnLastRipple(InkRipple::Confirmed, InkRipple::Canceled);
    endCurrentRipple(InkRipple::Canceled);
    setHighlightActive(Pressed, false);
    update();
}

void InkFeatures::confirm()
{
    // handleTap (ink_well.dart:1273-1276)
    turnLastRipple(InkRipple::Canceled, InkRipple::Confirmed);
    endCurrentRipple(InkRipple::Confirmed);
    setHighlightActive(Pressed, false);
    update();
}

// The last ripple, when it ended in this moment in one way, has ended in the other
void InkFeatures::turnLastRipple(InkRipple::End from, InkRipple::End to)
{
    if (!m_ripples.isEmpty() && m_ripples.last().end == from && m_ripples.last().endedAt == m_now)
        m_ripples.last().end = to;
}

QVector4D InkFeatures::cornerRadii(QSizeF size, qreal topLeft, qreal topRight, qreal bottomLeft,
                                   qreal bottomRight)
{
    const std::array<double, 4> radii =
            scaledCornerRadii(size, topLeft, topRight, bottomLeft, bottomRight);
    return QVector4D(float(radii[0]), float(radii[1]), float(radii[2]), float(radii[3]));
}

void InkFeatures::setPressX(qreal x)
{
    if (m_pressPoint.x() == x)
        return;
    m_pressPoint.setX(x);
    emit inputsChanged();
}

void InkFeatures::setPressY(qreal y)
{
    if (m_pressPoint.y() == y)
        return;
    m_pressPoint.setY(y);
    emit inputsChanged();
}

void InkFeatures::setSize(QSizeF size)
{
    if (m_size == size)
        return;
    m_size = size;
    emit inputsChanged();
    // the center of a ripple is taken from the size at each painting
    // (ink_ripple.dart:238-244)
    update();
}

void InkFeatures::setRippleRect(QRectF rect)
{
    if (m_rippleRect == rect)
        return;
    m_rippleRect = rect;
    emit inputsChanged();
    // as the size: the middle is taken from the box at each painting
    // (ink_ripple.dart:239-244), the target radius at the press (ink_ripple.dart:43-53, 141)
    update();
}

QRectF InkFeatures::effectiveRippleRect() const
{
    return m_rippleRect.isEmpty() ? QRectF(QPointF(), m_size) : m_rippleRect;
}

void InkFeatures::setColorAlpha(qreal alpha)
{
    if (m_colorAlpha == alpha)
        return;
    m_colorAlpha = alpha;
    emit inputsChanged();
    update();
}

void InkFeatures::setRippleColorAlpha(qreal alpha)
{
    if (m_rippleColorAlpha == alpha)
        return;
    m_rippleColorAlpha = alpha;
    emit inputsChanged();
    update();
}

void InkFeatures::setHoverOpacity(qreal opacity)
{
    setOpacity(Hover, opacity);
}

void InkFeatures::setFocusOpacity(qreal opacity)
{
    setOpacity(Focus, opacity);
}

void InkFeatures::setPressedOpacity(qreal opacity)
{
    setOpacity(Pressed, opacity);
}

void InkFeatures::setOpacity(HighlightType type, qreal opacity)
{
    if (m_opacities[type] == opacity)
        return;
    m_opacities[type] = opacity;
    emit inputsChanged();
    update();
}

void InkFeatures::setClock(qreal milliseconds)
{
    // Whole milliseconds, the steps in which Qt's animations count time: what an
    // animation makes of them between two numbers is not exactly whole, and a ripple that
    // ends after 375 ms shall end then, not a frame later.
    milliseconds = std::round(milliseconds);
    if (m_clock == milliseconds)
        return;
    // The animation that writes the clock begins at 0 whenever it is started: a value
    // below the last one is a new start.
    const double elapsed = milliseconds > m_clock ? milliseconds - m_clock : 0.0;
    m_clock = milliseconds;
    emit clockChanged();
    if (elapsed > 0.0)
        advance(elapsed);
}

void InkFeatures::setHighlightActive(HighlightType type, bool active)
{
    // updateHighlight (ink_well.dart:1043-1100): a highlight that begins or ends fades from
    // where it is
    if (m_enabled)
        m_highlights[type].active = active;
}

// The alpha of a highlight's color: the overlay color of its state alone
// (ink_well.dart:1418-1432)
int InkFeatures::alphaOf(HighlightType type) const
{
    return overlayAlpha(m_opacities[type], m_colorAlpha);
}

// The alpha of the color of a ripple: the overlay color of the states of the moment, with
// pressed among them (ink_well.dart:1132-1135, 1440-1443), in the ripple's color
int InkFeatures::rippleAlpha() const
{
    return overlayAlpha(overlayOpacity(true, m_hovered, m_focused, m_opacities[Pressed],
                                       m_opacities[Hover], m_opacities[Focus]),
                        m_rippleColorAlpha);
}

void InkFeatures::endCurrentRipple(InkRipple::End end)
{
    // _currentSplash is the last ripple, and only while it is held (ink_well.dart:1268,
    // 1274-1275)
    if (m_ripples.isEmpty() || m_ripples.last().end != InkRipple::Held)
        return;
    m_ripples.last().end = end;
    m_ripples.last().endedAt = m_now;
}

void InkFeatures::advance(double elapsed)
{
    m_now += elapsed;
    static constexpr std::array<double, HighlightTypeCount> durations {
        InkHighlight::pressedFadeDuration, InkHighlight::hoverFadeDuration,
        InkHighlight::focusFadeDuration
    };
    for (int type = 0; type < HighlightTypeCount; ++type) {
        Highlight &highlight = m_highlights[type];
        highlight.progress = InkHighlight::progress(highlight.progress, elapsed,
                                                    durations[type], highlight.active);
    }
    update();
}

void InkFeatures::update()
{
    bool animating = false;

    double rest = 1.0;
    for (int type = 0; type < HighlightTypeCount; ++type) {
        const Highlight &highlight = m_highlights[type];
        animating = animating || highlight.progress != (highlight.active ? 1.0 : 0.0);
        rest *= 1.0 - InkHighlight::alpha(alphaOf(HighlightType(type)), highlight.progress)
                        / 255.0;
    }
    const qreal highlightOpacity = 1.0 - rest;
    const bool highlighted = std::any_of(m_highlights.begin(), m_highlights.end(),
                                         [](const Highlight &highlight) {
                                             return highlight.active || highlight.progress > 0.0;
                                         });

    std::array<QVector4D, maxRipples> rippleValues;
    int slot = 0;
    // the ripples are computed in the coordinates of their box and drawn in the item's
    const QRectF box = effectiveRippleRect();
    for (qsizetype index = m_ripples.size() - 1; index >= 0; --index) {
        Ripple &ripple = m_ripples[index];
        if (ripple.end == InkRipple::Held) {
            // the color of the current ripple follows the states (ink_well.dart:1440-1443)
            ripple.colorAlpha = rippleAlpha();
        }
        const InkRipple::Frame frame =
                InkRipple::frame(m_now - ripple.pressedAt, m_now - ripple.endedAt, ripple.end,
                                 ripple.colorAlpha, ripple.targetRadius,
                                 ripple.position - box.topLeft(), box.size());
        // one that ended in this moment stays until the next: it may have ended otherwise
        const bool endedNow = ripple.end != InkRipple::Held && ripple.endedAt == m_now;
        if (frame.finished && !endedNow) {
            m_ripples.removeAt(index);
            continue;
        }
        animating = animating || !frame.settled || endedNow;
        const QPointF center = frame.center + box.topLeft();
        rippleValues[slot++] = QVector4D(float(center.x()), float(center.y()),
                                         float(frame.radius), float(frame.alpha / 255.0));
    }

    const bool drawn = highlighted || !m_ripples.isEmpty();
    const bool featuresDiffer = m_highlightOpacity != highlightOpacity
            || m_rippleValues != rippleValues;
    m_highlightOpacity = highlightOpacity;
    m_rippleValues = rippleValues;
    if (featuresDiffer)
        emit featuresChanged();
    if (m_drawn != drawn) {
        m_drawn = drawn;
        emit drawnChanged();
    }
    if (m_animating != animating) {
        m_animating = animating;
        emit animatingChanged();
    }
}

} // namespace Material3
