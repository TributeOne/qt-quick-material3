// SPDX-License-Identifier: BSD-3-Clause
#include "wavyprogress/wavyprogressmotion.h"

#include <QtTest/QSignalSpy>
#include <QtTest/QTest>

#include <cmath>

using Material3::CircularWavyProgressMotion;
using Material3::LinearWavyProgressMotion;
using Material3::WavyProgressMotionBase;
using namespace Material3::WavyProgressMotion;

// What moves in the wavy progress indicators (wavyprogressmotion.h), against the origin's
// animation specs: compose material3: ProgressIndicator.kt:930-1076 (PI),
// WavyProgressIndicator.kt:490-512 (WP) and the nodes of
// internal/LinearWavyProgressModifiers.kt (LW) and internal/CircularWavyProgressModifiers.kt
// (CW), with what keyframes, a tween and a cubic easing are at a time in compose animation
// core 1.12.0.
//
// The expected values that are no round numbers are what a transliteration of those specs
// into Python gives, with the cubic easing solved by bisection in 80 steps. Two of them were
// computed by hand: the linear indicator at 500 ms (the first head half way through its
// 1000 ms, the curve at 0.5; the first tail a quarter through, begun at 250 ms) and the
// circular one at 100 ms (a third of the first quarter turn, 30 degrees, since that way is
// even; 0.1 + 0.77 * 100 / 3000 of the circle).
class tst_WavyProgressMotion : public QObject
{
    Q_OBJECT

private slots:
    void easings_data();
    void easings();
    void amplitudeOnItsWay_data();
    void amplitudeOnItsWay();
    void defaultAmplitudes();
    void waveDurations();
    void linearLines_data();
    void linearLines();
    void circularTurns_data();
    void circularTurns();

    void madeWithItsAmplitude();
    void amplitudeTakesItsTime();
    void aChangeOnTheWayWaits();
    void aChangeNobodySeesIsThereAtOnce();
    void waveMovesWhileItIsDrawn();
    void clockThatBeginsAgain();
    void movingTellsWhetherTheClockIsNeeded();
    void linearDrawsItsValue();
    void linearIndeterminateAtItsTimes();
    void linearBeginsAgain();
    void theOtherKindIsMadeWithItsAmplitude_data();
    void theOtherKindIsMadeWithItsAmplitude();
    void theOtherKindHasNoMorphYet();
    void circularDrawsItsValue();
    void circularWavePeriod();
    void circularIndeterminateAtItsTimes();
    void circularMorphOnceTheAmplitudeMoved();
    void pathsOnlyWhenComplete();
};

#define COMPARE_WITHIN(actual, expected, tolerance)                                           \
    do {                                                                                      \
        const double actualValue = (actual);                                                  \
        const double expectedValue = (expected);                                              \
        QVERIFY2(std::abs(actualValue - expectedValue) <= (tolerance),                        \
                 qPrintable(QStringLiteral("%1, expected %2")                                 \
                                    .arg(actualValue, 0, 'g', 12)                             \
                                    .arg(expectedValue, 0, 'g', 12)));                        \
    } while (false)

void tst_WavyProgressMotion::easings_data()
{
    QTest::addColumn<double>("fraction");
    QTest::addColumn<double>("accelerate");
    QTest::addColumn<double>("decelerate");
    QTest::addColumn<double>("standardValue");

    QTest::newRow("0.1") << 0.1 << 0.005538248 << 0.621384396 << 0.156250000;
    QTest::newRow("0.25") << 0.25 << 0.035342649 << 0.831529746 << 0.607220362;
    QTest::newRow("0.5") << 0.5 << 0.153998192 << 0.950247475 << 0.877833605;
    QTest::newRow("0.75") << 0.75 << 0.405585509 << 0.990510957 << 0.975480068;
    QTest::newRow("0.9") << 0.9 << 0.683300925 << 0.998666346 << 0.996459041;
    // the ends, and what lies outside them, as they are (compose animation core 1.12.0:
    // Easing.kt:132, 148-149)
    QTest::newRow("0") << 0.0 << 0.0 << 0.0 << 0.0;
    QTest::newRow("1") << 1.0 << 1.0 << 1.0 << 1.0;
    QTest::newRow("-0.5") << -0.5 << -0.5 << -0.5 << -0.5;
    QTest::newRow("1.5") << 1.5 << 1.5 << 1.5 << 1.5;
}

void tst_WavyProgressMotion::easings()
{
    QFETCH(double, fraction);
    QFETCH(double, accelerate);
    QFETCH(double, decelerate);
    QFETCH(double, standardValue);
    COMPARE_WITHIN(emphasizedAccelerate.transform(fraction), accelerate, 1e-8);
    COMPARE_WITHIN(emphasizedDecelerate.transform(fraction), decelerate, 1e-8);
    COMPARE_WITHIN(standard.transform(fraction), standardValue, 1e-8);
}

void tst_WavyProgressMotion::amplitudeOnItsWay_data()
{
    QTest::addColumn<double>("milliseconds");
    QTest::addColumn<double>("up");
    QTest::addColumn<double>("down");
    QTest::addColumn<double>("fromPartUp");
    QTest::addColumn<double>("fromPartDown");

    // 0 to 1 and 0.3 to 1 by the standard curve, 1 to 0 and 0.6 to 0 by the emphasized
    // accelerate one, in 500 ms (WP:501-512)
    QTest::newRow("0") << 0.0 << 0.0 << 1.0 << 0.3 << 0.6;
    QTest::newRow("8") << 8.0 << 0.002340380 << 0.999858020 << 0.301638266 << 0.599914812;
    QTest::newRow("100") << 100.0 << 0.5 << 0.9776 << 0.65 << 0.58656;
    QTest::newRow("250") << 250.0 << 0.877833605 << 0.846001808 << 0.914483523 << 0.507601085;
    QTest::newRow("400") << 400.0 << 0.984862080 << 0.517456398 << 0.989403456 << 0.310473839;
    QTest::newRow("500") << 500.0 << 1.0 << 0.0 << 1.0 << 0.0;
    QTest::newRow("600") << 600.0 << 1.0 << 0.0 << 1.0 << 0.0;
    QTest::newRow("before it began") << -10.0 << 0.0 << 1.0 << 0.3 << 0.6;
}

