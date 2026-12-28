// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library and from the Flutter framework, see stepperframe.h.
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the
// BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are
// part of this project (BSD-3-Clause, see LICENSE).

#include "stepperframe.h"

#include "color/colormath.h"
#include "motion/easings.h"
#include "motion/itemseen.h"
#include "reveal/flickablescroll_p.h"
#include "reveal/reveal.h"
#include "steplook.h"

#include <algorithm>

namespace Material3 {

StepperFrame::StepperFrame(QQuickItem *parent) : QQuickItem(parent) { }

StepperFrame::~StepperFrame()
{
    for (StepLook *look : m_looks)
        look->frameGoes();
}

void StepperFrame::setCurrentStep(int step)
{
    if (m_currentStep == step)
        return;
    m_currentStep = step;
    rebuild();
    emit currentStepChanged();
}

void StepperFrame::setConnectorColor(const QColor &color)
{
    if (m_connectorColor == color)
        return;
    m_connectorColor = color;
    rebuild();
    emit connectorColorChanged();
    emit lineColorsChanged();
}

void StepperFrame::setDisabledConnectorColor(const QColor &color)
{
    if (m_disabledConnectorColor == color)
        return;
    m_disabledConnectorColor = color;
    rebuild();
    emit connectorColorChanged();
    emit lineColorsChanged();
}

void StepperFrame::setColorScheme(const ColorScheme &colors)
{
    if (m_colors == colors)
        return;
    m_colors = colors;
    refresh();
    emit themeChanged();
    emit lineColorsChanged();
}

void StepperFrame::setDark(bool dark)
{
    if (m_dark == dark)
        return;
    m_dark = dark;
    refresh();
    emit themeChanged();
    emit lineColorsChanged();
}

QColor StepperFrame::lineColor(bool active) const
{
    const QColor own = active ? m_connectorColor : m_disabledConnectorColor;
    if (own.isValid())
        return own;
    // Colors.grey.shade400 (colors.dart:2006)
    return active ? m_colors.primary() : QColor(0xbd, 0xbd, 0xbd);
}

QColor StepperFrame::circleColor(bool active) const
{
    const QColor own = active ? m_connectorColor : m_disabledConnectorColor;
    if (own.isValid())
        return own;
    if (!m_dark)
        return active ? m_colors.primary() : withOpacity(m_colors.onSurface(), 0.38); // S:528
    // S:530, whose background is the surface in the source's own dark scheme
    // (generated/color_scheme_defaults.g.dart:92-94)
    return active ? m_colors.secondary() : m_colors.surface();
}

void StepperFrame::addLook(StepLook *look)
{
    m_looks.push_back(look);
}

void StepperFrame::removeLook(StepLook *look)
{
    m_looks.erase(std::remove(m_looks.begin(), m_looks.end(), look), m_looks.end());
}

void StepperFrame::rebuild()
{
    if (!isComponentComplete())
        return;
    if (m_new || !isInSight(this)) {
        m_changed = false;
        for (StepLook *look : m_looks)
            look->settle();
        return;
    }
    m_changed = true;
    polish();
}

void StepperFrame::refresh()
{
    for (StepLook *look : m_looks)
        look->refresh();
}

void StepperFrame::componentComplete()
{
    QQuickItem::componentComplete();
    polish();
}

void StepperFrame::updatePolish()
{
    QQuickItem::updatePolish();
    m_new = false;
    if (!m_changed)
        return;
    m_changed = false;
    for (StepLook *look : m_looks)
        look->build();
}

void StepperFrame::scrollToTop(QQuickItem *item)
{
    if (!item)
        return;
    m_scrolls.clear();
    for (QQuickItem *view = parentItem(); view; view = view->parentItem()) {
        if (!FlickableScroll::scrolls(view, item))
            continue;
        const auto *content = view->property("contentItem").value<QQuickItem *>();
        const auto [first, last] = Reveal::ends(view, Qt::Vertical);
        const qreal top = item->mapToItem(content, QPointF()).y();
        const qreal place = std::clamp(top, first, std::max(first, last));
        if (place == view->property("contentY").toReal())
            continue;
        // Curves.fastOutSlowIn (S:887; flutter: animation/curves.dart:1867)
        m_scrolls.push_back(std::make_unique<FlickableScroll>(view, Qt::Vertical, scrollDuration,
                                                              Easings::legacy));
        m_scrolls.back()->scrollTo(place, true);
    }
}

} // namespace Material3
