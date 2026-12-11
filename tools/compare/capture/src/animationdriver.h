// SPDX-License-Identifier: BSD-3-Clause

#ifndef MATERIAL3_CAPTURE_ANIMATIONDRIVER_H
#define MATERIAL3_CAPTURE_ANIMATIONDRIVER_H

#include <QtCore/QAbstractAnimation>
#include <QtCore/QVariantAnimation>

// The clock of every animation in the process. Once installed, animation time
// only moves when the program calls advanceBy(), so "150 ms after the press"
// is exactly 150 ms for NumberAnimation, Behavior, Transition, Timer and the
// like, whatever the wall clock does.
//
// Qt stops the driver and falls back to wall-clock timers while only pauses
// are running (a Timer, a PauseAnimation). The endless animation kept running
// here prevents that, so the driver stays the clock from start to end.
//
// Animator types (OpacityAnimator and the like) follow this driver only with
// the basic render loop, where the scene graph renders on this thread. The
// threaded render loop gives them a driver of their own on the render thread.
class StepDriver : public QAnimationDriver
{
    Q_OBJECT

public:
    explicit StepDriver(QObject *parent = nullptr) : QAnimationDriver(parent)
    {
        install();
        m_keepRunning.setStartValue(0);
        m_keepRunning.setEndValue(1);
        m_keepRunning.setDuration(1000);
        m_keepRunning.setLoopCount(-1);
        m_keepRunning.start();
    }

    void advanceBy(qint64 milliseconds)
    {
        m_elapsed += milliseconds;
        advanceAnimation();
    }

    qint64 elapsed() const override { return m_elapsed; }

    // Qt never calls this for a driver it does not own; the program steps
    // with advanceBy().
    void advance() override { }

private:
    qint64 m_elapsed = 0;
    QVariantAnimation m_keepRunning;
};

#endif