void tst_WavyProgressMotion::amplitudeOnItsWay()
{
    QFETCH(double, milliseconds);
    QFETCH(double, up);
    QFETCH(double, down);
    QFETCH(double, fromPartUp);
    QFETCH(double, fromPartDown);
    QCOMPARE(amplitudeDuration, 500);
    COMPARE_WITHIN(amplitudeAt(0.0, 1.0, milliseconds), up, 1e-8);
    COMPARE_WITHIN(amplitudeAt(1.0, 0.0, milliseconds), down, 1e-8);
    COMPARE_WITHIN(amplitudeAt(0.3, 1.0, milliseconds), fromPartUp, 1e-8);
    COMPARE_WITHIN(amplitudeAt(0.6, 0.0, milliseconds), fromPartDown, 1e-8);
}

// WP:490-497
void tst_WavyProgressMotion::defaultAmplitudes()
{
    QCOMPARE(defaultAmplitude(0.0), 0.0);
    QCOMPARE(defaultAmplitude(0.1), 0.0);
    QCOMPARE(defaultAmplitude(0.100001), 1.0);
    QCOMPARE(defaultAmplitude(0.5), 1.0);
    QCOMPARE(defaultAmplitude(0.949999), 1.0);
    QCOMPARE(defaultAmplitude(0.95), 0.0);
    QCOMPARE(defaultAmplitude(1.0), 0.0);
}

// LW:301-305, CW:350-355
void tst_WavyProgressMotion::waveDurations()
{
    // a wavelength a second: 1000 ms
    QCOMPARE(waveDuration(40.0, 40.0), 1000);
    QCOMPARE(waveDuration(20.0, 20.0), 1000);
    QCOMPARE(waveDuration(40.0, 80.0), 500);
    QCOMPARE(waveDuration(40.0, 30.0), 1333); // rounded
    QCOMPARE(waveDuration(40.0, 16.0), 2500);
    // never below 50 ms
    QCOMPARE(waveDuration(1.0, 100.0), 50);
    // no speed or no length: the wave stands
    QCOMPARE(waveDuration(40.0, 0.0), 0);
    QCOMPARE(waveDuration(0.0, 40.0), 0);
    QCOMPARE(waveDuration(40.0, -1.0), 0);
    // round a circle with nine waves: nine times as long
    QCOMPARE(waveDuration(15.0, 15.0, 9), 9000);
    QCOMPARE(waveDuration(15.0, 45.0, 9), 3000);
    QCOMPARE(waveDuration(15.0, 15.0, 0), 0);
}

void tst_WavyProgressMotion::linearLines_data()
{
    QTest::addColumn<double>("milliseconds");
    QTest::addColumn<double>("firstHead");
    QTest::addColumn<double>("firstTail");
    QTest::addColumn<double>("secondHead");
    QTest::addColumn<double>("secondTail");

    QTest::newRow("0") << 0.0 << 0.0 << 0.0 << 0.0 << 0.0;
    QTest::newRow("100") << 100.0 << 0.005538248 << 0.0 << 0.0 << 0.0;
    QTest::newRow("250") << 250.0 << 0.035342649 << 0.0 << 0.0 << 0.0;
    QTest::newRow("500") << 500.0 << 0.153998192 << 0.035342649 << 0.0 << 0.0;
    QTest::newRow("650") << 650.0 << 0.282906032 << 0.094547626 << 0.0 << 0.0;
    QTest::newRow("900") << 900.0 << 0.683300925 << 0.282906032 << 0.049442809 << 0.0;
    QTest::newRow("1000") << 1000.0 << 1.0 << 0.405585509 << 0.100629643 << 0.007673519;
    QTest::newRow("1200") << 1200.0 << 1.0 << 0.819872144 << 0.279813096 << 0.072431624;
    QTest::newRow("1250") << 1250.0 << 1.0 << 1.0 << 0.346962194 << 0.100629643;
    QTest::newRow("1500") << 1500.0 << 1.0 << 1.0 << 1.0 << 0.346962194;
    QTest::newRow("1600") << 1600.0 << 1.0 << 1.0 << 1.0 << 0.523391714;
    QTest::newRow("1749") << 1749.0 << 1.0 << 1.0 << 1.0 << 0.995022627;
    // the cycle begins again (PI:1049)
    QTest::newRow("1750") << 1750.0 << 0.0 << 0.0 << 0.0 << 0.0;
    QTest::newRow("1850") << 1850.0 << 0.005538248 << 0.0 << 0.0 << 0.0;
    // keyframes count whole milliseconds: 4000.9 is 500 of the third cycle
    QTest::newRow("4000.9") << 4000.9 << 0.153998192 << 0.035342649 << 0.0 << 0.0;
    QTest::newRow("before it began") << -5.0 << 0.0 << 0.0 << 0.0 << 0.0;
}

void tst_WavyProgressMotion::linearLines()
{
    QFETCH(double, milliseconds);
    QFETCH(double, firstHead);
    QFETCH(double, firstTail);
    QFETCH(double, secondHead);
    QFETCH(double, secondTail);
    QCOMPARE(linearCycle, 1750);
    const LinearLines lines = linearIndeterminate(milliseconds);
    COMPARE_WITHIN(lines.firstHead, firstHead, 1e-8);
    COMPARE_WITHIN(lines.firstTail, firstTail, 1e-8);
    COMPARE_WITHIN(lines.secondHead, secondHead, 1e-8);
    COMPARE_WITHIN(lines.secondTail, secondTail, 1e-8);
}

