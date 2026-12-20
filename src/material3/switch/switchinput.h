// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.13.0,
// https://github.com/flutter/packages) and the Flutter framework 3.47.9
// (https://github.com/flutter/flutter): the tap and the horizontal drag of the Switch
// (switch.dart:841-874, 1054-1058; widgets/toggleable.dart:387-392) with the distances of
// the framework's recognizers (gestures/events.dart, gestures/recognizer.dart).
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the
// BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are
// part of this project (BSD-3-Clause, see LICENSE).

#pragma once

#include "gesture/dragfilter.h"

#include <QtQuick/QQuickItem>
#include <QtCore/QPointer>

namespace Material3 {

class SwitchMotion;

// The presses of the control a switch belongs to, a Switch or SwitchDelegate of Qt's
// templates, as the source's recognizers see them (DragFilter). The inside of SwitchMotion.
//
// The templates have a drag of their own, which begins after another distance and takes the
// place of the pointer over the indicator for the position, from which it also takes the new
// value. So the template is told of no move until a drag begins, and:
// - Only a press that began on the switch becomes a drag. A mouse is treated as a finger is,
//   with its own distance.
// - The control's pressed and down stay true until the release also when the press is no tap
//   any more: that is Qt's way for a switch, which keeps its press, and not the source's.
//   Only what is drawn and what the release does follow the source.
// - The release of a tap, and that of a drag that changes the value, go on to the template,
//   which toggles: toggled() comes once, then released() and clicked(), and a binding of
//   checked stays. Any other release is kept from it, and it tells canceled().
class SwitchInput : public DragFilter
{
public:
    explicit SwitchInput(SwitchMotion *motion);

    QQuickItem *area() const { return m_area; }
    void setArea(QQuickItem *area) { m_area = area; }
    void setMirrored(bool mirrored) { m_mirrored = mirrored; }

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

    bool pressBegan(const QPointF &place) override;
    void tapLost() override;
    bool dragBegan(const QPointF &place) override;
    bool dragMoved(const QPointF &place) override;
    bool tapEnded(const QPointF &place) override;
    bool dragEnded(const QPointF &place) override;
    // only a press on the switch may become a drag (pressBegan())
    bool dragsFrom(const QPointF &scenePosition) const override;

private:
    bool filterMouse(QPointerEvent *event);

    SwitchMotion *m_motion;
    QPointer<QQuickItem> m_area;
    bool m_mirrored = false;
    double m_lastX = 0.0;
};

} // namespace Material3
