// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library, see step.h.
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#include "step.h"

namespace Material3 {

void Step::setTitle(const QString &title)
{
    if (m_title == title)
        return;
    m_title = title;
    emit titleChanged();
    emit changed();
}

void Step::setSubtitle(const QString &subtitle)
{
    if (m_subtitle == subtitle)
        return;
    m_subtitle = subtitle;
    emit subtitleChanged();
    emit changed();
}

void Step::setLabel(const QString &label)
{
    if (m_label == label)
        return;
    m_label = label;
    emit labelChanged();
    emit changed();
}

void Step::setContent(QQuickItem *content)
{
    if (m_content == content)
        return;
    m_content = content;
    emit contentChanged();
    emit changed();
}

void Step::setIcon(QQuickItem *icon)
{
    if (m_icon == icon)
        return;
    m_icon = icon;
    emit iconChanged();
    emit changed();
}

void Step::setState(State state)
{
    if (m_state == state)
        return;
    m_state = state;
    emit stateChanged();
    emit changed();
}

void Step::setActive(bool active)
{
    if (m_active == active)
        return;
    m_active = active;
    emit isActiveChanged();
    emit changed();
}

void Step::setConnectorThickness(qreal thickness)
{
    if (m_connectorThickness == thickness)
        return;
    m_connectorThickness = thickness;
    emit styleChanged();
    emit changed();
}

void Step::setStyleColor(QColor &color, const QColor &newColor)
{
    if (color == newColor)
        return;
    color = newColor;
    emit styleChanged();
    emit changed();
}

} // namespace Material3