void tst_WavyProgressMotion::circularTurns_data()
{
    QTest::addColumn<double>("milliseconds");
    QTest::addColumn<double>("global");
    QTest::addColumn<double>("additional");
    QTest::addColumn<double>("sweep");

    QTest::newRow("0") << 0.0 << 0.0 << 0.0 << 0.1;
    QTest::newRow("100") << 100.0 << 18.0 << 30.0 << 0.125666667;
    QTest::newRow("150") << 150.0 << 27.0 << 45.0 << 0.1385;
    QTest::newRow("300") << 300.0 << 54.0 << 90.0 << 0.177;
    QTest::newRow("1000") << 1000.0 << 180.0 << 90.0 << 0.356666667;
    QTest::newRow("1500") << 1500.0 << 270.0 << 90.0 << 0.485;
    QTest::newRow("1650") << 1650.0 << 297.0 << 135.0 << 0.5235;
    QTest::newRow("1800") << 1800.0 << 324.0 << 180.0 << 0.562;
    QTest::newRow("2999") << 2999.0 << 539.82 << 180.0 << 0.869743333;
    QTest::newRow("3000") << 3000.0 << 540.0 << 180.0 << 0.87;
    QTest::newRow("3150") << 3150.0 << 567.0 << 225.0 << 0.848029866;
    QTest::newRow("4000") << 4000.0 << 720.0 << 270.0 << 0.306451900;
    QTest::newRow("4500") << 4500.0 << 810.0 << 270.0 << 0.194068124;
    QTest::newRow("4650") << 4650.0 << 837.0 << 315.0 << 0.172429399;
    QTest::newRow("5999") << 5999.0 << 1079.82 << 360.0 << 0.100000029;
    // the cycle begins again (PI:1072)
    QTest::newRow("6000") << 6000.0 << 0.0 << 0.0 << 0.1;
    QTest::newRow("6100") << 6100.0 << 18.0 << 30.0 << 0.125666667;
    QTest::newRow("12150") << 12150.0 << 27.0 << 45.0 << 0.1385;
    QTest::newRow("before it began") << -5.0 << 0.0 << 0.0 << 0.1;
}

void tst_WavyProgressMotion::circularTurns()
{
    QFETCH(double, milliseconds);
    QFETCH(double, global);
    QFETCH(double, additional);
    QFETCH(double, sweep);
    QCOMPARE(circularCycle, 6000);
    COMPARE_WITHIN(circularGlobalRotation(milliseconds), global, 1e-8);
    COMPARE_WITHIN(circularAdditionalRotation(milliseconds), additional, 1e-8);
    COMPARE_WITHIN(circularSweep(milliseconds), sweep, 1e-8);
}

// An object with the defaults of the linear indicator, complete
static void makeLinear(LinearWavyProgressMotion &motion, double position, double amplitude,
                       bool indeterminate = false)
{
    motion.classBegin();
    motion.setIndeterminate(indeterminate);
    motion.setPosition(position);
    motion.setAmplitude(amplitude);
    motion.setWavelength(indeterminate ? 20.0 : 40.0);
    motion.setWaveSpeed(indeterminate ? 20.0 : 40.0);
    motion.setStrokeWidth(4.0);
    motion.setTrackStrokeWidth(4.0);
    motion.setGapSize(4.0);
    motion.setStopSize(4.0);
    motion.setWidth(240.0);
    motion.setHeight(10.0);
    motion.componentComplete();
}

static void makeCircular(CircularWavyProgressMotion &motion, double position, double amplitude,
                         bool indeterminate = false)
{
    motion.classBegin();
    motion.setIndeterminate(indeterminate);
    motion.setPosition(position);
    motion.setAmplitude(amplitude);
    motion.setWavelength(15.0);
    motion.setWaveSpeed(15.0);
    motion.setStrokeWidth(4.0);
    motion.setTrackStrokeWidth(4.0);
    motion.setGapSize(4.0);
    motion.setWidth(48.0);
    motion.setHeight(48.0);
    motion.componentComplete();
}

// The clock as the animation of the QML file writes it: it goes on from where it is
struct Clock
{
    WavyProgressMotionBase &motion;
    double now = 0.0;

    void step(double milliseconds)
    {
        now += milliseconds;
        motion.setClock(now);
    }
};

// What the object is made with is there at once (LW:333-335, CW:572-576)
void tst_WavyProgressMotion::madeWithItsAmplitude()
{
    LinearWavyProgressMotion motion;
    makeLinear(motion, 0.5, 1.0);
    QCOMPARE(motion.shownAmplitude(), 1.0);
    QVERIFY(motion.isMoving()); // the wave
    QCOMPARE(motion.waveOffset(), 0.0);

    LinearWavyProgressMotion flat;
    makeLinear(flat, 0.05, 0.0);
    QCOMPARE(flat.shownAmplitude(), 0.0);
    QVERIFY(!flat.isMoving());

    // within 0..1 (LW:498, 651)
    LinearWavyProgressMotion beyond;
    makeLinear(beyond, 0.5, 3.0);
    QCOMPARE(beyond.shownAmplitude(), 1.0);
    QCOMPARE(beyond.amplitude(), 3.0);
}

