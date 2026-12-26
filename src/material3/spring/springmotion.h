// SPDX-License-Identifier: BSD-3-Clause
#pragma once

#include "motion/motionclock.h"
#include "springcontroller.h"

#include <QtQml/qqmlregistration.h>
#include <QtCore/QObject>

namespace Material3 {

// A number that a spring moves, for a part of the style that is written in QML, and nothing
// an app uses: a SpringController (springcontroller.h) on the clock of the small motions
// (motion/motionclock.h), so that it is stepped with every other animation of Qt and has no
// clock while it rests. A motion object in C++ owns its SpringControllers itself and needs
// none of this.
//
// A component of Material 3 has none: one is made when a component of Material 3 Expressive
// first moves, from SpringParts.motion,
//
//     motion.spring = SpringParts.motion.createObject(control) as SpringMotion;
//     motion.spring.spring = Springs.spring(control.Theme.motionScheme, Springs.DefaultSpatial);
//     motion.spring.animateTo(1);
//
// and its value is read where the component's own animation was read before. Which spring
// moves what comes from the component's origin; the numbers are those of Springs.
//
// - spring: the spring of the next animateTo(); a way that has begun keeps the one it has.
// - value: where it is. It is not kept between bounds: a spring that overshoots goes beyond
//   its end, and what cannot be drawn there is clamped where it is drawn. Written, it is
//   there at once and at rest.
// - animateTo(target): on its way there from where it is, with the velocity it has; with a
//   second argument, with that velocity in units a second, which a drag hands over.
// - snapToEnd: the value is the end itself once it rests (springcontroller.h, "Where it
//   rests"); true unless it is set otherwise, since what is drawn in QML reads the end (a
//   whole pixel, an opacity of 0).
// - stopAtEnd: a way is over where the number first is at its end or beyond it, on the end
//   itself and finished, so that it never goes beyond: for what its origin keeps in a range
//   that ends there (a sheet that settles on an anchor). It holds for the ways that begin
//   after it is set: a way keeps what it began with. Never beyond holds whatever snapToEnd
//   is: a spring that is done in the step that carries it to its end or beyond is on the end
//   too; one that is done short of it, which only a spring without snapToEnd is, rests
//   there, within the tolerance of its end. False unless it is set.
// - running, and finished(): the number rests because a way came to its end by itself. It
//   comes after the other signals of that tick, and only if the number still rests then: a
//   handler that sent it on its way again gets finished() for that way. A way that ends at
//   once, because what it was given is no spring (springcontroller.h, "The port's guard"),
//   is finished before animateTo() returns, so that who waits for finished() never waits for
//   ever. stop() and a written value give none. A spring that is at its end already is on
//   its way until the first tick, as in the source, and finished then.
// - a handler of any of its signals may destroy it, also in the tick of the clock.
// - restTime(from, to, velocity): the milliseconds after which the spring of the moment is
//   done on such a way, for what has to know before (the transition of a popup, which Qt
//   ends by a duration that is fixed when it begins), and passTime(), those after which it
//   first is at the end or beyond it.
class SpringMotion : public QObject, private MotionClock::Client
{
    Q_OBJECT
    Q_PROPERTY(Material3::SpringDescription spring READ spring WRITE setSpring NOTIFY springChanged
               FINAL)
    Q_PROPERTY(qreal value READ value WRITE setValue NOTIFY valueChanged FINAL)
    Q_PROPERTY(qreal target READ target NOTIFY targetChanged FINAL)
    Q_PROPERTY(qreal velocity READ velocity NOTIFY valueChanged FINAL)
    Q_PROPERTY(bool running READ isMoving NOTIFY runningChanged FINAL)
    Q_PROPERTY(bool snapToEnd READ snapToEnd WRITE setSnapToEnd NOTIFY snapToEndChanged FINAL)
    Q_PROPERTY(bool stopAtEnd READ stopAtEnd WRITE setStopAtEnd NOTIFY stopAtEndChanged FINAL)
    QML_ELEMENT

public:
    // No way of a spring of Material is longer; restTime() gives up there
    static constexpr int longestRestTime = 10000;

    explicit SpringMotion(QObject *parent = nullptr);
    ~SpringMotion() override;

    // The first whole millisecond at which a simulation of the spring from a place to an end
    // with a velocity is done (SpringSimulation::isDone); 0 for what is no spring
    static int restTime(const SpringDescription &spring, double from, double to, double velocity);
    // The first whole millisecond at which it is at the end or beyond it, where a spring
    // that goes beyond is for the first time; the rest time for one that does not come there
    // before it rests
    static int passTime(const SpringDescription &spring, double from, double to, double velocity);

    SpringDescription spring() const { return m_controller.spring; }
    void setSpring(const SpringDescription &spring);
    qreal value() const { return m_controller.value(); }
    void setValue(qreal value);
    qreal target() const { return m_controller.target(); }
    qreal velocity() const { return m_controller.velocity(); }
    bool isMoving() const { return m_controller.isRunning(); }
    bool snapToEnd() const { return m_controller.snapToEnd; }
    void setSnapToEnd(bool snapToEnd);
    bool stopAtEnd() const { return m_stopAtEnd; }
    void setStopAtEnd(bool stopAtEnd);

    Q_INVOKABLE void animateTo(qreal target);
    Q_INVOKABLE void animateTo(qreal target, qreal velocity);
    // It stays where it is
    Q_INVOKABLE void stop();
    Q_INVOKABLE int restTime(qreal from, qreal to, qreal velocity) const;
    Q_INVOKABLE int passTime(qreal from, qreal to, qreal velocity) const;

signals:
    void springChanged();
    void valueChanged();
    void targetChanged();
    void runningChanged();
    void snapToEndChanged();
    void stopAtEndChanged();
    void finished();

private:
    void advance(double milliseconds) override;
    bool isRunning() const override;
    // Tells what changed since the numbers given; false when a handler destroyed this object
    bool tell(double value, double target, bool running);

    SpringController m_controller { SpringDescription() };
    bool m_stopAtEnd = false;
    // the way of the moment stops at its end (stopAtEnd when it began), and it began below it
    bool m_stopsAtEnd = false;
    bool m_fromBelow = false;
};

} // namespace Material3
