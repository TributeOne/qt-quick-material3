// SPDX-License-Identifier: BSD-3-Clause
#include "wavyprogress/wavyprogressgeometry.h"

#include <QtTest/QTest>

#include <cmath>

using Material3::CubicBezier;
using Material3::RoundedPolygon;
using namespace Material3::WavyProgress;

// What the wavy progress indicators draw, as numbers (wavyprogressgeometry.h), against the
// origin's formulas: the drawing caches of compose material3:
// internal/LinearWavyProgressModifiers.kt (LW) and internal/CircularWavyProgressModifiers.kt
// (CW), and the path of a polygon in internal/ShapeUtil.kt (SU).
//
// Where an expected value of the linear indicator is no round number, it is what a
// transliteration of LW:841-1139 into Python gives, line by line, with the length along a
// curve by Simpson's rule in 2000 steps and its inverse by bisection: another way than the
// closed form here. Two of its cases were computed by hand: a flat line at 0.5 (the cap is
// max(4 / 2, 4 / 2) = 2, the head 120, the gap min(120 - 2, 4) = 4, the track from 240 - 2
// down to 120 + 4 + 2 * 2 = 128) and the stop indicator at 0.98 (its place 240 - 4 = 236
// is not beyond 240 * 0.98 + 2 = 237.2, so it is 4 - 1.2 = 2.8 wide and begins at 237.2).
// The expected values of the circular indicator follow from the circle it is at the
// amplitude 0: a radius of half the size less half the stroke, begun at twelve o'clock and
// laid clockwise, so that a length along it is an angle.
class tst_WavyProgressGeometry : public QObject
{
    Q_OBJECT

private slots:
    void quadLength();
    void quadPiece();
    void cubicLength();
    void linearDeterminate_data();
    void linearDeterminate();
    void linearFirstAndLastCurve();
    void linearFlatLine();
    void linearAmplitudeScalesAroundTheMiddle();
    void linearWaveMovesByAWavelength();
    void linearIndeterminate_data();
    void linearIndeterminate();
    void linearHigherThanWide();
    void linearTooManyWaves();
    void stopIndicator_data();
    void stopIndicator();
    void vertexCount_data();
    void vertexCount();
    void closedPathBeginsAtTwelve();
    void closedPathSegment();
    void circularCircle_data();
    void circularCircle();
    void circularStar();
    void circularWaveMovesByAWave();
    void circularMorph();
    void circularInAnOblong();
    void svgPaths();
};

static const double pi = 3.14159265358979323846;

#define COMPARE_WITHIN(actual, expected, tolerance)                                           \
    do {                                                                                      \
        const double actualValue = (actual);                                                  \
        const double expectedValue = (expected);                                              \
        QVERIFY2(std::abs(actualValue - expectedValue) <= (tolerance),                        \
                 qPrintable(QStringLiteral("%1, expected %2")                                 \
                                    .arg(actualValue, 0, 'g', 12)                             \
                                    .arg(expectedValue, 0, 'g', 12)));                        \
    } while (false)

// the defaults of the linear indicator: 240 by 10, a stroke and a track of 4, a gap of 4
// (compose material3: WavyProgressIndicator.kt:463-481)
static LinearInput linearInput(const QList<double> &fractions, double amplitude,
                               double waveOffset, double wavelength = 40.0)
{
    LinearInput input;
    input.width = 240.0;
    input.height = 10.0;
    input.wavelength = wavelength;
    input.fractions = fractions;
    input.amplitude = amplitude;
    input.waveOffset = waveOffset;
    input.gapSize = 4.0;
    input.strokeWidth = 4.0;
    input.trackStrokeWidth = 4.0;
    return input;
}

// the defaults of the circular indicator: 48 by 48, a stroke and a track of 4, a gap of 4,
// a wavelength of 15 (compose material3: WavyProgressIndicator.kt:472-487)
static CircularInput circularInput(double endProgress, double amplitude, double waveOffset = 0.0,
                                   bool motion = true)
{
    CircularInput input;
    input.width = 48.0;
    input.height = 48.0;
    input.wavelength = 15.0;
    input.strokeWidth = 4.0;
    input.trackStrokeWidth = 4.0;
    input.gapSize = 4.0;
    input.amplitude = amplitude;
    input.waveOffset = waveOffset;
    input.endProgress = endProgress;
    input.motion = motion;
    return input;
}

// The length of a half wave: of the determinate wave's first curve, 20 long and 6 to its
// control point (LW:932-944 with a wavelength of 40 in a height of 10 with a stroke of 4),
// 21.142318768561, and of the indeterminate one's, 10 long, 12.043471068322 (Simpson's rule
// in 20000 steps)
void tst_WavyProgressGeometry::quadLength()
{
    const Quad determinate { { 0, 0 }, { 10, 6 }, { 20, 0 } };
    COMPARE_WITHIN(determinate.length(), 21.142318768561, 1e-9);
    const Quad indeterminate { { 0, 0 }, { 5, 6 }, { 10, 0 } };
    COMPARE_WITHIN(indeterminate.length(), 12.043471068322, 1e-9);
    // a straight line, also with its control point not in the middle
    const Quad line { { 2, 5 }, { 61, 5 }, { 120, 5 } };
    COMPARE_WITHIN(line.length(), 118.0, 1e-12);
    COMPARE_WITHIN((Quad { { 0, 0 }, { 3, 4 }, { 30, 40 } }).length(), 50.0, 1e-9);
    COMPARE_WITHIN((Quad { { 1, 1 }, { 1, 1 }, { 1, 1 } }).length(), 0.0, 1e-12);

    COMPARE_WITHIN(determinate.lengthTo(0.0), 0.0, 1e-12);
    // symmetric: half of it at its middle
    COMPARE_WITHIN(determinate.lengthTo(0.5), 21.142318768561 / 2, 1e-9);
    // the inverse, from the transliteration: 7 along it is at 0.322769179
    COMPARE_WITHIN(determinate.parameterAt(7.0), 0.322769179, 1e-8);
    COMPARE_WITHIN(determinate.parameterAt(0.0), 0.0, 1e-12);
    COMPARE_WITHIN(determinate.parameterAt(-1.0), 0.0, 1e-12);
    COMPARE_WITHIN(determinate.parameterAt(21.142318768561), 1.0, 1e-8);
    COMPARE_WITHIN(determinate.parameterAt(100.0), 1.0, 1e-12);
    for (const double t : { 0.1, 0.37, 0.5, 0.9 })
        COMPARE_WITHIN(determinate.parameterAt(determinate.lengthTo(t)), t, 1e-9);
    COMPARE_WITHIN(line.parameterAt(59.0), 0.5, 1e-9);
}

