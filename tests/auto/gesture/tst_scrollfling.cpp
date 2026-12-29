// SPDX-License-Identifier: BSD-3-Clause
#include "gesture/scrollfling.h"

#include <QtTest/QTest>

#include <cmath>

using Material3::ScrollFling;

// The velocity with which the source's scroll views are let go, by the platform. What is expected
// was read from the running original (material_ui 1.14.0 on Flutter 3.47.9): for the strokes,
// DragEndDetails.primaryVelocity of a finger on its pages, for the short series the estimate of its
// trackers, with the check of a fling (gestures/monodrag.dart:1006-1029).
class tst_ScrollFling : public QObject
{
    Q_OBJECT

private slots:
    void release_data();
    void release();
    void pressBeginsAnew();
    void lastOneTakenBack();
    void limits();
};

struct Sample
{
    qint64 time;
    double place;
};
using Samples = QList<Sample>;

// As many moves, each so many ms and px after the one before
static Samples steady(int moves, int every, double each)
{
    Samples samples;
    for (int i = 0; i <= moves; ++i)
        samples.append({ qint64(every) * i, each * i });
    return samples;
}

void tst_ScrollFling::release_data()
{
    QTest::addColumn<ScrollFling::Platform>("platform");
    QTest::addColumn<Samples>("samples");
    QTest::addColumn<qint64>("rested");
    QTest::addColumn<double>("expected");

    Samples zigzag;
    for (int i = 0; i <= 40; ++i)
        zigzag.append({ 8 * i, 3.0 * i + i % 2 });
    // more than 20 within 100 ms
    Samples dense;
    for (int i = 0; i <= 30; ++i)
        dense.append({ 4 * i, 0.002 * i * i * i });

    QTest::newRow("Android, steady, 500 px/s, stands 39 ms")
            << ScrollFling::Android << Samples { { 0, 0 }, { 16, -8.0 }, { 32, -16.0 },
            { 48, -24.0 }, { 64, -32.0 }, { 80, -40.0 }, { 96, -48.0 }, { 112, -56.0 },
            { 128, -64.0 } } << qint64(39) << -500.0000000000119;
    QTest::newRow("Android, steady, 500 px/s, stands 41 ms")
            << ScrollFling::Android << Samples { { 0, 0 }, { 16, -8.0 }, { 32, -16.0 },
            { 48, -24.0 }, { 64, -32.0 }, { 80, -40.0 }, { 96, -48.0 }, { 112, -56.0 },
            { 128, -64.0 } } << qint64(41) << 0.0;
    QTest::newRow("Android, one move: 19")
            << ScrollFling::Android << Samples { { 0, 0 }, { 16, -19.0 } } << qint64(0) << 0.0;
    QTest::newRow("Android, two moves: 1 19")
            << ScrollFling::Android << Samples { { 0, 0 }, { 16, -1.0 }, { 32, -20.0 } }
            << qint64(0) << -1749.999999999987;
    QTest::newRow("Android, comes to 50 px/s from more, under")
            << ScrollFling::Android << Samples { { 0, 0 }, { 16, -10.0 }, { 32, -20.0 },
            { 48, -30.0 }, { 64, -39.0 }, { 80, -46.0 }, { 96, -51.0 }, { 112, -54.0 },
            { 128, -56.18 } } << qint64(0) << 0.0;
    QTest::newRow("Android, comes to 50 px/s from more, over")
            << ScrollFling::Android << Samples { { 0, 0 }, { 16, -10.0 }, { 32, -20.0 },
            { 48, -30.0 }, { 64, -39.0 }, { 80, -46.0 }, { 96, -51.0 }, { 112, -54.0 },
            { 128, -56.19 } } << qint64(0) << -50.156250000011745;
    QTest::newRow("Android, steady, every 8 ms, under")
            << ScrollFling::Android << steady(41, 8, -1.496) << qint64(0) << 0.0;
    QTest::newRow("Android, steady, every 33 ms, over")
            << ScrollFling::Android << Samples { { 0, 0 }, { 33, -6.006 }, { 66, -12.012 },
            { 99, -18.018 }, { 132, -24.024 }, { 165, -30.03 }, { 198, -36.036 },
            { 231, -42.042 }, { 264, -48.048 }, { 297, -54.054 }, { 330, -60.06 } } << qint64(0)
            << -182.00000000000065;
    QTest::newRow("IOS, gets faster, over")
            << ScrollFling::IOS << Samples { { 0, 0 }, { 16, -0.47 }, { 32, -0.94 },
            { 48, -1.41 }, { 64, -2.35 }, { 80, -3.29 }, { 96, -4.7 }, { 112, -6.58 },
            { 128, -9.4 }, { 144, -13.16 }, { 160, -18.33 } } << qint64(0) << -204.15624999999952;
    QTest::newRow("IOS, steady, 500 px/s, stands 39 ms")
            << ScrollFling::IOS << Samples { { 0, 0 }, { 16, -8.0 }, { 32, -16.0 }, { 48, -24.0 },
            { 64, -32.0 }, { 80, -40.0 }, { 96, -48.0 }, { 112, -56.0 }, { 128, -64.0 } }
            << qint64(39) << -500.0;
    QTest::newRow("IOS, steady, 500 px/s, stands 41 ms")
            << ScrollFling::IOS << Samples { { 0, 0 }, { 16, -8.0 }, { 32, -16.0 }, { 48, -24.0 },
            { 64, -32.0 }, { 80, -40.0 }, { 96, -48.0 }, { 112, -56.0 }, { 128, -64.0 } }
            << qint64(41) << 0.0;
    QTest::newRow("IOS, one move: 19")
            << ScrollFling::IOS << Samples { { 0, 0 }, { 16, -19.0 } } << qint64(0) << 0.0;
    QTest::newRow("IOS, steady, every 8 ms, under")
            << ScrollFling::IOS << steady(64, 8, -0.944) << qint64(0) << 0.0;
    QTest::newRow("IOS, steady, every 8 ms, over")
            << ScrollFling::IOS << steady(64, 8, -0.952) << qint64(0) << -118.99999999999977;
    QTest::newRow("MacOS, gets faster, over")
            << ScrollFling::MacOS << Samples { { 0, 0 }, { 16, -0.47 }, { 32, -0.94 },
            { 48, -1.41 }, { 64, -2.35 }, { 80, -3.29 }, { 96, -4.7 }, { 112, -6.58 },
            { 128, -9.4 }, { 144, -13.16 }, { 160, -18.33 } } << qint64(0) << -243.81249999999943;
    QTest::newRow("MacOS, steady, 500 px/s, stands 39 ms")
            << ScrollFling::MacOS << Samples { { 0, 0 }, { 16, -8.0 }, { 32, -16.0 },
            { 48, -24.0 }, { 64, -32.0 }, { 80, -40.0 }, { 96, -48.0 }, { 112, -56.0 },
            { 128, -64.0 } } << qint64(39) << -500.0;
    QTest::newRow("MacOS, steady, 500 px/s, stands 41 ms")
            << ScrollFling::MacOS << Samples { { 0, 0 }, { 16, -8.0 }, { 32, -16.0 },
            { 48, -24.0 }, { 64, -32.0 }, { 80, -40.0 }, { 96, -48.0 }, { 112, -56.0 },
            { 128, -64.0 } } << qint64(41) << 0.0;
    QTest::newRow("MacOS, steady 8, then 2 moves in place")
            << ScrollFling::MacOS << Samples { { 0, 0 }, { 16, -8.0 }, { 32, -16.0 },
            { 48, -24.0 }, { 64, -32.0 }, { 80, -40.0 }, { 96, -48.0 }, { 112, -56.0 },
            { 128, -56.0 }, { 144, -56.0 } } << qint64(0) << 0.0;
    QTest::newRow("MacOS, steady, every 8 ms, under")
            << ScrollFling::MacOS << steady(64, 8, -0.944) << qint64(0) << 0.0;
    QTest::newRow("MacOS, steady, every 8 ms, over")
            << ScrollFling::MacOS << steady(64, 8, -0.952) << qint64(0) << -118.99999999999977;
    QTest::newRow("Android, long")
            << ScrollFling::Android << zigzag << qint64(0) << 364.5104895104896;
    QTest::newRow("IOS, long")
            << ScrollFling::IOS << zigzag << qint64(0) << 337.5;
    QTest::newRow("MacOS, long")
            << ScrollFling::MacOS << zigzag << qint64(0) << 412.5;
    QTest::newRow("Android, dense")
            << ScrollFling::Android << dense << qint64(0) << 1244.4500000000023;
    QTest::newRow("IOS, dense")
            << ScrollFling::IOS << dense << qint64(0) << 1172.4500000000005;
    QTest::newRow("MacOS, dense")
            << ScrollFling::MacOS << dense << qint64(0) << 1223.3;
    QTest::newRow("Android, fastest")
            << ScrollFling::Android << Samples { { 0, 0.0 }, { 8, 720.0 }, { 16, 1440.0 },
            { 24, 2160.0 }, { 32, 2880.0 }, { 40, 3600.0 } } << qint64(0) << 8000.0;
    QTest::newRow("IOS, fastest")
            << ScrollFling::IOS << Samples { { 0, 0.0 }, { 8, 720.0 }, { 16, 1440.0 },
            { 24, 2160.0 }, { 32, 2880.0 }, { 40, 3600.0 } } << qint64(0) << 8000.0;
    QTest::newRow("MacOS, fastest")
            << ScrollFling::MacOS << Samples { { 0, 0.0 }, { 8, 720.0 }, { 16, 1440.0 },
            { 24, 2160.0 }, { 32, 2880.0 }, { 40, 3600.0 } } << qint64(0) << 64000.0;
    QTest::newRow("Android, one")
            << ScrollFling::Android << Samples { { 0, 5.0 } } << qint64(0) << 0.0;
    QTest::newRow("IOS, one")
            << ScrollFling::IOS << Samples { { 0, 5.0 } } << qint64(0) << 0.0;
    QTest::newRow("MacOS, one")
            << ScrollFling::MacOS << Samples { { 0, 5.0 } } << qint64(0) << 0.0;
    QTest::newRow("Android, two")
            << ScrollFling::Android << Samples { { 0, 0.0 }, { 8, 20.0 } } << qint64(0) << 0.0;
    QTest::newRow("IOS, two")
            << ScrollFling::IOS << Samples { { 0, 0.0 }, { 8, 20.0 } } << qint64(0) << 125.0;
    QTest::newRow("MacOS, two")
            << ScrollFling::MacOS << Samples { { 0, 0.0 }, { 8, 20.0 } } << qint64(0) << 500.0;
    QTest::newRow("Android, three")
            << ScrollFling::Android << Samples { { 0, 0.0 }, { 8, 20.0 }, { 16, 50.0 } }
            << qint64(0) << 4374.9999999999945;
    QTest::newRow("IOS, three")
            << ScrollFling::IOS << Samples { { 0, 0.0 }, { 8, 20.0 }, { 16, 50.0 } } << qint64(0)
            << 1062.5;
    QTest::newRow("MacOS, three")
            << ScrollFling::MacOS << Samples { { 0, 0.0 }, { 8, 20.0 }, { 16, 50.0 } }
            << qint64(0) << 2375.0;
    QTest::newRow("Android, same time")
            << ScrollFling::Android << Samples { { 0, 0.0 }, { 8, 20.0 }, { 8, 30.0 },
            { 16, 50.0 }, { 24, 60.0 } } << qint64(0) << 1310.483870967752;
    QTest::newRow("IOS, same time")
            << ScrollFling::IOS << Samples { { 0, 0.0 }, { 8, 20.0 }, { 8, 30.0 }, { 16, 50.0 },
            { 24, 60.0 } } << qint64(0) << 937.5;
    QTest::newRow("MacOS, same time")
            << ScrollFling::MacOS << Samples { { 0, 0.0 }, { 8, 20.0 }, { 8, 30.0 }, { 16, 50.0 },
            { 24, 60.0 } } << qint64(0) << 1875.0;
    QTest::newRow("Android, held")
            << ScrollFling::Android << Samples { { 0, 0.0 }, { 8, 20.0 }, { 16, 40.0 },
            { 76, 50.0 }, { 84, 60.0 }, { 92, 75.0 } } << qint64(0) << 2187.5000000000027;
    QTest::newRow("IOS, held")
            << ScrollFling::IOS << Samples { { 0, 0.0 }, { 8, 20.0 }, { 16, 40.0 }, { 76, 50.0 },
            { 84, 60.0 }, { 92, 75.0 } } << qint64(0) << 631.25;
    QTest::newRow("MacOS, held")
            << ScrollFling::MacOS << Samples { { 0, 0.0 }, { 8, 20.0 }, { 16, 40.0 },
            { 76, 50.0 }, { 84, 60.0 }, { 92, 75.0 } } << qint64(0) << 1212.5;
    QTest::newRow("Android, held 40")
            << ScrollFling::Android << Samples { { 0, 0.0 }, { 8, 20.0 }, { 16, 40.0 },
            { 56, 50.0 }, { 64, 60.0 }, { 72, 75.0 } } << qint64(0) << 221.37914123800385;
    QTest::newRow("IOS, held 40")
            << ScrollFling::IOS << Samples { { 0, 0.0 }, { 8, 20.0 }, { 16, 40.0 }, { 56, 50.0 },
            { 64, 60.0 }, { 72, 75.0 } } << qint64(0) << 681.25;
    QTest::newRow("MacOS, held 40")
            << ScrollFling::MacOS << Samples { { 0, 0.0 }, { 8, 20.0 }, { 16, 40.0 },
            { 56, 50.0 }, { 64, 60.0 }, { 72, 75.0 } } << qint64(0) << 1225.0;
    QTest::newRow("Android, turned")
            << ScrollFling::Android << Samples { { 0, 0.0 }, { 8, 20.0 }, { 16, 40.0 },
            { 24, 60.0 }, { 32, 50.0 }, { 40, 35.0 } } << qint64(0) << -2274.553571428581;
    QTest::newRow("IOS, turned")
            << ScrollFling::IOS << Samples { { 0, 0.0 }, { 8, 20.0 }, { 16, 40.0 }, { 24, 60.0 },
            { 32, 50.0 }, { 40, 35.0 } } << qint64(0) << 968.75;
    QTest::newRow("MacOS, turned")
            << ScrollFling::MacOS << Samples { { 0, 0.0 }, { 8, 20.0 }, { 16, 40.0 },
            { 24, 60.0 }, { 32, 50.0 }, { 40, 35.0 } } << qint64(0) << -812.5;
}

