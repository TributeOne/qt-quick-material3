// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the tap and the drag of its RangeSlider
// (range_slider.dart:1057-1068, 1521-1680), on the recognizers of the Flutter framework
// 3.47.9 (https://github.com/flutter/flutter; gesture/dragfilter.h).
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the
// BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are
// part of this project (BSD-3-Clause, see LICENSE).

#pragma once

#include "sliderinput.h"

QT_BEGIN_NAMESPACE
class QPointingDevice;
QT_END_NAMESPACE

namespace Material3 {

class RangeSliderMotion;

// The presses of a range slider. What sliderinput.h says of the time and the distances applies
// here too, but not all of the rest:
// - The template chooses the thumb of a press itself, by its handles, and cannot be told
//   another one (Qt 6.11.3: QQuickRangeSliderPrivate::handlePress()). So it hears of no press:
//   the thumb is chosen as the source does it (RangeSliderMotion::select()) and is made the
//   pressed one, and from there on the template is told of the places as that of a Slider.
// - A press that may mean either thumb chooses none. The first move sideways decides
//   (range_slider.dart:717-754, 1573-1605).
// - The thumb goes to the pointer with every move of a drag: the way up to the 18 pixels
//   counts (range_slider.dart:1578, 1604), unlike that of a Slider.
// - The two values keep their distance during a drag, and not at a tap
//   (range_slider.dart:1552, 1606-1615).
class RangeSliderInput : public SliderInput
{
public:
    explicit RangeSliderInput(RangeSliderMotion *motion);
    ~RangeSliderInput() override;

    void hold() override;
    void abort() override;

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

    bool pressBegan(const QPointF &place) override;
    bool dragBegan(const QPointF &place) override;
    bool dragMoved(const QPointF &place) override;
    bool tapEnded(const QPointF &place) override;
    bool dragEnded(const QPointF &place) override;

    void mousePressed(QPointerEvent *event, const QPointF &place) override;
    void mouseMoved(QPointerEvent *event, const QPointF &place, bool last) override;

private:
    // _handleDragUpdate (range_slider.dart:1573-1622)
    void update(const QPointF &place, bool last);
    void watch(const QPointingDevice *device);

    RangeSliderMotion *m_range;
    QMetaObject::Connection m_watch;
    // Where the pointer was, and where the template was told that it is
    QPointF m_last;
    QPointF m_told;
    // The control keeps the grab of a mouse
    bool m_mouseKept = false;
};

} // namespace Material3
