// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library and from the Flutter framework, see
// navigationmotion.h.
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the
// BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are
// part of this project (BSD-3-Clause, see LICENSE).

#include "navigationmotion.h"

#include <QtCore/QMetaObject>

namespace Material3 {

// ThreePointCubic.transformInternal (flutter: animation/curves.dart:503-528), behind
// Curve.transform, which gives 0 and 1 as they are (curves.dart:93-95)
double ThreePointCubic::transform(double t) const
{
    if (t == 0.0 || t == 1.0)
        return t;
    const bool firstCurve = t < midpoint.x();
    const double scaleX = firstCurve ? midpoint.x() : 1.0 - midpoint.x();
    const double scaleY = firstCurve ? midpoint.y() : 1.0 - midpoint.y();
    const double scaledT = (t - (firstCurve ? 0.0 : midpoint.x())) / scaleX;
    if (firstCurve) {
        const Cubic curve { a1.x() / scaleX, a1.y() / scaleY, b1.x() / scaleX, b1.y() / scaleY };
        return curve.transform(scaledT) * scaleY;
    }
    const Cubic curve { (a2.x() - midpoint.x()) / scaleX, (a2.y() - midpoint.y()) / scaleY,
                        (b2.x() - midpoint.x()) / scaleX, (b2.y() - midpoint.y()) / scaleY };
    return curve.transform(scaledT) * scaleY + midpoint.y();
}

// Tween(begin: .4, end: 1.0) of the curve (navigation_bar.dart:866-870)
double NavigationMotion::indicatorScaleAt(double value)
{
    return 0.4 + (1.0 - 0.4) * easeInOutCubicEmphasized.transform(value);
}

// _DestinationLayoutAnimationBuilder (navigation_bar.dart:995-1007): FlippedCurve is
// 1 - curve(1 - t) (flutter: animation/curves.dart:1247)
double NavigationMotion::layoutValueAt(int labelBehavior, double value, bool reverseCurve)
{
    switch (labelBehavior) {
    case AlwaysHide:
        return 0.0;
    case OnlyShowSelected:
        return reverseCurve ? 1.0 - easeInOutCubicEmphasized.transform(1.0 - value)
                            : easeInOutCubicEmphasized.transform(value);
    default:
        return 1.0;
    }
}

NavigationMotion::NavigationMotion(QObject *parent) : QObject(parent) { }

NavigationMotion::~NavigationMotion() = default;

void NavigationMotion::componentComplete()
{
    m_complete = true;
    m_selection.setValue(m_selected ? 1.0 : 0.0);
    m_fade.setValue(m_selected ? 1.0 : 0.0);
    emit changed();
}

void NavigationMotion::completed()
{
    QMetaObject::invokeMethod(this, [this] { m_ready = true; }, Qt::QueuedConnection);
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
            m_selection.setValue(selected ? 1.0 : 0.0);
            m_fade.setValue(selected ? 1.0 : 0.0);
        } else {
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
    return m_fade.value > 0.0 && m_selection.status != AnimationController::Dismissed;
}

qreal NavigationMotion::indicatorScale() const
{
    return m_selection.status == AnimationController::Dismissed
            ? 0.0
            : indicatorScaleAt(m_selection.value);
}

qreal NavigationMotion::layoutValue() const
{
    return layoutValueAt(m_labelBehavior, m_selection.value, m_selection.usesReverseCurve());
}

void NavigationMotion::advance(double milliseconds)
{
    m_selection.advance(milliseconds);
    m_fade.advance(milliseconds);
    emit changed();
}

bool NavigationMotion::isRunning() const
{
    return m_selection.running || m_fade.running;
}

} // namespace Material3