void tst_WavyProgressGeometry::quadPiece()
{
    const Quad quad { { 0, 0 }, { 10, 6 }, { 20, 0 } };
    const Quad piece = quad.piece(0.25, 0.75);
    // a piece lies on the curve: its ends and its middle
    QCOMPARE(piece.start, quad.pointAt(0.25));
    QCOMPARE(piece.end, quad.pointAt(0.75));
    const QPointF middle = piece.pointAt(0.5);
    COMPARE_WITHIN(middle.x(), quad.pointAt(0.5).x(), 1e-12);
    COMPARE_WITHIN(middle.y(), quad.pointAt(0.5).y(), 1e-12);
    // the top of the wave is half as high as its control point (LW:939-941)
    COMPARE_WITHIN(quad.pointAt(0.5).y(), 3.0, 1e-12);
    QCOMPARE(quad.piece(0.0, 1.0), quad);
    COMPARE_WITHIN(piece.length(), quad.lengthTo(0.75) - quad.lengthTo(0.25), 1e-9);
}

void tst_WavyProgressGeometry::cubicLength()
{
    const CubicBezier line = CubicBezier::straightLine({ 1, 2 }, { 4, 6 });
    COMPARE_WITHIN(cubicLengthTo(line), 5.0, 1e-9);
    COMPARE_WITHIN(cubicLengthTo(line, 0.5), 2.5, 1e-9);
    COMPARE_WITHIN(cubicParameterAt(line, 2.5), 0.5, 1e-9);
    // a quarter of the unit circle as the polygons make it
    const CubicBezier arc = CubicBezier::circularArc({ 0, 0 }, { 1, 0 }, { 0, 1 });
    COMPARE_WITHIN(cubicLengthTo(arc), pi / 2, 5e-4);
    // the same curve as a quadratic one, raised to a cubic
    const Quad quad { { 0, 0 }, { 10, 6 }, { 20, 0 } };
    const CubicBezier raised = CubicBezier::fromPoints(
            quad.start, quad.start + (quad.control - quad.start) * 2 / 3,
            quad.end + (quad.control - quad.end) * 2 / 3, quad.end);
    COMPARE_WITHIN(cubicLengthTo(raised), quad.length(), 1e-7);
    COMPARE_WITHIN(cubicLengthTo(raised, 0.3), quad.lengthTo(0.3), 1e-7);
    COMPARE_WITHIN(cubicParameterAt(raised, 7.0), 0.322769179, 1e-7);
    COMPARE_WITHIN(cubicParameterAt(raised, -1.0), 0.0, 1e-12);
    COMPARE_WITHIN(cubicParameterAt(raised, 100.0), 1.0, 1e-12);
    COMPARE_WITHIN(cubicLengthTo(CubicBezier::point({ 3, 3 })), 0.0, 1e-12);
}

void tst_WavyProgressGeometry::linearDeterminate_data()
{
    QTest::addColumn<double>("progress");
    QTest::addColumn<double>("amplitude");
    QTest::addColumn<double>("waveOffset");
    QTest::addColumn<int>("curves");
    QTest::addColumn<QPointF>("start");
    QTest::addColumn<QPointF>("end");
    QTest::addColumn<QList<QLineF>>("track");

    const auto line = [](double from, double to) { return QLineF(from, 5.0, to, 5.0); };
    // the transliteration's cases
    QTest::newRow("0.5, the whole wave")
            << 0.5 << 1.0 << 0.0 << 6 << QPointF(1.856398, 6.010452) << QPointF(120.0, 5.0)
            << QList<QLineF> { line(238, 128) };
    QTest::newRow("0.5, the wave a quarter on")
            << 0.5 << 1.0 << 0.25 << 7 << QPointF(2.108620, 7.866612) << QPointF(120.0, 8.0)
            << QList<QLineF> { line(238, 128) };
    QTest::newRow("0.37, amplitude 0.6, offset 0.7")
            << 0.37 << 0.6 << 0.7 << 5 << QPointF(2.0, 3.2) << QPointF(88.988674, 4.079148)
            << QList<QLineF> { line(238, 96.8) };
    QTest::newRow("0.5, flat") << 0.5 << 0.0 << 0.0 << 1 << QPointF(2.0, 5.0)
                               << QPointF(120.0, 5.0) << QList<QLineF> { line(238, 128) };
    // nothing of the line, the whole track
    QTest::newRow("0") << 0.0 << 0.0 << 0.0 << 0 << QPointF() << QPointF()
                       << QList<QLineF> { line(238, 2) };
    // a head below the cap's width: still nothing, and no gap (LW:1054-1063)
    QTest::newRow("0.005") << 0.005 << 0.0 << 0.0 << 0 << QPointF() << QPointF()
                           << QList<QLineF> { line(238, 2) };
    // the gap grows with the line until it is whole: min(4.8 - 2, 4) (LW:1058-1061)
    QTest::newRow("0.02") << 0.02 << 0.0 << 0.0 << 1 << QPointF(2.0, 5.0) << QPointF(4.8, 5.0)
                          << QList<QLineF> { line(238, 11.6) };
    // no room for a piece of track (LW:1114)
    QTest::newRow("0.99") << 0.99 << 0.0 << 0.0 << 1 << QPointF(2.0, 5.0)
                          << QPointF(237.6, 5.0) << QList<QLineF> {};
    QTest::newRow("1") << 1.0 << 0.0 << 0.0 << 1 << QPointF(2.0, 5.0) << QPointF(238.0, 5.0)
                       << QList<QLineF> {};
}

void tst_WavyProgressGeometry::linearDeterminate()
{
    QFETCH(double, progress);
    QFETCH(double, amplitude);
    QFETCH(double, waveOffset);
    QFETCH(int, curves);
    QFETCH(QPointF, start);
    QFETCH(QPointF, end);
    QFETCH(QList<QLineF>, track);

    const LinearPaths paths = linearPaths(linearInput({ 0.0, progress }, amplitude, waveOffset));
    QCOMPARE(paths.strokeCapWidth, 2.0); // max(4 / 2, 4 / 2) (LW:921)
    QCOMPARE(paths.progress.size(), 1);
    const QList<Quad> line = paths.progress.first();
    QCOMPARE(line.size(), curves);
    if (curves > 0) {
        COMPARE_WITHIN(line.first().start.x(), start.x(), 2e-6);
        COMPARE_WITHIN(line.first().start.y(), start.y(), 2e-6);
        COMPARE_WITHIN(line.last().end.x(), end.x(), 2e-6);
        COMPARE_WITHIN(line.last().end.y(), end.y(), 2e-6);
        // one line without a break
        for (qsizetype i = 1; i < line.size(); ++i)
            QCOMPARE(line.at(i).start, line.at(i - 1).end);
    }
    QCOMPARE(paths.track.size(), track.size());
    for (qsizetype i = 0; i < track.size(); ++i) {
        COMPARE_WITHIN(paths.track.at(i).x1(), track.at(i).x1(), 1e-9);
        COMPARE_WITHIN(paths.track.at(i).x2(), track.at(i).x2(), 1e-9);
        QCOMPARE(paths.track.at(i).y1(), 5.0);
        QCOMPARE(paths.track.at(i).y2(), 5.0);
    }
}

