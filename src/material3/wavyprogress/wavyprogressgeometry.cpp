// SPDX-License-Identifier: BSD-3-Clause
// Derived from Material's library for Jetpack Compose, Compose Material 3 1.5.0, see
// wavyprogressgeometry.h.
// Copyright 2025 The Android Open Source Project. Copyright 2024 The Android Open Source
// Project. Used under the Apache License, Version 2.0, see THIRD_PARTY_NOTICES.md. The Qt
// integration and all changes are part of this project (BSD-3-Clause, see LICENSE).
//
// Short references: as in wavyprogressgeometry.h.

#include "wavyprogressgeometry.h"

#include <QtCore/QHash>
#include <QtCore/qmath.h>

#include <algorithm>
#include <cmath>
#include <utility>

namespace Material3 {

namespace WavyProgress {

namespace {

const double pi = 3.14159265358979323846;

// The square of the speed of a quadratic curve is a t^2 + b t + c
struct QuadSpeed
{
    double a;
    double b;
    double c;

    explicit QuadSpeed(const Quad &quad)
    {
        const QPointF second = quad.start - 2 * quad.control + quad.end;
        const QPointF first = quad.control - quad.start;
        a = 4 * QPointF::dotProduct(second, second);
        b = 8 * QPointF::dotProduct(second, first);
        c = 4 * QPointF::dotProduct(first, first);
    }

    double at(double t) const { return std::sqrt(std::max(0.0, (a * t + b) * t + c)); }