void tst_WavyProgressMotion::amplitudeTakesItsTime()
{
    LinearWavyProgressMotion motion;
    makeLinear(motion, 0.05, 0.0);
    Clock clock { motion };
    QSignalSpy shown(&motion, &WavyProgressMotionBase::shownAmplitudeChanged);

    motion.setAmplitude(1.0);
    QCOMPARE(motion.shownAmplitude(), 0.0); // nothing steps
    QVERIFY(motion.isMoving());
    clock.step(8);
    COMPARE_WITHIN(motion.shownAmplitude(), 0.002340380, 1e-8);
    clock.step(92);
    COMPARE_WITHIN(motion.shownAmplitude(), 0.5, 1e-8);
    clock.step(150);
    COMPARE_WITHIN(motion.shownAmplitude(), 0.877833605, 1e-8);
    clock.step(250);
    QCOMPARE(motion.shownAmplitude(), 1.0);
    QCOMPARE(shown.size(), 4); // one for each of the four steps
    QVERIFY(motion.isMoving()); // the wave goes on

    // and back, by the other curve
    motion.setAmplitude(0.0);
    QCOMPARE(motion.shownAmplitude(), 1.0);
    clock.step(250);
    COMPARE_WITHIN(motion.shownAmplitude(), 0.846001808, 1e-8);
    clock.step(150);
    COMPARE_WITHIN(motion.shownAmplitude(), 0.517456398, 1e-8);
    clock.step(100);
    QCOMPARE(motion.shownAmplitude(), 0.0);
    QVERIFY(!motion.isMoving());
    // the same value again begins nothing
    motion.setAmplitude(0.0);
    QVERIFY(!motion.isMoving());
}

// A change while the amplitude is on its way waits for the end of that way and begins then,
// from what is shown; nothing steps
void tst_WavyProgressMotion::aChangeOnTheWayWaits()
{
    LinearWavyProgressMotion motion;
    makeLinear(motion, 0.05, 0.0);
    Clock clock { motion };

    motion.setAmplitude(1.0);
    clock.step(100);
    COMPARE_WITHIN(motion.shownAmplitude(), 0.5, 1e-8);
    motion.setAmplitude(0.0);
    COMPARE_WITHIN(motion.shownAmplitude(), 0.5, 1e-8);
    clock.step(150); // 250 ms of the first way
    COMPARE_WITHIN(motion.shownAmplitude(), 0.877833605, 1e-8);
    clock.step(250); // its end
    QCOMPARE(motion.shownAmplitude(), 1.0);
    QVERIFY(motion.isMoving());
    clock.step(250); // 250 ms of the way back
    COMPARE_WITHIN(motion.shownAmplitude(), 0.846001808, 1e-8);
    clock.step(250);
    QCOMPARE(motion.shownAmplitude(), 0.0);
    QVERIFY(!motion.isMoving());

    // a change on the way that is taken back: the way goes on to its end and that is all
    motion.setAmplitude(1.0);
    clock.step(100);
    motion.setAmplitude(0.3);
    motion.setAmplitude(1.0);
    clock.step(400);
    QCOMPARE(motion.shownAmplitude(), 1.0);
    clock.step(100);
    QCOMPARE(motion.shownAmplitude(), 1.0);

    // to a part of the wave: from where it is, by the curve of its direction
    motion.setAmplitude(0.3);
    clock.step(250);
    COMPARE_WITHIN(motion.shownAmplitude(), 1.0 + (0.3 - 1.0) * (1 - 0.846001808), 1e-8);
    clock.step(250);
    COMPARE_WITHIN(motion.shownAmplitude(), 0.3, 1e-12);
}

void tst_WavyProgressMotion::aChangeNobodySeesIsThereAtOnce()
{
    LinearWavyProgressMotion motion;
    makeLinear(motion, 0.05, 0.0);
    Clock clock { motion };
    motion.setSeen(false);
    motion.setAmplitude(1.0);
    QCOMPARE(motion.shownAmplitude(), 1.0);
    motion.setSeen(true);
    motion.setAmplitude(0.0);
    clock.step(100);
    QVERIFY(motion.shownAmplitude() < 1.0 && motion.shownAmplitude() > 0.0);
    // a way that is on when nobody sees it any more is at its end
    motion.setSeen(false);
    QCOMPARE(motion.shownAmplitude(), 0.0);
    QVERIFY(!motion.isMoving());
}

// The wave moves one wavelength in its period, while it is drawn (LW:301-321, 514)
void tst_WavyProgressMotion::waveMovesWhileItIsDrawn()
{
    LinearWavyProgressMotion motion;
    makeLinear(motion, 0.5, 1.0);
    Clock clock { motion };
    clock.step(250);
    COMPARE_WITHIN(motion.waveOffset(), 0.25, 1e-9);
    clock.step(500);
    COMPARE_WITHIN(motion.waveOffset(), 0.75, 1e-9);
    clock.step(500);
    COMPARE_WITHIN(motion.waveOffset(), 0.25, 1e-9); // value % 1 (LW:320)

    // another speed goes on from where the wave is (LW:268-274, 307-310)
    motion.setWaveSpeed(80.0);
    COMPARE_WITHIN(motion.waveOffset(), 0.25, 1e-9);
    clock.step(125);
    COMPARE_WITHIN(motion.waveOffset(), 0.5, 1e-9);
    // without a speed the wave stands at 0 (LW:323-326)
    motion.setWaveSpeed(0.0);
    QCOMPARE(motion.waveOffset(), 0.0);
    QVERIFY(!motion.isMoving());
    clock.step(100);
    QCOMPARE(motion.waveOffset(), 0.0);
    motion.setWaveSpeed(40.0);
    QVERIFY(motion.isMoving());

    // a flat line does not move, and the wave goes on from where it stood
    clock.step(100);
    const double offset = motion.waveOffset();
    COMPARE_WITHIN(offset, 0.1, 1e-9);
    motion.setAmplitude(0.0);
    clock.step(500);
    QCOMPARE(motion.shownAmplitude(), 0.0);
    COMPARE_WITHIN(motion.waveOffset(), 0.6, 1e-9); // it moved while it went flat
    clock.step(300);
    COMPARE_WITHIN(motion.waveOffset(), 0.6, 1e-9);
    motion.setAmplitude(1.0);
    clock.step(100);
    COMPARE_WITHIN(motion.waveOffset(), 0.7, 1e-9);
}