// the control points of the first and the last curve, from the transliteration
void tst_WavyProgressGeometry::linearFirstAndLastCurve()
{
    LinearPaths paths = linearPaths(linearInput({ 0.0, 0.5 }, 1.0, 0.0));
    COMPARE_WITHIN(paths.pathScale, 1.057115938, 1e-8);
    QList<Quad> line = paths.progress.first();
    COMPARE_WITHIN(line.first().control.x(), 10.928199, 2e-6);
    COMPARE_WITHIN(line.first().control.y(), 10.443081, 2e-6);
    COMPARE_WITHIN(line.last().control.x(), 110.0, 2e-6);
    COMPARE_WITHIN(line.last().control.y(), -1.0, 2e-6);
    // the first curve goes down: its control point is height - stroke below the middle
    // (LW:944), the next one above it (LW:957)
    COMPARE_WITHIN(line.at(1).control.y(), 5.0 - 6.0, 1e-9);
    COMPARE_WITHIN(line.at(2).control.y(), 5.0 + 6.0, 1e-9);

    paths = linearPaths(linearInput({ 0.0, 0.37 }, 0.6, 0.7));
    line = paths.progress.first();
    COMPARE_WITHIN(line.first().control.x(), 7.0, 2e-6);
    COMPARE_WITHIN(line.first().control.y(), 3.2, 2e-6);
    COMPARE_WITHIN(line.last().control.x(), 80.494337, 2e-6);
    COMPARE_WITHIN(line.last().control.y(), 1.942039, 2e-6);

    // a width that is no multiple of the wavelength, a third of it, the wave half on
    LinearInput wide = linearInput({ 0.0, 1.0 / 3 }, 1.0, 0.5);
    wide.width = 333.0;
    paths = linearPaths(wide);
    line = paths.progress.first();
    QCOMPARE(line.size(), 6);
    COMPARE_WITHIN(line.first().start.x(), 1.856398, 2e-6);
    COMPARE_WITHIN(line.first().start.y(), 3.989548, 2e-6);
    COMPARE_WITHIN(line.last().end.x(), 111.056409, 2e-6);
    COMPARE_WITHIN(line.last().end.y(), 7.966520, 2e-6);
    COMPARE_WITHIN(paths.track.first().x1(), 331.0, 1e-9);
    COMPARE_WITHIN(paths.track.first().x2(), 119.0, 1e-9);

    // a stroke of 6 and a track of 8 in a height of 14, with a gap of 6: the cap is 4
    LinearInput thick = linearInput({ 0.0, 0.5 }, 1.0, 0.0);
    thick.height = 14.0;
    thick.strokeWidth = 6.0;
    thick.trackStrokeWidth = 8.0;
    thick.gapSize = 6.0;
    paths = linearPaths(thick);
    QCOMPARE(paths.strokeCapWidth, 4.0);
    COMPARE_WITHIN(paths.pathScale, 1.098230084, 1e-8);
    line = paths.progress.first();
    COMPARE_WITHIN(line.first().start.x(), 3.671434, 2e-6);
    COMPARE_WITHIN(line.first().start.y(), 9.397970, 2e-6);
    COMPARE_WITHIN(line.last().end.x(), 120.0, 2e-6);
    COMPARE_WITHIN(line.last().end.y(), 7.0, 2e-6);
    COMPARE_WITHIN(paths.track.first().x1(), 236.0, 1e-9);
    COMPARE_WITHIN(paths.track.first().x2(), 134.0, 1e-9);
}

// With the amplitude 0 the path is one line, whatever the wavelength and the offset
// (LW:928-930, 1075-1080)
void tst_WavyProgressGeometry::linearFlatLine()
{
    const LinearPaths paths = linearPaths(linearInput({ 0.0, 0.5 }, 0.0, 0.3, 0.0));
    QCOMPARE(paths.pathScale, 1.0);
    const QList<Quad> line = paths.progress.first();
    QCOMPARE(line.size(), 1);
    QCOMPARE(line.first().start, QPointF(2.0, 5.0));
    QCOMPARE(line.first().end, QPointF(120.0, 5.0));
    QCOMPARE(line.first().control.y(), 5.0);
}

// The wave is the whole one, scaled around the middle of the height (LW:1088-1100): every
// point is the middle plus the amplitude times its distance from it
void tst_WavyProgressGeometry::linearAmplitudeScalesAroundTheMiddle()
{
    const QList<Quad> whole = linearPaths(linearInput({ 0.0, 0.8 }, 1.0, 0.4)).progress.first();
    const QList<Quad> part = linearPaths(linearInput({ 0.0, 0.8 }, 0.25, 0.4)).progress.first();
    QCOMPARE(part.size(), whole.size());
    for (qsizetype i = 0; i < whole.size(); ++i) {
        for (const auto point : { &Quad::start, &Quad::control, &Quad::end }) {
            COMPARE_WITHIN((part.at(i).*point).x(), (whole.at(i).*point).x(), 1e-9);
            COMPARE_WITHIN((part.at(i).*point).y(), 5.0 + 0.25 * ((whole.at(i).*point).y() - 5.0),
                           1e-9);
        }
    }
    // the whole wave reaches 3 above and below the middle, half of height - stroke, so the
    // stroke lies in the height (LW:939-944)
    double top = 5.0;
    double bottom = 5.0;
    for (const Quad &quad : whole) {
        top = std::min(top, quad.pointAt(0.5).y());
        bottom = std::max(bottom, quad.pointAt(0.5).y());
    }
    COMPARE_WITHIN(top, 2.0, 1e-9);
    COMPARE_WITHIN(bottom, 8.0, 1e-9);
}

// An offset of 1 is a whole wavelength: the picture of the offset 0 again (LW:1075-1092)
void tst_WavyProgressGeometry::linearWaveMovesByAWavelength()
{
    const QList<Quad> still = linearPaths(linearInput({ 0.0, 0.6 }, 1.0, 0.0)).progress.first();
    const QList<Quad> moved = linearPaths(linearInput({ 0.0, 0.6 }, 1.0, 1.0)).progress.first();
    QCOMPARE(moved.size(), still.size());
    for (qsizetype i = 0; i < still.size(); ++i) {
        COMPARE_WITHIN(moved.at(i).start.x(), still.at(i).start.x(), 1e-7);
        COMPARE_WITHIN(moved.at(i).start.y(), still.at(i).start.y(), 1e-7);
        COMPARE_WITHIN(moved.at(i).control.y(), still.at(i).control.y(), 1e-7);
        COMPARE_WITHIN(moved.at(i).end.x(), still.at(i).end.x(), 1e-7);
    }
    // half a wavelength on, the wave is upside down
    const QList<Quad> half = linearPaths(linearInput({ 0.0, 0.6 }, 1.0, 0.5)).progress.first();
    COMPARE_WITHIN(half.first().start.x(), still.first().start.x(), 1e-7);
    COMPARE_WITHIN(half.first().start.y() - 5.0, 5.0 - still.first().start.y(), 1e-7);
}

