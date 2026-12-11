// SPDX-License-Identifier: BSD-3-Clause
#include "progress/progressmotion.h"

#include <QtTest/QSignalSpy>
#include <QtTest/QTest>

#include <cmath>

using Material3::CircularProgressMotion;
using Material3::Cubic;
using Material3::LinearProgressMotion;
using namespace Material3::ProgressMotion;

// The progress indicators as numbers: the constants of the source, the lines of the linear
// indicator against the rectangles the reference measured on the original, and the arc of
// the circular one against the source's formulas.
class tst_ProgressMotion : public QObject
{
    Q_OBJECT

private slots:
    void constants();
    void curves();
    void linearDeterminate_data();
    void linearDeterminate();
    void linearAgainstReference_data();
    void linearAgainstReference();
    void linearTrackIsWhatTheLinesLeave_data();
    void linearTrackIsWhatTheLinesLeave();
    void linearRepeats();
    void circularDeterminate_data();
    void circularDeterminate();
    void circularAtAMoment_data();
    void circularAtAMoment();
    void circularRepeats();
    void circularIsContinuous();
    void linearObject();
    void circularObject();
    void linearInputsNotify();
    void circularInputsNotify();
};

static bool near(double a, double b, double tolerance = 1e-12)
{
    return std::abs(a - b) <= tolerance;
}

void tst_ProgressMotion::constants()
{
    QCOMPARE(linearCycle, 1800); // progress_indicator.dart:25
    QCOMPARE(circularCycle, 1333 * 2222); // progress_indicator.dart:28
    QCOMPARE(circularPathCycle, 1333); // progress_indicator.dart:1089
    QCOMPARE(circularRotationCycle, 2222); // progress_indicator.dart:1090
}

static void compareCubic(const Cubic &curve, double a, double b, double c, double d)
{
    QCOMPARE(curve.a, a);
    QCOMPARE(curve.b, b);
    QCOMPARE(curve.c, c);
    QCOMPARE(curve.d, d);
}

void tst_ProgressMotion::curves()
{
    compareCubic(line1HeadCurve, 0.2, 0.0, 0.8, 1.0); // progress_indicator.dart:194
    compareCubic(line1TailCurve, 0.4, 0.0, 1.0, 1.0); // progress_indicator.dart:199
    compareCubic(line2HeadCurve, 0.0, 0.0, 0.65, 1.0); // progress_indicator.dart:204
    compareCubic(line2TailCurve, 0.10, 0.0, 0.45, 1.0); // progress_indicator.dart:209
    compareCubic(fastOutSlowIn, 0.4, 0.0, 0.2, 1.0); // flutter: animation/curves.dart:1867

    // Interval (flutter: animation/curves.dart:176-187): 0 before, 1 after, the curve
    // between
    QCOMPARE(interval(0.1, 0.25, 0.75, fastOutSlowIn), 0.0);
    QCOMPARE(interval(0.25, 0.25, 0.75, fastOutSlowIn), 0.0);
    QCOMPARE(interval(0.5, 0.25, 0.75, fastOutSlowIn), fastOutSlowIn.transform(0.5));
    QCOMPARE(interval(0.75, 0.25, 0.75, fastOutSlowIn), 1.0);
    QCOMPARE(interval(0.9, 0.25, 0.75, fastOutSlowIn), 1.0);

    // SawTooth (flutter: animation/curves.dart:138-141)
    QCOMPARE(sawTooth(0.0, 4), 0.0);
    QCOMPARE(sawTooth(0.125, 4), 0.5);
    QCOMPARE(sawTooth(0.25, 4), 0.0);
    QCOMPARE(sawTooth(0.875, 4), 0.5);
    // the end of the time is given back as it is (flutter: animation/curves.dart:92-96)
    QCOMPARE(sawTooth(1.0, 4), 1.0);
}

