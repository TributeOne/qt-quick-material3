// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): what its progress indicators paint as functions of
// their value and of time, from its _LinearProgressIndicatorPainter, its
// _CircularProgressIndicatorPainter and its _CircularProgressIndicatorState
// (progress_indicator.dart), with the framework's curves Interval and SawTooth (Flutter
// 3.47.9, https://github.com/flutter/flutter, animation/curves.dart).
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the
// BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are
// part of this project (BSD-3-Clause, see LICENSE).

#pragma once

#include "motion/easings.h"

#include <QtQml/qqmlregistration.h>
#include <QtCore/QObject>
#include <QtCore/QPointF>

namespace Material3 {

// The progress indicators as numbers: where the lines of the linear indicator are and
// which arc the circular one draws, for a value or at a moment of the indeterminate
// animation. Functions of their arguments alone; time is given in milliseconds since the
// animation began.
namespace ProgressMotion {

// The length of the linear indicator's cycle in milliseconds
// (_kIndeterminateLinearDuration, progress_indicator.dart:25)
inline constexpr int linearCycle = 1800;
// The same of the circular indicator (_kIndeterminateCircularDuration,
// progress_indicator.dart:28). The arc runs a cycle of 1333 ms and turns once in 2222 ms;
// after this time both are where they began.
inline constexpr int circularPathCycle = 1333;
inline constexpr int circularRotationCycle = 2222;
inline constexpr int circularCycle = circularPathCycle * circularRotationCycle;

// Curves.fastOutSlowIn (flutter: animation/curves.dart:1867), the curve of the arc's two
// ends (progress_indicator.dart:1093, 1096)
inline constexpr Cubic fastOutSlowIn { 0.4, 0.0, 0.2, 1.0 };

// The curves of the four ends of the linear indicator's two lines
inline constexpr Cubic line1HeadCurve { 0.2, 0.0, 0.8, 1.0 }; // progress_indicator.dart:194
inline constexpr Cubic line1TailCurve { 0.4, 0.0, 1.0, 1.0 }; // progress_indicator.dart:199
inline constexpr Cubic line2HeadCurve { 0.0, 0.0, 0.65, 1.0 }; // progress_indicator.dart:204
inline constexpr Cubic line2TailCurve { 0.10, 0.0, 0.45, 1.0 }; // progress_indicator.dart:209

// The framework's Interval: the curve between begin and end of the time 0..1, 0 before
// and 1 after (flutter: animation/curves.dart:176-187)
double interval(double t, double begin, double end, const Cubic &curve);

// The framework's SawTooth: count times from 0 to 1 over the time 0..1 (flutter:
// animation/curves.dart:138-141, and 92-96 for the two ends)
double sawTooth(double t, int count);

// A piece of the linear indicator's bar, as shares of its width from the start of the
// bar (the left end in a left-to-right layout). Nothing is painted for a span that is
// empty (progress_indicator.dart:221-223).
struct Span
{
    double start = 0.0;
    double end = 0.0;

    bool isEmpty() const { return end - start <= 0.0; }
    friend bool operator==(const Span &a, const Span &b)
    {
        return a.start == b.start && a.end == b.end;
    }
};

// What the linear indicator paints, in the order it paints it
// (progress_indicator.dart:268-350, without a track gap): the track in up to three pieces,
// which are what the lines leave free, and the lines. The determinate indicator has one
// piece of track, the whole bar, and one line over it.
struct LinearSpans
{
    Span trackBeforeLine1;
    Span line1;
    Span trackBetweenLines;
    Span line2;
    Span trackAfterLine2;