// The animation of the QML file begins again at 0 when it starts again, and after its
// cycle: the time counts from what it adds
void tst_WavyProgressMotion::clockThatBeginsAgain()
{
    LinearWavyProgressMotion motion;
    makeLinear(motion, 0.5, 1.0);
    motion.setClock(100);
    COMPARE_WITHIN(motion.waveOffset(), 0.1, 1e-9);
    motion.setClock(300);
    COMPARE_WITHIN(motion.waveOffset(), 0.3, 1e-9);
    motion.setClock(0); // started again
    COMPARE_WITHIN(motion.waveOffset(), 0.3, 1e-9);
    motion.setClock(50);
    COMPARE_WITHIN(motion.waveOffset(), 0.35, 1e-9);
    QCOMPARE(motion.cycle(), 1000000000);
}

void tst_WavyProgressMotion::movingTellsWhetherTheClockIsNeeded()
{
    LinearWavyProgressMotion motion;
    makeLinear(motion, 0.05, 0.0);
    QSignalSpy moving(&motion, &WavyProgressMotionBase::movingChanged);
    QVERIFY(!motion.isMoving());
    motion.setPosition(0.07);
    QVERIFY(!motion.isMoving());
    motion.setAmplitude(1.0);
    QVERIFY(motion.isMoving());
    QCOMPARE(moving.size(), 1);
    motion.setIndeterminate(true);
    QVERIFY(motion.isMoving());
    // indeterminate and flat: the lines still run
    motion.setAmplitude(0.0);
    Clock clock { motion };
    clock.step(600);
    QCOMPARE(motion.shownAmplitude(), 0.0);
    QVERIFY(motion.isMoving());
    motion.setIndeterminate(false);
    QVERIFY(!motion.isMoving());
}

// The paths of the determinate linear indicator are those of its geometry at its value
void tst_WavyProgressMotion::linearDrawsItsValue()
{
    LinearWavyProgressMotion motion;
    makeLinear(motion, 0.5, 0.0);
    QCOMPARE(motion.trackPath(), QStringLiteral("M238 5L128 5"));
    QCOMPARE(motion.progressPath(), QStringLiteral("M2 5Q61 5 120 5"));
    QCOMPARE(motion.stopIndicatorX(), 236.0);
    QCOMPARE(motion.stopIndicatorSize(), 4.0);

    QSignalSpy progress(&motion, &WavyProgressMotionBase::progressPathChanged);
    QSignalSpy track(&motion, &WavyProgressMotionBase::trackPathChanged);
    QSignalSpy stop(&motion, &LinearWavyProgressMotion::stopIndicatorChanged);
    motion.setPosition(0.98);
    QCOMPARE(motion.trackPath(), QString());
    QCOMPARE(motion.progressPath(), QStringLiteral("M2 5Q118.6 5 235.2 5"));
    COMPARE_WITHIN(motion.stopIndicatorX(), 237.2, 1e-9);
    COMPARE_WITHIN(motion.stopIndicatorSize(), 2.8, 1e-9);
    QCOMPARE(progress.size(), 1);
    QCOMPARE(track.size(), 1);
    QCOMPARE(stop.size(), 1);
    // beyond its range it is the end of it (LW:482)
    motion.setPosition(7.0);
    QCOMPARE(motion.progressPath(), QStringLiteral("M2 5Q120 5 238 5"));
    QCOMPARE(motion.stopIndicatorSize(), 0.0);
    motion.setPosition(-1.0);
    QCOMPARE(motion.progressPath(), QString());
    QCOMPARE(motion.trackPath(), QStringLiteral("M238 5L2 5"));

    // the wave: what the geometry gives for the amplitude and the offset that are shown
    LinearWavyProgressMotion wavy;
    makeLinear(wavy, 0.5, 1.0);
    Clock clock { wavy };
    clock.step(250);
    Material3::WavyProgress::LinearInput input;
    input.width = 240.0;
    input.height = 10.0;
    input.wavelength = 40.0;
    input.fractions = { 0.0, 0.5 };
    input.amplitude = 1.0;
    input.waveOffset = 0.25;
    input.gapSize = 4.0;
    input.strokeWidth = 4.0;
    input.trackStrokeWidth = 4.0;
    using Material3::WavyProgress::linearPaths;
    QCOMPARE(wavy.progressPath(), Material3::WavyProgress::svgPath(linearPaths(input).progress));
    QVERIFY(wavy.progressPath().startsWith(QStringLiteral("M2.1086 7.8666Q")));
    QCOMPARE(wavy.paths().progress.first().size(), 7);

    // another size, another stroke, another gap
    wavy.setWidth(333.0);
    QCOMPARE(wavy.trackPath(), QStringLiteral("M331 5L174.5 5"));
    wavy.setGapSize(10.0);
    QCOMPARE(wavy.trackPath(), QStringLiteral("M331 5L180.5 5"));
    wavy.setTrackStrokeWidth(8.0);
    QCOMPARE(wavy.trackPath(), QStringLiteral("M329 5L184.5 5"));
    wavy.setStopSize(2.0);
    // min(8, 2) wide, a quarter of the track in (LW:737-747)
    QCOMPARE(wavy.stopIndicatorX(), 333.0 - 2.0 - 2.0);
    QCOMPARE(wavy.stopIndicatorSize(), 2.0);
}