void tst_ProgressMotion::linearDeterminate_data()
{
    QTest::addColumn<double>("position");
    QTest::addColumn<double>("end");

    QTest::newRow("0") << 0.0 << 0.0;
    QTest::newRow("0.25") << 0.25 << 0.25;
    QTest::newRow("0.5") << 0.5 << 0.5;
    QTest::newRow("1") << 1.0 << 1.0;
    // clampDouble(value, 0.0, 1.0) (progress_indicator.dart:265)
    QTest::newRow("below") << -0.5 << 0.0;
    QTest::newRow("above") << 1.5 << 1.0;
}

void tst_ProgressMotion::linearDeterminate()
{
    QFETCH(double, position);
    QFETCH(double, end);
    const LinearSpans spans = Material3::ProgressMotion::linearDeterminate(position);
    // the whole track under the line (progress_indicator.dart:269-276)
    QCOMPARE(spans.trackBeforeLine1.start, 0.0);
    QCOMPARE(spans.trackBeforeLine1.end, 1.0);
    QCOMPARE(spans.line1.start, 0.0);
    QCOMPARE(spans.line1.end, end);
    // no line at 0 (progress_indicator.dart:284)
    QCOMPARE(spans.line1.isEmpty(), end == 0.0);
    QVERIFY(spans.trackBetweenLines.isEmpty());
    QVERIFY(spans.line2.isEmpty());
    QVERIFY(spans.trackAfterLine2.isEmpty());
}

void tst_ProgressMotion::linearAgainstReference_data()
{
    QTest::addColumn<double>("milliseconds");
    QTest::addColumn<bool>("secondLine");
    QTest::addColumn<double>("x"); // of the line, from the left end of the bar
    QTest::addColumn<double>("width");

    // The rectangles of the parts indicator and indicator_2 in
    // tools/golden/reference/linear_progress/indeterminate.indeterminate-<ms>.macos.light.json,
    // less the bar's x of 20. The bar is 200 wide. Each file lists one line only: the other
    // one is not painted at that moment.
    QTest::newRow("300 ms") << 300.0 << false << 0.0 << 75.042;
    QTest::newRow("700 ms") << 700.0 << false << 62.733 << 132.324;
    QTest::newRow("1200 ms") << 1200.0 << true << 0.0 << 95.899;
    QTest::newRow("1500 ms") << 1500.0 << true << 128.924 << 65.09;
}

void tst_ProgressMotion::linearAgainstReference()
{
    QFETCH(double, milliseconds);
    QFETCH(bool, secondLine);
    QFETCH(double, x);
    QFETCH(double, width);
    const LinearSpans spans = linearIndeterminate(milliseconds);
    const Span painted = secondLine ? spans.line2 : spans.line1;
    const Span other = secondLine ? spans.line1 : spans.line2;
    // the reference has three decimals
    const double tolerance = 0.00051;
    QVERIFY2(near(painted.start * 200.0, x, tolerance),
             qPrintable(QString::number(painted.start * 200.0, 'f', 6)));
    QVERIFY2(near((painted.end - painted.start) * 200.0, width, 2 * tolerance),
             qPrintable(QString::number((painted.end - painted.start) * 200.0, 'f', 6)));
    QVERIFY(other.isEmpty());
}

void tst_ProgressMotion::linearTrackIsWhatTheLinesLeave_data()
{
    QTest::addColumn<double>("milliseconds");

    for (int milliseconds = 0; milliseconds < 1800; milliseconds += 25)
        QTest::addRow("%d ms", milliseconds) << double(milliseconds);
}

// Without a track gap the pieces of the track and the lines lie end to end and fill the
// bar (progress_indicator.dart:299-350).
void tst_ProgressMotion::linearTrackIsWhatTheLinesLeave()
{
    QFETCH(double, milliseconds);
    const LinearSpans spans = linearIndeterminate(milliseconds);
    // from the start of the bar: the track after line 2, line 2, the track between the
    // lines, line 1, the track before line 1
    double at = 0.0;
    for (const Span &span : { spans.trackAfterLine2, spans.line2, spans.trackBetweenLines,
                              spans.line1, spans.trackBeforeLine1 }) {
        if (span.isEmpty())
            continue;
        QCOMPARE(span.start, at);
        QVERIFY(span.end <= 1.0);
        at = span.end;
    }
    QCOMPARE(at, 1.0);
}

