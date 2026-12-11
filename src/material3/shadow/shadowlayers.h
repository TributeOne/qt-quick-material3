// SPDX-License-Identifier: BSD-3-Clause
#pragma once

#include "physicalshadow.h"

#include <QtQml/qqmlregistration.h>
#include <QtGui/QColor>
#include <QtGui/QVector4D>
#include <QtCore/QObject>
#include <QtCore/QPointF>
#include <QtCore/QSizeF>

namespace Material3 {

// The inside of ElevationShadow, and nothing an app uses: ElevationShadow.qml gives it an
// elevation, the shadow color and the screen's pixel ratio, and draws the two layers it
// computes with PhysicalShadow. It may change with ElevationShadow at any time.
class ShadowLayers : public QObject
{
    Q_OBJECT
    Q_PROPERTY(qreal elevation READ elevation WRITE setElevation NOTIFY changed FINAL)
    Q_PROPERTY(QColor color READ color WRITE setColor NOTIFY changed FINAL)
    Q_PROPERTY(qreal devicePixelRatio READ devicePixelRatio WRITE setDevicePixelRatio
               NOTIFY changed FINAL)
    // whether there is anything to draw
    Q_PROPERTY(bool drawn READ isDrawn NOTIFY changed FINAL)
    // the colors of the layers for the shader: red, green, blue and alpha, not premultiplied
    Q_PROPERTY(QVector4D ambientColor READ ambientColor NOTIFY changed FINAL)
    Q_PROPERTY(QVector4D spotColor READ spotColor NOTIFY changed FINAL)
    // the ramps: (ambient inset, ambient outset, spot inset, spot outset)
    Q_PROPERTY(QVector4D ramps READ ramps NOTIFY changed FINAL)
    Q_PROPERTY(QPointF spotOffset READ spotOffset NOTIFY changed FINAL)
    Q_PROPERTY(qreal leftMargin READ leftMargin NOTIFY changed FINAL)
    Q_PROPERTY(qreal topMargin READ topMargin NOTIFY changed FINAL)
    Q_PROPERTY(qreal rightMargin READ rightMargin NOTIFY changed FINAL)
    Q_PROPERTY(qreal bottomMargin READ bottomMargin NOTIFY changed FINAL)
    QML_ELEMENT

public:
    explicit ShadowLayers(QObject *parent = nullptr);

    qreal elevation() const { return m_elevation; }
    void setElevation(qreal elevation);
    QColor color() const { return m_color; }
    void setColor(const QColor &color);
    qreal devicePixelRatio() const { return m_devicePixelRatio; }
    void setDevicePixelRatio(qreal ratio);

    bool isDrawn() const;
    QVector4D ambientColor() const;
    QVector4D spotColor() const;
    QVector4D ramps() const;
    QPointF spotOffset() const { return m_geometry.spotOffset; }
    qreal leftMargin() const { return m_geometry.margins.left(); }
    qreal topMargin() const { return m_geometry.margins.top(); }
    qreal rightMargin() const { return m_geometry.margins.right(); }
    qreal bottomMargin() const { return m_geometry.margins.bottom(); }

    // The corner radii as they are drawn in an item of the given size, for the shader:
    // top left, top right, bottom left, bottom right (scaledCornerRadii in
    // ink/inkripple.h)
    Q_INVOKABLE static QVector4D cornerRadii(QSizeF size, qreal topLeft, qreal topRight,
                                             qreal bottomLeft, qreal bottomRight);

signals:
    void changed();

private:
    void update();

    qreal m_elevation = 0.0;
    QColor m_color = QColor(0, 0, 0, 0);
    qreal m_devicePixelRatio = 1.0;
    PhysicalShadow::Geometry m_geometry;
    QColor m_ambientColor = QColor(0, 0, 0, 0);
    QColor m_spotColor = QColor(0, 0, 0, 0);
};

} // namespace Material3
