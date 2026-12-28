// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the icon and the texts of a step of its Stepper
// (stepper.dart); and from the Flutter framework 3.47.9 (https://github.com/flutter/flutter): its
// AnimatedCrossFade (widgets/animated_cross_fade.dart).
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the
// BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are
// part of this project (BSD-3-Clause, see LICENSE).
//
// The references S are lines of stepper.dart.

#pragma once

#include "motion/animationcontroller.h"
#include "motion/motionclock.h"
#include "step.h"
#include "stepmotion.h"
#include "stepperframe.h"

#include <QtQml/QQmlParserStatus>
#include <QtQml/qqmlregistration.h>
#include <QtGui/QColor>
#include <QtCore/QObject>
#include <QtCore/QPointer>

namespace Material3 {


// What the header of one step shows at a moment, and nothing an app uses: the circle and the
// triangle of its icon with what is in them, and the colors.
//
// The motion of the icon is the source's (S:592-612). A step that keeps its state has a plain
// icon, whose circle goes to another color in 200 ms (S:540-542). One whose state is another one
// than at the build before has a cross fade between the circle and the triangle of an error in
// its place, and that one is new and stands at its end from its first frame: so a change of the
// state is there at once, and the color of the circle with it. Only when the state changes at
// two builds that follow each other the cross fade is there for the second, and shows it in
// 200 ms: the way from an error to another state or back. A build that leaves the state as it is
// ends that.
//
// The colors of the texts always go in 200 ms, along fastOutSlowIn, that of the label linearly
// (S:759-763, 768-772, 781-784). A color of another theme is there at once, which in the source
// fades as well.
class StepLook : public QObject, public QQmlParserStatus, private MotionClock::Client
{
    Q_OBJECT
    Q_INTERFACES(QQmlParserStatus)
    Q_PROPERTY(Material3::StepperFrame *frame READ frame WRITE setFrame NOTIFY frameChanged FINAL)
    Q_PROPERTY(Material3::Step *step READ step WRITE setStep NOTIFY stepChanged FINAL)

    // The state whose icon is in the circle, and that whose is in the triangle: the one that
    // fades out keeps the old state's (S:553-556, 580-583)
    Q_PROPERTY(Material3::Step::State circleState READ circleState NOTIFY moved FINAL)
    Q_PROPERTY(Material3::Step::State triangleState READ triangleState NOTIFY moved FINAL)
    Q_PROPERTY(qreal circleOpacity READ circleOpacity NOTIFY moved FINAL)
    Q_PROPERTY(qreal triangleOpacity READ triangleOpacity NOTIFY moved FINAL)
    // Which of them lies over the other: the one that comes
    Q_PROPERTY(bool triangleOnTop READ isTriangleOnTop NOTIFY moved FINAL)
    Q_PROPERTY(QColor circleColor READ circleColor NOTIFY moved FINAL)
    Q_PROPERTY(QColor triangleColor READ triangleColor NOTIFY moved FINAL)
    // The color of the number and of the icons
    Q_PROPERTY(QColor markColor READ markColor NOTIFY moved FINAL)
    Q_PROPERTY(QColor titleColor READ titleColor NOTIFY moved FINAL)
    Q_PROPERTY(QColor labelColor READ labelColor NOTIFY moved FINAL)
    // The line after the step
    Q_PROPERTY(QColor lineColor READ lineColor NOTIFY moved FINAL)
    // The same in a horizontal Stepper, where the step may have its own (S:950)
    Q_PROPERTY(QColor ownLineColor READ ownLineColor NOTIFY moved FINAL)
    QML_ELEMENT

public:
    static constexpr double duration = 200.0; // kThemeAnimationDuration (theme.dart:20)

    explicit StepLook(QObject *parent = nullptr);
    ~StepLook() override;

    // The opacity of what goes and of what comes, at a value of the cross fade's controller
    // from 0 to 1: Interval(0.0, 0.6) and Interval(0.4, 1.0) of fastOutSlowIn (S:597-598)
    static double firstOpacity(double value);
    static double secondOpacity(double value);

    StepperFrame *frame() const { return m_frame; }
    void setFrame(StepperFrame *frame);
    Step *step() const { return m_step; }
    void setStep(Step *step);

    Step::State circleState() const;
    Step::State triangleState() const;
    qreal circleOpacity() const { return firstOpacity(m_fade.value); }
    qreal triangleOpacity() const { return secondOpacity(m_fade.value); }
    bool isTriangleOnTop() const { return m_state == Step::Error; }
    QColor circleColor() const { return m_circle.shown(); }
    QColor triangleColor() const;
    QColor markColor() const;
    QColor titleColor() const { return m_title.shown(); }
    QColor labelColor() const { return m_label.shown(); }
    QColor lineColor() const;
    QColor ownLineColor() const;

    // The frame's: the next build, or everything at once, or the colors of another theme
    void build();
    void settle();
    void refresh();
    void frameGoes() { m_frame = nullptr; }

    void classBegin() override { }
    void componentComplete() override;

signals:
    void frameChanged();
    void stepChanged();
    void moved();

private:
    void advance(double milliseconds) override;
    bool isRunning() const override;
    void take();
    QColor circleEnd() const;
    QColor textEnd() const;

    StepperFrame *m_frame = nullptr;
    QPointer<Step> m_step;
    AnimationController m_fade { duration };
    // Curves.fastOutSlowIn (S:541, 762; flutter: animation/curves.dart:1867), and no curve for
    // the label (flutter: widgets/implicit_animations.dart:288)
    StepColor m_circle { Easings::legacy };
    StepColor m_title { Easings::legacy };
    StepColor m_label { Easings::linear };
    // The state at the last build, that at the build before, and whether they differ
    Step::State m_state = Step::Indexed;
    Step::State m_oldState = Step::Indexed;
    bool m_active = false;
    bool m_crossFade = false;
    bool m_complete = false;
};

} // namespace Material3
