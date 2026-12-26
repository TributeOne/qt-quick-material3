// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): its MaterialShapeBorder with the border between two
// of them (material_shape_border.dart), as far as an item that fills a shape needs it, and
// pathFromCubics (shapes/cubic.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).
//
// A line without a file name is one of material_shape_border.dart.

#pragma once

#include "morph.h"
#include "roundedpolygon.h"

#include <QtQml/qqmlparserstatus.h>
#include <QtQml/qqmlregistration.h>
#include <QtCore/QList>
#include <QtCore/QObject>
#include <QtCore/QString>

namespace Material3 {

// A shape of the unit square in the rectangle of an item: the source's MaterialShapeBorder
// as numbers. Functions of their arguments, but for the morphs that are kept.
namespace MaterialShapeBorder {

// How many morphs are kept (_morphCacheSize, :61)
inline constexpr int morphCacheSize = 20;

// The morph between two shapes, a kept one where there is one: making it is far more work
// than asking it, and a transition asks for the same one with every frame (:65-76). The
// last 20 that were asked for are kept (:453-486). For the thread of the scene only.
Morph morphBetween(const RoundedPolygon &start, const RoundedPolygon &end);
// For tests: whether that morph is kept (:424-426)
bool isMorphCached(const RoundedPolygon &start, const RoundedPolygon &end);

// The curves of the border on the way from a to b (:93-108, 196-206): those of a at 0, of b
// at 1 and when both are the same shape, else those of the morph between them, also beyond
// its ends
QList<CubicBezier> cubics(const RoundedPolygon &a, const RoundedPolygon &b, double t);

// The curves in a rectangle of a width and a height at the origin (_pathFromRect, :370-398).
// With squash 0 the shape is a square of the shorter side in the middle, with 1 it has the
// rectangle's sides, and between them what lies between. None for a rectangle without a
// size.
QList<CubicBezier> cubicsInRect(const QList<CubicBezier> &cubics, double squash, double width,
                                double height);

// The closed outline of the curves as a path of SVG, each point scaled and then moved: "M x
// y C x y x y x y ... Z" with six digits behind the point (pathFromCubics,
// shapes/cubic.dart:442-512, without a start angle and not repeated)
QString svgPath(const QList<CubicBezier> &cubics, double scale = 1.0, double dx = 0.0,
                double dy = 0.0);

} // namespace MaterialShapeBorder

// The inside of MaterialShape, and nothing an app uses: the item's QML file gives it the
// shapes, the progress between them, the squash and its size, and draws the path. It may
// change with the item at any time.
class MaterialShapePath : public QObject, public QQmlParserStatus
{
    Q_OBJECT
    Q_INTERFACES(QQmlParserStatus)
    Q_PROPERTY(int shape READ shape WRITE setShape NOTIFY shapeChanged FINAL)
    Q_PROPERTY(int endShape READ endShape WRITE setEndShape NOTIFY endShapeChanged FINAL)
    Q_PROPERTY(qreal progress READ progress WRITE setProgress NOTIFY progressChanged FINAL)
    Q_PROPERTY(qreal squash READ squash WRITE setSquash NOTIFY squashChanged FINAL)
    Q_PROPERTY(qreal width READ width WRITE setWidth NOTIFY widthChanged FINAL)
    Q_PROPERTY(qreal height READ height WRITE setHeight NOTIFY heightChanged FINAL)
    Q_PROPERTY(QString path READ path NOTIFY pathChanged FINAL)
    QML_ELEMENT

public:
    explicit MaterialShapePath(QObject *parent = nullptr);

    // Values of MaterialShapes.Shape. Another number is the circle, with a warning when it
    // is set.
    int shape() const { return m_shape; }
    void setShape(int shape);
    int endShape() const { return m_endShape; }
    void setEndShape(int shape);
    qreal progress() const { return m_progress; }
    void setProgress(qreal progress);
    // Kept within 0 and 1, as the source keeps it (:31, 95)
    qreal squash() const { return m_squash; }
    void setSquash(qreal squash);
    qreal width() const { return m_width; }
    void setWidth(qreal width);
    qreal height() const { return m_height; }
    void setHeight(qreal height);

    QString path() const { return m_path; }

    // Declared in QML, it makes no path until all its properties are set: one path, not
    // one for each of them
    void classBegin() override;
    void componentComplete() override;

signals:
    void shapeChanged();
    void endShapeChanged();
    void progressChanged();
    void squashChanged();
    void widthChanged();
    void heightChanged();
    void pathChanged();

private:
    void update();

    int m_shape = 0;
    int m_endShape = 0;
    qreal m_progress = 0.0;
    qreal m_squash = 0.0;
    qreal m_width = 0.0;
    qreal m_height = 0.0;
    QString m_path;
    bool m_complete = true;
};

} // namespace Material3
