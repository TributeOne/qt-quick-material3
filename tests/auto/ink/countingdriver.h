// SPDX-License-Identifier: BSD-3-Clause
#pragma once

#include <QtCore/QAnimationDriver>
#include <QtCore/QTimer>

// For the tests that something at rest asks for nothing (scrollbar/tst_idle.cpp,
// animatedicon/tst_animatediconidle.cpp).
//
// Qt's animations at their own pace, and how often they were moved. A window that draws with the
// graphics card draws a frame each time; the software renderer offscreen leaves out those in
// which nothing changed, so the frames alone would not tell.
class CountingDriver : public QAnimationDriver
{
public:
    CountingDriver()
    {
        m_timer.setInterval(8);
        connect(&m_timer, &QTimer::timeout, this, [this] {
            ++ticks;
            advance();
        });
        connect(this, &QAnimationDriver::started, &m_timer, qOverload<>(&QTimer::start));
        connect(this, &QAnimationDriver::stopped, &m_timer, &QTimer::stop);
    }

    int ticks = 0;

private:
    QTimer m_timer;
};
