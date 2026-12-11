// SPDX-License-Identifier: BSD-3-Clause
#include "outlineshape.h"

namespace Material3 {

OutlineShape::OutlineShape(QObject *parent) : QObject(parent) { }

void OutlineShape::setValue(qreal &member, qreal value)
{
    if (member == value)
        return;
    member = value;
    update();
}

void OutlineShape::setSize(QSizeF size)
{
    if (m_size == size)
        return;
    m_size = size;
    update();
}

void OutlineShape::setDevicePixelRatio(qreal ratio)
{
    setValue(m_devicePixelRatio, ratio);
}

void OutlineShape::setStrokeWidth(qreal width)
{
    setValue(m_strokeWidth, width);
}

void OutlineShape::setTopLeftRadius(qreal radius)
{
    setValue(m_radii[0], radius);
}

void OutlineShape::setTopRightRadius(qreal radius)
{
    setValue(m_radii[1], radius);
}

void OutlineShape::setBottomLeftRadius(qreal radius)
{
    setValue(m_radii[2], radius);
}

void OutlineShape::setBottomRightRadius(qreal radius)
{
    setValue(m_radii[3], radius);
}

void OutlineShape::setGapStart(qreal start)
{
    setValue(m_gapStart, start);
}

void OutlineShape::setGapExtent(qreal extent)
{
    setValue(m_gapExtent, extent);
}

bool OutlineShape::isDrawn() const
{
    return m_geometry.stroke > 0.0 && m_geometry.width > 0.0 && m_geometry.height > 0.0;
}

QSizeF OutlineShape::boxSize() const
{
    return QSizeF(m_geometry.width, m_geometry.height);
}

QVector4D OutlineShape::cornerRadii() const
{
    return QVector4D(float(m_geometry.radii[0]), float(m_geometry.radii[1]),
                     float(m_geometry.radii[2]), float(m_geometry.radii[3]));
}

QVector4D OutlineShape::strokeAndGap() const
{
    return QVector4D(float(m_geometry.stroke), float(m_geometry.gapStart),
                     float(m_geometry.gapEnd), 0.0f);
}

void OutlineShape::update()
{
    m_geometry = outlineGeometry(m_size, m_devicePixelRatio, m_strokeWidth, m_radii[0],
                                 m_radii[1], m_radii[2], m_radii[3], m_gapStart, m_gapExtent);
    emit changed();
}

} // namespace Material3
