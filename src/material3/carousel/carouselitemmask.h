// SPDX-License-Identifier: BSD-3-Clause
#pragma once

#include <QtCore/QObject>
#include <QtCore/QPointF>
#include <QtQuick/QQuickItem>

#include <algorithm>
#include <cmath>

namespace Material3 {

// The corners an item of a CarouselView is cut to take no press and no hover, as a clip of the
// source takes none (flutter 3.47.9: rendering/proxy_box.dart, RenderPhysicalShape.hitTest): the
// containmentMask of the item, and of its button. A child of what it masks.
class CarouselItemMask : public QObject
{
    Q_OBJECT

public:
    explicit CarouselItemMask(QQuickItem *item) : QObject(item), m_item(item) { }

    void setRadius(double radius) { m_radius = radius; }

    Q_INVOKABLE bool contains(const QPointF &point) const
    {
        const double halfWidth = 0.5 * m_item->width();
        const double halfHeight = 0.5 * m_item->height();
        const double x = std::abs(point.x() - halfWidth);
        const double y = std::abs(point.y() - halfHeight);
        if (x > halfWidth || y > halfHeight)
            return false;
        const double corner = std::min({ m_radius, halfWidth, halfHeight });
        const double dx = x - halfWidth + corner;
        const double dy = y - halfHeight + corner;
        return dx <= 0.0 || dy <= 0.0 || dx * dx + dy * dy <= corner * corner;
    }

private:
    QQuickItem *m_item;
    double m_radius = 0.0;
};

} // namespace Material3