void tst_ProgressMotion::linearRepeats()
{
    // at the start nothing but the track
    const LinearSpans start = linearIndeterminate(0.0);
    QVERIFY(start.line1.isEmpty());
    QVERIFY(start.line2.isEmpty());
    QCOMPARE(start.trackBeforeLine1.start, 0.0);
    QCOMPARE(start.trackBeforeLine1.end, 1.0);

    QVERIFY(linearIndeterminate(1800.0) == start);
    const LinearSpans later = linearIndeterminate(1800.0 * 7 + 300.0);
    QVERIFY(near(later.line1.end, linearIndeterminate(300.0).line1.end, 1e-9));
    // a time before the start counts as the start
    QVERIFY(linearIndeterminate(-5.0) == start);
}

void tst_ProgressMotion::circularDeterminate_data()
{
    QTest::addColumn<double>("position");
    QTest::addColumn<double>("sweep");

    // clampDouble(value, 0.0, 1.0) * (2 pi - 0.001) (progress_indicator.dart:699-700, 721)
    QTest::newRow("0") << 0.0 << 0.0;
    QTest::newRow("0.25") << 0.25 << 1.5705463267948965;
    QTest::newRow("0.5") << 0.5 << 3.141092653589793;
    QTest::newRow("1") << 1.0 << 6.282185307179586;
    QTest::newRow("below") << -1.0 << 0.0;
    QTest::newRow("above") << 3.0 << 6.282185307179586;
}

void tst_ProgressMotion::circularDeterminate()
{
    QFETCH(double, position);
    QFETCH(double, sweep);
    const Arc arc = Material3::ProgressMotion::circularDeterminate(position);
    QCOMPARE(arc.start, -M_PI / 2.0); // progress_indicator.dart:722
    QVERIFY2(near(arc.sweep, sweep), qPrintable(QString::number(arc.sweep, 'f', 15)));
}

void tst_ProgressMotion::circularAtAMoment_data()
{
    QTest::addColumn<double>("milliseconds");
    QTest::addColumn<double>("start");
    QTest::addColumn<double>("sweep");

    // Computed from the source's formulas (progress_indicator.dart:693-701, 1089-1101) by
    // a second implementation, with the framework's Cubic.transform and its error bound:
    // v = (ms / (1333 * 2222)) % 1, p = SawTooth(2222)(v), r = SawTooth(1333)(v),
    // head = Interval(0, 0.5, fastOutSlowIn)(p), tail = Interval(0.5, 1, fastOutSlowIn)(p),
    // start = -pi/2 + tail * 3/2 pi + r * 2 pi + p * pi/2,
    // sweep = max(head * 3/2 pi - tail * 3/2 pi, 0.001).
    QTest::newRow("0 ms") << 0.0 << -1.5707963267948966 << 0.001;
    // the four time points of the reference scenes circular_progress/indeterminate
    QTest::newRow("200 ms") << 200.0 << -0.7695747262141496 << 1.7279613845275397;
    QTest::newRow("500 ms") << 500.0 << 0.43225767465697107 << 4.52182126629162;
    QTest::newRow("800 ms") << 800.0 << 2.269623821202429 << 4.076855234710353;
    QTest::newRow("1100 ms") << 1100.0 << 7.130118370894715 << 0.418193085889186;
    // the arc's cycle begins again, the turn goes on
    QTest::newRow("1333 ms") << 1333.0 << 2.198549314280886 << 0.001;
    QTest::newRow("2000 ms") << 2000.0 << 4.870636825693188 << 4.712375506909179;
    // the turn begins again, the arc's cycle goes on
    QTest::newRow("2222 ms") << 2222.0 << 1.639899616467531 << 2.549283385599879;
    QTest::newRow("5000 ms") << 5000.0 << 4.847541224464515 << 1.0458318489000913;
}