void tst_WavyProgressGeometry::linearIndeterminate_data()
{
    QTest::addColumn<QList<double>>("fractions");
    QTest::addColumn<double>("waveOffset");
    QTest::addColumn<QList<int>>("curves");
    QTest::addColumn<QList<QPointF>>("ends");
    QTest::addColumn<QList<QLineF>>("track");

    const auto line = [](double from, double to) { return QLineF(from, 5.0, to, 5.0); };
    // the transliteration's cases, with the indeterminate wavelength of 20: the start and
    // the end of each line that is drawn. The fractions are tail and head of the first line,
    // then of the second (LW:662-667).
    QTest::newRow("the first line alone")
            << QList<double> { 0.1, 0.6, 0.0, 0.0 } << 0.4 << QList<int> { 13, 0 }
            << QList<QPointF> { { 23.704016, 3.303622 }, { 143.704016, 3.303622 } }
            << QList<QLineF> { line(238, 152), line(16, 10), line(10, 2) };
    QTest::newRow("both lines")
            // (the second line begins where a curve ends; the transliteration counts one
            // more curve, of no length, before it)
            << QList<double> { 0.7, 1.0, 0.05, 0.4 } << 0.4 << QList<int> { 8, 9 }
            << QList<QPointF> { { 168.188425, 2.169482 },
                                { 238.188425, 7.830518 },
                                { 12.0, 5.0 },
                                { 95.811575, 7.830518 } }
            << QList<QLineF> { line(160, 104), line(4, 2) };
    QTest::newRow("neither") << QList<double> { 0.0, 0.0, 0.0, 0.0 } << 0.0
                             << QList<int> { 0, 0 } << QList<QPointF> {}
                             << QList<QLineF> { line(238, 2) };
    QTest::newRow("the second line at the end")
            << QList<double> { 1.0, 1.0, 0.9, 1.0 } << 0.0 << QList<int> { 0, 3 }
            << QList<QPointF> { { 216.188425, 2.169482 }, { 238.295984, 3.303622 } }
            << QList<QLineF> { line(208, 2) };
}

void tst_WavyProgressGeometry::linearIndeterminate()
{
    QFETCH(QList<double>, fractions);
    QFETCH(double, waveOffset);
    QFETCH(QList<int>, curves);
    QFETCH(QList<QPointF>, ends);
    QFETCH(QList<QLineF>, track);

    const LinearPaths paths = linearPaths(linearInput(fractions, 1.0, waveOffset, 20.0));
    COMPARE_WITHIN(paths.pathScale, 1.204347107, 1e-8);
    QCOMPARE(paths.progress.size(), 2);
    qsizetype end = 0;
    for (qsizetype i = 0; i < 2; ++i) {
        const QList<Quad> line = paths.progress.at(i);
        QCOMPARE(line.size(), curves.at(i));
        if (line.isEmpty())
            continue;
        COMPARE_WITHIN(line.first().start.x(), ends.at(end).x(), 2e-6);
        COMPARE_WITHIN(line.first().start.y(), ends.at(end).y(), 2e-6);
        COMPARE_WITHIN(line.last().end.x(), ends.at(end + 1).x(), 2e-6);
        COMPARE_WITHIN(line.last().end.y(), ends.at(end + 1).y(), 2e-6);
        end += 2;
    }
    // A line of no length that goes on from the piece before it adds nothing and is left
    // out: the transliteration has (2, 2) after (238, 2) in the third case.
    QCOMPARE(paths.track.size(), track.size());
    for (qsizetype i = 0; i < track.size(); ++i) {
        COMPARE_WITHIN(paths.track.at(i).x1(), track.at(i).x1(), 1e-9);
        COMPARE_WITHIN(paths.track.at(i).x2(), track.at(i).x2(), 1e-9);
    }
}

// An indicator that is higher than wide has no room for caps (LW:916-919)
void tst_WavyProgressGeometry::linearHigherThanWide()
{
    LinearInput input = linearInput({ 0.0, 0.5 }, 0.0, 0.0);
    input.width = 9.0;
    const LinearPaths paths = linearPaths(input);
    QCOMPARE(paths.strokeCapWidth, 0.0);
    QCOMPARE(paths.progress.first().first().start, QPointF(0.0, 5.0));
    QCOMPARE(paths.progress.first().first().end, QPointF(4.5, 5.0));
    // from the end to the head and the gap, without the room of the caps: 4.5 + 4
    QCOMPARE(paths.track.size(), 1);
    QCOMPARE(paths.track.first().x1(), 9.0);
    QCOMPARE(paths.track.first().x2(), 8.5);
}

// A wave so short that the indicator would need more than maxLinearHalfWaves half waves is
// no picture any more, and making it would take the time of that many curves in every
// frame: it is a flat line. The origin lays them all (LW:953-959).
void tst_WavyProgressGeometry::linearTooManyWaves()
{
    QCOMPARE(maxLinearHalfWaves, 10000);
    // (240 + 2 * 0.05) / 0.025 = 9604 half waves: still a wave
    LinearPaths paths = linearPaths(linearInput({ 0.0, 0.5 }, 1.0, 0.0, 0.05));
    QVERIFY(paths.progress.first().size() > 4000);
    QVERIFY(paths.pathScale > 1.5);
    // (240 + 2 * 0.04) / 0.02 = 12004
    paths = linearPaths(linearInput({ 0.0, 0.5 }, 1.0, 0.3, 0.04));
    QCOMPARE(paths.progress.first().size(), 1);
    QCOMPARE(paths.pathScale, 1.0);
    QCOMPARE(paths.progress.first().first().start, QPointF(2.0, 5.0));
    QCOMPARE(paths.progress.first().first().end, QPointF(120.0, 5.0));
    QCOMPARE(paths.track.size(), 1);
    paths = linearPaths(linearInput({ 0.0, 0.5 }, 1.0, 0.3, 1e-6));
    QCOMPARE(paths.progress.first().size(), 1);
    QCOMPARE(paths.progress.first().first().end, QPointF(120.0, 5.0));
    paths = linearPaths(linearInput({ 0.0, 0.5 }, 1.0, 0.3, 1e-300));
    QCOMPARE(paths.progress.first().size(), 1);
}

void tst_WavyProgressGeometry::stopIndicator_data()
{
    QTest::addColumn<double>("progress");
    QTest::addColumn<double>("trackStrokeWidth");
    QTest::addColumn<double>("insets");
    QTest::addColumn<double>("x");
    QTest::addColumn<double>("size");

    // min(4, 4) wide at 240 - 4 (LW:737-747), until 240 * progress + 2 reaches it
    // (LW:748-752)
    QTest::newRow("0") << 0.0 << 4.0 << 2.0 << 236.0 << 4.0;
    QTest::newRow("0.5") << 0.5 << 4.0 << 2.0 << 236.0 << 4.0;
    QTest::newRow("0.975, where it begins to shrink") << 0.975 << 4.0 << 2.0 << 236.0 << 4.0;
    QTest::newRow("0.98") << 0.98 << 4.0 << 2.0 << 237.2 << 2.8;
    QTest::newRow("0.99") << 0.99 << 4.0 << 2.0 << 239.6 << 0.4;
    QTest::newRow("1") << 1.0 << 4.0 << 2.0 << 242.0 << 0.0;
    // in a track that is thicker than it, a quarter of the track further in (LW:740-745)
    QTest::newRow("a track of 8") << 0.5 << 8.0 << 4.0 << 234.0 << 4.0;
    QTest::newRow("a track of 8, 0.97") << 0.97 << 8.0 << 4.0 << 236.8 << 1.2;
}

