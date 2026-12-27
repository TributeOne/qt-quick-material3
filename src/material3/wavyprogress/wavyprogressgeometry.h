// SPDX-License-Identifier: BSD-3-Clause
// Derived from Material's library for Jetpack Compose, Compose Material 3 1.5.0
// (https://developer.android.com/jetpack/androidx/releases/compose-material3): what its wavy
// progress indicators draw, from the drawing caches of
// commonMain/androidx/compose/material3/internal/LinearWavyProgressModifiers.kt and
// commonMain/androidx/compose/material3/internal/CircularWavyProgressModifiers.kt
// (Copyright 2025 The Android Open Source Project) and the path of a polygon in
// commonMain/androidx/compose/material3/internal/ShapeUtil.kt (Copyright 2024 The Android
// Open Source Project). Used under the Apache License, Version 2.0, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).
//
// Short references: LW is compose material3: internal/LinearWavyProgressModifiers.kt, CW
// compose material3: internal/CircularWavyProgressModifiers.kt, SU compose material3:
// internal/ShapeUtil.kt.

#pragma once

#include "polygon/morph.h"
#include "polygon/roundedpolygon.h"

#include <QtCore/QLineF>
#include <QtCore/QList>
#include <QtCore/QPointF>
#include <QtCore/QString>

namespace Material3 {

// The wavy progress indicators as geometry: the wave of the linear one and the star of the
// circular one, the piece of each that a progress shows, the track that is left and the stop
// indicator. Functions of their arguments alone, in the logical pixels of the indicator.
//
// The origin cuts a piece out of a path by lengths along it, with Android's PathMeasure, which
// measures a curve as the short lines it flattens it into. Here the length along a curve is
// the curve's own: of a quadratic curve in closed form, of a cubic one by a quadrature. By
// how much the two differ is not measured here; as an estimate it is of the order of the
// flattening's tolerance, half a device pixel.
namespace WavyProgress {

// A quadratic Bezier curve, a half wave of the linear indicator (LW:954)
struct Quad
{
    QPointF start;
    QPointF control;
    QPointF end;

    QPointF pointAt(double t) const;
    // the length of the curve from its start to t
    double lengthTo(double t) const;
    double length() const { return lengthTo(1.0); }
    // the t at which the curve is that long from its start; 0 below, 1 beyond its length
    double parameterAt(double length) const;
    // the curve between two of its parameters
    Quad piece(double t0, double t1) const;

    friend bool operator==(const Quad &a, const Quad &b)
    {
        return a.start == b.start && a.control == b.control && a.end == b.end;
    }
};

// What a linear indicator is drawn from
struct LinearInput
{
    double width = 0.0;
    double height = 0.0;
    // the length of a wave; only read while the amplitude is not 0
    double wavelength = 0.0;
    // pairs of the start and the end of a line, as shares of the width: one pair with a
    // value, two indeterminate (LW:478-484, 660-668)
    QList<double> fractions;
    // 0 a flat line, 1 the whole wave
    double amplitude = 0.0;
    // by how much of a wavelength the wave has moved, 0..1
    double waveOffset = 0.0;
    double gapSize = 0.0;
    double strokeWidth = 0.0;
    double trackStrokeWidth = 0.0;
};

struct LinearPaths
{
    // one path for each pair of fractions, empty where nothing is drawn; stroked with
    // round caps
    QList<QList<Quad>> progress;
    // the pieces of the track at half the height, each from its right end to its left one
    // as the origin draws them; stroked with round caps
    QList<QLineF> track;
    // by how much a line with round caps reaches beyond its path (LW:914-922), which the
    // stop indicator is given as its inset (LW:543)
    double strokeCapWidth = 0.0;
    // the length along the full wave for a unit of width (LW:971)
    double pathScale = 1.0;
};

// The most half waves a linear indicator is drawn with. A wavelength so short that the width
// and the two wavelengths beyond it (LW:951) would need more is drawn as a flat line: such a
// wave is no picture any more, and its curves would be made anew in every frame.
inline constexpr int maxLinearHalfWaves = 10000;

// LinearProgressDrawingCache.updatePaths (LW:841-1139)
LinearPaths linearPaths(const LinearInput &input);

// The dot at the end of the track of a linear indicator with a value: where its box begins
// and how wide it is, 0 when there is none; it is as high as wide, in the middle of the
// height (drawStopIndicator, LW:729-777)
struct StopIndicator
{
    double x = 0.0;
    double size = 0.0;
};

StopIndicator stopIndicator(double progressEnd, double width, double maxStopIndicatorSize,
                            double horizontalInsets, double trackStrokeWidth);

// The length along a cubic curve from its start to t, and the t at which it is that long
double cubicLengthTo(const CubicBezier &cubic, double t = 1.0);
double cubicParameterAt(const CubicBezier &cubic, double length);

// The number of waves round a circular indicator: its circumference in wavelengths, at least
// five (CW:1341-1342, 1409)
inline constexpr int minCircularVertexCount = 5;
int circularVertexCount(double width, double height, double strokeWidth, double wavelength);

// The two shapes of a circular indicator, each in the unit square: the circle of the track
// and the star of the wave (CW:1347-1355)
RoundedPolygon circularTrackPolygon(int vertexCount);
RoundedPolygon circularWavePolygon(int vertexCount);

// A closed path of cubic curves with the lengths along it. What pathFromCubics makes of the
// curves of a polygon or of a morph (SU:114-174), turned so that it begins at twelve
// o'clock of the pivot, and then scaled and put into the middle of the indicator as
// processPath does it (CW:1162-1167).
struct ClosedPath
{
    QList<CubicBezier> cubics;
    // the length up to the end of each curve
    QList<double> lengths;
    // the middle of the box around every point of the path, its control points too, as
    // Path.getBounds gives it
    QPointF boundsCenter;