    // an antiderivative of the speed
    double integral(double t) const
    {
        // a straight line whose control point is its middle: an even speed
        if (a <= 1e-12 * (c + 1e-300))
            return std::sqrt(c) * t;
        const double speed = at(t);
        const double linear = (2 * a * t + b) / (4 * a) * speed;
        const double discriminant = 4 * a * c - b * b;
        // the three points in one line: the speed is a |t - t0|, without the logarithm
        if (discriminant <= 1e-12 * a * c)
            return linear;
        const double root = std::sqrt(a);
        return linear + discriminant / (8 * a * root) * std::log(2 * a * t + b + 2 * root * speed);
    }
};

QPointF cubicDerivative(const CubicBezier &cubic, double t)
{
    const double u = 1 - t;
    const double x = 3 * (u * u * (cubic.control0X - cubic.anchor0X)
                          + 2 * u * t * (cubic.control1X - cubic.control0X)
                          + t * t * (cubic.anchor1X - cubic.control1X));
    const double y = 3 * (u * u * (cubic.control0Y - cubic.anchor0Y)
                          + 2 * u * t * (cubic.control1Y - cubic.control0Y)
                          + t * t * (cubic.anchor1Y - cubic.control1Y));
    return { x, y };
}

double cubicSpeed(const CubicBezier &cubic, double t)
{
    const QPointF derivative = cubicDerivative(cubic, t);
    return std::hypot(derivative.x(), derivative.y());
}

// The origin's fastCoerceIn: the lower bound first, also where the two are the wrong way
// round
double coerceIn(double value, double minimum, double maximum)
{
    return value < minimum ? minimum : value > maximum ? maximum : value;
}

// The t of a curve at a length along it: Newton's steps, kept between two bounds and halved
// where a step would leave them
template<typename Length, typename Speed>
double parameterAtLength(double length, double total, Length lengthTo, Speed speedAt)
{
    if (!(length > 0.0))
        return 0.0;
    if (!(length < total))
        return 1.0;
    double low = 0.0;
    double high = 1.0;
    double t = length / total;
    for (int i = 0; i < 60; ++i) {
        const double difference = lengthTo(t) - length;
        if (std::abs(difference) <= 1e-12 * total)
            break;
        if (difference > 0)
            high = t;
        else
            low = t;
        const double speed = speedAt(t);
        double next = speed > 0 ? t - difference / speed : -1.0;
        if (!(next > low && next < high))
            next = (low + high) / 2;
        if (next == t)
            break;
        t = next;
    }
    return t;
}

// the piece of a cubic curve between two of its parameters
CubicBezier cubicPiece(const CubicBezier &cubic, double t0, double t1)
{
    CubicBezier piece = cubic;
    if (t1 < 1.0)
        piece = piece.split(t1).first;
    if (t0 > 0.0)
        piece = piece.split(t1 > 0.0 ? t0 / t1 : 0.0).second;
    return piece;
}

// A number with up to four decimals, without zeros at its end
void appendNumber(QString &path, double value)
{
    qint64 number = std::llround(value * 10000);
    if (number < 0) {
        path += QLatin1Char('-');
        number = -number;
    }
    path += QString::number(number / 10000);
    int decimals = int(number % 10000);
    if (decimals == 0)
        return;
    path += QLatin1Char('.');
    int divisor = 1000;
    while (decimals > 0) {
        path += QLatin1Char(char('0' + decimals / divisor));
        decimals %= divisor;
        divisor /= 10;
    }
}

void appendPoint(QString &path, QPointF point)
{
    appendNumber(path, point.x());
    path += QLatin1Char(' ');
    appendNumber(path, point.y());
}

} // namespace

QPointF Quad::pointAt(double t) const
{
    const double u = 1 - t;
    return u * u * start + 2 * u * t * control + t * t * end;
}

double Quad::lengthTo(double t) const
{
    const QuadSpeed speed(*this);
    return speed.integral(t) - speed.integral(0.0);
}

double Quad::parameterAt(double length) const
{
    const QuadSpeed speed(*this);
    const double from = speed.integral(0.0);
    return parameterAtLength(
            length, speed.integral(1.0) - from,
            [&speed, from](double t) { return speed.integral(t) - from; },
            [&speed](double t) { return speed.at(t); });
}

Quad Quad::piece(double t0, double t1) const
{
    if (t0 == 0.0 && t1 == 1.0)
        return *this;
    const QPointF from = pointAt(t0);
    // half of the derivative at t0, over the piece's share of the curve
    const QPointF derivative = (1 - t0) * (control - start) + t0 * (end - control);
    return { from, from + derivative * (t1 - t0), pointAt(t1) };
}

LinearPaths linearPaths(const LinearInput &input)
{
    LinearPaths paths;
    const double width = input.width;
    const double height = input.height;
    if (!(width > 0.0) || !(height > 0.0))
        return paths;
    const double wavelength = input.wavelength;
    const double half = wavelength / 2;
    // The half waves over the width and two wavelengths more (LW:951-959), which the origin
    // counts one by one. A wave without a length has none to lay (the origin's loop would
    // not end), and one that needs more than maxLinearHalfWaves is not laid: a flat line.
    const double halfWaves = wavelength > 0.0 ? std::floor((width + wavelength * 2) / half) : 0.0;
    const bool wavy = halfWaves >= 1.0 && halfWaves <= maxLinearHalfWaves;
    const double amplitude = wavy ? input.amplitude : 0.0;
    const double halfHeight = height / 2;

    // LW:914-922; both strokes have round caps
    const double cap = height > width
            ? 0.0
            : std::max(input.strokeWidth / 2, input.trackStrokeWidth / 2);
    paths.strokeCapWidth = cap;

    // The full path (LW:925-962): a line, or half waves of the whole amplitude, the first
    // one downwards, over the width and two wavelengths more. All have one length.
    const double controlY = height - input.strokeWidth;
    int count = 1;
    double curveLength = width;
    if (amplitude != 0.0) {
        count = int(halfWaves);
        curveLength = (Quad { { 0.0, 0.0 }, { half / 2, controlY }, { half, 0.0 } }).length();
    }
    const auto curve = [&](int index) {
        if (amplitude == 0.0)
            return Quad { { 0.0, halfHeight }, { width / 2, halfHeight }, { width, halfHeight } };
        const double x = index * half;
        return Quad { { x, halfHeight },
                      { x + half / 2, halfHeight + (index % 2 == 0 ? controlY : -controlY) },
                      { x + half, halfHeight } };
    };
    const double fullLength = count * curveLength;
    // The length along the path for a unit of its width (LW:970-971). The origin adds
    // 0.00000001 to the width, in floats, which changes no width but one of 0.
    paths.pathScale = fullLength / (amplitude == 0.0 ? width : count * half);

    // PathMeasure.getSegment (LW:1081-1085): nothing unless start is below stop
    const auto segment = [&](double start, double stop) {
        QList<Quad> result;
        start = std::max(start, 0.0);
        stop = std::min(stop, fullLength);
        if (!(start < stop))
            return result;
        const int first = std::min(count - 1, int(start / curveLength));
        for (int index = first; index < count; ++index) {
            const double from = index * curveLength;
            const double to = from + curveLength;
            if (from >= stop)
                break;
            if (to <= start)
                continue;
            const Quad quad = curve(index);
            const double t0 = start <= from ? 0.0 : quad.parameterAt(start - from);
            const double t1 = stop >= to ? 1.0 : quad.parameterAt(stop - from);
            if (t1 > t0)
                result.append(quad.piece(t0, t1));
        }
        return result;
    };

    // LW:1023-1139
    double adjustedTrackGapSize = input.gapSize;
    bool activeIndicatorVisible = false;
    double nextEndTrackOffset = width - cap;
    double pen = nextEndTrackOffset;
    const auto lineTo = [&](double x) {
        // a line of no length adds nothing to the line before it
        if (x != pen)
            paths.track.append(QLineF(pen, halfHeight, x, halfHeight));
        pen = x;
    };
    const qsizetype lines = input.fractions.size() / 2;
    paths.progress.reserve(lines);
    for (qsizetype i = 0; i < lines; ++i) {
        const double startFraction = input.fractions.at(i * 2);
        const double endFraction = input.fractions.at(i * 2 + 1);
        const double barTail = startFraction * width;
        const double barHead = endFraction * width;

        if (i == 0) {
            // the gap and the insets grow with a line that just enters the track
            adjustedTrackGapSize = barHead < cap ? 0.0 : std::min(barHead - cap, input.gapSize);
            activeIndicatorVisible = barHead >= cap;
        }
        // room for the caps
        const double adjustedBarHead = coerceIn(barHead, cap, width - cap);
        const double adjustedBarTail = coerceIn(barTail, cap, width - cap);

        QList<Quad> line;
        if (std::abs(endFraction - startFraction) > 0.0) {
            const double waveShift = amplitude != 0.0 ? input.waveOffset * wavelength : 0.0;
            line = segment((adjustedBarTail + waveShift) * paths.pathScale,
                           (adjustedBarHead + waveShift) * paths.pathScale);
            // moved back by the shift, and flattened to the amplitude around the middle of
            // the height (LW:1088-1100)
            const double dx = waveShift > 0.0 ? -waveShift : 0.0;
            const auto shown = [&](QPointF point) {
                return QPointF(point.x() + dx,
                               (1 - amplitude) * halfHeight + amplitude * point.y());
            };
            for (Quad &quad : line)
                quad = { shown(quad.start), shown(quad.control), shown(quad.end) };
        }
        paths.progress.append(line);

        // the track is drawn from the right to the left, in what the lines leave
        const double adaptiveTrackSpacing = activeIndicatorVisible
                ? adjustedTrackGapSize + cap * 2
                : adjustedTrackGapSize;
        if (nextEndTrackOffset > adjustedBarHead + adaptiveTrackSpacing)
            lineTo(std::max(cap, adjustedBarHead + adaptiveTrackSpacing));
        if (barHead > barTail) {
            nextEndTrackOffset = std::max(cap, adjustedBarTail - adaptiveTrackSpacing);
            pen = nextEndTrackOffset;
        }
    }
    // what is left of the track before the lines
    if (nextEndTrackOffset > cap)
        lineTo(cap);
    return paths;
}

StopIndicator stopIndicator(double progressEnd, double width, double maxStopIndicatorSize,
                            double horizontalInsets, double trackStrokeWidth)
{
    StopIndicator stop;
    // LW:737-752
    stop.size = std::min(trackStrokeWidth, maxStopIndicatorSize);
    const double offset = stop.size == trackStrokeWidth ? 0.0 : trackStrokeWidth / 4;
    stop.x = width - stop.size - offset;
    const double progressX = width * progressEnd + horizontalInsets;
    if (stop.x <= progressX) {
        stop.size = std::max(0.0, stop.size - (progressX - stop.x));
        stop.x = progressX;
    }
    return stop;
}

double cubicLengthTo(const CubicBezier &cubic, double t)
{
    if (!(t > 0.0))
        return 0.0;
    t = std::min(t, 1.0);
    // Gauss and Legendre's rule with eight points, in four parts
    static const double nodes[4] = { 0.1834346424956498, 0.5255324099163290,
                                     0.7966664774136267, 0.9602898564975363 };
    static const double weights[4] = { 0.3626837833783620, 0.3137066458778873,
                                       0.2223810344533745, 0.1012285362903763 };
    const int parts = 4;
    const double half = t / parts / 2;
    double sum = 0.0;
    for (int part = 0; part < parts; ++part) {
        const double middle = (2 * part + 1) * half;
        for (int i = 0; i < 4; ++i) {
            sum += weights[i] * (cubicSpeed(cubic, middle - nodes[i] * half)
                                 + cubicSpeed(cubic, middle + nodes[i] * half));
        }
    }
    return sum * half;
}

double cubicParameterAt(const CubicBezier &cubic, double length)
{
    return parameterAtLength(
            length, cubicLengthTo(cubic),
            [&cubic](double t) { return cubicLengthTo(cubic, t); },
            [&cubic](double t) { return cubicSpeed(cubic, t); });
}

int circularVertexCount(double width, double height, double strokeWidth, double wavelength)
{
    if (!(wavelength > 0.0))
        return minCircularVertexCount;
    // CW:1341-1342
    const double radius = std::min(width, height) / 2 - strokeWidth / 2;
    const double count = std::floor(2 * pi * radius / wavelength + 0.5);
    if (!(count > minCircularVertexCount))
        return minCircularVertexCount;
    // more waves than there could be pixels round a circle are no picture any more
    return int(std::min(count, 10000.0));
}

namespace {

// The shapes of a number of waves, made once for all the indicators that have that number:
// they are the same for each, and making them costs more than all the rest of an indicator.
// The morph is made when the first of them needs it. Kept in a static table without a lock:
// an indicator makes its paths in the thread of its QML engine, the GUI thread, and this is
// used from no other.
struct CircularShapeSet
{
    RoundedPolygon track;
    RoundedPolygon wave;
    Morph morph;
    bool hasMorph = false;
};

CircularShapeSet &circularShapeSet(int vertexCount)
{
    static QHash<int, CircularShapeSet> sets;
    auto found = sets.find(vertexCount);
    if (found == sets.end()) {
        // an app has a few sizes of indicators; one that goes through many keeps the last
        if (sets.size() >= 16)
            sets.clear();
        CircularShapeSet set;
        set.track = RoundedPolygon::circle(vertexCount).normalized(); // CW:1347
        // CW:1348-1355
        set.wave = RoundedPolygon::star(vertexCount, 1.0, 0.75, CornerRounding { 0.35, 0.4 },
                                        CornerRounding { 0.5, 0.0 })
                           .normalized();
        found = sets.insert(vertexCount, set);
    }
    return *found;
}

} // namespace

RoundedPolygon circularTrackPolygon(int vertexCount)
{
    return circularShapeSet(vertexCount).track;
}

RoundedPolygon circularWavePolygon(int vertexCount)
{
    return circularShapeSet(vertexCount).wave;
}

QList<CubicBezier> ClosedPath::segment(double start, double stop) const
{
    QList<CubicBezier> result;
    start = std::max(start, 0.0);
    stop = std::min(stop, length());
    if (!(start < stop))
        return result;
    // the first curve that ends beyond the start
    qsizetype index = std::upper_bound(lengths.cbegin(), lengths.cend(), start) - lengths.cbegin();
    for (; index < cubics.size(); ++index) {
        const double from = index > 0 ? lengths.at(index - 1) : 0.0;
        const double to = lengths.at(index);
        if (from >= stop)
            break;
        if (!(to > from)) // a curve of no length is no part of what is measured
            continue;
        const CubicBezier &cubic = cubics.at(index);
        const double t0 = start <= from ? 0.0 : cubicParameterAt(cubic, start - from);
        const double t1 = stop >= to ? 1.0 : cubicParameterAt(cubic, stop - from);
        if (t1 > t0)
            result.append(cubicPiece(cubic, t0, t1));
    }
    return result;
}

ClosedPath ClosedPath::fromCubics(const QList<CubicBezier> &cubics, QPointF rotationPivot,
                                  bool repeatPath, double scaleX, double scaleY, QPointF center)
{
    ClosedPath path;
    if (cubics.isEmpty())
        return path;

    // By how much the path is turned, around the origin, so that its first point lies at 270
    // degrees of the pivot (SU:163-173). Positive is clockwise, as the y axis points down.
    const CubicBezier &first = cubics.first();
    const double angleToFirstCubic =
            std::atan2(first.anchor0Y - rotationPivot.y(), first.anchor0X - rotationPivot.x());
    const double turn = -angleToFirstCubic + 270.0 * pi / 180.0;
    const double sine = std::sin(turn);
    const double cosine = std::cos(turn);
    // then scaled (CW:1113-1114, 1163)
    const auto placed = [=](double x, double y) {
        return QPointF((cosine * x - sine * y) * scaleX, (sine * x + cosine * y) * scaleY);
    };

    path.cubics.reserve(cubics.size() * (repeatPath ? 2 : 1) + 1);
    for (const CubicBezier &cubic : cubics)
        path.cubics.append(cubic.transformed(placed));
    if (repeatPath) {
        // once more, after a line to its beginning where it does not end there (SU:143-159)
        const qsizetype count = path.cubics.size();
        const QPointF end = path.cubics.last().anchor1();
        const QPointF begin = path.cubics.first().anchor0();
        if (end != begin)
            path.cubics.append(CubicBezier::straightLine(end, begin));
        for (qsizetype i = 0; i < count; ++i)
            path.cubics.append(path.cubics.at(i));
    }

    // The box around all its points, the control points too, as Path.getBounds measures it;
    // its middle goes into the middle of the indicator (CW:1164-1166)
    double left = path.cubics.first().anchor0X;
    double right = left;
    double top = path.cubics.first().anchor0Y;
    double bottom = top;
    const auto include = [&](double x, double y) {
        left = std::min(left, x);
        right = std::max(right, x);
        top = std::min(top, y);
        bottom = std::max(bottom, y);
    };
    for (const CubicBezier &cubic : std::as_const(path.cubics)) {
        include(cubic.control0X, cubic.control0Y);
        include(cubic.control1X, cubic.control1Y);
        include(cubic.anchor1X, cubic.anchor1Y);
    }
    const double dx = center.x() - (left + right) / 2;
    const double dy = center.y() - (top + bottom) / 2;
    path.boundsCenter = center;

    path.lengths.reserve(path.cubics.size());
    double length = 0.0;
    for (CubicBezier &cubic : path.cubics) {
        cubic.anchor0X += dx;
        cubic.anchor0Y += dy;
        cubic.control0X += dx;
        cubic.control0Y += dy;
        cubic.control1X += dx;
        cubic.control1Y += dy;
        cubic.anchor1X += dx;
        cubic.anchor1Y += dy;
        length += cubicLengthTo(cubic);
        path.lengths.append(length);
    }
    return path;
}

void CircularWave::update(const CircularInput &input, bool requiresMorph)
{
    // nothing without a size; the origin refuses a wavelength of 0 (CW:1329)
    if (!(input.width > 0.0) || !(input.height > 0.0) || !(input.wavelength > 0.0)) {
        m_progress.clear();
        m_track.clear();
        m_fullProgress = {};
        m_fullTrack = {};
        m_progressLength = 0.0;
        m_hasFullPaths = false;
        m_trackIsCut = false;
        return;
    }
    updateShapes(input, requiresMorph);
    updateFullPaths(input);
    updateDrawPaths(input);
}

void CircularWave::forgetMorph()
{
    if (!m_hasMorph)
        return;
    m_hasMorph = false;
    m_morphIsCurrent = false;
    m_morph = {};
    m_hasFullPaths = false;
}

// CircularShapes.update (CW:1323-1364). The origin keeps a morph it once made when the
// number of waves changes while none is asked for, and then draws the old number; here the
// morph is always of the shapes that are there.
void CircularWave::updateShapes(const CircularInput &input, bool requiresMorph)
{
    const int count = circularVertexCount(input.width, input.height, input.strokeWidth,
                                          input.wavelength);
    if (count != m_vertexCount) {
        // the circle has as many vertices as the star, for a smoother morph (CW:1345-1346)
        m_trackPolygon = circularTrackPolygon(count);
        m_wavePolygon = circularWavePolygon(count);
        m_vertexCount = count;
        m_morphIsCurrent = false;
        m_hasFullPaths = false;
    }
    if (requiresMorph)
        m_hasMorph = true;
    if (m_hasMorph && !m_morphIsCurrent) {
        CircularShapeSet &set = circularShapeSet(count);
        if (!set.hasMorph) {
            set.morph = Morph(set.track, set.wave);
            set.hasMorph = true;
        }
        m_morph = set.morph;
        m_morphIsCurrent = true;
        m_hasFullPaths = false;
    }
}

// CircularProgressDrawingCache.updateFullPaths (CW:1060-1159)
bool CircularWave::updateFullPaths(const CircularInput &input)
{
    if (m_hasFullPaths && m_fullInput.width == input.width && m_fullInput.height == input.height
        && m_fullInput.amplitude == input.amplitude && m_fullInput.wavelength == input.wavelength
        && m_fullInput.strokeWidth == input.strokeWidth
        && m_fullInput.trackStrokeWidth == input.trackStrokeWidth
        && m_fullInput.gapSize == input.gapSize && m_fullInput.motion == input.motion) {
        return false;
    }
    // both strokes have round caps (CW:1103-1111)
    m_strokeCapWidth = input.height > input.width
            ? 0.0
            : std::max(input.strokeWidth / 2, input.trackStrokeWidth / 2);
    const double scaleX = input.width - input.strokeWidth;
    const double scaleY = input.height - input.strokeWidth;
    const QPointF center(input.width / 2, input.height / 2);

    // CircularShapes.getProgressPath (CW:1378-1406): the morph once there is one, with the
    // middle of the unit square as its pivot; else the star at the whole amplitude and the
    // circle at every other, each around its own middle (SU:53-69)
    if (m_hasMorph) {
        m_fullProgress = ClosedPath::fromCubics(m_morph.toCubics(input.amplitude), { 0.5, 0.5 },
                                                input.motion, scaleX, scaleY, center);
    } else {
        const RoundedPolygon &polygon = input.amplitude == 1.0 ? m_wavePolygon : m_trackPolygon;
        m_fullProgress = ClosedPath::fromCubics(polygon.cubics(), polygon.center(), input.motion,
                                                scaleX, scaleY, center);
    }
    // a path that is laid twice is once round at half its length (CW:1131-1136)
    m_progressLength = input.motion ? m_fullProgress.length() / 2 : m_fullProgress.length();
    m_fullTrack = ClosedPath::fromCubics(m_trackPolygon.cubics(), m_trackPolygon.center(), false,
                                         scaleX, scaleY, center);
    m_fullInput = input;
    m_hasFullPaths = true;
    m_trackIsCut = false;
    return true;
}

// CircularProgressDrawingCache.updateDrawPaths (CW:1182-1262)
void CircularWave::updateDrawPaths(const CircularInput &input)
{
    const double pStart = 0.0;
    const double pStop = input.endProgress * m_progressLength;

    const double trackGapSize = std::min(pStop, input.gapSize);
    const double horizontalInsets = std::min(pStop, m_strokeCapWidth);
    const double trackSpacing = horizontalInsets * 2 + trackGapSize;

    if (input.motion) {
        // the piece further along the path, turned back by the same share of a turn around
        // the middle of the path's box
        const double offset = std::clamp(input.waveOffset, 0.0, 1.0);
        const double shift = offset * m_progressLength;
        m_progress = m_fullProgress.segment(pStart + shift, pStop + shift);
        const double offsetAngle = std::fmod(offset * 360.0, 360.0);
        if (offsetAngle != 0.0) {
            const QPointF pivot = m_fullProgress.boundsCenter;
            const double turn = -offsetAngle * pi / 180.0;
            const double sine = std::sin(turn);
            const double cosine = std::cos(turn);
            const auto turned = [=](double x, double y) {
                const double dx = x - pivot.x();
                const double dy = y - pivot.y();
                return QPointF(pivot.x() + cosine * dx - sine * dy,
                               pivot.y() + sine * dx + cosine * dy);
            };
            for (CubicBezier &cubic : m_progress)
                cubic = cubic.transformed(turned);
        }
    } else {
        m_progress = m_fullProgress.segment(pStart, pStop);
    }

    // The track does not depend on where the wave is: it is cut anew only when its ends or
    // its path have changed, not in every frame of a wave that moves
    const double trackLength = m_fullTrack.length();
    const double trackStart = input.endProgress * trackLength + trackSpacing;
    const double trackStop = trackLength - trackSpacing;
    if (m_trackIsCut && m_trackStart == trackStart && m_trackStop == trackStop)
        return;
    m_trackStart = trackStart;
    m_trackStop = trackStop;
    m_trackIsCut = true;
    if (trackLength > 0.0)
        m_track = m_fullTrack.segment(trackStart, trackStop);
    else
        m_track.clear();
}

QString svgPath(const QList<QList<Quad>> &paths)
{
    QString path;
    for (const QList<Quad> &quads : paths) {
        if (quads.isEmpty())
            continue;
        path.reserve(path.size() + quads.size() * 32 + 16);
        path += QLatin1Char('M');
        appendPoint(path, quads.first().start);
        for (const Quad &quad : quads) {
            path += QLatin1Char('Q');
            appendPoint(path, quad.control);
            path += QLatin1Char(' ');
            appendPoint(path, quad.end);
        }
    }
    return path;
}

QString svgPath(const QList<QLineF> &lines)
{
    QString path;
    for (const QLineF &line : lines) {
        path += QLatin1Char('M');
        appendPoint(path, line.p1());
        path += QLatin1Char('L');
        appendPoint(path, line.p2());
    }
    return path;
}

QString svgPath(const QList<CubicBezier> &cubics)
{
    QString path;
    if (cubics.isEmpty())
        return path;
    path.reserve(cubics.size() * 48 + 16);
    path += QLatin1Char('M');
    appendPoint(path, cubics.first().anchor0());
    for (const CubicBezier &cubic : cubics) {
        path += QLatin1Char('C');
        appendPoint(path, cubic.control0());
        path += QLatin1Char(' ');
        appendPoint(path, cubic.control1());
        path += QLatin1Char(' ');
        appendPoint(path, cubic.anchor1());
    }
    return path;
}

} // namespace WavyProgress

} // namespace Material3