// Indeterminate, the lines are where the origin's four keyframes are (PI:980-1025), and
// there is no stop indicator (LW:702-719)
void tst_WavyProgressMotion::linearIndeterminateAtItsTimes()
{
    LinearWavyProgressMotion motion;
    makeLinear(motion, 0.3, 1.0, true);
    QVERIFY(motion.isMoving());
    QCOMPARE(motion.stopIndicatorSize(), 0.0);
    // at its start: the track alone
    QCOMPARE(motion.progressPath(), QString());
    QCOMPARE(motion.trackPath(), QStringLiteral("M238 5L2 5"));

    Clock clock { motion };
    using Material3::WavyProgress::LinearInput;
    using Material3::WavyProgress::linearPaths;
    using Material3::WavyProgress::svgPath;
    double now = 0.0;
    for (const double milliseconds : { 500.0, 900.0, 1200.0, 1600.0, 1750.0 + 500.0 }) {
        clock.step(milliseconds - now);
        now = milliseconds;
        const LinearLines lines = linearIndeterminate(milliseconds);
        LinearInput input;
        input.width = 240.0;
        input.height = 10.0;
        input.wavelength = 20.0;
        input.fractions = { lines.firstTail, lines.firstHead, lines.secondTail,
                            lines.secondHead };
        input.amplitude = 1.0;
        // the wave has moved a wavelength a second
        COMPARE_WITHIN(motion.waveOffset(), std::fmod(milliseconds / 1000.0, 1.0), 1e-9);
        input.waveOffset = motion.waveOffset();
        input.gapSize = 4.0;
        input.strokeWidth = 4.0;
        input.trackStrokeWidth = 4.0;
        const auto paths = linearPaths(input);
        QCOMPARE(motion.elapsed(), qint64(milliseconds * 1000));
        QCOMPARE(motion.progressPath(), svgPath(paths.progress));
        QCOMPARE(motion.trackPath(), svgPath(paths.track));
        QCOMPARE(motion.stopIndicatorSize(), 0.0);
    }
    // at 500 ms of a cycle the first line reaches from 0.0353 to 0.154 of the width: its
    // head at 36.96
    QCOMPARE(motion.paths().progress.size(), 2);
    QVERIFY(!motion.paths().progress.first().isEmpty());
    QVERIFY(motion.paths().progress.last().isEmpty());
    COMPARE_WITHIN(motion.paths().track.first().x2(), 0.153998192 * 240 + 8, 1e-6);
}

// A change of indeterminate begins again, as the origin's other kind is a new node: the
// cycle at 0, and the amplitude that holds then at once (LW:333-335, CW:572-576)
void tst_WavyProgressMotion::linearBeginsAgain()
{
    LinearWavyProgressMotion motion;
    makeLinear(motion, 0.5, 1.0, true);
    Clock clock { motion };
    clock.step(700);
    QCOMPARE(motion.elapsed(), qint64(700000));
    motion.setIndeterminate(false);
    QCOMPARE(motion.elapsed(), qint64(0));
    QCOMPARE(motion.stopIndicatorSize(), 4.0);
    QCOMPARE(motion.shownAmplitude(), 1.0);
    // what begins it may give it its amplitude after that: there at once too
    motion.setAmplitude(0.0);
    QCOMPARE(motion.shownAmplitude(), 0.0);
    QVERIFY(!motion.isMoving());
    // from its first step on a change takes its time
    clock.step(100);
    motion.setAmplitude(1.0);
    QCOMPARE(motion.shownAmplitude(), 0.0);
    clock.step(100);
    COMPARE_WITHIN(motion.shownAmplitude(), 0.5, 1e-8);
    motion.setIndeterminate(true);
    QCOMPARE(motion.shownAmplitude(), 1.0);
    QCOMPARE(motion.elapsed(), qint64(0));
    QCOMPARE(motion.waveOffset(), 0.0);
    QCOMPARE(motion.progressPath(), QString());
    clock.step(500);
    QCOMPARE(motion.elapsed(), qint64(500000));
}

void tst_WavyProgressMotion::theOtherKindIsMadeWithItsAmplitude_data()
{
    QTest::addColumn<bool>("circular");
    QTest::addColumn<bool>("toIndeterminate");
    QTest::addColumn<bool>("amplitudeFirst");

    for (const bool circular : { false, true }) {
        for (const bool toIndeterminate : { false, true }) {
            for (const bool amplitudeFirst : { false, true }) {
                QTest::addRow("%s, %s, %s", circular ? "circular" : "linear",
                              toIndeterminate ? "to indeterminate" : "to a value",
                              amplitudeFirst ? "the amplitude first" : "the kind first")
                        << circular << toIndeterminate << amplitudeFirst;
            }
        }
    }
}

// The QML file gives the kind and the amplitude that follows from it one after the other, in
// an order it does not choose. Whichever comes first, the amplitude of the new kind is shown
// at once: 1 for an indeterminate indicator, 0 for one with the value 0.05.
void tst_WavyProgressMotion::theOtherKindIsMadeWithItsAmplitude()
{
    QFETCH(bool, circular);
    QFETCH(bool, toIndeterminate);
    QFETCH(bool, amplitudeFirst);

    LinearWavyProgressMotion linear;
    CircularWavyProgressMotion ring;
    WavyProgressMotionBase &motion = circular ? static_cast<WavyProgressMotionBase &>(ring)
                                              : static_cast<WavyProgressMotionBase &>(linear);
    const double before = toIndeterminate ? 0.0 : 1.0;
    const double after = toIndeterminate ? 1.0 : 0.0;
    if (circular)
        makeCircular(ring, 0.05, before, !toIndeterminate);
    else
        makeLinear(linear, 0.05, before, !toIndeterminate);
    Clock clock { motion };
    clock.step(300);
    QCOMPARE(motion.shownAmplitude(), before);

    if (amplitudeFirst) {
        motion.setAmplitude(after);
        motion.setIndeterminate(toIndeterminate);
    } else {
        motion.setIndeterminate(toIndeterminate);
        motion.setAmplitude(after);
    }
    QCOMPARE(motion.shownAmplitude(), after);
    QCOMPARE(motion.isMoving(), toIndeterminate);
    clock.step(100);
    QCOMPARE(motion.shownAmplitude(), after);
    QCOMPARE(motion.isMoving(), toIndeterminate);

    // Without a step: once what began it is through, a change takes its time (not that of
    // an indeterminate circular indicator, which never does)
    motion.setIndeterminate(!toIndeterminate);
    motion.setAmplitude(before);
    QCOMPARE(motion.shownAmplitude(), before);
    QCoreApplication::processEvents();
    motion.setAmplitude(0.5);
    if (circular && !toIndeterminate)
        QCOMPARE(motion.shownAmplitude(), 0.5);
    else
        QCOMPARE(motion.shownAmplitude(), before);
}