void tst_WavyProgressGeometry::stopIndicator()
{
    QFETCH(double, progress);
    QFETCH(double, trackStrokeWidth);
    QFETCH(double, insets);
    QFETCH(double, x);
    QFETCH(double, size);

    const StopIndicator stop =
            Material3::WavyProgress::stopIndicator(progress, 240.0, 4.0, insets, trackStrokeWidth);
    COMPARE_WITHIN(stop.x, x, 1e-9);
    COMPARE_WITHIN(stop.size, size, 1e-9);
}

void tst_WavyProgressGeometry::vertexCount_data()
{
    QTest::addColumn<double>("width");
    QTest::addColumn<double>("height");
    QTest::addColumn<double>("strokeWidth");
    QTest::addColumn<double>("wavelength");
    QTest::addColumn<int>("count");

    // round(2 pi (48 / 2 - 4 / 2) / 15) = round(9.215) (CW:1341-1342)
    QTest::newRow("the defaults") << 48.0 << 48.0 << 4.0 << 15.0 << 9;
    // 2 pi 22 / 14.5 = 9.533
    QTest::newRow("rounded up") << 48.0 << 48.0 << 4.0 << 14.5 << 10;
    // the shorter side counts: 2 pi 22 / 15
    QTest::newRow("an oblong") << 96.0 << 48.0 << 4.0 << 15.0 << 9;
    // 2 pi 46 / 15 = 19.27
    QTest::newRow("twice the size") << 96.0 << 96.0 << 4.0 << 15.0 << 19;
    // 2 pi 22 / 60 = 2.3: never fewer than five (CW:1409)
    QTest::newRow("a long wave") << 48.0 << 48.0 << 4.0 << 60.0 << 5;
}

void tst_WavyProgressGeometry::vertexCount()
{
    QFETCH(double, width);
    QFETCH(double, height);
    QFETCH(double, strokeWidth);
    QFETCH(double, wavelength);
    QFETCH(int, count);
    QCOMPARE(circularVertexCount(width, height, strokeWidth, wavelength), count);
}

static double angleFrom(QPointF center, QPointF point)
{
    return std::atan2(point.y() - center.y(), point.x() - center.x()) * 180 / pi;
}

// The middle of a closed path of a shape that is the same after a ninth of a turn: the mean
// of 720 points at even distances along it, once round. (Its curves are not of one length,
// so the mean of their ends is not the middle.)
static QPointF middleOf(const ClosedPath &path, bool laidTwice = false)
{
    const double round = laidTwice ? path.length() / 2 : path.length();
    QPointF sum = path.cubics.first().anchor0();
    const int points = 720;
    for (int i = 1; i < points; ++i)
        sum += path.segment(0.0, round * i / points).last().anchor1();
    return sum / points;
}

// The radius of the circle in the unit square. The origin fits the box around all the points
// of the polygon into the square, the control points too (RoundedPolygon.normalized), which
// lie outside the circle: its radius is a little less than a half, and the circle that is
// drawn a little smaller than the box the stroke leaves.
static double unitRadius()
{
    const RoundedPolygon circle = circularTrackPolygon(9);
    const QPointF anchor = circle.cubics().first().anchor0();
    return std::hypot(anchor.x() - circle.center().x(), anchor.y() - circle.center().y());
}

// in degrees from twelve o'clock, clockwise
static double clockAngle(QPointF center, QPointF point)
{
    double angle = angleFrom(center, point) + 90;
    if (angle < -1e-6)
        angle += 360;
    return angle;
}

