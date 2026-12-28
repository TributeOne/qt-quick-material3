// SPDX-License-Identifier: BSD-3-Clause
#include "inkonneed.h"
#include "moduleitem_p.h"

#include <QtQuick/QQuickItem>

namespace Material3 {

InkOnNeed::InkOnNeed(QObject *parent) : QObject(parent) { }

// The ink asks this object for everything it shows, so it goes first, also where the control
// stays
InkOnNeed::~InkOnNeed()
{
    delete m_ink;
}

void InkOnNeed::setControl(QQuickItem *control)
{
    if (m_control == control)
        return;
    if (m_control)
        disconnect(m_control, nullptr, this, nullptr);
    m_control = control;
    if (control) {
        connect(control, SIGNAL(downChanged()), this, SLOT(makeIfNeeded()));
        connect(control, SIGNAL(visualFocusChanged()), this, SLOT(makeIfNeeded()));
    }
    emit controlChanged();
}

void InkOnNeed::setPlace(const char *type, QQuickItem *parent)
{
    m_type = type;
    m_parent = parent;
}

void InkOnNeed::setHovered(bool hovered)
{
    if (m_hovered == hovered)
        return;
    m_hovered = hovered;
    emit hoveredChanged();
    makeIfNeeded();
}

void InkOnNeed::setColors(const QColor &overlay, const QColor &pressed)
{
    if (m_overlayColor == overlay && m_pressedColor == pressed)
        return;
    m_overlayColor = overlay;
    m_pressedColor = pressed;
    emit colorsChanged();
}

void InkOnNeed::setRadius(qreal radius)
{
    if (m_radius == radius)
        return;
    m_radius = radius;
    emit radiusChanged();
}

void InkOnNeed::setTapDown(QObject *tapDown)
{
    if (m_tapDown == tapDown)
        return;
    m_tapDown = tapDown;
    emit tapDownChanged();
}

void InkOnNeed::makeIfNeeded()
{
    if (m_ink || !m_control
        || !(m_hovered || m_control->property("down").toBool()
             || m_control->property("visualFocus").toBool()))
        return;
    // an app's own
    if (!m_parent && m_control->property("background").value<QQuickItem *>())
        return;
    m_ink = createModuleItem(m_type, m_parent ? m_parent : m_control,
                             { { QStringLiteral("ink"), QVariant::fromValue(this) } });
    if (!m_ink)
        return;
    if (m_parent)
        m_ink->setParentItem(m_parent);
    else
        m_control->setProperty("background", QVariant::fromValue(m_ink.data()));
    m_begun = true;
    emit begunChanged();
}

} // namespace Material3