void tst_ProgressMotion::circularAtAMoment()
{
    QFETCH(double, milliseconds);
    QFETCH(double, start);
    QFETCH(double, sweep);
    const Arc arc = circularIndeterminate(milliseconds);
    QVERIFY2(near(arc.start, start, 1e-9), qPrintable(QString::number(arc.start, 'f', 15)));
    QVERIFY2(near(arc.sweep, sweep, 1e-9), qPrintable(QString::number(arc.sweep, 'f', 15)));
}

void tst_ProgressMotion::circularRepeats()
{
    const Arc start = circularIndeterminate(0.0);
    const Arc again = circularIndeterminate(double(circularCycle));
    QCOMPARE(again.start, start.start);
    QCOMPARE(again.sweep, start.sweep);
    const Arc later = circularIndeterminate(double(circularCycle) + 200.0);
    QVERIFY(near(later.start, circularIndeterminate(200.0).start, 1e-6));
    QVERIFY(near(later.sweep, circularIndeterminate(200.0).sweep, 1e-6));
    const Arc before = circularIndeterminate(-5.0);
    QCOMPARE(before.start, start.start);
}

// The two ends of the arc move without a jump, across the ends of the arc's cycle and of
// the turn as well: a whole turn more or less is the same place.
void tst_ProgressMotion::circularIsContinuous()
{
    const auto distance = [](double a, double b) {
        return std::abs(std::remainder(a - b, 2.0 * M_PI));
    };
    Arc last = circularIndeterminate(0.0);
    for (int milliseconds = 1; milliseconds <= 3 * 2222; ++milliseconds) {
        const Arc arc = circularIndeterminate(milliseconds);
        // at most 0.03 rad in a millisecond; the curve is computed with the source's error
        // bound of 0.001, which can add 0.01
        QVERIFY2(distance(arc.start, last.start) < 0.05, qPrintable(QString::number(milliseconds)));
        QVERIFY2(distance(arc.start + arc.sweep, last.start + last.sweep) < 0.05,
                 qPrintable(QString::number(milliseconds)));
        QVERIFY(arc.sweep >= 0.001);
        // never more than three quarters of the circle
        QVERIFY(arc.sweep <= 1.5 * M_PI + 1e-9);
        last = arc;
    }
}

void tst_ProgressMotion::linearObject()
{
    LinearProgressMotion motion;
    QSignalSpy spy(&motion, &LinearProgressMotion::spansChanged);
    // determinate at 0: the track alone
    QCOMPARE(motion.trackBeforeLine1(), QPointF(0.0, 1.0));
    QCOMPARE(motion.line1(), QPointF());
    QCOMPARE(motion.line2(), QPointF());

    motion.setPosition(0.25);
    QCOMPARE(spy.count(), 1);
    QCOMPARE(motion.line1(), QPointF(0.0, 0.25));
    QCOMPARE(motion.trackBeforeLine1(), QPointF(0.0, 1.0));
    // the clock means nothing while there is a value
    motion.setClock(700.0);
    QCOMPARE(spy.count(), 1);
    QCOMPARE(motion.line1(), QPointF(0.0, 0.25));

    motion.setIndeterminate(true);
    QCOMPARE(spy.count(), 2);
    const LinearSpans spans = linearIndeterminate(700.0);
    QCOMPARE(motion.line1(), QPointF(spans.line1.start, spans.line1.end));
    QCOMPARE(motion.trackBeforeLine1(),
             QPointF(spans.trackBeforeLine1.start, spans.trackBeforeLine1.end));
    QCOMPARE(motion.trackBetweenLines(), QPointF(0.0, spans.line1.start));
    QCOMPARE(motion.line2(), QPointF());
    QCOMPARE(motion.trackAfterLine2(), QPointF());
    // and the position means nothing without one
    motion.setPosition(0.75);
    QCOMPARE(spy.count(), 2);

    motion.setClock(1500.0);
    QCOMPARE(spy.count(), 3);
    QCOMPARE(motion.line1(), QPointF());
    QVERIFY(motion.line2().y() > motion.line2().x());
    QCOMPARE(motion.trackAfterLine2(), QPointF(0.0, motion.line2().x()));

    motion.setIndeterminate(false);
    QCOMPARE(motion.line1(), QPointF(0.0, 0.75));
    QCOMPARE(motion.line2(), QPointF());
}

