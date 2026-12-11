// SPDX-License-Identifier: BSD-3-Clause
#include "shadowlayers.h"

#include "ink/inkripple.h"

#include <array>

namespace Material3 {

static QVector4D toVector(QColor color)
{
    return QVector4D(color.redF(), color.greenF(), color.blueF(), color.alphaF());
}

ShadowLayers::ShadowLayers(QObject *parent) : QObject(parent) { }

void ShadowLayers::setElevation(qreal elevation)
{
    if (m_elevation == elevation)
        return;
    m_elevation = elevation;
    update();
}

void ShadowLayers::setColor(const QColor &color)
{
    if (m_color == color)
        return;
    m_color = color;
    update();
}

void ShadowLayers::setDevicePixelRatio(qreal ratio)
{
    if (m_devicePixelRatio == ratio)
        return;
    m_devicePixelRatio = ratio;
    update();
}

bool ShadowLayers::isDrawn() const
{
    return m_elevation > 0.0 && (m_ambientColor.alpha() > 0 || m_spotColor.alpha() > 0);
}

QVector4D ShadowLayers::ambientColor() const
{
    return toVector(m_ambientColor);
}

QVector4D ShadowLayers::spotColor() const
{
    return toVector(m_spotColor);
}

QVector4D ShadowLayers::ramps() const
{
    return QVector4D(float(m_geometry.ambientInset), float(m_geometry.ambientOutset),
                     float(m_geometry.spotRadius), float(m_geometry.spotRadius));
}

QVector4D ShadowLayers::cornerRadii(QSizeF size, qreal topLeft, qreal topRight,
                                    qreal bottomLeft, qreal bottomRight)
{
    const std::array<double, 4> radii =
            scaledCornerRadii(size, topLeft, topRight, bottomLeft, bottomRight);
    return QVector4D(float(radii[0]), float(radii[1]), float(radii[2]), float(radii[3]));
}

void ShadowLayers::update()
{
    m_geometry = PhysicalShadow::geometry(m_elevation, m_devicePixelRatio);
    m_ambientColor = PhysicalShadow::ambientColor(m_color);
    m_spotColor = PhysicalShadow::spotColor(m_color);
    emit changed();
}

} // namespace Material3
