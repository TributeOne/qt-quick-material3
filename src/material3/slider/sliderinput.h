// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the tap and the drag of its
// Slider (slider.dart:1153-1168, 1581-1702), on the recognizers of the Flutter framework
// 3.47.9 (https://github.com/flutter/flutter; gesture/dragfilter.h).
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the
// BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are
// part of this project (BSD-3-Clause, see LICENSE).

#pragma once

#include "gesture/dragfilter.h"

namespace Material3 {

class SliderMotionBase;

// The presses of a slider, as the source's recognizers see them (DragFilter). The inside of
// SliderMotion; RangeSliderInput is that of a RangeSlider.
//
// The template computes the value from the place of the pointer, and Slider.qml gives it a
// handle and paddings with which that is the source's arithmetic. The template does so for a
// mouse: the value jumps at the press and follows each pixel. So it is in the source, where a
// mouse has no rival for the press: it does not drag a scrollable (flutter:
// widgets/scroll_configuration.dart:29-37), and a recognizer without a rival wins at once
// (flutter: gestures/arena.dart:254-275).
//
// A finger may be meant for the page. The template gets its press, and is pressed from then
// on, but no more of it: it is told of the places that count, as of those of a mouse.
// - The value goes to the finger with the release of a tap, after the press timeout of 100 ms
//   (slider.dart:1675-1677), or when the finger went 18 pixels sideways. The source waits only
//   where something else wants the finger; Qt Quick cannot tell whether something else does.
// - A tap counts where it began (TapDownDetails, flutter: gestures/tap.dart:722-726).
// - A drag after the press timeout goes on from the value set there: the way up to the 18
//   pixels does not count (slider.dart:1582, 1642-1669; flutter:
//   gestures/monodrag.dart:805-808), so the thumb stays that much behind the finger.
// - A finger that went too far up or down after the press timeout and that nobody took
//   changes nothing more, and the interaction ends with its release.
class SliderInput : public DragFilter
{
public:
    explicit SliderInput(SliderMotionBase *motion);

    // The press timeout is over
    virtual void hold();
    void abort() override;

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

    bool pressBegan(const QPointF &place) override;
    void tapLost() override;
    bool dragBegan(const QPointF &place) override;
    bool dragMoved(const QPointF &place) override;
    bool tapEnded(const QPointF &place) override;
    bool dragEnded(const QPointF &place) override;
    bool strayEnded() override;

    // The left button of a mouse went down, and what came of it
    virtual void mousePressed(QPointerEvent *event, const QPointF &place);
    virtual void mouseMoved(QPointerEvent *event, const QPointF &place, bool last);
    // Whether a finger or a mouse is followed
    bool isFollowing() const { return m_mouse || isBusy(); }
    // Tells the template of a place, as of one of a mouse
    void tell(const QPointF &place, bool last);

    QPointF m_press;

private:
    bool filterMouse(QPointerEvent *event);
    bool filterWheel(QEvent *event);
    void deliver(QEvent *event, qreal x, bool last);

    SliderMotionBase *m_motion;
    // The left button is down
    bool m_mouse = false;
    // An event of the filter's own is on its way to the template
    bool m_delivering = false;
    // What the thumb is beside the finger
    double m_shift = 0.0;
};

} // namespace Material3
