// SPDX-License-Identifier: BSD-3-Clause
#include "gesture/composevelocity.h"
#include "gesture/pointervelocity.h"

#include <QtTest/QTest>

#include <cmath>

using Material3::ComposeVelocity;
using Material3::PointerVelocity;

// The velocity of a release as Compose's own tracker takes it (compose ui 1.12.0:
// input/pointer/util/VelocityTracker.kt:226-338, 383-475, PlatformVelocityTracker.kt:66-122),
// which a sheet of Material 3 Expressive hands its spring. The numbers expected were computed
// outside of this project's code, by a transliteration of the Kotlin tracker that computes in
// single precision as it does; the port has to give the same float.
class tst_ComposeVelocity : public QObject
{
    Q_OBJECT

private slots:
    void velocity_data();
    void velocity();
    void pressBeginsAnew();
    void androidsTrackerIsAsItWas();
};

struct Sample
{
    qint64 time;
    double position;
};
using Samples = QList<Sample>;

static Samples series(int count, qint64 start, int step, double (*position)(int))
{
    Samples samples;
    for (int i = 0; i < count; ++i)
        samples.append({ start + qint64(step) * i, position(i) });
    return samples;
}

void tst_ComposeVelocity::velocity_data()
{
    QTest::addColumn<Samples>("samples");
    QTest::addColumn<qint64>("lift");
    QTest::addColumn<float>("expected");

    const Samples uniform = series(7, 1000, 10, [](int i) { return 300.0 + 10.0 * i; });
    const Samples parabola =
            series(11, 2000, 8, [](int i) { return 100.0 + 0.01 * (8.0 * i) * (8.0 * i); });
    // 10 a sample of 10 ms: 1000 a second, as single precision has it
    QTest::newRow("uniform") << uniform << qint64(1060) << 999.998718f;
    // 0.01 t²: 1.6 a millisecond at its end
    QTest::newRow("parabola") << parabola << qint64(2080) << 1599.99951f;
    // the lift adds no place: the velocity is that of the last move
    QTest::newRow("parabola, lifted 8 ms later") << parabola << qint64(2088) << 1599.99951f;
    QTest::newRow("upwards") << series(9, 500, 7,
                                       [](int i) { return 420.5 - 3.25 * i - 0.125 * i * i; })
                             << qint64(556) << -750.02478f;
    // a lift more than 40 ms after the last move: the pointer has stopped
    // (PlatformVelocityTracker.kt:110-114)
    QTest::newRow("rest before the lift") << uniform << qint64(1101) << 0.0f;
    QTest::newRow("rest of exactly 40 ms") << uniform << qint64(1100) << 999.998718f;
    // fewer than three samples give none (VelocityTracker.kt:179-183, 274)
    QTest::newRow("one sample") << Samples { { 1000, 10.0 } } << qint64(1000) << 0.0f;
    QTest::newRow("two samples") << Samples { { 1000, 10.0 }, { 1010, 30.0 } } << qint64(1010)
                                 << 0.0f;
    QTest::newRow("three samples")
            << Samples { { 1000, 10.0 }, { 1010, 30.0 }, { 1016, 39.0 } } << qint64(1016)
            << 1312.49548f;
    // only what is no older than 100 ms than the newest counts (VelocityTracker.kt:263)
    QTest::newRow("older than the horizon")
            << series(15, 3000, 10, [](int i) { return 0.002 * std::pow(10.0 * i, 2.5) / 10.0; })
            << qint64(3140) << 792.131287f;
    // more than 40 ms between two samples: only what came after (VelocityTracker.kt:263)
    QTest::newRow("a pause on the way")
            << Samples { { 0, 0.0 },   { 10, 20.0 }, { 20, 40.0 }, { 70, 41.0 },
                         { 80, 47.0 }, { 90, 55.0 }, { 100, 65.0 } }
            << qint64(100) << 1100.0011f;
    QTest::newRow("a pause that leaves two")
            << Samples { { 0, 0.0 }, { 10, 20.0 }, { 20, 40.0 }, { 70, 41.0 }, { 80, 47.0 } }
            << qint64(80) << 0.0f;
    // the last 20 (VelocityTracker.kt:31, 226-229)
    QTest::newRow("more than the history")
            << series(30, 100, 4, [](int i) { return 50.0 + 0.5 * i + 0.03 * i * i; })
            << qint64(216) << 560.002991f;
    // both count, where Android's tracker keeps the later one
    QTest::newRow("two at the same time")
            << Samples { { 0, 0.0 },   { 8, 5.0 },   { 16, 12.0 },
                         { 16, 13.0 }, { 24, 22.0 }, { 32, 33.0 } }
            << qint64(32) << 1537.49817f;
    // no fit: what is no number is no velocity (VelocityTracker.kt:309-310)
    QTest::newRow("all at the same time")
            << Samples { { 5, 1.0 }, { 5, 2.0 }, { 5, 4.0 } } << qint64(5) << 0.0f;
    QTest::newRow("at rest") << Samples { { 0, 77.0 }, { 10, 77.0 }, { 20, 77.0 }, { 30, 77.0 } }
                             << qint64(30) << 0.0f;
    // The gestures of the comparison with the running original, a finger's y at every 16 ms
    // (tools/compose_reference/reference/bottom_sheet/<scene>.<scheme>/track.json, "gesture")
    QTest::newRow("release_up: a rest of 160 ms before the lift")
            << Samples { { 0, 200.0 },  { 16, 184.0 }, { 32, 168.0 },  { 48, 188.0 },
                         { 64, 201.0 }, { 80, 209.0 }, { 96, 213.0 },  { 112, 215.0 },
                         { 128, 216.0 }, { 288, 216.0 } }
            << qint64(288) << 0.0f;
    QTest::newRow("release_down: faster and faster")
            << Samples { { 0, 200.0 },  { 16, 184.0 }, { 32, 168.0 },  { 48, 176.0 },
                         { 64, 188.0 }, { 80, 204.0 }, { 96, 224.0 },  { 112, 248.0 },
                         { 128, 276.0 }, { 144, 308.0 } }
            << qint64(144) << 2125.02051f;
    QTest::newRow("swipe_up_rest")
            << Samples { { 0, 200.0 },  { 16, 184.0 }, { 32, 168.0 },
                         { 48, 152.0 }, { 64, 136.0 }, { 80, 120.0 } }
            << qint64(80) << -1000.00549f;
    QTest::newRow("swipe_up_below_half: down and back up")
            << Samples { { 0, 200.0 },   { 16, 184.0 },  { 32, 168.0 },  { 48, 208.0 },
                         { 64, 264.0 },  { 80, 314.0 },  { 96, 330.0 },  { 112, 340.0 },
                         { 128, 344.0 }, { 144, 342.0 }, { 160, 334.0 }, { 176, 320.0 } }
            << qint64(176) << -1062.47229f;
    QTest::newRow("uneven times")
            << Samples { { 10, 400.0 }, { 19, 404.5 },  { 25, 409.25 }, { 38, 425.0 },
                         { 41, 430.5 }, { 57, 462.75 }, { 66, 485.0 } }
            << qint64(70) << 2748.30542f;
}