// The other kind is a new node of the origin, whose amplitude was never on its way and which
// has no morph (CW:612, 805, 1269-1303)
void tst_WavyProgressMotion::theOtherKindHasNoMorphYet()
{
    CircularWavyProgressMotion motion;
    makeCircular(motion, 0.5, 1.0);
    Clock clock { motion };
    clock.step(100);
    motion.setAmplitude(0.0);
    clock.step(500);
    QVERIFY(motion.wave().hasMorph());
    motion.setIndeterminate(true);
    motion.setAmplitude(1.0);
    QVERIFY(!motion.wave().hasMorph());
    clock.step(100);
    QVERIFY(!motion.wave().hasMorph());
    motion.setAmplitude(0.5);
    QVERIFY(motion.wave().hasMorph());
    // and back: a value whose amplitude has not been on its way
    motion.setIndeterminate(false);
    motion.setAmplitude(1.0);
    QVERIFY(!motion.wave().hasMorph());
    clock.step(100);
    motion.setAmplitude(0.0);
    QVERIFY(motion.wave().hasMorph());
}

void tst_WavyProgressMotion::circularDrawsItsValue()
{
    using Material3::WavyProgress::CircularInput;
    using Material3::WavyProgress::CircularWave;
    using Material3::WavyProgress::svgPath;

    CircularWavyProgressMotion motion;
    makeCircular(motion, 0.5, 1.0);
    QCOMPARE(motion.vertexCount(), 9);
    QCOMPARE(motion.rotation(), 0.0);
    QVERIFY(motion.isMoving());
    QVERIFY(!motion.wave().hasMorph());

    CircularInput input;
    input.width = 48.0;
    input.height = 48.0;
    input.wavelength = 15.0;
    input.strokeWidth = 4.0;
    input.trackStrokeWidth = 4.0;
    input.gapSize = 4.0;
    input.amplitude = 1.0;
    input.endProgress = 0.5;
    input.motion = true; // a speed above 0 (CW:567)
    CircularWave wave;
    wave.update(input, false);
    QVERIFY(!motion.progressPath().isEmpty());
    QCOMPARE(motion.progressPath(), svgPath(wave.progress()));
    QCOMPARE(motion.trackPath(), svgPath(wave.track()));

    // the wave moved: 900 ms of the 9000 it takes round
    Clock clock { motion };
    clock.step(900);
    COMPARE_WITHIN(motion.waveOffset(), 0.1, 1e-9);
    input.waveOffset = motion.waveOffset();
    wave.update(input, false);
    QCOMPARE(motion.progressPath(), svgPath(wave.progress()));

    // a value: clamped (CW:564)
    motion.setPosition(2.0);
    QCOMPARE(motion.trackPath(), QString());
    motion.setPosition(-1.0);
    QCOMPARE(motion.progressPath(), QString());
    QVERIFY(!motion.trackPath().isEmpty());

    // without a speed the wave stands and its path is laid once (CW:567, 643)
    CircularWavyProgressMotion standing;
    makeCircular(standing, 0.5, 1.0);
    standing.setWaveSpeed(0.0);
    QVERIFY(!standing.isMoving());
    input.motion = false;
    input.waveOffset = 0.0;
    CircularWave still;
    still.update(input, false);
    QCOMPARE(standing.progressPath(), svgPath(still.progress()));

    // another size: more waves
    QSignalSpy count(&motion, &CircularWavyProgressMotion::vertexCountChanged);
    motion.setWidth(96.0);
    motion.setHeight(96.0);
    QCOMPARE(motion.vertexCount(), 19);
    QCOMPARE(count.size(), 1);
}

// Round the circle the wave takes as many periods as it has waves (CW:350-355)
void tst_WavyProgressMotion::circularWavePeriod()
{
    CircularWavyProgressMotion motion;
    makeCircular(motion, 0.5, 1.0);
    Clock clock { motion };
    clock.step(1000); // one wave on: a ninth
    COMPARE_WITHIN(motion.waveOffset(), 1.0 / 9, 1e-9);
    motion.setWaveSpeed(45.0);
    clock.step(1000);
    COMPARE_WITHIN(motion.waveOffset(), 4.0 / 9, 1e-9);
    clock.step(2000);
    COMPARE_WITHIN(motion.waveOffset(), 1.0 / 9, 1e-9);

    // the wave stands while the line is a circle, and moves from when it is to be a wave
    // (CW:626-631) until it is a circle again (CW:599-603)
    CircularWavyProgressMotion flat;
    makeCircular(flat, 0.05, 0.0);
    Clock flatClock { flat };
    QVERIFY(!flat.isMoving());
    flat.setAmplitude(1.0);
    QVERIFY(flat.isMoving());
    flatClock.step(900);
    COMPARE_WITHIN(flat.waveOffset(), 0.1, 1e-9);
    flat.setAmplitude(0.0);
    flatClock.step(450);
    COMPARE_WITHIN(flat.waveOffset(), 0.15, 1e-9);
    flatClock.step(50);
    QCOMPARE(flat.shownAmplitude(), 0.0);
    QVERIFY(!flat.isMoving());
}