// pathFromCubics turns the path so that it begins at 270 degrees of the pivot, twelve
// o'clock (SU:163-173), and processPath scales it and puts the middle of its box into the
// middle of the indicator (CW:1162-1167)
void tst_WavyProgressGeometry::closedPathBeginsAtTwelve()
{
    // What follows from the origin: circle(9) is nine arcs of 40 degrees around the vertices
    // at 0, 40, ... degrees, each one cubic curve whose control points lie k = 4/3 tan(10
    // degrees) along the tangents at its ends; the one around 0 degrees is cut in two there,
    // where the path of a polygon begins. The box around all its points reaches 1 to the
    // left, where two arcs meet at 180 degrees, 1 to the right, where the two halves meet
    // with upright tangents, and sin 100 - k cos 100 = 1.0256 up and down: 2 wide and 2.0513
    // high. normalized() fits the longer side into 1 (RoundedPolygon.normalized), and the
    // indicator scales that by 48 - 4 (CW:1113-1114): a radius of 44 / 2.0513 = 21.450.
    const double degree = pi / 180;
    const double k = 4.0 / 3.0 * std::tan(10 * degree);
    const double reachUp = std::sin(100 * degree) - k * std::cos(100 * degree);
    COMPARE_WITHIN(2 * reachUp, 2.0513, 5e-5);
    const double radius = 44.0 * unitRadius();
    COMPARE_WITHIN(radius, 44.0 / (2 * reachUp), 1e-6);
    COMPARE_WITHIN(radius, 21.450, 5e-4);

    const RoundedPolygon circle = circularTrackPolygon(9);
    const ClosedPath path = ClosedPath::fromCubics(circle.cubics(), circle.center(), false,
                                                   44.0, 44.0, { 24.0, 24.0 });
    QCOMPARE(path.cubics.size(), circle.cubics().size());
    QCOMPARE(path.lengths.size(), path.cubics.size());
    // the middle of the box of all its points is the middle of the indicator
    COMPARE_WITHIN(path.boundsCenter.x(), 24.0, 1e-9);
    COMPARE_WITHIN(path.boundsCenter.y(), 24.0, 1e-9);
    double left = 1e9, right = -1e9, top = 1e9, bottom = -1e9;
    for (const CubicBezier &cubic : path.cubics) {
        for (const QPointF point : { cubic.anchor0(), cubic.control0(), cubic.control1(),
                                     cubic.anchor1() }) {
            left = std::min(left, point.x());
            right = std::max(right, point.x());
            top = std::min(top, point.y());
            bottom = std::max(bottom, point.y());
        }
    }
    COMPARE_WITHIN((left + right) / 2, 24.0, 1e-9);
    COMPARE_WITHIN((top + bottom) / 2, 24.0, 1e-9);
    // And the middle of the circle is the middle of that box: the box is as far from it on
    // either side, 1 radius to the left and the right of the polygon and 1.0256 up and down,
    // which the turn to twelve o'clock makes 1.0256 to the left and the right
    const QPointF middle = middleOf(path);
    COMPARE_WITHIN(middle.x(), 24.0, 1e-6);
    COMPARE_WITHIN(middle.y(), 24.0, 1e-6);
    COMPARE_WITHIN(left, 2.0, 1e-9);
    COMPARE_WITHIN(right, 46.0, 1e-9);
    COMPARE_WITHIN(top, 24.0 - radius, 1e-6);
    COMPARE_WITHIN(bottom, 24.0 + radius, 1e-6);

    const QPointF start = path.cubics.first().anchor0();
    COMPARE_WITHIN(clockAngle(middle, start), 0.0, 1e-3);
    COMPARE_WITHIN(std::hypot(start.x() - middle.x(), start.y() - middle.y()), radius, 1e-6);
    // closed, and clockwise: a quarter of the way round it is at three o'clock
    COMPARE_WITHIN(path.cubics.last().anchor1X, start.x(), 1e-9);
    COMPARE_WITHIN(path.cubics.last().anchor1Y, start.y(), 1e-9);
    COMPARE_WITHIN(path.length(), 2 * pi * radius, 0.02);
    const QList<CubicBezier> quarter = path.segment(0.0, path.length() / 4);
    COMPARE_WITHIN(clockAngle(middle, quarter.last().anchor1()), 90.0, 0.05);

    // laid twice it is twice as long and has the same box
    const ClosedPath twice = ClosedPath::fromCubics(circle.cubics(), circle.center(), true, 44.0,
                                                    44.0, { 24.0, 24.0 });
    QCOMPARE(twice.cubics.size(), 2 * path.cubics.size());
    COMPARE_WITHIN(twice.length(), 2 * path.length(), 1e-9);
    COMPARE_WITHIN(twice.cubics.first().anchor0X, start.x(), 1e-9);
    COMPARE_WITHIN(twice.cubics.at(path.cubics.size()).anchor0X, start.x(), 1e-9);

    // the star begins at twelve o'clock too, at one of its tips
    const RoundedPolygon star = circularWavePolygon(9);
    const ClosedPath wave = ClosedPath::fromCubics(star.cubics(), star.center(), false, 44.0,
                                                   44.0, { 24.0, 24.0 });
    COMPARE_WITHIN(wave.boundsCenter.x(), 24.0, 1e-9);
    COMPARE_WITHIN(wave.boundsCenter.y(), 24.0, 1e-9);
    const QPointF waveMiddle = middleOf(wave);
    const QPointF tip = wave.cubics.first().anchor0();
    COMPARE_WITHIN(clockAngle(waveMiddle, tip), 0.0, 1e-3);
    double greatest = 0.0;
    for (const CubicBezier &cubic : wave.cubics) {
        greatest = std::max(greatest, std::hypot(cubic.anchor1X - waveMiddle.x(),
                                                 cubic.anchor1Y - waveMiddle.y()));
    }
    COMPARE_WITHIN(std::hypot(tip.x() - waveMiddle.x(), tip.y() - waveMiddle.y()), greatest,
                   1e-6);
    // the wave is longer than the circle
    QVERIFY(wave.length() > path.length() * 1.01);
}

void tst_WavyProgressGeometry::closedPathSegment()
{
    const RoundedPolygon circle = circularTrackPolygon(9);
    const ClosedPath path = ClosedPath::fromCubics(circle.cubics(), circle.center(), false,
                                                   44.0, 44.0, { 24.0, 24.0 });
    const QPointF middle = middleOf(path);
    const double length = path.length();
    // PathMeasure.getSegment gives nothing unless start < stop
    QVERIFY(path.segment(10.0, 10.0).isEmpty());
    QVERIFY(path.segment(20.0, 10.0).isEmpty());
    QVERIFY(path.segment(length, length + 5).isEmpty());
    // and keeps both in the path
    const QList<CubicBezier> all = path.segment(-5.0, length + 5.0);
    // every curve that has a length: one of none is no part of what is measured
    qsizetype curves = 0;
    for (const CubicBezier &cubic : path.cubics)
        curves += cubicLengthTo(cubic) > 0.0 ? 1 : 0;
    QCOMPARE(all.size(), curves);
    QCOMPARE(all.first().anchor0(), path.cubics.first().anchor0());

    // a piece from within one curve to within another: its ends are that far along, on the
    // circle, at the angles the lengths are
    const double from = length * 0.1;
    const double to = length * 0.45;
    const QList<CubicBezier> piece = path.segment(from, to);
    QVERIFY(!piece.isEmpty());
    for (qsizetype i = 1; i < piece.size(); ++i)
        QCOMPARE(piece.at(i).anchor0(), piece.at(i - 1).anchor1());
    COMPARE_WITHIN(clockAngle(middle, piece.first().anchor0()), 36.0, 0.05);
    COMPARE_WITHIN(clockAngle(middle, piece.last().anchor1()), 162.0, 0.05);
    double pieceLength = 0.0;
    for (const CubicBezier &cubic : piece)
        pieceLength += cubicLengthTo(cubic);
    COMPARE_WITHIN(pieceLength, to - from, 1e-6);

    // a piece within one curve
    qsizetype longest = 0;
    for (qsizetype i = 1; i < path.cubics.size(); ++i) {
        if (cubicLengthTo(path.cubics.at(i)) > cubicLengthTo(path.cubics.at(longest)))
            longest = i;
    }
    const double before = longest > 0 ? path.lengths.at(longest - 1) : 0.0;
    const double own = path.lengths.at(longest) - before;
    const QList<CubicBezier> within = path.segment(before + own * 0.25, before + own * 0.5);
    QCOMPARE(within.size(), 1);
    COMPARE_WITHIN(cubicLengthTo(within.first()), own * 0.25, 1e-6);
}

void tst_WavyProgressGeometry::circularCircle_data()
{
    QTest::addColumn<double>("progress");
    QTest::addColumn<bool>("motion");
    // the angles at which the progress and the track end, in degrees from twelve o'clock,
    // clockwise; -1 where there is none
    QTest::addColumn<double>("progressEnd");
    QTest::addColumn<double>("trackStart");
    QTest::addColumn<double>("trackEnd");

    // The gap is min(length of the progress, 4) and the inset min(that length, 2), so the
    // track begins 2 * 2 + 4 = 8 after the progress and ends as far before twelve o'clock
    // (CW:1204-1209, 1249-1250): that share of the circumference in degrees
    const double spacing = 8.0 / (2 * pi * 44.0 * unitRadius()) * 360;
    QTest::newRow("0: the whole track") << 0.0 << true << -1.0 << 0.0 << 360.0;
    QTest::newRow("0.25") << 0.25 << true << 90.0 << 90.0 + spacing << 360.0 - spacing;
    QTest::newRow("0.25, a wave that stands") << 0.25 << false << 90.0 << 90.0 + spacing
                                              << 360.0 - spacing;
    QTest::newRow("0.6") << 0.6 << true << 216.0 << 216.0 + spacing << 360.0 - spacing;
    // 0.01 of the way: gap and inset are no more than the progress is long, three times its
    // 3.6 degrees
    QTest::newRow("0.01: gap and inset no longer than the progress")
            << 0.01 << true << 3.6 << 3.6 + 3 * 3.6 << 360.0 - 3 * 3.6;
    // no room for a track: 324 degrees and the spacing are beyond 360 less the spacing
    QTest::newRow("0.9: no track") << 0.9 << true << 324.0 << -1.0 << -1.0;
    QTest::newRow("1") << 1.0 << true << 360.0 << -1.0 << -1.0;
}

