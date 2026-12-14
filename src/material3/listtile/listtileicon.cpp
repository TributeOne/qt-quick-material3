// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.13.0,
// https://github.com/flutter/packages): the icon theme that its ListTile puts around its
// widgets (list_tile.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#include "listtileicon_p.h"

#include <QtCore/QVariant>

namespace Material3 {

ListTileIcon::ListTileIcon(QQuickItem *icon, const QColor &color)
    : m_icon(icon), m_color(color), m_own(icon->property("color").value<QColor>())
{
    // by name, since Icon is written in QML
    connect(icon, SIGNAL(colorChanged()), this, SLOT(apply()));
    icon->setProperty("color", m_color);
}

void ListTileIcon::setColor(const QColor &color)
{
    m_color = color;
    if (!m_icon)
        return;
    // not the Icon's own color, which apply() keeps
    const QColor own = m_own;
    m_icon->setProperty("color", m_color);
    m_own = own;
}

void ListTileIcon::giveBack()
{
    if (!m_icon)
        return;
    disconnect(m_icon, nullptr, this, nullptr);
    m_icon->setProperty("color", m_own);
}

void ListTileIcon::apply()
{
    const QColor color = m_icon ? m_icon->property("color").value<QColor>() : m_color;
    if (color == m_color)
        return;
    m_own = color;
    m_icon->setProperty("color", m_color);
}

} // namespace Material3
