// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library and from the Flutter framework, see
// navigationmotion.h.
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the
// BSD 3-Clause License, see THIRD_PARTY_NOTICES.md.
// With Material 3 Expressive: which springs move a destination, from Material's library for
// Jetpack Compose, Compose Material 3 1.5.0
// (https://developer.android.com/jetpack/androidx/releases/compose-material3,
// commonMain/androidx/compose/material3/NavigationBar.kt and NavigationRail.kt), see
// navigationmotion.h. Copyright 2021 The Android Open Source Project. Used under the Apache
// License, Version 2.0, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part
// of this project (BSD-3-Clause, see LICENSE).
//
// Short references: as in navigationmotion.h.

#include "navigationmotion.h"

#include "color/colormath.h"
#include "motion/easings.h"
#include "spring/springs.h"

#include <QtCore/QMetaObject>

#include <algorithm>

namespace Material3 {

// Tween(begin: .4, end: 1.0) of the curve (navigation_bar.dart:866-870)
double NavigationMotion::indicatorScaleAt(double value)
{
    return 0.4 + (1.0 - 0.4) * Curves::easeInOutCubicEmphasized.transform(value);
}

// _DestinationLayoutAnimationBuilder (navigation_bar.dart:995-1007): FlippedCurve is
// 1 - curve(1 - t) (flutter: animation/curves.dart:1247)
double NavigationMotion::layoutValueAt(int labelBehavior, double value, bool reverseCurve)
{
    switch (labelBehavior) {
    case AlwaysHide:
        return 0.0;
    case OnlyShowSelected:
        return reverseCurve ? 1.0 - Curves::easeInOutCubicEmphasized.transform(1.0 - value)
                            : Curves::easeInOutCubicEmphasized.transform(value);
    default:
        return 1.0;
    }
}

// Curves.easeInOut (flutter: animation/curves.dart:1735)
static constexpr Cubic easeInOut { 0.42, 0.0, 0.58, 1.0 };

// 1 - _positionAnimation (navigation_rail.dart:850), which runs along the curve of the
// destination's reversed animation (:712-718): the destination's way there has the
// reverseCurve, the flipped one, and 1 - flipped(1 - t) is the curve itself
double NavigationMotion::railLayoutValueAt(double value, bool reverseCurve)
{
    return reverseCurve ? 1.0 - easeInOut.transform(1.0 - value) : easeInOut.transform(value);
}

// Interval (navigation_rail.dart:856-859; flutter: animation/curves.dart:158-194)
double NavigationMotion::railLabelValueAt(double value, bool selected)
{
    const double begin = selected ? 0.25 : 0.75;
    const double end = selected ? 0.75 : 1.0;
    return std::clamp((value - begin) / (end - begin), 0.0, 1.0);
}

NavigationMotion::NavigationMotion(QObject *parent) : QObject(parent) { }

NavigationMotion::~NavigationMotion() = default;

void NavigationMotion::componentComplete()
{
    m_complete = true;
    showAtOnce();
    emit changed();
}

void NavigationMotion::showAtOnce()
{
    m_selection.setValue(m_selected ? 1.0 : 0.0);
    m_fade.setValue(m_selected ? 1.0 : 0.0);
    m_springs.reset();
}

void NavigationMotion::completed()
{
    ++m_moments;
    QMetaObject::invokeMethod(this, [this] { m_ready = --m_moments == 0; },
                              Qt::QueuedConnection);
}

// _resetState (navigation_rail.dart:638-641)
void NavigationMotion::settle()
{
    // one that is still being made has no way yet
    if (!m_complete || (!m_ready && m_moments == 0))
        return;
    m_ready = false;
    showAtOnce();
    completed();
    emit changed();
}

// didUpdateWidget of _SelectableAnimatedBuilder (navigation_bar.dart:1288-1301): the
// selection from where it is, the fade (alwaysDoFullAnimation, :895) from its far end, as the
// selection's status turns between forward or completed and reverse or dismissed
void NavigationMotion::setSelected(bool selected)
{
    if (m_selected == selected)
        return;
    m_selected = selected;
    if (m_complete) {
        if (!m_ready) {
            showAtOnce();
        } else {
            // animateFloatAsState of the two (CN:235-246), from what is shown
            if (const auto scheme = Springs::expressiveScheme(this)) {
                if (!m_springs) {
                    // The width that is shown, between the source's two ends, also of an
                    // indicator of the other level that is on its way; that one is whole
                    // while it is drawn and has no opacity between
                    const double size =
                            std::clamp((indicatorScale() - 0.4) / (1.0 - 0.4), 0.0, 1.0);
                    const double alpha = isIndicatorShown() ? 1.0 : 0.0;
                    m_springs.reset(new ItemSprings { SpringController(SpringDescription(), size),
                                                      SpringController(SpringDescription(),
                                                                       alpha) });
                    m_springs->size.snapToEnd = true;
                    m_springs->alpha.snapToEnd = true;
                }
                // CN:245, 239
                m_springs->size.spring = Springs::spring(*scheme, Springs::FastSpatial);
                m_springs->alpha.spring = Springs::spring(*scheme, Springs::DefaultEffects);
                m_springs->size.animateTo(selected ? 1.0 : 0.0);
                m_springs->alpha.animateTo(selected ? 1.0 : 0.0);
            } else if (m_springs
                       && (m_springs->size.isRunning() || m_springs->alpha.isRunning())) {
                // A way that began with springs ends with them, with the springs they have:
                // the level of Material 3 takes the destination at rest
                m_springs->size.animateTo(selected ? 1.0 : 0.0);
                m_springs->alpha.animateTo(selected ? 1.0 : 0.0);
            } else {
                m_springs.reset();
            }
            const bool wasForward = isForwardOrCompleted();
            m_selection.run(selected);
            if (isForwardOrCompleted() != wasForward) {
                m_fade.setValue(selected ? 0.0 : 1.0);
                m_fade.run(selected);
            }
            if (isRunning())
                MotionClock::run(this);
        }
        emit changed();
    }
    emit inputsChanged();
}

void NavigationMotion::setPlace(Place place)
{
    if (m_place == place)
        return;
    m_place = place;
    m_selection.duration = place == InRail ? railSelectionDuration : selectionDuration;
    emit inputsChanged();
    emit changed();
}

void NavigationMotion::setLabelBehavior(int labelBehavior)
{
    if (m_labelBehavior == labelBehavior)
        return;
    m_labelBehavior = labelBehavior;
    emit inputsChanged();
    emit changed();
}

bool NavigationMotion::isForwardOrCompleted() const
{
    return m_selection.status == AnimationController::Forward
            || m_selection.status == AnimationController::Completed;
}

// Drawn while the fade is above 0 and the scale is not 0 (see the header)
bool NavigationMotion::isIndicatorShown() const
{
    if (m_springs)
        return m_springs->alpha.value() > 0.0;
    return m_fade.value > 0.0 && m_selection.status != AnimationController::Dismissed;
}

qreal NavigationMotion::indicatorScale() const
{
    // the source's ends (navigation_bar.dart:866-870) by the progress Compose has (CN:556)
    if (m_springs)
        return 0.4 + (1.0 - 0.4) * std::max(0.0, m_springs->size.value());
    return m_selection.status == AnimationController::Dismissed
            ? 0.0
            : indicatorScaleAt(m_selection.value);
}

qreal NavigationMotion::layoutValue() const
{
    if (m_springs && m_labelBehavior == OnlyShowSelected)
        return std::max(0.0, m_springs->size.value()); // CN:556, 687
    if (m_place == InRail && m_labelBehavior == OnlyShowSelected)
        return railLayoutValueAt(m_selection.value, m_selection.usesReverseCurve());
    return layoutValueAt(m_labelBehavior, m_selection.value, m_selection.usesReverseCurve());
}

qreal NavigationMotion::labelValue() const
{
    if (m_springs && m_labelBehavior == OnlyShowSelected)
        return std::clamp(m_springs->alpha.value(), 0.0, 1.0); // CN:546
    if (m_place == InRail && m_labelBehavior == OnlyShowSelected)
        return railLabelValueAt(m_selection.value, m_selected);
    return layoutValue();
}

qreal NavigationMotion::indicatorOpacity() const
{
    return m_springs ? std::clamp(m_springs->alpha.value(), 0.0, 1.0) : 1.0; // CN:278
}

bool NavigationMotion::blends() const
{
    return m_springs && m_springs->alpha.isRunning();
}

// animateColorAsState (CN:190-193, 205-208), by the source's Color.lerp
QColor NavigationMotion::blend(const QColor &unselected, const QColor &selected) const
{
    if (!m_springs)
        return isForwardOrCompleted() ? selected : unselected;
    return mixColors(unselected, selected, std::clamp(m_springs->alpha.value(), 0.0, 1.0));
}

void NavigationMotion::advance(double milliseconds)
{
    if (m_springs) {
        m_springs->size.advance(milliseconds);
        m_springs->alpha.advance(milliseconds);
    }
    m_selection.advance(milliseconds);
    m_fade.advance(milliseconds);
    emit changed();
}

bool NavigationMotion::isRunning() const
{
    return m_selection.running || m_fade.running
            || (m_springs && (m_springs->size.isRunning() || m_springs->alpha.isRunning()));
}

} // namespace Material3
