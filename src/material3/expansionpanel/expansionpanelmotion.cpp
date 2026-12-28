// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library and from the Flutter framework, see
// expansionpanelmotion.h.
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the
// BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are
// part of this project (BSD-3-Clause, see LICENSE).

#include "expansionpanelmotion.h"

#include <algorithm>

namespace Material3 {

// flutter: animation/curves.dart:176-187
double ExpansionPanelMotion::bodyOpacityAt(double value)
{
    return Easings::legacy.transform(std::clamp((value - 0.4) / (1.0 - 0.4), 0.0, 1.0));
}

static void run(AnimationController &controller, bool forward, double duration)
{
    controller.duration = duration;
    controller.run(forward);
    if (!controller.running)
        controller.setValue(forward ? 1.0 : 0.0);
}

void ExpansionPanelMotion::update(bool expanded, const QMarginsF &margin, double duration)
{
    if (margin != m_marginTo) {
        m_marginFrom = this->margin();
        m_marginTo = margin;
        m_header.begin(duration);
    }
    if (expanded == m_expanded)
        return;
    m_expanded = expanded;
    run(m_fade, expanded, duration);
    run(m_icon, expanded, iconDuration);
}

void ExpansionPanelMotion::show(bool expanded, const QMarginsF &margin)
{
    m_expanded = expanded;
    m_marginFrom = m_marginTo = margin;
    m_header.finish();
    m_fade.setValue(expanded ? 1.0 : 0.0);
    m_icon.setValue(expanded ? 1.0 : 0.0);
}

void ExpansionPanelMotion::showBody(double height)
{
    m_heightFrom = m_heightTo = height;
    m_size.finish();
    m_sizeState = Stable;
    m_changedNow = false;
}

void ExpansionPanelMotion::layOutBody(double height, double duration)
{
    if (duration <= 0.0) {
        showBody(height);
        return;
    }
    if (height == m_heightTo)
        return;
    if (m_changedNow) {
        m_heightTo = height;
        if (m_sizeState == Unstable)
            m_heightFrom = height;
        return;
    }
    if (m_sizeState == Stable) {
        m_heightFrom = bodyHeight(); // _layoutStable()
        m_sizeState = Changed;
    } else {
        m_heightFrom = height; // it changed twice: no way, but the height itself
        m_sizeState = Unstable;
    }
    m_heightTo = height;
    m_size.begin(duration);
    m_changedNow = true;
}

void ExpansionPanelMotion::advance(double milliseconds)
{
    if (!m_changedNow) {
        // a frame without a change: the height has settled (_layoutChanged(), _layoutUnstable())
        if (m_sizeState == Unstable)
            m_size.finish();
        m_sizeState = Stable;
    }
    m_changedNow = false;
    m_header.advance(milliseconds);
    m_fade.advance(milliseconds);
    m_icon.advance(milliseconds);
    m_size.advance(milliseconds);
}

bool ExpansionPanelMotion::isRunning() const
{
    return m_header.isRunning() || m_fade.running || m_icon.running || m_size.isRunning()
            || m_sizeState != Stable;
}

// EdgeInsets.lerp
QMarginsF ExpansionPanelMotion::margin() const
{
    if (!m_header.isRunning())
        return m_marginTo;
    return m_marginFrom + (m_marginTo - m_marginFrom) * m_header.share();
}

double ExpansionPanelMotion::bodyHeight() const
{
    if (!m_size.isRunning())
        return m_heightTo;
    return m_heightFrom + (m_heightTo - m_heightFrom) * m_size.share();
}

bool ExpansionPanelMotion::hasBody() const
{
    return m_expanded || m_fade.value > 0.0 || bodyHeight() > 0.0;
}

double ExpansionPanelMotion::iconTurns() const
{
    return 0.5 * Easings::legacy.transform(m_icon.value);
}

} // namespace Material3