void tst_ProgressMotion::circularObject()
{
    CircularProgressMotion motion;
    QSignalSpy spy(&motion, &CircularProgressMotion::arcChanged);
    // degrees, from twelve o'clock
    QCOMPARE(motion.startAngle(), -90.0);
    QCOMPARE(motion.sweepAngle(), 0.0);

    motion.setPosition(0.5);
    QCOMPARE(spy.count(), 1);
    QCOMPARE(motion.startAngle(), -90.0);
    // half of a turn less 0.001 rad
    QVERIFY(near(motion.sweepAngle(), 180.0 - 0.0005 * 180.0 / M_PI, 1e-9));
    motion.setClock(500.0);
    QCOMPARE(spy.count(), 1);

    motion.setIndeterminate(true);
    QCOMPARE(spy.count(), 2);
    QVERIFY(near(motion.startAngle(), 24.766540419983485, 1e-7));
    QVERIFY(near(motion.sweepAngle(), 259.08127427101135, 1e-7));
    motion.setPosition(0.75);
    QCOMPARE(spy.count(), 2);
    motion.setClock(800.0);
    QCOMPARE(spy.count(), 3);
    QVERIFY(near(motion.startAngle(), 130.03986603725374, 1e-7));
}

// Each input has its own change signal, emitted when its value changes, also when what is
// drawn stays the same: the position while indeterminate, a position beyond 1, which is
// drawn as 1, and the clock while there is a value. A binding on an input follows it.
template <typename Motion, typename DrawnSignal>
static void verifyInputsNotify(DrawnSignal drawnChanged)
{
    Motion motion;
    QSignalSpy drawn(&motion, drawnChanged);
    QSignalSpy position(&motion, &Motion::positionChanged);
    QSignalSpy clock(&motion, &Motion::clockChanged);
    QSignalSpy indeterminate(&motion, &Motion::indeterminateChanged);
    QVERIFY(position.isValid());
    QVERIFY(clock.isValid());
    QVERIFY(indeterminate.isValid());

    // a position beyond 1 is drawn as 1: the second changes nothing drawn
    motion.setPosition(1.5);
    QCOMPARE(position.count(), 1);
    QCOMPARE(drawn.count(), 1);
    motion.setPosition(2.0);
    QCOMPARE(position.count(), 2);
    QCOMPARE(drawn.count(), 1);
    QCOMPARE(motion.position(), 2.0);
    // the same value again: nothing
    motion.setPosition(2.0);
    QCOMPARE(position.count(), 2);

    // the clock while there is a value
    motion.setClock(700.0);
    QCOMPARE(clock.count(), 1);
    QCOMPARE(drawn.count(), 1);

    motion.setIndeterminate(true);
    QCOMPARE(indeterminate.count(), 1);
    QCOMPARE(drawn.count(), 2);
    // the position while indeterminate
    motion.setPosition(0.3);
    motion.setPosition(0.6);
    QCOMPARE(position.count(), 4);
    QCOMPARE(drawn.count(), 2);
    motion.setIndeterminate(true);
    QCOMPARE(indeterminate.count(), 1);
}

void tst_ProgressMotion::linearInputsNotify()
{
    verifyInputsNotify<LinearProgressMotion>(&LinearProgressMotion::spansChanged);
}

void tst_ProgressMotion::circularInputsNotify()
{
    verifyInputsNotify<CircularProgressMotion>(&CircularProgressMotion::arcChanged);
}

QTEST_GUILESS_MAIN(tst_ProgressMotion)
#include "tst_progressmotion.moc"
