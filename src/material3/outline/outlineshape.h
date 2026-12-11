// SPDX-License-Identifier: BSD-3-Clause
#pragma once

#include "outlinecoverage.h"

#include <QtQml/qqmlregistration.h>
#include <QtGui/QVector4D>
#include <QtCore/QObject>
#include <QtCore/QSizeF>

namespace Material3 {

// The inside of Outline, and nothing an app uses: Outline.qml gives it the item's size, the
// screen's pixel ratio and the properties of the outline, and hands what it computes
// (outlineGeometry() in outlinecoverage.h, in device pixels) to outline.frag. It may change
// with Outline at any time.
class OutlineShape : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QSizeF size READ size WRITE setSize NOTIFY changed FINAL)
    Q_PROPERTY(qreal devicePixelRatio READ devicePixelRatio WRITE setDevicePixelRatio
               NOTIFY changed FINAL)
    Q_PROPERTY(qreal strokeWidth READ strokeWidth WRITE setStrokeWidth NOTIFY changed FINAL)
    Q_PROPERTY(qreal topLeftRadius READ topLeftRadius WRITE setTopLeftRadius NOTIFY changed
               FINAL)
    Q_PROPERTY(qreal topRightRadius READ topRightRadius WRITE setTopRightRadius NOTIFY changed
               FINAL)
    Q_PROPERTY(qreal bottomLeftRadius READ bottomLeftRadius WRITE setBottomLeftRadius
               NOTIFY changed FINAL)
    Q_PROPERTY(qreal bottomRightRadius READ bottomRightRadius WRITE setBottomRightRadius
               NOTIFY changed FINAL)
    Q_PROPERTY(qreal gapStart READ gapStart WRITE setGapStart NOTIFY changed FINAL)
    Q_PROPERTY(qreal gapExtent READ gapExtent WRITE setGapExtent NOTIFY changed FINAL)
    // whether the stroke has a width in a box that is not empty
    Q_PROPERTY(bool drawn READ isDrawn NOTIFY changed FINAL)
    // for the shader, in device pixels: the box, the outer corner radii (top left, top
    // right, bottom left, bottom right), and the stroke's width with the gap's start and end
    Q_PROPERTY(QSizeF boxSize READ boxSize NOTIFY changed FINAL)
    Q_PROPERTY(QVector4D cornerRadii READ cornerRadii NOTIFY changed FINAL)
    Q_PROPERTY(QVector4D strokeAndGap READ strokeAndGap NOTIFY changed FINAL)
    QML_ELEMENT

public:
    explicit OutlineShape(QObject *parent = nullptr);

    QSizeF size() const { return m_size; }
    void setSize(QSizeF size);
    qreal devicePixelRatio() const { return m_devicePixelRatio; }
    void setDevicePixelRatio(qreal ratio);
    qreal strokeWidth() const { return m_strokeWidth; }
    void setStrokeWidth(qreal width);
    qreal topLeftRadius() const { return m_radii[0]; }
    void setTopLeftRadius(qreal radius);
    qreal topRightRadius() const { return m_radii[1]; }
    void setTopRightRadius(qreal radius);
    qreal bottomLeftRadius() const { return m_radii[2]; }
    void setBottomLeftRadius(qreal radius);
    qreal bottomRightRadius() const { return m_radii[3]; }
    void setBottomRightRadius(qreal radius);
    qreal gapStart() const { return m_gapStart; }
    void setGapStart(qreal start);
    qreal gapExtent() const { return m_gapExtent; }
    void setGapExtent(qreal extent);

    bool isDrawn() const;
    QSizeF boxSize() const;
    QVector4D cornerRadii() const;
    QVector4D strokeAndGap() const;
    const OutlineGeometry &geometry() const { return m_geometry; }

signals:
    void changed();

private:
    void setValue(qreal &member, qreal value);
    void update();

    QSizeF m_size;
    qreal m_devicePixelRatio = 1.0;
    qreal m_strokeWidth = 0.0;
    std::array<qreal, 4> m_radii {};
    qreal m_gapStart = 0.0;
    qreal m_gapExtent = 0.0;
    OutlineGeometry m_geometry;
};

} // namespace Material3