void tst_WavyProgressGeometry::circularCircle()
{
    QFETCH(double, progress);
    QFETCH(bool, motion);
    QFETCH(double, progressEnd);
    QFETCH(double, trackStart);
    QFETCH(double, trackEnd);

    const double radius = 44.0 * unitRadius();
    CircularWave wave;
    wave.update(circularInput(progress, 0.0, 0.0, motion), false);
    QCOMPARE(wave.vertexCount(), 9);
    QVERIFY(!wave.hasMorph());
    COMPARE_WITHIN(wave.progressLength(), 2 * pi * radius, 0.02);
    // the path of a wave that may move is laid twice (CW:1131-1136)
    COMPARE_WITHIN(wave.fullProgress().length(), (motion ? 2 : 1) * wave.progressLength(), 1e-9);
    const QPointF middle = middleOf(wave.fullTrack());
    COMPARE_WITHIN(middleOf(wave.fullProgress(), motion).x(), middle.x(), 1e-6);

    const QList<CubicBezier> drawn = wave.progress();
    if (progressEnd < 0) {
        QVERIFY(drawn.isEmpty());
    } else {
        QVERIFY(!drawn.isEmpty());
        COMPARE_WITHIN(clockAngle(middle, drawn.first().anchor0()), 0.0, 0.05);
        double end = clockAngle(middle, drawn.last().anchor1());
        if (progressEnd == 360.0 && end < 1.0)
            end += 360;
        COMPARE_WITHIN(end, progressEnd, 0.05);
        for (const CubicBezier &cubic : drawn) {
            COMPARE_WITHIN(std::hypot(cubic.anchor1X - middle.x(), cubic.anchor1Y - middle.y()),
                           radius, 0.01);
        }
    }
    const QList<CubicBezier> track = wave.track();
    if (trackStart < 0) {
        QVERIFY(track.isEmpty());
    } else {
        QVERIFY(!track.isEmpty());
        COMPARE_WITHIN(clockAngle(middle, track.first().anchor0()), trackStart, 0.05);
        double end = clockAngle(middle, track.last().anchor1());
        if (trackEnd == 360.0 && end < 1.0)
            end += 360;
        COMPARE_WITHIN(end, trackEnd, 0.05);
    }
}

// the least and the greatest distance of a path from its middle, at 720 points along it
static std::pair<double, double> reach(const ClosedPath &path, bool laidTwice = false)
{
    const QPointF middle = middleOf(path, laidTwice);
    const double round = laidTwice ? path.length() / 2 : path.length();
    double least = 1e9;
    double greatest = 0.0;
    for (int i = 1; i <= 720; ++i) {
        const QPointF point = path.segment(0.0, round * i / 720).last().anchor1();
        const double distance = std::hypot(point.x() - middle.x(), point.y() - middle.y());
        least = std::min(least, distance);
        greatest = std::max(greatest, distance);
    }
    return { least, greatest };
}

// With the amplitude 1 and no morph the wave is the star (CW:1399-1400): nine waves in the
// box that the stroke leaves, and the track stays the circle
void tst_WavyProgressGeometry::circularStar()
{
    CircularWave wave;
    wave.update(circularInput(1.0, 1.0, 0.0, false), false);
    QVERIFY(!wave.hasMorph());
    QVERIFY(!wave.progress().isEmpty());
    const QPointF middle = middleOf(wave.fullProgress());
    COMPARE_WITHIN(clockAngle(middle, wave.progress().first().anchor0()), 0.0, 1e-3);
    const auto [least, greatest] = reach(wave.fullProgress());
    // The tips reach nearly as far as the box, 22 from the middle. The star's inner radius
    // is 0.75 of the outer one, a difference of 5.5 here, of which the rounding of its
    // corners leaves about 2.5 between the tips and the valleys of the wave (CW:1351-1353)
    // The numbers are those of the star that the part polygon makes of the origin's
    // arguments (CW:1348-1355; that part is tested against the original), in the box of 44:
    // its tips 21.481 from its middle and its valleys 19.004
    COMPARE_WITHIN(greatest, 21.481, 2e-3);
    COMPARE_WITHIN(least, 19.004, 2e-3);
    QVERIFY(wave.progressLength() > wave.fullTrack().length() * 1.01);
    // every point of it within the box, its control points too
    for (const CubicBezier &cubic : wave.fullProgress().cubics) {
        for (const QPointF point : { cubic.control0(), cubic.control1(), cubic.anchor1() }) {
            QVERIFY(point.x() >= 2.0 - 1e-9 && point.x() <= 46.0 + 1e-9);
            QVERIFY(point.y() >= 2.0 - 1e-9 && point.y() <= 46.0 + 1e-9);
        }
    }

    // Half of it ends opposite its beginning, and the track follows by the lengths of the
    // circle (CW:1249-1250)
    wave.update(circularInput(0.5, 1.0, 0.0, false), false);
    const QPointF trackMiddle = middleOf(wave.fullTrack());
    const double spacing = 8.0 / wave.fullTrack().length() * 360;
    COMPARE_WITHIN(clockAngle(middle, wave.progress().last().anchor1()), 180.0, 0.05);
    COMPARE_WITHIN(clockAngle(trackMiddle, wave.track().first().anchor0()), 180.0 + spacing,
                   0.05);
    COMPARE_WITHIN(clockAngle(trackMiddle, wave.track().last().anchor1()), 360.0 - spacing,
                   0.05);
}

