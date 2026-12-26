// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages), see loadingindicatormotion.h.
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).
//
// A line without a file name is one of loading_indicator.dart.

// No fused operations, as in src/material3/polygon/cubicbezier.cpp: the turn of the circle
// and the pose are compared with the original's numbers digit by digit
#if defined(__clang__)
#  pragma STDC FP_CONTRACT OFF
#elif defined(__GNUC__)
#  pragma GCC optimize("fp-contract=off")
#elif defined(_MSC_VER)
#  pragma fp_contract(off)
#endif

#include "loadingindicatormotion.h"

#include "polygon/materialshapeborder.h"
#include "polygon/materialshapes.h"
#include "spring/springsimulation.h"

#include <cmath>

namespace Material3 {

namespace LoadingMotion {

using namespace ShapeMath;

namespace {

constexpr double pi = 3.1415926535897932; // dart:math's pi

} // namespace

double morphSpring(double seconds)
{
    // :46-52
    static const SpringSimulation spring(
            SpringDescription::withDampingRatio(morphSpringMass, morphSpringStiffness,
                                                morphSpringDampingRatio),
            0.0, 1.0, 0.0, true);
    return spring.x(seconds);
}

QList<RoundedPolygon> indeterminatePolygons()
{
    static const QList<RoundedPolygon> polygons {
        MaterialShapes::polygon(MaterialShapes::SoftBurst),
        MaterialShapes::polygon(MaterialShapes::Cookie9Sided),
        MaterialShapes::polygon(MaterialShapes::Pentagon),
        MaterialShapes::polygon(MaterialShapes::Pill),
        MaterialShapes::polygon(MaterialShapes::Sunny),
        MaterialShapes::polygon(MaterialShapes::Cookie4Sided),
        MaterialShapes::polygon(MaterialShapes::Oval),
    }; // :244-254
    return polygons;
}

QList<RoundedPolygon> determinatePolygons()
{
    // Half the angle between two vertices of the circle lines them up with the soft
    // burst's (:264-268)
    static const QList<RoundedPolygon> polygons {
        rotated(MaterialShapes::polygon(MaterialShapes::Circle), 2 * pi / 20),
        MaterialShapes::polygon(MaterialShapes::SoftBurst),
    };
    return polygons;
}

RoundedPolygon rotated(const RoundedPolygon &polygon, double angle)
{
    const QPointF center = polygon.calculateBounds().center(); // :274-282
    const double centerX = center.x();
    const double centerY = center.y();
    const double cos = cosine(angle);
    const double sin = sine(angle);

    return polygon.transformed([centerX, centerY, cos, sin](double x, double y) {
        const double dx = x - centerX;
        const double dy = y - centerY;
        return QPointF(centerX + dx * cos - dy * sin, centerY + dx * sin + dy * cos);
    });
}

QList<Morph> buildMorphs(const QList<RoundedPolygon> &polygons, bool loops)
{
    QList<RoundedPolygon> normalized; // :462-468
    normalized.reserve(polygons.size());
    for (const RoundedPolygon &polygon : polygons)
        normalized.append(polygon.normalized());

    QList<Morph> morphs;
    const qsizetype count = normalized.size();
    for (qsizetype i = 0; i < count - (loops ? 0 : 1); ++i)
        morphs.append(Morph(normalized[i], normalized[(i + 1) % count]));
    return morphs;
}

double calculateScaleFactor(const QList<RoundedPolygon> &polygons)
{
    double scaleFactor = 1.0; // :478-497

    for (const RoundedPolygon &polygon : polygons) {
        // the approximate bounds are what a shape is normalized by
        const ShapeBounds bounds = polygon.calculateApproximateBounds();
        const ShapeBounds maxBounds = polygon.calculateMaxBounds();
        // a shape that is a point says nothing about the others (:486-488)
        if (maxBounds.isEmpty() || (bounds.width() <= 0 && bounds.height() <= 0))
            continue;
        // the larger of the two, so that a long shape, a pill, does not shrink the others
        // too much (:491-494)
        scaleFactor = dartMin(scaleFactor, dartMax(bounds.width() / maxBounds.width(),
                                                   bounds.height() / maxBounds.height()));
    }

    return scaleFactor;
}

QList<Morph> defaultIndeterminateMorphs()
{
    static const QList<Morph> morphs = buildMorphs(indeterminatePolygons(), true); // :383-386
    return morphs;
}

QList<Morph> defaultDeterminateMorphs()
{
    static const QList<Morph> morphs = buildMorphs(determinatePolygons(), false); // :391-394
    return morphs;
}

double defaultScaleFactor()
{
    static const double scaleFactor
            = calculateScaleFactor(determinatePolygons() + indeterminatePolygons()); // :374-377
    return scaleFactor;
}

double determinateRotation(double value)
{
    return -value * pi; // :313
}

Pose determinatePose(double value, int morphCount)
{
    // each morph has the same share of the value; without the special case 1 would be the
    // start of a morph after the last (:318-325)
    return { int(dartMin(std::floor(value * morphCount), morphCount - 1)),
             value == 1.0 ? 1.0 : dartModulo(value * morphCount, 1.0),
             determinateRotation(value) };
}

Pose indeterminatePose(qint64 elapsedUs, int morphCount, double startRotation)
{
    constexpr qint64 intervalUs = qint64(morphInterval) * 1000; // :331-333
    constexpr qint64 globalRotationUs = qint64(globalRotationDuration) * 1000;
    const qint64 completedMorphs = elapsedUs / intervalUs;
    const double morphProgress = morphSpring(double(elapsedUs % intervalUs) / 1000000); // :335
    const double globalTurns = double(elapsedUs % globalRotationUs) / globalRotationUs;
    // each morph adds a quarter turn to the steady rotation (:339-340)
    const double morphTurns = (completedMorphs % 4 + morphProgress) / 4;

    return { int(completedMorphs % morphCount), morphProgress,
             startRotation + 2 * pi * (globalTurns + morphTurns) }; // :342-346
}

Outline outline(const Morph &morph, double progress)
{
    Outline result;
    result.cubics = morph.toCubics(progress); // :588
    if (result.cubics.isEmpty())
        return result;

    // The bounds of the source's path: of its points as single precision numbers, the
    // control points among them (flutter 3.47.9:
    // engine/src/flutter/lib/ui/painting/path.cc:315-323; a path begins at the first anchor
    // and has the three other points of every curve, shapes/cubic.dart:454-471)
    float left = float(result.cubics.first().anchor0X);
    float top = float(result.cubics.first().anchor0Y);
    float right = left;
    float bottom = top;
    const auto include = [&](double x, double y) {
        const float fx = float(x);
        const float fy = float(y);
        left = std::min(left, fx);
        right = std::max(right, fx);
        top = std::min(top, fy);
        bottom = std::max(bottom, fy);
    };
    for (const CubicBezier &cubic : std::as_const(result.cubics)) {
        include(cubic.control0X, cubic.control0Y);
        include(cubic.control1X, cubic.control1Y);
        include(cubic.anchor1X, cubic.anchor1Y);
    }
    result.bounds = { left, top, right, bottom };
    result.center = result.bounds.center(); // :591
    return result;
}

} // namespace LoadingMotion

using namespace LoadingMotion;

LoadingIndicatorMotion::LoadingIndicatorMotion(QObject *parent)
    : QObject(parent)
{
}

void LoadingIndicatorMotion::setIndeterminate(bool indeterminate)
{
    if (m_indeterminate == indeterminate)
        return;
    const int oldMorphCount = morphCount();
    m_indeterminate = indeterminate;
    beginAgain(!indeterminate, oldMorphCount);
    emit indeterminateChanged();
    update();
}

void LoadingIndicatorMotion::setPosition(qreal position)
{
    if (m_position == position)
        return;
    m_position = position;
    emit positionChanged();
    if (!m_indeterminate)
        update();
}

void LoadingIndicatorMotion::setPolygons(const QList<int> &polygons)
{
    if (m_polygons == polygons)
        return;
    const int oldMorphCount = morphCount();
    m_polygons = polygons;

    QList<RoundedPolygon> shapes;
    if (polygons.size() == 1) {
        // :441-445
        qWarning("Material3: LoadingIndicator: polygons needs at least two shapes to morph "
                 "between, 1 given");
    } else {
        for (const int shape : polygons) {
            if (shape < 0 || shape >= MaterialShapes::count) {
                qWarning("Material3: LoadingIndicator: %d in polygons is no shape of "
                         "MaterialShapes",
                         shape);
                shapes.clear();
                break;
            }
            shapes.append(MaterialShapes::polygon(MaterialShapes::Shape(shape)));
        }
    }
    // the same shapes begin nothing again (:408-409)
    if (shapes != m_shapes) {
        m_shapes = shapes;
        m_morphs.clear();
        beginAgain(m_indeterminate, oldMorphCount);
    }
    emit polygonsChanged();
    update();
}

void LoadingIndicatorMotion::setExtent(qreal extent)
{
    if (m_extent == extent)
        return;
    m_extent = extent;
    emit extentChanged();
    update();
}

void LoadingIndicatorMotion::setClock(qreal milliseconds)
{
    if (std::isnan(milliseconds) || m_clock == milliseconds)
        return;
    m_clock = milliseconds;
    const qint64 clockUs = std::llround(milliseconds * 1000);
    // an animation that started again writes its start: its time counts from there
    const qint64 passed = clockUs >= m_clockUs ? clockUs - m_clockUs : clockUs;
    m_clockUs = clockUs;
    emit clockChanged();
    if (m_indeterminate && passed > 0) {
        m_elapsedUs += passed;
        update();
    }
}

qreal LoadingIndicatorMotion::indicatorExtent() const
{
    return m_extent * activeIndicatorScale;
}

qreal LoadingIndicatorMotion::rotation() const
{
    return m_rotation * 180 / pi;
}

double LoadingIndicatorMotion::value() const
{
    return clampDouble(m_position, 0.0, 1.0); // :285
}

int LoadingIndicatorMotion::morphCount() const
{
    // as many morphs as shapes when it goes round, one less when not (:466)
    const int shapes = m_shapes.isEmpty() ? (m_indeterminate ? 7 : 2) : int(m_shapes.size());
    return m_indeterminate ? shapes : shapes - 1;
}

Pose LoadingIndicatorMotion::pose() const
{
    // :583-586
    return m_indeterminate ? indeterminatePose(m_elapsedUs, morphCount(), m_startRotation)
                           : determinatePose(value(), morphCount());
}

void LoadingIndicatorMotion::beginAgain(bool wasIndeterminate, int oldMorphCount)
{
    // The new shapes begin with the first one, at the rotation that was drawn last
    // (:410-417)
    m_startRotation = wasIndeterminate
            ? indeterminatePose(m_elapsedUs, oldMorphCount, m_startRotation).rotation
            : determinateRotation(value());
    m_elapsedUs = 0;
}

void LoadingIndicatorMotion::classBegin()
{
    m_complete = false;
}

void LoadingIndicatorMotion::componentComplete()
{
    m_complete = true;
    update();
}

void LoadingIndicatorMotion::update()
{
    if (!m_complete)
        return;
    const Pose now = pose();
    if (m_rotation != now.rotation) {
        m_rotation = now.rotation;
        emit rotationChanged();
    }

    QString path;
    if (m_extent > 0) {
        QList<Morph> morphs;
        double scaleFactor;
        if (m_shapes.isEmpty()) { // :448-450
            morphs = m_indeterminate ? defaultIndeterminateMorphs() : defaultDeterminateMorphs();
            scaleFactor = defaultScaleFactor();
        } else { // :452-453
            if (m_morphs.isEmpty() || m_morphsAreIndeterminate != m_indeterminate) {
                m_morphs = buildMorphs(m_shapes, m_indeterminate);
                m_morphsAreIndeterminate = m_indeterminate;
                m_scaleFactor = calculateScaleFactor(m_shapes);
            }
            morphs = m_morphs;
            scaleFactor = m_scaleFactor;
        }

        const Outline shape = outline(morphs[now.morphIndex], now.morphProgress);
        // :524, 587
        const double side = m_extent * (scaleFactor * activeIndicatorScale);
        const double middle = indicatorExtent() / 2;
        // the center of the bounds to the middle of the box, scaled (:596-599)
        path = MaterialShapeBorder::svgPath(shape.cubics, side, middle - shape.center.x() * side,
                                            middle - shape.center.y() * side);
    }
    if (m_path != path) {
        m_path = path;
        emit pathChanged();
    }
}

} // namespace Material3
