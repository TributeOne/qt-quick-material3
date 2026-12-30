// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages), see animatediconframe.h.
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).
//
// A line without a file name is one of animated_icons/animated_icons.dart.

// No fused operations: the points are compared with the original's number by number
// (tests/auto/animatedicon/tst_animatediconframe.cpp), see polygon/cubicbezier.cpp
#if defined(__clang__)
#  pragma STDC FP_CONTRACT OFF
#elif defined(__GNUC__)
#  pragma GCC optimize("fp-contract=off")
#elif defined(_MSC_VER)
#  pragma fp_contract(off)
#endif

#include "animatediconframe.h"

#include "animatedicondata_p.h"
#include "animatedicons.h"
#include "playpause.h"

#include <QtCore/qlogging.h>

#include <cmath>

namespace Material3 {

namespace {

// ui.lerpDouble and Offset.lerp (flutter 3.47.9: engine/src/flutter/lib/ui/lerp.dart:13-32,
// engine/src/flutter/lib/ui/geometry.dart:314-328). The first gives equal ends themselves,
// which the numbers between two equal ones need not be.
double lerp(double a, double b, double t)
{
    return a == b ? a : a * (1.0 - t) + b * t;
}

QPointF lerp(const QPointF &a, const QPointF &b, double t)
{
    return { a.x() * (1.0 - t) + b.x() * t, a.y() * (1.0 - t) + b.y() * t };
}

// _interpolate (:297-308): linear between the two values around the progress
template <typename T>
T interpolate(QSpan<const T> values, double progress)
{
    if (values.size() == 1)
        return values[0];
    const double target = lerp(0.0, double(values.size() - 1), progress);
    const double low = std::floor(target);
    return lerp(values[qsizetype(low)], values[qsizetype(std::ceil(target))], target - low);
}

// Whether a curve is the line between its ends, its control points being those
bool isLine(const CubicBezier &curve)
{
    return curve.control0X == curve.anchor0X && curve.control0Y == curve.anchor0Y
            && curve.control1X == curve.anchor1X && curve.control1Y == curve.anchor1Y;
}

const AnimatedIconData *dataOf(int icon)
{
    const QSpan<const AnimatedIconData> icons = animatedIconData();
    return icon >= 0 && icon < icons.size() ? &icons[icon] : nullptr;
}

// The forms of an icon that are not the source's; none for one that is drawn as there
QList<QPainterPath> ownForms(int icon, bool rounded, double progress)
{
    if (icon == AnimatedIcons::PlayPauseMorph)
        return rounded ? PlayPause::roundedMorph(progress) : PlayPause::morph(progress);
    if (icon == AnimatedIcons::PlayPause && rounded)
        return PlayPause::roundedTurn(progress);
    return {};
}

} // namespace

namespace AnimatedIconMotion {

double clamped(double progress)
{
    if (progress < 0.0)
        return 0.0;
    // also what is no number, as there
    return progress <= 1.0 ? progress : 1.0;
}

double opacity(const AnimatedIconPath &path, double progress)
{
    return interpolate(path.opacities, progress);
}

QList<QList<CubicBezier>> contours(const AnimatedIconPath &path, double progress)
{
    QList<QList<CubicBezier>> result;
    result.reserve(path.contours.size());
    for (const AnimatedIconContour &contour : path.contours) {
        QList<CubicBezier> curves;
        curves.reserve(contour.curves.size());
        QPointF from = interpolate(contour.start, progress);
        for (const AnimatedIconCurve &curve : contour.curves) {
            const QPointF control0 = interpolate(curve.control0, progress);
            const QPointF control1 = interpolate(curve.control1, progress);
            const QPointF target = interpolate(curve.target, progress);
            curves.append({ from.x(), from.y(), control0.x(), control0.y(), control1.x(),
                            control1.y(), target.x(), target.y() });
            from = target;
        }
        result.append(curves);
    }
    return result;
}

QString svgPath(const AnimatedIconData &icon, const AnimatedIconPath &path, double progress,
                double side, bool mirrored)
{
    if (!(side > 0.0))
        return {};
    const double scale = side / icon.size.width(); // :126
    // rotate(pi) and translate(-width, -height): both axes turn round (:163-164)
    const double signedScale = mirrored ? -scale : scale;
    const double origin = mirrored ? side : 0.0;
    QString result;
    const auto append = [&result, signedScale, origin](double x, double y) {
        result += QLatin1Char(' ');
        result += QString::number(signedScale * x + origin, 'f', 6);
        result += QLatin1Char(' ');
        result += QString::number(signedScale * y + origin, 'f', 6);
    };
    const QList<QList<CubicBezier>> all = contours(path, progress);
    for (const QList<CubicBezier> &contour : all) {
        result += result.isEmpty() ? QLatin1String("M") : QLatin1String(" M");
        append(contour.first().anchor0X, contour.first().anchor0Y);
        for (const CubicBezier &curve : contour) {
            if (isLine(curve)) {
                result += QLatin1String(" L");
            } else {
                result += QLatin1String(" C");
                append(curve.control0X, curve.control0Y);
                append(curve.control1X, curve.control1Y);
            }
            append(curve.anchor1X, curve.anchor1Y);
        }
        result += QLatin1String(" Z");
    }
    return result;
}

} // namespace AnimatedIconMotion

AnimatedIconFrame::AnimatedIconFrame(QObject *parent)
    : QObject(parent)
{
}

void AnimatedIconFrame::setIcon(int icon)
{
    if (m_icon == icon)
        return;
    m_icon = icon;
    if (!dataOf(icon) && icon != AnimatedIcons::PlayPauseMorph)
        qWarning("Material3: AnimatedIcon: %d is no icon of AnimatedIcons", icon);
    emit iconChanged();
    update();
}

void AnimatedIconFrame::setProgress(qreal progress)
{
    if (m_progress == progress)
        return;
    m_progress = progress;
    emit progressChanged();
    update();
}

void AnimatedIconFrame::setSize(qreal size)
{
    if (m_size == size)
        return;
    m_size = size;
    emit sizeChanged();
    update();
}

void AnimatedIconFrame::setRightToLeft(bool rightToLeft)
{
    if (m_rightToLeft == rightToLeft)
        return;
    m_rightToLeft = rightToLeft;
    emit rightToLeftChanged();
    update();
}

void AnimatedIconFrame::setRounded(bool rounded)
{
    if (m_rounded == rounded)
        return;
    m_rounded = rounded;
    emit roundedChanged();
    update();
}

void AnimatedIconFrame::classBegin()
{
    m_complete = false;
}

void AnimatedIconFrame::componentComplete()
{
    m_complete = true;
    update();
}

const AnimatedIconData *AnimatedIconFrame::data() const
{
    return dataOf(m_icon);
}

void AnimatedIconFrame::update()
{
    if (!m_complete)
        return;
    QStringList paths;
    QList<qreal> opacities;
    const double progress = AnimatedIconMotion::clamped(m_progress); // :168
    const QList<QPainterPath> forms = ownForms(m_icon, m_rounded, progress);
    if (!forms.isEmpty()) {
        // One path of both halves: where they lie over each other a translucent color shows once
        QStringList parts;
        for (const QPainterPath &form : forms) {
            if (const QString part = PlayPause::svgPath(form, m_size); !part.isEmpty())
                parts.append(part);
        }
        paths.append(parts.join(QLatin1Char(' ')));
        opacities.append(1.0);
    } else if (const AnimatedIconData *icon = data()) {
        const bool mirrored = m_rightToLeft && icon->matchTextDirection; // :127
        for (const AnimatedIconPath &path : icon->paths) {
            const double opacity = AnimatedIconMotion::opacity(path, progress);
            opacities.append(opacity);
            paths.append(opacity > 0.0 ? AnimatedIconMotion::svgPath(*icon, path, progress,
                                                                     m_size, mirrored)
                                       : QString());
        }
    }
    // the opacities first: whoever makes something per path finds its opacity there
    const bool newOpacities = opacities != m_opacities;
    const bool newPaths = paths != m_paths;
    m_opacities = opacities;
    m_paths = paths;
    if (newOpacities)
        emit opacitiesChanged();
    if (newPaths)
        emit pathsChanged();
}

} // namespace Material3
