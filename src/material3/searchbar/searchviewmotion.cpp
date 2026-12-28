// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0) and the Flutter
// framework, see searchviewmotion.h.
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the
// BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are
// part of this project (BSD-3-Clause, see LICENSE).

#include "searchviewmotion.h"

#include "motion/curves.h"

#include <QtCore/QtGlobal>

namespace Material3 {

namespace {

// Interval with the curve linear (flutter 3.47.9: animation/curves.dart:158-187)
struct Interval
{
    double begin;
    double end;

    double transform(double t) const { return qBound(0.0, (t - begin) / (end - begin), 1.0); }
    // FlippedCurve: 1 - transform(1 - t)
    double flipped(double t) const { return 1.0 - transform(1.0 - t); }
};

constexpr Interval viewFade { 0.0, 1.0 / 2.0 }; // search_anchor.dart:44
constexpr Interval iconsFade { 1.0 / 6.0, 2.0 / 6.0 }; // search_anchor.dart:45
constexpr Interval dividerFade { 0.0, 1.0 / 6.0 }; // search_anchor.dart:46
constexpr Interval listFade { 133.0 / 600.0, 233.0 / 600.0 }; // search_anchor.dart:47-50

double along(const Interval &forwards, const Interval &reverse, double t, bool backwards)
{
    // A curved animation is its parent's value at both ends, whatever the curve
    // (flutter 3.47.9: animation/animations.dart:452-467)
    if (!(t > 0.0))
        return 0.0;
    if (t >= 1.0)
        return 1.0;
    return backwards ? reverse.flipped(t) : forwards.transform(t);
}

// clampDouble (flutter 3.47.9: foundation/math.dart), without its assertion
double clampDouble(double x, double min, double max)
{
    if (x < min)
        return min;
    return x > max ? max : x;
}

} // namespace

SearchViewMotion::SearchViewMotion(QObject *parent) : QObject(parent) { }

qreal SearchViewMotion::curved(qreal progress, bool backwards)
{
    if (!(progress > 0.0))
        return 0.0;
    if (progress >= 1.0)
        return 1.0;
    // search_anchor.dart:907-911
    const ThreePointCubic &curve = Curves::easeInOutCubicEmphasized;
    return backwards ? 1.0 - curve.transform(1.0 - progress) : curve.transform(progress);
}

qreal SearchViewMotion::viewOpacity(qreal progress, bool backwards)
{
    return along(viewFade, viewFade, progress, backwards); // search_anchor.dart:918-924
}

qreal SearchViewMotion::iconsOpacity(qreal curved, bool backwards)
{
    return along(iconsFade, iconsFade, curved, backwards); // search_anchor.dart:1107-1111
}

qreal SearchViewMotion::dividerOpacity(qreal curved, bool backwards)
{
    // On the way back the source turns the view's interval round and not the divider's
    // (search_anchor.dart:1112-1116)
    return along(dividerFade, viewFade, curved, backwards);
}

qreal SearchViewMotion::listOpacity(qreal curved, bool backwards)
{
    return along(listFade, listFade, curved, backwards); // search_anchor.dart:1117-1121
}

QRectF SearchViewMotion::dockedRect(const QRectF &anchor, const QSizeF &window,
                                    const QSizeF &minimum, const QSizeF &maximum,
                                    qreal heightShare, bool mirrored)
{
    const double width = clampDouble(anchor.width(), minimum.width(), maximum.width());
    const double height =
            clampDouble(window.height() * heightShare, minimum.height(), maximum.height());
    double x = anchor.left();
    double y = anchor.top();
    if (mirrored) {
        x = anchor.right() < width ? 0.0 : qMax(anchor.right() - width, 0.0);
    } else if (window.width() - anchor.left() < width) {
        x = window.width() - qMin(width, window.width());
    }
    if (window.height() - anchor.top() < height)
        y = window.height() - qMin(height, window.height());
    return { x, y, width, height };
}

QRectF SearchViewMotion::between(const QRectF &from, const QRectF &to, qreal share)
{
    const auto lerp = [share](qreal a, qreal b) { return a + (b - a) * share; };
    const QPointF topLeft(lerp(from.left(), to.left()), lerp(from.top(), to.top()));
    const QPointF bottomRight(lerp(from.right(), to.right()), lerp(from.bottom(), to.bottom()));
    return { topLeft, bottomRight };
}

} // namespace Material3
