// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages) and the Flutter framework 3.47.9
// (https://github.com/flutter/flutter), see progressmotion.h.
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the
// BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are
// part of this project (BSD-3-Clause, see LICENSE).

#include "progressmotion.h"

#include <QtCore/qmath.h>

#include <algorithm>
#include <cmath>

namespace Material3 {

namespace ProgressMotion {

// A controller that repeats has the value (time / period) % 1.0 (flutter:
// animation/animation_controller.dart:1032-1033).
static double repeating(double milliseconds, int cycle)
{
    if (!(milliseconds > 0.0)) // also not a number
        return 0.0;
    return std::fmod(milliseconds / cycle, 1.0);
}

double interval(double t, double begin, double end, const Cubic &curve)
{
    // Curve.transform gives the two ends back as they are (flutter:
    // animation/curves.dart:92-96), and so does Cubic::transform for what
    // Interval.transformInternal clamps to them (flutter: animation/curves.dart:182-186).
    if (t == 0.0 || t == 1.0)
        return t;
    return curve.transform(std::clamp((t - begin) / (end - begin), 0.0, 1.0));
}

double sawTooth(double t, int count)
{
    if (t == 0.0 || t == 1.0)
        return t;
    t *= count;
    return t - std::trunc(t);
}

LinearSpans linearDeterminate(double position)
{
    // clampDouble(value, 0.0, 1.0) (progress_indicator.dart:265)
    const double value = std::isnan(position) ? 0.0 : std::clamp(position, 0.0, 1.0);
    LinearSpans spans;
    // Without a track gap the track begins at 0 (progress_indicator.dart:269-276).
    spans.trackBeforeLine1 = { 0.0, 1.0 };
    // progress_indicator.dart:284-286
    if (value > 0.0)
        spans.line1 = { 0.0, value };
    return spans;
}

LinearSpans linearIndeterminate(double milliseconds)
{
    const double t = repeating(milliseconds, linearCycle);
    const double cycle = linearCycle;
    // progress_indicator.dart:191-210, 294-297
    const double line1Head = interval(t, 0.0, 750.0 / cycle, line1HeadCurve);
    const double line1Tail = interval(t, 333.0 / cycle, (333.0 + 750.0) / cycle, line1TailCurve);
    const double line2Head =
            interval(t, 1000.0 / cycle, (1000.0 + 567.0) / cycle, line2HeadCurve);
    const double line2Tail =
            interval(t, 1267.0 / cycle, (1267.0 + 533.0) / cycle, line2TailCurve);

    // The source's drawLinearIndicator paints nothing for an empty span
    // (progress_indicator.dart:221-223).
    const auto span = [](double start, double end) {
        const Span result { start, end };
        return result.isEmpty() ? Span() : result;
    };

    // What follows is the source without a track gap: its trackGapFraction is 0, and with
    // it every getEffectiveTrackGapFraction.
    LinearSpans spans;
    // The track before line 1 (progress_indicator.dart:301-306)
    if (line1Head < 1.0)
        spans.trackBeforeLine1 = span(line1Head > 0.0 ? line1Head : 0.0, 1.0);
    // Line 1 (progress_indicator.dart:309-315)
    spans.line1 = span(line1Tail, line1Head);
    // The track between the lines (progress_indicator.dart:320-332)
    if (line1Tail > 0.0) {
        spans.trackBetweenLines = span(line2Head > 0.0 ? line2Head : 0.0,
                                       line1Tail < 1.0 ? line1Tail : 1.0);
    }
    // Line 2 (progress_indicator.dart:335-341)
    spans.line2 = span(line2Tail, line2Head);
    // The track after line 2 (progress_indicator.dart:345-350)
    if (line2Tail > 0.0)
        spans.trackAfterLine2 = span(0.0, line2Tail < 1.0 ? line2Tail : 1.0);
    return spans;
}

static constexpr double twoPi = M_PI * 2.0; // progress_indicator.dart:718
static constexpr double epsilon = 0.001; // progress_indicator.dart:719
// "Canvas.drawArc(r, 0, 2*PI) doesn't draw anything, so just get close."
// (progress_indicator.dart:720-721)
static constexpr double fullSweep = twoPi - epsilon;
static constexpr double startAngle = -M_PI / 2.0; // progress_indicator.dart:722

Arc circularDeterminate(double position)
{
    const double value = std::isnan(position) ? 0.0 : std::clamp(position, 0.0, 1.0);
    // progress_indicator.dart:693-694, 699-700
    return { startAngle, value * fullSweep };
}

CircularPhase circularPhase(double milliseconds)
{
    const double t = repeating(milliseconds, circularCycle);
    // _pathCount and _rotationCount (progress_indicator.dart:1089-1090): how often the
    // arc's cycle and the turn fit into the controller's time
    const int pathCount = circularCycle / circularPathCycle;
    const int rotationCount = circularCycle / circularRotationCycle;
    // A chained tween evaluates its parent first (flutter: animation/tween.dart:143-145, the class
    // _ChainedEvaluation): the saw tooth, then the interval.
    const double path = sawTooth(t, pathCount);

    CircularPhase phase;
    phase.head = interval(path, 0.0, 0.5, fastOutSlowIn); // progress_indicator.dart:1092-1094
    phase.tail = interval(path, 0.5, 1.0, fastOutSlowIn); // progress_indicator.dart:1095-1097
    phase.offset = path; // progress_indicator.dart:1098
    phase.rotation = sawTooth(t, rotationCount); // progress_indicator.dart:1099-1101
    return phase;
}

Arc circularArc(const CircularPhase &phase)
{
    // progress_indicator.dart:695-698, 701
    return { startAngle + phase.tail * 3 / 2 * M_PI + phase.rotation * M_PI * 2.0
                     + phase.offset * 0.5 * M_PI,
             std::max(phase.head * 3 / 2 * M_PI - phase.tail * 3 / 2 * M_PI, epsilon) };
}

Arc circularIndeterminate(double milliseconds)
{
    return circularArc(circularPhase(milliseconds));
}

} // namespace ProgressMotion

LinearProgressMotion::LinearProgressMotion(QObject *parent)
    : QObject(parent), m_spans(ProgressMotion::linearDeterminate(0.0))
{
}

void LinearProgressMotion::setIndeterminate(bool indeterminate)
{
    if (m_indeterminate == indeterminate)
        return;
    m_indeterminate = indeterminate;
    update();
    emit indeterminateChanged();
}

void LinearProgressMotion::setPosition(qreal position)
{
    if (m_position == position)
        return;
    m_position = position;
    update();
    emit positionChanged();
}

void LinearProgressMotion::setClock(qreal milliseconds)
{
    if (m_clock == milliseconds)
        return;
    m_clock = milliseconds;
    update();
    emit clockChanged();
}

QPointF LinearProgressMotion::point(const ProgressMotion::Span &span)
{
    return span.isEmpty() ? QPointF() : QPointF(span.start, span.end);
}

void LinearProgressMotion::update()
{
    const ProgressMotion::LinearSpans spans =
            m_indeterminate ? ProgressMotion::linearIndeterminate(m_clock)
                            : ProgressMotion::linearDeterminate(m_position);
    if (spans == m_spans)
        return;
    m_spans = spans;
    emit spansChanged();
}

CircularProgressMotion::CircularProgressMotion(QObject *parent)
    : QObject(parent), m_arc(ProgressMotion::circularDeterminate(0.0))
{
}

void CircularProgressMotion::setIndeterminate(bool indeterminate)
{
    if (m_indeterminate == indeterminate)
        return;
    m_indeterminate = indeterminate;
    update();
    emit indeterminateChanged();
}

void CircularProgressMotion::setPosition(qreal position)
{
    if (m_position == position)
        return;
    m_position = position;
    update();
    emit positionChanged();
}

void CircularProgressMotion::setClock(qreal milliseconds)
{
    if (m_clock == milliseconds)
        return;
    m_clock = milliseconds;
    update();
    emit clockChanged();
}

qreal CircularProgressMotion::startAngle() const
{
    return qRadiansToDegrees(m_arc.start);
}

qreal CircularProgressMotion::sweepAngle() const
{
    return qRadiansToDegrees(m_arc.sweep);
}

void CircularProgressMotion::update()
{
    const ProgressMotion::Arc arc =
            m_indeterminate ? ProgressMotion::circularIndeterminate(m_clock)
                            : ProgressMotion::circularDeterminate(m_position);
    if (arc.start == m_arc.start && arc.sweep == m_arc.sweep)
        return;
    m_arc = arc;
    emit arcChanged();
}

} // namespace Material3