void tst_ComposeVelocity::velocity()
{
    QFETCH(Samples, samples);
    QFETCH(qint64, lift);
    QFETCH(float, expected);
    ComposeVelocity tracker;
    tracker.press(samples.first().time, samples.first().position);
    for (qsizetype i = 1; i < samples.size(); ++i)
        tracker.move(samples.at(i).time, samples.at(i).position);
    const double velocity = tracker.release(lift);
    QVERIFY2(float(velocity) == expected,
             qPrintable(QStringLiteral("%1, expected %2")
                                .arg(velocity, 0, 'g', 10)
                                .arg(double(expected), 0, 'g', 10)));
}

// A press forgets what came before it (PlatformVelocityTracker.kt:90-92)
void tst_ComposeVelocity::pressBeginsAnew()
{
    ComposeVelocity tracker;
    tracker.press(0, 0.0);
    for (int i = 1; i <= 6; ++i)
        tracker.move(10 * i, 10.0 * i);
    QCOMPARE(float(tracker.release(60)), 999.998718f);
    tracker.press(70, 500.0);
    tracker.move(80, 500.0);
    QCOMPARE(tracker.release(80), 0.0);
    // three at one place: what the fit leaves of nothing in single precision
    tracker.move(90, 500.0);
    QCOMPARE(float(tracker.release(90)), -0.103652328f);
}

// The tracker of the side sheet and the swipeable row: two samples give their slope, and of
// two at one time the later one counts
void tst_ComposeVelocity::androidsTrackerIsAsItWas()
{
    PointerVelocity tracker;
    tracker.press(1000, 10.0);
    tracker.move(1010, 30.0);
    QCOMPARE(tracker.release(1010), 2000.0);
    PointerVelocity same;
    same.press(0, 0.0);
    same.move(10, 10.0);
    same.move(20, 99.0);
    same.move(20, 20.0);
    QCOMPARE(same.release(20), 1000.0);
}

QTEST_GUILESS_MAIN(tst_ComposeVelocity)

#include "tst_composevelocity.moc"
