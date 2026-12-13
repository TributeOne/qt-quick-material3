// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include "motion/motionclock.h"

#include <functional>

using Material3::MotionClock;

// The clock by itself, stepped (ink/steppedscene.h). What the toggles do with it is in
// toggle/tst_togglemotion.cpp.
class tst_MotionClock : public QObject
{
    Q_OBJECT

private slots:
    void movesUntilItRests();
    void goesWhileItIsMoved();
    void beginsWhileAnotherIsMoved();
};

static const QByteArray scene = "Item { width: 20; height: 20 }";

class Client : public MotionClock::Client
{
public:
    explicit Client(double milliseconds) : left(milliseconds) { }

    double left;
    QList<double> times;
    std::function<void()> moved = [] { };

private:
    void advance(double milliseconds) override
    {
        left -= milliseconds;
        times << milliseconds;
        // a copy: the client may go in it
        const auto tell = moved;
        tell();
    }
    bool isRunning() const override { return left > 0.0; }
};

void tst_MotionClock::movesUntilItRests()
{
    SteppedScene stepped(scene);
    Client client(50.0);
    MotionClock::run(&client);
    MotionClock::run(&client);
    stepped.step(0);
    stepped.step(30);
    stepped.step(30);
    stepped.step(30);
    QCOMPARE(client.times, (QList<double> { 30.0, 30.0 }));
    // and again
    client.left = 10.0;
    MotionClock::run(&client);
    stepped.step(0);
    stepped.step(20);
    QCOMPARE(client.times, (QList<double> { 30.0, 30.0, 20.0 }));
}

void tst_MotionClock::goesWhileItIsMoved()
{
    SteppedScene stepped(scene);
    auto first = std::make_unique<Client>(50.0);
    Client second(50.0);
    first->moved = [&first] { first.reset(); };
    MotionClock::run(first.get());
    MotionClock::run(&second);
    stepped.step(0);
    stepped.step(20);
    QVERIFY(!first);
    stepped.step(40);
    QCOMPARE(second.times, (QList<double> { 20.0, 40.0 }));
}

void tst_MotionClock::beginsWhileAnotherIsMoved()
{
    SteppedScene stepped(scene);
    Client first(50.0);
    Client second(30.0);
    first.moved = [&second] { MotionClock::run(&second); };
    MotionClock::run(&first);
    stepped.step(0);
    stepped.step(20);
    QCOMPARE(second.times, QList<double>());
    stepped.step(20);
    QCOMPARE(second.times, (QList<double> { 20.0 }));
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_MotionClock>(argc, argv);
}

#include "tst_motionclock.moc"
