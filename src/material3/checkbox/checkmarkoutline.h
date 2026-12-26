// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the check mark and the dash that its Checkbox and its
// chips paint (checkbox.dart, _drawCheck and _drawDash; chip.dart, _paintCheck), as the area
// that their strokes cover with the defaults of the framework's Paint (Flutter 3.47.9,
// https://github.com/flutter/flutter: engine/src/flutter/lib/ui/painting.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).
//
// Short references: CB is checkbox.dart, C chip.dart, P flutter:
// engine/src/flutter/lib/ui/painting.dart.

#pragma once

#include <QtQml/qqmlregistration.h>
#include <QtCore/QList>
#include <QtCore/QObject>
#include <QtCore/QPointF>

#include <cmath>

namespace Material3 {

// The singleton CheckMarkOutline, and nothing an app uses: the outline of a check mark or a
// dash, as a function of the points of its strokes. CheckBoxIndicator.qml and ChipContent.qml
// fill it; C++ code calls the same function.
//
// The source strokes a path along the points (CB:779-784, 818-866; C:2119-2148). Here the
// area of that stroke is filled, because Qt's renderer for curves (Shape.CurveRenderer)
// smooths a stroke along its sides only: the vertices of a butt cap are moved across the
// stroke and not along it, so the cap is cut hard along the pixels (Qt 6.11.3). The end of a
// mark that draws itself then advances in rows of pixels, where the source's is smooth. The
// edges of a fill are smooth all round.
class CheckMarkOutline : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    // The outline of what a stroke of twice the half width along the points covers, with
    // Paint's defaults: butt caps, which end the stroke square at its end points, and miter
    // joins with the limit 4 (P:1490, 1525, 1535). The last point is the first.
    //
    // Two points are one line, the dash or the first stroke of the check: a rectangle. Three
    // are the two strokes of the check, which meet at a right angle whatever the size of
    // their square (CB:830-832, C:2134-2136: both run at 45 degrees), and only such a corner
    // is answered: both rectangles with the square of the join outside the corner, whose
    // miter of 1.41 is within the limit. While the second stroke is shorter than the half
    // width, its inner half lies within the first one, and its end leaves that at its end
    // point. A stroke without a length has no direction and covers nothing, so the second
    // adds nothing then, and there is no outline without the first.
    //
    // Two things are taken for granted of three points and not asked; the outline is wrong
    // without them:
    //  - the first stroke is at least halfWidth long. The inner corner of the outline lies
    //    that far back along it from the corner, and would lie before its start;
    //  - the corner turns the way the mark does: (b - a) x (c - b) < 0 in the coordinates of
    //    an item, y down, as a stroke down to the right and then one up to the right turn.
    //    The outer side of the corner is then the side across the first stroke that the
    //    outline begins on. A corner that turns the other way would get the square of its
    //    join on its inner side.
    Q_INVOKABLE static QList<QPointF> of(const QList<QPointF> &points, qreal halfWidth)
    {
        if (points.size() < 2)
            return {};
        const QPointF a = points.at(0);
        const QPointF b = points.at(1);
        const qreal firstLength = std::hypot(b.x() - a.x(), b.y() - a.y());
        if (firstLength == 0.0)
            return {};
        // across the first stroke, to the outer side of the corner
        const QPointF o(-(b.y() - a.y()) / firstLength * halfWidth,
                        (b.x() - a.x()) / firstLength * halfWidth);
        const QPointF c = points.size() > 2 ? points.at(2) : b;
        const qreal secondLength = std::hypot(c.x() - b.x(), c.y() - b.y());
        if (secondLength == 0.0)
            return { a + o, b + o, b - o, a - o, a + o };
        // across the second stroke, to the same side
        const QPointF p(-(c.y() - b.y()) / secondLength * halfWidth,
                        (c.x() - b.x()) / secondLength * halfWidth);
        if (secondLength >= halfWidth)
            return { a + o, b + o + p, c + p, c - p, b - o - p, a - o, a + o };
        return { a + o, b + o + p, c + p, c, b - o, a - o, a + o };
    }
};

} // namespace Material3