    double length() const { return lengths.isEmpty() ? 0.0 : lengths.last(); }
    // PathMeasure.getSegment: the curves between two lengths along the path; none unless
    // start is below stop
    QList<CubicBezier> segment(double start, double stop) const;

    static ClosedPath fromCubics(const QList<CubicBezier> &cubics, QPointF rotationPivot,
                                 bool repeatPath, double scaleX, double scaleY,
                                 QPointF center);
};

// What a circular indicator is drawn from
struct CircularInput
{
    double width = 0.0;
    double height = 0.0;
    double wavelength = 0.0;
    double strokeWidth = 0.0;
    double trackStrokeWidth = 0.0;
    double gapSize = 0.0;
    // 0 the circle, 1 the whole star
    double amplitude = 0.0;
    // by how much of the circumference the wave has moved, 0..1
    double waveOffset = 0.0;
    // the end of the progress, 0..1, from twelve o'clock clockwise
    double endProgress = 0.0;
    // whether the wave may move: the path is then laid twice (CW:1118-1136)
    bool motion = false;

    friend bool operator==(const CircularInput &a, const CircularInput &b)
    {
        return a.width == b.width && a.height == b.height && a.wavelength == b.wavelength
                && a.strokeWidth == b.strokeWidth && a.trackStrokeWidth == b.trackStrokeWidth
                && a.gapSize == b.gapSize && a.amplitude == b.amplitude
                && a.waveOffset == b.waveOffset && a.endProgress == b.endProgress
                && a.motion == b.motion;
    }
};

// The circular indicator's shapes and paths, kept between two pictures as the origin keeps
// them: CircularShapes (CW:1269-1407) and CircularProgressDrawingCache (CW:897-1263).
class CircularWave
{
public:
    // requiresMorph: whether the amplitude is or was on its way between 0 and 1. From the
    // first time it is, the wave is drawn from the morph between the circle and the star, at
    // every amplitude (CW:1385-1404).
    void update(const CircularInput &input, bool requiresMorph);

    QList<CubicBezier> progress() const { return m_progress; }
    QList<CubicBezier> track() const { return m_track; }
    int vertexCount() const { return m_vertexCount; }
    bool hasMorph() const { return m_hasMorph; }
    // for an indicator that begins again as the origin's other kind, a new node without one
    void forgetMorph();
    const ClosedPath &fullProgress() const { return m_fullProgress; }
    const ClosedPath &fullTrack() const { return m_fullTrack; }
    // the length of the wave once round (CW:1131-1136)
    double progressLength() const { return m_progressLength; }

private:
    void updateShapes(const CircularInput &input, bool requiresMorph);
    bool updateFullPaths(const CircularInput &input);
    void updateDrawPaths(const CircularInput &input);

    int m_vertexCount = -1;
    RoundedPolygon m_trackPolygon;
    RoundedPolygon m_wavePolygon;
    Morph m_morph;
    bool m_hasMorph = false;
    bool m_morphIsCurrent = false;
    CircularInput m_fullInput;
    bool m_hasFullPaths = false;
    ClosedPath m_fullProgress;
    ClosedPath m_fullTrack;
    double m_progressLength = 0.0;
    double m_strokeCapWidth = 0.0;
    QList<CubicBezier> m_progress;
    QList<CubicBezier> m_track;
    // what the track was last cut at
    bool m_trackIsCut = false;
    double m_trackStart = 0.0;
    double m_trackStop = 0.0;
};

// The paths as the property path of a PathSvg takes them. Each list of curves is a subpath
// of its own; nothing for none.
QString svgPath(const QList<QList<Quad>> &paths);
QString svgPath(const QList<QLineF> &lines);
QString svgPath(const QList<CubicBezier> &cubics);

} // namespace WavyProgress

} // namespace Material3
