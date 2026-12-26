// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages), see materialshapeborder.h.
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).
//
// A line without a file name is one of material_shape_border.dart.

// No fused operations, as in cubicbezier.cpp
#if defined(__clang__)
#  pragma STDC FP_CONTRACT OFF
#elif defined(__GNUC__)
#  pragma GCC optimize("fp-contract=off")
#elif defined(_MSC_VER)
#  pragma fp_contract(off)
#endif

#include "materialshapeborder.h"

#include "materialshapes.h"

#include <QtCore/qlogging.h>

#include <cmath>

namespace Material3 {

namespace MaterialShapeBorder {

using namespace ShapeMath;

namespace {

struct CachedMorph
{
    RoundedPolygon start;
    RoundedPolygon end;
    Morph morph;
};

// In the order they were last asked for, the oldest first: the source's _LruCache on a map
// that keeps the order of its entries (:453-486)
QList<CachedMorph> &morphCache()
{
    static QList<CachedMorph> cache;
    return cache;
}

qsizetype cachedIndex(const RoundedPolygon &start, const RoundedPolygon &end)
{
    const QList<CachedMorph> &cache = morphCache();
    for (qsizetype i = 0; i < cache.size(); ++i) {
        if (cache[i].start == start && cache[i].end == end)
            return i;
    }
    return -1;
}

} // namespace

Morph morphBetween(const RoundedPolygon &start, const RoundedPolygon &end)
{
    QList<CachedMorph> &cache = morphCache();
    const qsizetype index = cachedIndex(start, end);
    if (index >= 0) {
        // asked for again: the newest (:474-478)
        cache.move(index, cache.size() - 1);
        return cache.last().morph;
    }
    if (cache.size() == morphCacheSize) // :480-482
        cache.removeFirst();
    cache.append({ start, end, Morph(start, end) });
    return cache.last().morph;
}

bool isMorphCached(const RoundedPolygon &start, const RoundedPolygon &end)
{
    return cachedIndex(start, end) >= 0;
}

QList<CubicBezier> cubics(const RoundedPolygon &a, const RoundedPolygon &b, double t)
{
    // the ends are the shapes themselves (:197-203)
    if (t == 0)
        return a.cubics();
    if (t == 1.0)
        return b.cubics();
    if (a == b) // :98-100
        return b.cubics();
    return morphBetween(a, b).toCubics(t); // :102-104, 290
}

QList<CubicBezier> cubicsInRect(const QList<CubicBezier> &cubics, double squash,
                                double rectWidth, double rectHeight)
{
    // a rectangle without a size has no path (:375-377)
    if (!(rectWidth > 0) || !(rectHeight > 0))
        return {};

    double width = rectWidth; // :379-386
    double height = rectHeight;
    if (dartMin(std::abs(rectWidth), std::abs(rectHeight)) == rectWidth)
        height = squash * height + (1 - squash) * width;
    else
        width = squash * width + (1 - squash) * height;

    // moved into the middle, then scaled (:388-397)
    const double dx = (rectWidth - width) / 2;
    const double dy = (rectHeight - height) / 2;
    QList<CubicBezier> result;
    result.reserve(cubics.size());
    for (const CubicBezier &cubic : cubics) {
        result.append({ width * cubic.anchor0X + dx, height * cubic.anchor0Y + dy,
                        width * cubic.control0X + dx, height * cubic.control0Y + dy,
                        width * cubic.control1X + dx, height * cubic.control1Y + dy,
                        width * cubic.anchor1X + dx, height * cubic.anchor1Y + dy });
    }
    return result;
}

QString svgPath(const QList<CubicBezier> &cubics, double scale, double dx, double dy)
{
    QString path;
    if (cubics.isEmpty())
        return path;
    const auto append = [&path, scale, dx, dy](double x, double y) {
        path += QLatin1Char(' ');
        path += QString::number(scale * x + dx, 'f', 6);
        path += QLatin1Char(' ');
        path += QString::number(scale * y + dy, 'f', 6);
    };
    path.reserve(cubics.size() * 70);
    // shapes/cubic.dart:454-471, 492-494
    path += QLatin1Char('M');
    append(cubics.first().anchor0X, cubics.first().anchor0Y);
    for (const CubicBezier &cubic : cubics) {
        path += QLatin1String(" C");
        append(cubic.control0X, cubic.control0Y);
        append(cubic.control1X, cubic.control1Y);
        append(cubic.anchor1X, cubic.anchor1Y);
    }
    path += QLatin1String(" Z");
    return path;
}

} // namespace MaterialShapeBorder

namespace {

bool isShape(int shape)
{
    return shape >= 0 && shape < MaterialShapes::count;
}

// The circle for a number that is no shape. The warning is the setter's, once for a value:
// this is asked with every path, one for each frame of a morph.
RoundedPolygon polygonOf(int shape)
{
    return MaterialShapes::polygon(isShape(shape) ? MaterialShapes::Shape(shape)
                                                  : MaterialShapes::Circle);
}

void warnUnlessShape(int shape)
{
    if (!isShape(shape))
        qWarning("Material3: MaterialShape: %d is no shape of MaterialShapes", shape);
}

} // namespace

MaterialShapePath::MaterialShapePath(QObject *parent)
    : QObject(parent)
{
}

void MaterialShapePath::setShape(int shape)
{
    if (m_shape == shape)
        return;
    m_shape = shape;
    warnUnlessShape(shape);
    emit shapeChanged();
    update();
}

void MaterialShapePath::setEndShape(int shape)
{
    if (m_endShape == shape)
        return;
    m_endShape = shape;
    warnUnlessShape(shape);
    emit endShapeChanged();
    update();
}

void MaterialShapePath::setProgress(qreal progress)
{
    if (m_progress == progress)
        return;
    m_progress = progress;
    emit progressChanged();
    update();
}

void MaterialShapePath::setSquash(qreal squash)
{
    squash = ShapeMath::clampDouble(squash, 0.0, 1.0);
    if (m_squash == squash)
        return;
    m_squash = squash;
    emit squashChanged();
    update();
}

void MaterialShapePath::setWidth(qreal width)
{
    if (m_width == width)
        return;
    m_width = width;
    emit widthChanged();
    update();
}

void MaterialShapePath::setHeight(qreal height)
{
    if (m_height == height)
        return;
    m_height = height;
    emit heightChanged();
    update();
}

void MaterialShapePath::classBegin()
{
    m_complete = false;
}

void MaterialShapePath::componentComplete()
{
    m_complete = true;
    update();
}

void MaterialShapePath::update()
{
    if (!m_complete)
        return;
    QString path;
    // nothing is made for an item without a size
    if (m_width > 0 && m_height > 0) {
        path = MaterialShapeBorder::svgPath(MaterialShapeBorder::cubicsInRect(
                MaterialShapeBorder::cubics(polygonOf(m_shape), polygonOf(m_endShape), m_progress),
                m_squash, m_width, m_height));
    }
    if (m_path != path) {
        m_path = path;
        emit pathChanged();
    }
}

} // namespace Material3
