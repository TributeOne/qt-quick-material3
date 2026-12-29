// SPDX-License-Identifier: BSD-3-Clause
#include "reveal/flickablevelocity_p.h"

#include <QtCore/QThread>
#include <QtTest/QTest>

#include <limits>

using Material3::FlickableVelocity;

// Whether a finger that lets a Flickable go has rested, by the times of its events: more than 40 ms
// (flutter 3.47.9: gestures/velocity_tracker.dart:142, 181)
class tst_FlickableVelocity : public QObject
{
    Q_OBJECT

private slots:
    void byTheTimes_data();
    void byTheTimes();
    void withoutAMovement();
    void withoutATime();
    void stalledProgram();
};

void tst_FlickableVelocity::byTheTimes_data()
{
    static constexpr quint64 largest = std::numeric_limits<quint64>::max();
    QTest::addColumn<quint64>("moved");
    QTest::addColumn<quint64>("lifted");
    QTest::addColumn<bool>("rested");
    QTest::newRow("at once") << quint64(1000) << quint64(1000) << false;
    QTest::newRow("40 ms") << quint64(1000) << quint64(1040) << false;
    QTest::newRow("41 ms") << quint64(1000) << quint64(1041) << true;
    QTest::newRow("long") << quint64(1000) << quint64(100000) << true;
    // the difference is not a very long time
    QTest::newRow("before the movement") << quint64(1000) << quint64(999) << false;
    QTest::newRow("long before") << largest << quint64(1) << false;
    QTest::newRow("40 ms, late times") << largest - 40 << largest << false;
    QTest::newRow("41 ms, late times") << largest - 41 << largest << true;
}

void tst_FlickableVelocity::byTheTimes()
{
    QFETCH(quint64, moved);
    QFETCH(quint64, lifted);
    FlickableVelocity velocity;
    // only the last movement counts
    velocity.moved(5);
    velocity.moved(moved);
    QTEST(velocity.hasRested(lifted), "rested");
    // the lift is no movement
    QTEST(velocity.hasRested(lifted), "rested");
}

void tst_FlickableVelocity::withoutAMovement()
{
    const FlickableVelocity velocity;
    QVERIFY(velocity.hasRested(0));
    QVERIFY(velocity.hasRested(10));
}

// A time on one side only says nothing, so the program's clock decides, which every movement
// starts. A lift within 40 ms is tried again on a machine that is too busy
void tst_FlickableVelocity::withoutATime()
{
    const std::pair<quint64, quint64> times[] = { { 0, 0 }, { 1000, 0 }, { 0, 5000 } };
    for (const auto &[moved, lifted] : times) {
        bool seen = false;
        for (int attempt = 0; attempt < 20 && !seen; ++attempt) {
            FlickableVelocity velocity;
            QElapsedTimer since;
            since.start();
            velocity.moved(moved);
            const bool rested = velocity.hasRested(lifted);
            if (since.elapsed() > FlickableVelocity::stoppedTime)
                continue;
            QVERIFY(!rested);
            seen = true;
        }
        QVERIFY(seen);
        FlickableVelocity velocity;
        velocity.moved(moved);
        QThread::msleep(45);
        QVERIFY(velocity.hasRested(lifted));
    }
}

// The program stands still before the lift, and the finger moved up to it: it has not rested by the
// times of the events. By the program's clock, which is all that is left without them, it has
void tst_FlickableVelocity::stalledProgram()
{
    FlickableVelocity velocity;
    velocity.moved(1000);
    QThread::msleep(60);
    QVERIFY(!velocity.hasRested(1008));
    QVERIFY(velocity.hasRested(0));
}

QTEST_MAIN(tst_FlickableVelocity)

#include "tst_flickablevelocity.moc"
