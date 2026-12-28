// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages), see rangeslidermotion.h.
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#include "rangeslidermotion.h"

#include "color/colormath.h"
#include "textfield/composedtext.h"

#include <QtGui/QFocusEvent>
#include <QtCore/QPointer>

#include <algorithm>
#include <cmath>

namespace Material3 {

// Elevations of the thumb (range_slider_parts.dart:790-791)
static constexpr double restingElevation = 1.0;
static constexpr double pressedElevation = 6.0;
// What two positions may differ by and still be one
static constexpr double nearly = 1e-9;

RangeSliderMotion::Thumb RangeSliderMotion::select(double first, double second, double tap,
                                                   double width, double movement, bool mirrored)
{
    // RangeSlider._minTouchTargetWidth is kMinInteractiveDimension, 48
    static constexpr double touchRadius = 24.0;
    const bool onFirst = std::abs(tap - first) * width < touchRadius;
    const bool onSecond = std::abs(tap - second) * width < touchRadius;
    if (!onFirst || !onSecond)
        return tap * 2.0 < first + second ? FirstThumb : SecondThumb;
    if (movement == 0.0)
        return NoThumb;
    return (movement < 0.0) != mirrored ? FirstThumb : SecondThumb;
}

double RangeSliderMotion::stepped(double first, double second, Thumb thumb, bool up,
                                  double division, double unit, double separation)
{
    const double step = division > 0.0 ? division : unit;
    first = snapped(first, division);
    second = snapped(second, division);
    if (thumb == FirstThumb) {
        if (!up)
            return std::clamp(first - step, 0.0, 1.0);
        // two decimals for a continuous slider, as in the source; those of a discrete one are
        // its divisions, of which the source loses the finer ones
        const double next = division > 0.0 ? snapped(first + step, division)
                                           : std::round((first + step) * 100.0) / 100.0;
        return next <= second - separation + nearly ? next : first;
    }
    if (up)
        return std::clamp(second + step, 0.0, 1.0);
    const double next = second - step;
    return next >= first + separation - nearly ? next : second;
}

// Color.alphaBlend of two translucent colors (flutter 3.47.9:
// engine/src/flutter/lib/ui/painting.dart:468-484)
QColor RangeSliderMotion::indicatorColorOf(const ColorScheme &scheme)
{
    const QColor front = withOpacity(scheme.onSurface(), 0.60);
    const QColor back = withOpacity(scheme.surface(), 0.90);
    const float alpha = front.alphaF();
    const float backAlpha = back.alphaF() * (1.0f - alpha);
    const float whole = alpha + backAlpha;
    const auto channel = [&](float a, float b) { return (a * alpha + b * backAlpha) / whole; };
    return QColor::fromRgbF(channel(front.redF(), back.redF()),
                            channel(front.greenF(), back.greenF()),
                            channel(front.blueF(), back.blueF()), whole);
}

RangeSliderMotion::RangeSliderMotion(QObject *parent) : SliderMotionBase(parent), m_input(this) { }

QObject *RangeSliderMotion::node(Thumb thumb) const
{
    if (!control() || thumb == NoThumb)
        return nullptr;
    return control()->property(thumb == FirstThumb ? "first" : "second").value<QObject *>();
}

QList<QObject *> RangeSliderMotion::nodes() const
{
    return { node(FirstThumb), node(SecondThumb) };
}

void RangeSliderMotion::setPosition(Thumb thumb, qreal position)
{
    Side &side = thumb == FirstThumb ? m_first : m_second;
    if (side.position == position)
        return;
    side.position = position;
    if (m_interacting && !m_delivering && thumb == m_held && isPressed())
        m_overruled = true;
    emit inputsChanged();
    retarget();
}

void RangeSliderMotion::setItem(Side &side, QQuickItem *item)
{
    if (side.item == item)
        return;
    if (side.item)
        side.item->removeEventFilter(this);
    side.item = item;
    if (item)
        item->installEventFilter(this);
    emit inputsChanged();
}

bool RangeSliderMotion::eventFilter(QObject *watched, QEvent *event)
{
    const Thumb thumb = watched == m_first.item ? FirstThumb
            : watched == m_second.item          ? SecondThumb
                                                : NoThumb;
    if (thumb == NoThumb)
        return false;
    if (event->type() == QEvent::FocusIn) {
        m_focused = thumb;
        switch (static_cast<QFocusEvent *>(event)->reason()) {
        case Qt::TabFocusReason:
        case Qt::BacktabFocusReason:
        case Qt::ShortcutFocusReason:
            m_showsFocus = true;
            break;
        case Qt::MouseFocusReason: // startWith()
        case Qt::ActiveWindowFocusReason:
            break;
        default:
            m_showsFocus = false;
            break;
        }
        update();
    } else if (event->type() == QEvent::FocusOut && m_focused == thumb) {
        m_focused = NoThumb;
        update();
    }
    return false;
}

void RangeSliderMotion::showFocus(bool shows)
{
    if (m_showsFocus == shows)
        return;
    m_showsFocus = shows;
    update();
}

RangeSliderMotion::Thumb RangeSliderMotion::thumbAt(qreal x, double movement) const
{
    return select(m_first.position, m_second.position, positionAt(x), control()->width(),
                  movement, isMirrored());
}

// The new one is pressed before the other one is not any more, so that the press never ends
void RangeSliderMotion::press(Thumb thumb)
{
    const QPointer<RangeSliderMotion> alive(this);
    m_held = thumb;
    node(thumb)->setProperty("pressed", true);
    if (alive)
        node(thumb == FirstThumb ? SecondThumb : FirstThumb)->setProperty("pressed", false);
}

void RangeSliderMotion::pressNearest(qreal x)
{
    const Thumb thumb = thumbAt(x, 0.0);
    if (thumb != NoThumb)
        press(thumb);
}

bool RangeSliderMotion::begin(qreal x)
{
    return startWith(thumbAt(x, 0.0), x, false);
}

bool RangeSliderMotion::beginAlong(qreal x, double movement)
{
    return startWith(thumbAt(x, movement), x, true);
}

bool RangeSliderMotion::startWith(Thumb thumb, qreal x, bool drag)
{
    m_selected = thumb;
    if (thumb == NoThumb) {
        update();
        return false;
    }
    // The app may destroy the slider, or take the press away from it, whenever it is told
    const QPointer<RangeSliderMotion> alive(this);
    press(thumb);
    if (!alive || !isPressed())
        return false;
    const Side &side = thumb == FirstThumb ? m_first : m_second;
    if (!drag && side.item) {
        side.item->forceActiveFocus(Qt::MouseFocusReason);
        if (!alive || !isPressed())
            return false;
    }
    m_interacting = true;
    m_overruled = false;
    m_drag = side.position;
    emit started();
    if (!alive || !m_interacting)
        return false;
    beginInteraction(x, !drag);
    return true;
}

void RangeSliderMotion::endUnused()
{
    m_overlay.run(false);
    losePress();
}

void RangeSliderMotion::loseUnchosen()
{
    if (!isPressed())
        endPress();
}

double RangeSliderMotion::separation() const
{
    return division() > 0.0 || travelLength() <= 0.0 ? 0.0 : leastSeparation / travelLength();
}

qreal RangeSliderMotion::apart(qreal x) const
{
    const double least = separation();
    if (least <= 0.0)
        return x;
    const double position = positionAt(x);
    if (m_held == FirstThumb) {
        const double limit = std::max(0.0, m_second.position - least);
        return position > limit ? centerAt(limit) : x;
    }
    const double limit = std::min(1.0, m_first.position + least);
    return position < limit ? centerAt(limit) : x;
}

void RangeSliderMotion::retarget()
{
    const double drag = m_interacting ? dragPosition() : 0.0;
    const bool firstHeld = m_interacting && m_held == FirstThumb;
    const bool secondHeld = m_interacting && m_held == SecondThumb;
    const bool moves = placesTakeTime();
    // the template keeps the two in order
    m_first.place.go(firstHeld ? std::min(drag, m_second.position)
                               : snapped(m_first.position, division()),
                     moves && !(firstHeld && !snaps()));
    m_second.place.go(secondHeld ? std::max(drag, m_first.position)
                                 : snapped(m_second.position, division()),
                      moves && !(secondHeld && !snaps()));
    update();
}

// The slider may show another row of a list from now on: no thumb of it has been chosen
void RangeSliderMotion::restPlaces()
{
    m_selected = NoThumb;
    if (!isHovered())
        m_first.pointedAt = m_second.pointedAt = false;
    m_first.place.rest(snapped(m_first.position, division()));
    m_second.place.rest(snapped(m_second.position, division()));
}

void RangeSliderMotion::advancePlaces(double elapsed)
{
    m_first.place.advance(elapsed);
    m_second.place.advance(elapsed);
}

bool RangeSliderMotion::placesMove() const
{
    return m_first.place.isMoving() || m_second.place.isMoving();
}

// hoveringStartThumb, hoveringEndThumb and _updateForHover (range_slider.dart:1335-1367,
// 1665-1680): every pointer says which circles it is over, a finger too, and that stays as it
// was when the pointer leaves. The overlay is asked only when one of the three changes, so the
// circle that went with the end of a press stays away until the pointer has been elsewhere.
void RangeSliderMotion::updateHover(bool pointed)
{
    if (pointed && isEnabled()) {
        for (Side *side : { &m_first, &m_second }) {
            side->pointedAt = std::abs(pointer().x() - side->center) <= fullOverlayRadius
                    && std::abs(pointer().y() - middle()) <= fullOverlayRadius;
        }
    }
    const Hover hover { isEnabled() && isHovered(), m_first.pointedAt, m_second.pointedAt };
    if (!(m_hover == hover)) {
        m_hover = hover;
        if (overlayRests())
            m_overlay.run(true);
        else if (!m_interacting)
            m_overlay.run(false);
    }
    update();
}

bool RangeSliderMotion::overlayRests() const
{
    return isEnabled() && isHovered() && (m_first.pointedAt || m_second.pointedAt);
}

// The template leaves a position where the pointer was in some cases (SliderMotion::agree()).
// setValues() computes both again from the values, and is silent about values that stay
// (Qt 6.11.3: QQuickRangeSlider::setValues())
void RangeSliderMotion::agree()
{
    QMetaObject::invokeMethod(control(), "setValues",
                              Q_ARG(double, node(FirstThumb)->property("value").toDouble()),
                              Q_ARG(double, node(SecondThumb)->property("value").toDouble()));
}

void RangeSliderMotion::step(Thumb thumb, bool up, qreal unit)
{
    if (!isEnabled() || m_interacting || thumb == NoThumb || !control())
        return;
    const QPointer<RangeSliderMotion> alive(this);
    QObject *side = node(thumb);
    if (write(side, valueAt(stepped(m_first.position, m_second.position, thumb, up, division(),
                                    unit, separation())))) {
        QMetaObject::invokeMethod(side, "moved");
    }
    if (alive)
        ComposedText::commit();
}

bool RangeSliderMotion::stepFocused(bool up, qreal unit)
{
    if (m_focused == NoThumb)
        return false;
    step(m_focused, up, unit);
    return true;
}

void RangeSliderMotion::updatePlaces()
{
    bool changed = false;
    for (Side *side : { &m_first, &m_second }) {
        const double center = centerAt(side->place.shown);
        changed = changed || side->placeShown != side->place.shown || side->center != center;
        side->placeShown = side->place.shown;
        side->center = center;
    }
    if (changed)
        emit placeChanged();
}

// The circles (range_slider.dart:1794-1865): that of a thumb with the focus is there at once,
// the others are for the thumb that was changed last and those under a pointer. They have one
// color in every state (:2316), so they grow and shrink.
void RangeSliderMotion::updateOverlay(double radius, double share)
{
    const bool firstSelected = m_selected == FirstThumb && !m_second.pointedAt;
    const bool secondSelected = m_selected == SecondThumb && !m_first.pointedAt;
    const Thumb focus = isEnabled() && m_showsFocus ? m_focused : NoThumb;
    const bool firstOnTop = m_selected == FirstThumb;
    const QColor color = withOpacity(scheme().primary(), 0.12);
    const auto elevation = [share](bool selected) {
        return restingElevation + (selected ? (pressedElevation - restingElevation) * share : 0.0);
    };
    const bool firstShown = radius > 0.0 && (firstSelected || m_first.pointedAt);
    const bool secondShown = radius > 0.0 && (secondSelected || m_second.pointedAt);
    if (overlayRadius() == radius && overlayColor() == color && m_focusDrawn == focus
        && m_firstOnTop == firstOnTop && m_first.overlayShown == firstShown
        && m_second.overlayShown == secondShown && m_first.elevation == elevation(firstSelected)
        && m_second.elevation == elevation(secondSelected)) {
        return;
    }
    setOverlay(radius, color);
    m_focusDrawn = focus;
    m_firstOnTop = firstOnTop;
    m_first.overlayShown = firstShown;
    m_second.overlayShown = secondShown;
    m_first.elevation = elevation(firstSelected);
    m_second.elevation = elevation(secondSelected);
    emit overlayChanged();
}

SliderMotionBase::Colors RangeSliderMotion::colorsAt(double enabled) const
{
    const QColor primary = scheme().primary();
    const QColor onPrimary = scheme().onPrimary();
    const QColor onSurface = scheme().onSurface();
    return {
        mixColors(withOpacity(onSurface, 0.32), primary, enabled),
        mixColors(withOpacity(onSurface, 0.12), withOpacity(primary, 0.24), enabled),
        {},
        mixColors(withOpacity(onPrimary, 0.12), withOpacity(onPrimary, 0.54), enabled),
        mixColors(withOpacity(onSurface, 0.12), withOpacity(primary, 0.54), enabled),
        mixColors(blendOver(withOpacity(onSurface, 0.38), scheme().surface()), primary, enabled),
        indicatorColorOf(scheme()),
    };
}

} // namespace Material3