// The two do the same sum in another order, in doubles. For the source's (gestures/lsq_solver.dart)
// the error is at most about the rounding of a double, 1.1e-16, times its 60 steps, the square of
// the longest time, 100 ms, and the sum of the places times their weights, which is under 10000 a
// second here: less than 1e-6.
void tst_ScrollFling::release()
{
    QFETCH(ScrollFling::Platform, platform);
    QFETCH(Samples, samples);
    QFETCH(qint64, rested);
    QFETCH(double, expected);
    for (const double direction : { 1.0, -1.0 }) {
        ScrollFling fling(platform);
        fling.press(samples.constFirst().time, direction * samples.constFirst().place);
        for (qsizetype i = 1; i < samples.size(); ++i)
            fling.move(samples.at(i).time, direction * samples.at(i).place);
        const double velocity = fling.release(rested);
        QVERIFY2(std::abs(velocity - direction * expected) < 1e-6,
                 qPrintable(QStringLiteral("%1, expected %2")
                                    .arg(velocity, 0, 'g', 12)
                                    .arg(direction * expected, 0, 'g', 12)));
    }
}

static void feed(ScrollFling &fling, const Samples &samples)
{
    fling.press(samples.constFirst().time, samples.constFirst().place);
    for (qsizetype i = 1; i < samples.size(); ++i)
        fling.move(samples.at(i).time, samples.at(i).place);
}