    friend bool operator==(const LinearSpans &a, const LinearSpans &b)
    {
        return a.trackBeforeLine1 == b.trackBeforeLine1 && a.line1 == b.line1
                && a.trackBetweenLines == b.trackBetweenLines && a.line2 == b.line2
                && a.trackAfterLine2 == b.trackAfterLine2;
    }
};

// The determinate linear indicator at a position, which is clamped to 0..1
// (progress_indicator.dart:265-289)
LinearSpans linearDeterminate(double position);

// The indeterminate linear indicator at a moment (progress_indicator.dart:191-210,
// 294-350). The time repeats every linearCycle.
LinearSpans linearIndeterminate(double milliseconds);

// An arc as the source's Canvas.drawArc takes it: angles in radians, 0 at three o'clock,
// clockwise
struct Arc
{
    double start = 0.0;
    double sweep = 0.0;
};

// The determinate circular indicator at a position, which is clamped to 0..1: from twelve
// o'clock, a full turn less the 0.001 the source leaves out (progress_indicator.dart:
// 693-701, 718-722)
Arc circularDeterminate(double position);

// What the source's four tweens of the circular indicator give at a moment
// (progress_indicator.dart:1092-1101), each from 0 to 1. The time repeats every circularCycle.
struct CircularPhase
{
    double head = 0.0;
    double tail = 0.0;
    double offset = 0.0;
    double rotation = 0.0;
};

CircularPhase circularPhase(double milliseconds);

// The arc they make (progress_indicator.dart:695-701)
Arc circularArc(const CircularPhase &phase);

// The indeterminate circular indicator at a moment (progress_indicator.dart:693-701,
// 1089-1101). The time repeats every circularCycle.
Arc circularIndeterminate(double milliseconds);

} // namespace ProgressMotion

// The inside of LinearProgressIndicator, and nothing an app uses: the indicator's QML file
// gives it the position and a clock and draws the spans. It may change with the indicator
// at any time.
//
// A span is a point: x is its start and y its end, as shares of the bar's width from the
// start of the bar. A span that is not painted is (0, 0).
//
// Time comes in through the property clock, in milliseconds, which an animation of the
// QML file writes while the indicator is indeterminate and visible. There is no other
// clock.
class LinearProgressMotion : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool indeterminate READ isIndeterminate WRITE setIndeterminate
               NOTIFY indeterminateChanged FINAL)
    Q_PROPERTY(qreal position READ position WRITE setPosition NOTIFY positionChanged FINAL)
    Q_PROPERTY(qreal clock READ clock WRITE setClock NOTIFY clockChanged FINAL)
    Q_PROPERTY(int cycle READ cycle CONSTANT FINAL)
    Q_PROPERTY(QPointF trackBeforeLine1 READ trackBeforeLine1 NOTIFY spansChanged FINAL)
    Q_PROPERTY(QPointF line1 READ line1 NOTIFY spansChanged FINAL)
    Q_PROPERTY(QPointF trackBetweenLines READ trackBetweenLines NOTIFY spansChanged FINAL)
    Q_PROPERTY(QPointF line2 READ line2 NOTIFY spansChanged FINAL)
    Q_PROPERTY(QPointF trackAfterLine2 READ trackAfterLine2 NOTIFY spansChanged FINAL)
    QML_ELEMENT

public:
    explicit LinearProgressMotion(QObject *parent = nullptr);

    bool isIndeterminate() const { return m_indeterminate; }
    void setIndeterminate(bool indeterminate);
    qreal position() const { return m_position; }
    void setPosition(qreal position);
    qreal clock() const { return m_clock; }
    void setClock(qreal milliseconds);
    // The time after which the clock may begin again at 0
    int cycle() const { return ProgressMotion::linearCycle; }

    QPointF trackBeforeLine1() const { return point(m_spans.trackBeforeLine1); }
    QPointF line1() const { return point(m_spans.line1); }
    QPointF trackBetweenLines() const { return point(m_spans.trackBetweenLines); }
    QPointF line2() const { return point(m_spans.line2); }
    QPointF trackAfterLine2() const { return point(m_spans.trackAfterLine2); }

signals:
    // Each input reports a change of its own value, also when what is drawn stays the same
    // (a position while indeterminate, or beyond 1). spansChanged reports what is drawn.
    void indeterminateChanged();
    void positionChanged();
    void clockChanged();
    void spansChanged();

private:
    static QPointF point(const ProgressMotion::Span &span);
    void update();

    bool m_indeterminate = false;
    qreal m_position = 0.0;
    qreal m_clock = 0.0;
    ProgressMotion::LinearSpans m_spans;
};

// The inside of CircularProgressIndicator, and nothing an app uses; see
// LinearProgressMotion. The arc is given as Qt Quick's PathAngleArc takes it: in degrees,
// 0 at three o'clock, clockwise.
class CircularProgressMotion : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool indeterminate READ isIndeterminate WRITE setIndeterminate
               NOTIFY indeterminateChanged FINAL)
    Q_PROPERTY(qreal position READ position WRITE setPosition NOTIFY positionChanged FINAL)
    Q_PROPERTY(qreal clock READ clock WRITE setClock NOTIFY clockChanged FINAL)
    Q_PROPERTY(int cycle READ cycle CONSTANT FINAL)
    Q_PROPERTY(qreal startAngle READ startAngle NOTIFY arcChanged FINAL)
    Q_PROPERTY(qreal sweepAngle READ sweepAngle NOTIFY arcChanged FINAL)
    QML_ELEMENT

public:
    explicit CircularProgressMotion(QObject *parent = nullptr);

    bool isIndeterminate() const { return m_indeterminate; }
    void setIndeterminate(bool indeterminate);
    qreal position() const { return m_position; }
    void setPosition(qreal position);
    qreal clock() const { return m_clock; }
    void setClock(qreal milliseconds);
    // The time after which the clock may begin again at 0
    int cycle() const { return ProgressMotion::circularCycle; }

    qreal startAngle() const;
    qreal sweepAngle() const;

signals:
    // Each input reports a change of its own value, also when what is drawn stays the same
    // (a position while indeterminate, or beyond 1). arcChanged reports what is drawn.
    void indeterminateChanged();
    void positionChanged();
    void clockChanged();
    void arcChanged();

private:
    void update();

    bool m_indeterminate = false;
    qreal m_position = 0.0;
    qreal m_clock = 0.0;
    ProgressMotion::Arc m_arc;
};

} // namespace Material3