// Indeterminate, the picture is turned and the arc is as long as the origin's three
// animations say (PI:930-977; CW:831-858), and the amplitude is the one given, at once
// (CW:844)
void tst_WavyProgressMotion::circularIndeterminateAtItsTimes()
{
    using Material3::WavyProgress::CircularInput;
    using Material3::WavyProgress::CircularWave;
    using Material3::WavyProgress::svgPath;

    CircularWavyProgressMotion motion;
    makeCircular(motion, 0.3, 1.0, true);
    QVERIFY(motion.isMoving());
    QCOMPARE(motion.rotation(), 90.0); // CW:857

    CircularInput input;
    input.width = 48.0;
    input.height = 48.0;
    input.wavelength = 15.0;
    input.strokeWidth = 4.0;
    input.trackStrokeWidth = 4.0;
    input.gapSize = 4.0;
    input.amplitude = 1.0;
    input.endProgress = 0.1;
    input.motion = true;
    CircularWave wave;
    wave.update(input, false);
    QCOMPARE(motion.progressPath(), svgPath(wave.progress()));
    QCOMPARE(motion.trackPath(), svgPath(wave.track()));

    Clock clock { motion };
    QSignalSpy rotation(&motion, &CircularWavyProgressMotion::rotationChanged);
    double now = 0.0;
    for (const double milliseconds : { 100.0, 1000.0, 1650.0, 3150.0, 4650.0, 6100.0 }) {
        clock.step(milliseconds - now);
        now = milliseconds;
        COMPARE_WITHIN(motion.rotation(),
                       circularGlobalRotation(milliseconds)
                               + circularAdditionalRotation(milliseconds) + 90.0,
                       1e-9);
        input.endProgress = circularSweep(milliseconds);
        // the wave has moved a ninth of the way round a second
        COMPARE_WITHIN(motion.waveOffset(), std::fmod(milliseconds / 9000.0, 1.0), 1e-9);
        input.waveOffset = motion.waveOffset();
        wave.update(input, false);
        QCOMPARE(motion.progressPath(), svgPath(wave.progress()));
        QCOMPARE(motion.trackPath(), svgPath(wave.track()));
    }
    QCOMPARE(rotation.size(), 6);
    // at 100 ms: 18 + 30 + 90 degrees
    QCOMPARE(circularGlobalRotation(100) + circularAdditionalRotation(100) + 90.0, 138.0);

    // the amplitude that is given is drawn at once
    motion.setAmplitude(0.0);
    QCOMPARE(motion.shownAmplitude(), 0.0);
    QVERIFY(motion.isMoving()); // the arc still runs
    const double offset = motion.waveOffset();
    clock.step(100);
    QCOMPARE(motion.waveOffset(), offset); // and a circle has no wave to move (CW:794, 845)
    // with a value again: no turn
    motion.setIndeterminate(false);
    QCOMPARE(motion.rotation(), 0.0);
}

// The wave is drawn from the morph between the circle and the star from when its amplitude
// was first on its way (CW:612, 1331-1336), an indeterminate one from when its amplitude was
// first between 0 and 1 (CW:805)
void tst_WavyProgressMotion::circularMorphOnceTheAmplitudeMoved()
{
    CircularWavyProgressMotion motion;
    makeCircular(motion, 0.5, 1.0);
    Clock clock { motion };
    clock.step(100);
    QVERIFY(!motion.wave().hasMorph());
    motion.setAmplitude(0.0);
    QVERIFY(motion.wave().hasMorph());
    clock.step(250);
    COMPARE_WITHIN(motion.shownAmplitude(), 0.846001808, 1e-8);
    clock.step(250);
    QCOMPARE(motion.shownAmplitude(), 0.0);
    QVERIFY(motion.wave().hasMorph());

    CircularWavyProgressMotion indeterminate;
    makeCircular(indeterminate, 0.0, 1.0, true);
    QVERIFY(!indeterminate.wave().hasMorph());
    indeterminate.setAmplitude(0.0);
    QVERIFY(!indeterminate.wave().hasMorph());
    indeterminate.setAmplitude(0.5);
    QVERIFY(indeterminate.wave().hasMorph());
    indeterminate.setAmplitude(1.0);
    QVERIFY(indeterminate.wave().hasMorph());
}

// Declared in QML, an object draws nothing until all its properties are set, and nothing
// without a size
void tst_WavyProgressMotion::pathsOnlyWhenComplete()
{
    LinearWavyProgressMotion motion;
    QSignalSpy progress(&motion, &WavyProgressMotionBase::progressPathChanged);
    QSignalSpy track(&motion, &WavyProgressMotionBase::trackPathChanged);
    motion.classBegin();
    motion.setPosition(0.5);
    motion.setStrokeWidth(4.0);
    motion.setTrackStrokeWidth(4.0);
    motion.setGapSize(4.0);
    motion.setWidth(240.0);
    motion.setHeight(10.0);
    QCOMPARE(progress.size(), 0);
    QCOMPARE(track.size(), 0);
    motion.componentComplete();
    QCOMPARE(progress.size(), 1);
    QCOMPARE(track.size(), 1);

    LinearWavyProgressMotion sizeless;
    makeLinear(sizeless, 0.5, 1.0);
    sizeless.setWidth(0.0);
    QCOMPARE(sizeless.progressPath(), QString());
    QCOMPARE(sizeless.trackPath(), QString());
    QCOMPARE(sizeless.stopIndicatorSize(), 0.0);

    CircularWavyProgressMotion circle;
    makeCircular(circle, 0.5, 1.0);
    circle.setHeight(0.0);
    QCOMPARE(circle.progressPath(), QString());
    QCOMPARE(circle.trackPath(), QString());
    // a wavelength of 0 would have no number of waves (CW:1329)
    CircularWavyProgressMotion waveless;
    makeCircular(waveless, 0.5, 1.0);
    waveless.setWavelength(0.0);
    QCOMPARE(waveless.progressPath(), QString());
}

QTEST_GUILESS_MAIN(tst_WavyProgressMotion)

#include "tst_wavyprogressmotion.moc"
