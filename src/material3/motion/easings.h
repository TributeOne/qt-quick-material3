// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages) and the Flutter framework 3.47.9
// (https://github.com/flutter/flutter): the curves below are the constants of the Material
// library's class Easing (generated/motion_defaults_m3.g.dart), with the same names, and
// Cubic is the framework's class of that name (animation/curves.dart).
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the
// BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are
// part of this project (BSD-3-Clause, see LICENSE).

#pragma once

#include <QtQml/qqmlregistration.h>
#include <QtCore/QList>
#include <QtCore/QObject>

namespace Material3 {

// A cubic Bezier curve from (0, 0) to (1, 1) with the control points (a, b) and (c, d):
// the framework's Cubic (flutter: animation/curves.dart:365-394).
struct Cubic
{
    double a;
    double b;
    double c;
    double d;

    // The value of the curve at t, computed the way the source computes it, with its
    // error bound, so that C++ code animates like the original. t below 0 counts as 0, t
    // above 1 as 1.
    double transform(double t) const;

    // The curve as the property easing.bezierCurve of a QML animation takes it: the two
    // control points and the end point, [a, b, c, d, 1, 1].
    QList<qreal> bezierCurve() const { return { a, b, c, d, 1.0, 1.0 }; }
};

// The singleton Easings: the easing curves of Material 3. The source's class is called
// Easing; Qt Quick has a type of that name (docs/decisions/0002).
//
// In QML a curve is a list<real> for a Bezier spline easing; the type has to be set with
// it:
//
//     NumberAnimation {
//         duration: Durations.medium2
//         easing.type: Easing.BezierSpline
//         easing.bezierCurve: Easings.standard
//     }
//
// C++ code reads the same curves as Cubic values and evaluates them:
// Material3::Easings::standard.transform(t).
class Easings : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QList<qreal> emphasizedAccelerate READ emphasizedAccelerateBezierCurve CONSTANT
               FINAL)
    Q_PROPERTY(QList<qreal> emphasizedDecelerate READ emphasizedDecelerateBezierCurve CONSTANT
               FINAL)
    Q_PROPERTY(QList<qreal> linear READ linearBezierCurve CONSTANT FINAL)
    Q_PROPERTY(QList<qreal> standard READ standardBezierCurve CONSTANT FINAL)
    Q_PROPERTY(QList<qreal> standardAccelerate READ standardAccelerateBezierCurve CONSTANT FINAL)
    Q_PROPERTY(QList<qreal> standardDecelerate READ standardDecelerateBezierCurve CONSTANT FINAL)
    Q_PROPERTY(QList<qreal> legacyDecelerate READ legacyDecelerateBezierCurve CONSTANT FINAL)
    Q_PROPERTY(QList<qreal> legacyAccelerate READ legacyAccelerateBezierCurve CONSTANT FINAL)
    Q_PROPERTY(QList<qreal> legacy READ legacyBezierCurve CONSTANT FINAL)
    QML_ELEMENT
    QML_SINGLETON

public:
    // motion_defaults_m3.g.dart:162
    static constexpr Cubic emphasizedAccelerate { 0.3, 0.0, 0.8, 0.15 };
    // motion_defaults_m3.g.dart:170
    static constexpr Cubic emphasizedDecelerate { 0.05, 0.7, 0.1, 1.0 };
    static constexpr Cubic linear { 0.0, 0.0, 1.0, 1.0 }; // motion_defaults_m3.g.dart:178
    static constexpr Cubic standard { 0.2, 0.0, 0.0, 1.0 }; // motion_defaults_m3.g.dart:186
    // motion_defaults_m3.g.dart:194
    static constexpr Cubic standardAccelerate { 0.3, 0.0, 1.0, 1.0 };
    // motion_defaults_m3.g.dart:202
    static constexpr Cubic standardDecelerate { 0.0, 0.0, 0.0, 1.0 };
    // motion_defaults_m3.g.dart:210
    static constexpr Cubic legacyDecelerate { 0.0, 0.0, 0.2, 1.0 };
    // motion_defaults_m3.g.dart:218
    static constexpr Cubic legacyAccelerate { 0.4, 0.0, 1.0, 1.0 };
    static constexpr Cubic legacy { 0.4, 0.0, 0.2, 1.0 }; // motion_defaults_m3.g.dart:226

    QList<qreal> emphasizedAccelerateBezierCurve() const
    {
        return emphasizedAccelerate.bezierCurve();
    }
    QList<qreal> emphasizedDecelerateBezierCurve() const
    {
        return emphasizedDecelerate.bezierCurve();
    }
    QList<qreal> linearBezierCurve() const { return linear.bezierCurve(); }
    QList<qreal> standardBezierCurve() const { return standard.bezierCurve(); }
    QList<qreal> standardAccelerateBezierCurve() const { return standardAccelerate.bezierCurve(); }
    QList<qreal> standardDecelerateBezierCurve() const { return standardDecelerate.bezierCurve(); }
    QList<qreal> legacyDecelerateBezierCurve() const { return legacyDecelerate.bezierCurve(); }
    QList<qreal> legacyAccelerateBezierCurve() const { return legacyAccelerate.bezierCurve(); }
    QList<qreal> legacyBezierCurve() const { return legacy.bezierCurve(); }
};

} // namespace Material3
