// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): what its RefreshProgressIndicator paints
// (progress_indicator.dart, _RefreshProgressIndicatorState, _RefreshProgressIndicatorPainter).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).
//
// A line without a file name is one of progress_indicator.dart, as in "(:1392)".

#pragma once

#include "progress/progressmotion.h"

#include <QtQml/qqmlregistration.h>
#include <QtCore/QObject>
#include <QtCore/QPointF>
#include <QtGui/QPolygonF>

namespace Material3 {

// The circle of a RefreshIndicator as numbers: the arc, and the arrow head at its end, for a
// value while the list is pulled and for a time while it turns.
namespace RefreshCircle {

// Where the arrow head begins to grow and where it is whole (:1388-1393)
inline constexpr double headBegin = 0.1;
inline constexpr double headEnd = 0.33;

struct Look
{
    ProgressMotion::Arc arc;
    // The size of the arrow head, 0 for none (arrowheadScale)
    double head = 0.0;
};

// While the list is pulled: the value, 0 to 1, is how far (:1424-1430, 1436-1447,
// 1460-1469)
Look pulled(double value);
// While it turns, the given time after the value it had (_lastValue) became null (:1419-1422,
// 1106-1112): the arc goes on from the one it had then
Look turning(double value, double milliseconds);

// The arrow head at the end of an arc of the given radius around (0, 0) (paintArrowhead(),
// :1284-1310), empty without one
QPolygonF arrowHead(const Look &look, double radius, double strokeWidth);

} // namespace RefreshCircle

// The inside of RefreshProgressIndicator, and nothing an app uses, like CircularProgressMotion:
// the QML file gives it the position and a clock and draws what it says. The angles are in
// degrees, 0 at three o'clock, clockwise.
class RefreshCircleMotion : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool indeterminate MEMBER m_indeterminate WRITE setIndeterminate
               NOTIFY inputsChanged FINAL)
    Q_PROPERTY(qreal position MEMBER m_position WRITE setPosition NOTIFY inputsChanged FINAL)
    Q_PROPERTY(qreal clock MEMBER m_clock WRITE setClock NOTIFY inputsChanged FINAL)
    Q_PROPERTY(qreal size MEMBER m_size WRITE setSize NOTIFY inputsChanged FINAL)
    Q_PROPERTY(qreal strokeWidth MEMBER m_strokeWidth WRITE setStrokeWidth NOTIFY inputsChanged
               FINAL)
    Q_PROPERTY(int cycle READ cycle CONSTANT FINAL)
    Q_PROPERTY(qreal radius READ radius NOTIFY inputsChanged FINAL)
    Q_PROPERTY(qreal startAngle READ startAngle NOTIFY lookChanged FINAL)
    Q_PROPERTY(qreal sweepAngle READ sweepAngle NOTIFY lookChanged FINAL)
    Q_PROPERTY(QList<QPointF> arrowHead READ arrowHead NOTIFY lookChanged FINAL)
    QML_ELEMENT

public:
    explicit RefreshCircleMotion(QObject *parent = nullptr);

    void setIndeterminate(bool indeterminate);
    // Not heard while indeterminate: the arc goes on from the one it had
    void setPosition(qreal position);
    void setClock(qreal milliseconds);
    // The surface, as wide as it is high
    void setSize(qreal size);
    void setStrokeWidth(qreal width);
    int cycle() const { return ProgressMotion::circularCycle; }

    // The padding of 12 (:1354) around the arc, whose stroke lies half outside of its box
    // (strokeAlign 0, :1581)
    qreal radius() const { return m_size / 2.0 - 12.0; }
    qreal startAngle() const;
    qreal sweepAngle() const;
    // In the coordinates of the surface
    QList<QPointF> arrowHead() const;

signals:
    void inputsChanged();
    void lookChanged();

private:
    void update();

    bool m_indeterminate = false;
    qreal m_position = 0.0;
    qreal m_clock = 0.0;
    qreal m_size = 0.0;
    qreal m_strokeWidth = 0.0;
    // The position the circle was pulled to last
    qreal m_pulled = 0.0;
    RefreshCircle::Look m_look;
};

} // namespace Material3