void tst_ScrollFling::pressBeginsAnew()
{
    for (const auto platform : { ScrollFling::Android, ScrollFling::IOS, ScrollFling::MacOS }) {
        ScrollFling fling(platform);
        QCOMPARE(fling.release(0), 0.0);
        feed(fling, steady(8, 8, 10));
        QVERIFY(std::abs(fling.release(0) - 1250.0) < 1e-6);
        // elsewhere, and 30 ms after the last move of the press before
        const qint64 time = 94;
        fling.press(time, 300.0);
        fling.move(time + 8, 301.0);
        fling.move(time + 16, 302.0);
        QCOMPARE(fling.release(0), 0.0);
    }
}

void tst_ScrollFling::lastOneTakenBack()
{
    for (const auto platform : { ScrollFling::Android, ScrollFling::IOS, ScrollFling::MacOS }) {
        ScrollFling fling(platform);
        feed(fling, steady(8, 8, 10));
        fling.move(72, 200.0);
        QVERIFY(std::abs(fling.release(0) - 1250.0) > 1.0);
        fling.withdraw();
        QVERIFY(std::abs(fling.release(0) - 1250.0) < 1e-6);
    }
}

// widgets/scroll_physics.dart:457, 469, 472, 780, 807-810 as the original's TabBarView and
// CarouselView have them, on every platform
void tst_ScrollFling::limits()
{
    QCOMPARE(ScrollFling::leastVelocity(ScrollFling::Android), 50.0);
    QCOMPARE(ScrollFling::leastVelocity(ScrollFling::IOS), 100.0);
    QCOMPARE(ScrollFling::leastVelocity(ScrollFling::MacOS), 100.0);
    QCOMPARE(ScrollFling::mostVelocity(ScrollFling::Android), 8000.0);
    QCOMPARE(ScrollFling::mostVelocity(ScrollFling::IOS), 8000.0);
    QCOMPARE(ScrollFling::mostVelocity(ScrollFling::MacOS), 64000.0);
}

QTEST_GUILESS_MAIN(tst_ScrollFling)

#include "tst_scrollfling.moc"