// The wave is moved by cutting the piece further along the path laid twice and turning it
// back by the same share of a turn (CW:1214-1239). After one wave, a ninth of the way, the
// picture is that of the beginning.
void tst_WavyProgressGeometry::circularWaveMovesByAWave()
{
    CircularWave still;
    still.update(circularInput(0.5, 1.0, 0.0), false);
    CircularWave moved;
    moved.update(circularInput(0.5, 1.0, 1.0 / 9), false);
    const QList<CubicBezier> a = still.progress();
    const QList<CubicBezier> b = moved.progress();
    QVERIFY(!a.isEmpty());
    QVERIFY(!b.isEmpty());
    // The turn is around the middle of the box, which is not quite the middle of the star,
    // so the two pictures differ by a little
    // by what a turn of 40 degrees moves a point that far from its pivot: 2 d sin 20
    const QPointF starMiddle = middleOf(still.fullProgress(), true);
    const QPointF pivot = still.fullProgress().boundsCenter;
    const double apart = 2 * std::hypot(starMiddle.x() - pivot.x(), starMiddle.y() - pivot.y())
            * std::sin(20 * pi / 180);
    QVERIFY2(apart > 0.05 && apart < 0.08, qPrintable(QString::number(apart)));
    COMPARE_WITHIN(std::hypot(b.first().anchor0X - a.first().anchor0X,
                              b.first().anchor0Y - a.first().anchor0Y),
                   apart, 2e-3);
    COMPARE_WITHIN(std::hypot(b.last().anchor1X - a.last().anchor1X,
                              b.last().anchor1Y - a.last().anchor1Y),
                   apart, 2e-3);

    // half a wave on, the piece begins in a valley: nearer to the middle, at the same angle
    CircularWave half;
    half.update(circularInput(0.5, 1.0, 0.5 / 9), false);
    const QPointF middle = middleOf(still.fullProgress(), true);
    const QPointF start = half.progress().first().anchor0();
    COMPARE_WITHIN(clockAngle(middle, start), 0.0, 2.0);
    QVERIFY(std::hypot(start.x() - middle.x(), start.y() - middle.y())
            < std::hypot(a.first().anchor0X - middle.x(), a.first().anchor0Y - middle.y()) - 2.0);

    // a wave that stands is not laid twice and ignores the offset
    CircularWave standing;
    standing.update(circularInput(0.5, 1.0, 0.3, false), false);
    CircularWave reference;
    reference.update(circularInput(0.5, 1.0, 0.0, false), false);
    QVERIFY(!standing.progress().isEmpty());
    QCOMPARE(standing.progress(), reference.progress());
    QCOMPARE(standing.fullProgress().cubics.size() * 2, still.fullProgress().cubics.size());
}

// With a morph the wave is drawn from it at every amplitude (CW:1385-1394): at 0 it is the
// circle, at 1 the star, and between them it lies between
void tst_WavyProgressGeometry::circularMorph()
{
    const double radius = 44.0 * unitRadius();
    CircularWave wave;
    wave.update(circularInput(1.0, 0.0), true);
    QVERIFY(wave.hasMorph());
    COMPARE_WITHIN(reach(wave.fullProgress(), true).first, radius, 0.05);
    COMPARE_WITHIN(reach(wave.fullProgress(), true).second, radius, 0.05);
    COMPARE_WITHIN(wave.progressLength(), 2 * pi * radius, 0.05);
    wave.update(circularInput(1.0, 0.5), true);
    const double between =
            reach(wave.fullProgress(), true).second - reach(wave.fullProgress(), true).first;
    wave.update(circularInput(1.0, 1.0), true);
    const double star =
            reach(wave.fullProgress(), true).second - reach(wave.fullProgress(), true).first;
    // the star's 21.481 - 19.004 (circularStar), and about half of it half way
    COMPARE_WITHIN(star, 2.477, 3e-3);
    QVERIFY2(between > 1.1 && between < 1.4,
             qPrintable(QStringLiteral("%1 %2").arg(star).arg(between)));
    COMPARE_WITHIN(clockAngle(middleOf(wave.fullProgress(), true),
                              wave.progress().first().anchor0()),
                   0.0, 1.0);
    // the morph stays although it is no longer asked for (CW:1330-1336)
    wave.update(circularInput(1.0, 1.0), false);
    QVERIFY(wave.hasMorph());

    // another number of waves makes its shapes and its morph anew
    CircularInput longer = circularInput(1.0, 1.0);
    longer.wavelength = 25.0; // round(138.23 / 25) = 6
    wave.update(longer, false);
    QCOMPARE(wave.vertexCount(), 6);
    CircularWave fresh;
    fresh.update(longer, true);
    COMPARE_WITHIN(wave.progressLength(), fresh.progressLength(), 1e-6);
}

// processPath scales the two axes apart (CW:1113-1114): in an oblong the circle is an
// ellipse in the box the stroke leaves
void tst_WavyProgressGeometry::circularInAnOblong()
{
    CircularInput input = circularInput(1.0, 0.0);
    input.width = 96.0;
    CircularWave wave;
    wave.update(input, false);
    QCOMPARE(wave.vertexCount(), 9);
    double left = 1e9, right = 0.0, top = 1e9, bottom = 0.0;
    const ClosedPath &path = wave.fullProgress();
    for (int i = 1; i <= 720; ++i) {
        // laid twice: once round is half of it
        const QPointF point = path.segment(0.0, path.length() / 2 * i / 720).last().anchor1();
        left = std::min(left, point.x());
        right = std::max(right, point.x());
        top = std::min(top, point.y());
        bottom = std::max(bottom, point.y());
    }
    // 92 wide and 44 high, each less what the circle is smaller than its box
    COMPARE_WITHIN(right - left, 92.0 * 2 * unitRadius(), 0.3);
    COMPARE_WITHIN(bottom - top, 44.0 * 2 * unitRadius(), 0.3);
    COMPARE_WITHIN((left + right) / 2, 48.0, 0.5);
    COMPARE_WITHIN((top + bottom) / 2, 24.0, 0.5);
}

void tst_WavyProgressGeometry::svgPaths()
{
    const Quad quad { { 0, 0 }, { 10, 6.25 }, { 20, 0 } };
    const Quad next { { 20, 0 }, { 30, -6 }, { 40, 0 } };
    QCOMPARE(svgPath(QList<QList<Quad>> { { quad, next }, {}, { quad } }),
             QStringLiteral("M0 0Q10 6.25 20 0Q30 -6 40 0M0 0Q10 6.25 20 0"));
    QCOMPARE(svgPath(QList<QList<Quad>> {}), QString());
    QCOMPARE(svgPath(QList<QLineF> { QLineF(238, 5, 128, 5), QLineF(16, 5, 2.5, 5) }),
             QStringLiteral("M238 5L128 5M16 5L2.5 5"));
    QCOMPARE(svgPath(QList<QLineF> {}), QString());
    const CubicBezier cubic = CubicBezier::fromPoints({ 1, 2 }, { 3, 4 }, { 5, 6 }, { 7, 8.125 });
    const CubicBezier after = CubicBezier::fromPoints({ 7, 8.125 }, { 1, 1 }, { 2, 2 }, { 3, 3 });
    QCOMPARE(svgPath(QList<CubicBezier> { cubic, after }),
             QStringLiteral("M1 2C3 4 5 6 7 8.125C1 1 2 2 3 3"));
    QCOMPARE(svgPath(QList<CubicBezier> {}), QString());
    // four decimals, without zeros at the end
    QCOMPARE(svgPath(QList<QLineF> { QLineF(1.23456789, 0.5, -0.00001, 2) }),
             QStringLiteral("M1.2346 0.5L0 2"));
}

QTEST_APPLESS_MAIN(tst_WavyProgressGeometry)

#include "tst_wavyprogressgeometry.moc"
