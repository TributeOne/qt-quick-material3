// SPDX-License-Identifier: BSD-3-Clause
#include "playpause.h"

#include "animatedicondata_p.h"
#include "animatediconframe.h"
#include "animatedicons.h"

#include <QtCore/QtMath>

#include <algorithm>
#include <array>
#include <cmath>

namespace Material3 {

namespace {

// A half of the sign: four corners. With round corners they are the centers of the corners'
// circles, and the form is what lies within the radius of the four-sided figure.
using Quad = std::array<QPointF, 4>;

double lerp(double a, double b, double t)
{
    return a + (b - a) * t;
}

double smoothStep(double t)
{
    return t * t * (3.0 - 2.0 * t);
}

QPointF rotated(const QPointF &p, double angle)
{
    const double c = std::cos(angle);
    const double s = std::sin(angle);
    return { p.x() * c - p.y() * s, p.x() * s + p.y() * c };
}

// The corners without those that lie within the others, in the order in which the angle grows
// (Andrew's monotone chain). Two are left of a bar, whose circles touch its whole width.
QList<QPointF> hull(QList<QPointF> points)
{
    std::sort(points.begin(), points.end(), [](const QPointF &a, const QPointF &b) {
        return a.x() < b.x() || (a.x() == b.x() && a.y() < b.y());
    });
    const auto chain = [&points](auto begin, auto end) {
        QList<QPointF> result;
        for (auto it = begin; it != end; ++it) {
            while (result.size() >= 2) {
                const QPointF u = result.last() - result.at(result.size() - 2);
                const QPointF v = *it - result.last();
                if (u.x() * v.y() - u.y() * v.x() > 1e-9)
                    break;
                result.removeLast();
            }
            if (result.isEmpty() || std::hypot(it->x() - result.last().x(),
                                               it->y() - result.last().y()) > 1e-6)
                result.append(*it);
        }
        return result;
    };
    QList<QPointF> lower = chain(points.cbegin(), points.cend());
    QList<QPointF> upper = chain(points.crbegin(), points.crend());
    if (!lower.isEmpty())
        lower.removeLast();
    if (!upper.isEmpty())
        upper.removeLast();
    return lower + upper;
}

QPainterPath rounded(const QList<QPointF> &points, double radius)
{
    const QList<QPointF> corners = hull(points);
    const qsizetype count = corners.size();
    const auto angleAfter = [&corners, count](qsizetype i) {
        const QPointF edge = corners.at((i + 1) % count) - corners.at(i);
        return std::atan2(edge.y(), edge.x());
    };
    QPainterPath path;
    for (qsizetype i = 0; i < count; ++i) {
        const double before = angleAfter((i + count - 1) % count);
        double turn = angleAfter(i) - before;
        if (turn < 0.0)
            turn += 2.0 * M_PI;
        // the outward normal of an edge is a quarter turn back; QPainterPath counts angles
        // the other way round
        const double from = before - M_PI / 2.0;
        const QRectF circle(corners.at(i) - QPointF(radius, radius),
                            QSizeF(2.0 * radius, 2.0 * radius));
        if (i == 0)
            path.arcMoveTo(circle, -from * 180.0 / M_PI);
        path.arcTo(circle, -from * 180.0 / M_PI, -turn * 180.0 / M_PI);
    }
    path.closeSubpath();
    return path;
}

QPainterPath sharp(const Quad &quad)
{
    QPainterPath path(quad[0]);
    for (const QPointF &point : { quad[1], quad[2], quad[3] })
        path.lineTo(point);
    path.closeSubpath();
    return path;
}

QList<QPointF> pointsOf(const Quad &quad)
{
    return { quad[0], quad[1], quad[2], quad[3] };
}

// The circles of the glyphs' corners, at the size 48 (960 units there): the triangle's have the
// radius 2, the bars', which are 8 wide, 4
constexpr double playRadius = 2.0;
constexpr double pauseRadius = 4.0;
constexpr double triangleLeft = 18.0;
constexpr double triangleTop = 13.65;
constexpr double triangleTip = 34.28;
constexpr double middle = 24.0;
constexpr double triangleBottom = 2.0 * middle - triangleTop;
constexpr double leftBar = 16.0;
constexpr double rightBar = 32.0;
constexpr double barTop = 14.0;
constexpr double barBottom = 34.0;

// The two halves; at the progress 0 they are one form, without the line between them
QList<QPainterPath> roundedHalves(const Quad &first, const Quad &second, double radius,
                                  bool together)
{
    if (together)
        return { rounded(pointsOf(first) + pointsOf(second), radius), QPainterPath() };
    return { rounded(pointsOf(first), radius), rounded(pointsOf(second), radius) };
}

Quad lerp(const Quad &a, const Quad &b, double tx, double ty)
{
    Quad result;
    for (size_t i = 0; i < result.size(); ++i)
        result[i] = { lerp(a[i].x(), b[i].x(), tx), lerp(a[i].y(), b[i].y(), ty) };
    return result;
}

// A half of the source's sign, the path of this index in its data
Quad sourceQuad(int path, double progress)
{
    const AnimatedIconData &data = animatedIconData()[AnimatedIcons::PlayPause];
    const QList<CubicBezier> curves
            = AnimatedIconMotion::contours(data.paths[path], progress).first();
    Quad quad;
    for (size_t i = 0; i < quad.size(); ++i)
        quad[i] = { curves.at(qsizetype(i)).anchor0X, curves.at(qsizetype(i)).anchor0Y };
    return quad;
}

} // namespace

namespace PlayPause {

QList<QPainterPath> roundedTurn(double progress)
{
    // The source's corners, each moved to where the round form has its circle. The distance is
    // known at both ends and turns with the half, by a quarter turn in all. The corners of a
    // bar's end come together as it gets its width, not before: until a quarter of the way
    // the ends of the halves are narrower than that.
    static constexpr std::array<Quad, 2> play {
        Quad { QPointF(triangleLeft, triangleTop), QPointF(triangleLeft, middle),
               QPointF(triangleTip, middle), QPointF(triangleTip, middle) },
        Quad { QPointF(triangleTip, middle), QPointF(triangleLeft, middle),
               QPointF(triangleLeft, triangleBottom), QPointF(triangleTip, middle) },
    };
    static constexpr std::array<Quad, 2> pause {
        Quad { QPointF(rightBar, barTop), QPointF(rightBar, barTop),
               QPointF(rightBar, barBottom), QPointF(rightBar, barBottom) },
        Quad { QPointF(leftBar, barBottom), QPointF(leftBar, barTop),
               QPointF(leftBar, barTop), QPointF(leftBar, barBottom) },
    };
    // the edge along which the halves lie together, from the triangle's left side to its tip
    static constexpr std::array<std::array<size_t, 2>, 2> seam { { { 1, 2 }, { 1, 0 } } };

    const double t = smoothStep(std::max(0.0, (progress - 0.25) / 0.75));
    std::array<Quad, 2> halves;
    for (size_t half = 0; half < halves.size(); ++half) {
        const Quad now = sourceQuad(int(half), progress);
        const Quad atPlay = sourceQuad(int(half), 0.0);
        const Quad atPause = sourceQuad(int(half), 1.0);
        const QPointF along = now[seam[half][1]] - now[seam[half][0]];
        const double angle = std::atan2(along.y(), along.x());
        for (size_t i = 0; i < now.size(); ++i) {
            const QPointF first = play[half][i] - atPlay[i];
            const QPointF last = rotated(pause[half][i] - atPause[i], -M_PI / 2.0);
            halves[half][i] = now[i] + rotated(first + (last - first) * t, angle);
        }
    }
    return roundedHalves(halves[0], halves[1], lerp(playRadius, pauseRadius, t),
                         progress <= 0.0);
}

QList<QPainterPath> morph(double progress)
{
    // the source's ends, the triangle divided at 27
    const Quad play = sourceQuad(0, 0.0);
    const double left = play[0].x();
    const double top = play[0].y();
    const double tip = play[2].x();
    constexpr double line = 27.0;
    const double edge = middle - (middle - top) * (tip - line) / (tip - left);
    const auto mirrored = [](double y) { return 2.0 * middle - y; };
    if (progress <= 0.0) {
        return { sharp({ QPointF(left, top), QPointF(tip, middle), QPointF(tip, middle),
                         QPointF(left, mirrored(top)) }),
                 QPainterPath() };
    }
    const Quad first = lerp({ QPointF(left, top), QPointF(line, edge),
                              QPointF(line, mirrored(edge)), QPointF(left, mirrored(top)) },
                            { QPointF(12, 10), QPointF(20, 10), QPointF(20, 38), QPointF(12, 38) },
                            progress, progress);
    const Quad second = lerp({ QPointF(line, edge), QPointF(tip, middle), QPointF(tip, middle),
                               QPointF(line, mirrored(edge)) },
                             { QPointF(28, 10), QPointF(36, 10), QPointF(36, 38), QPointF(28, 38) },
                             progress, progress);
    return { sharp(first), sharp(second) };
}

QList<QPainterPath> roundedMorph(double progress)
{
    constexpr double line = 26.0;
    constexpr double edge = middle
            - (middle - triangleTop) * (triangleTip - line) / (triangleTip - triangleLeft);
    constexpr double edgeBelow = 2.0 * middle - edge;
    const Quad first = lerp({ QPointF(triangleLeft, triangleTop), QPointF(line, edge),
                              QPointF(line, edgeBelow), QPointF(triangleLeft, triangleBottom) },
                            { QPointF(leftBar, barTop), QPointF(leftBar, barTop),
                              QPointF(leftBar, barBottom), QPointF(leftBar, barBottom) },
                            progress, progress);
    // the right half grows in height a little later, or it would stand out over the left one
    // where they still lie together
    const double height = 0.6 * smoothStep(progress) + 0.4 * progress * progress;
    const Quad second = lerp({ QPointF(line, edge), QPointF(triangleTip, middle),
                               QPointF(triangleTip, middle), QPointF(line, edgeBelow) },
                             { QPointF(rightBar, barTop), QPointF(rightBar, barTop),
                               QPointF(rightBar, barBottom), QPointF(rightBar, barBottom) },
                             progress, height);
    return roundedHalves(first, second, lerp(playRadius, pauseRadius, progress), progress <= 0.0);
}

QString svgPath(const QPainterPath &form, double inSide)
{
    if (!(inSide > 0.0) || form.isEmpty())
        return {};
    const double scale = inSide / side;
    QString result;
    for (int i = 0; i < form.elementCount(); ++i) {
        const QPainterPath::Element element = form.elementAt(i);
        if (element.type == QPainterPath::MoveToElement)
            result += QLatin1String(result.isEmpty() ? "M" : " M");
        else if (element.type == QPainterPath::LineToElement)
            result += QLatin1String(" L");
        else if (element.type == QPainterPath::CurveToElement)
            result += QLatin1String(" C");
        result += QLatin1Char(' ') + QString::number(element.x * scale, 'f', 6);
        result += QLatin1Char(' ') + QString::number(element.y * scale, 'f', 6);
    }
    return result + QLatin1String(" Z");
}

} // namespace PlayPause

} // namespace Material3
