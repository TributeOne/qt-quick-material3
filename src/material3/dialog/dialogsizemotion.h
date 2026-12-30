// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the AnimatedContainer of its DatePickerDialog
// (date_picker.dart:52, 809-813) and of its TimePickerDialog (time_picker.dart:45,
// 2736-2743), and from the Flutter framework 3.47.9 (https://github.com/flutter/flutter): what an
// AnimatedContainer does with another size (widgets/implicit_animations.dart:384-405).
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the
// BSD 3-Clause License. The way by a spring is that of Compose Material 3 1.5.0
// (https://developer.android.com/jetpack/androidx/releases/compose-material3, DatePicker.kt).
// Copyright 2022 The Android Open Source Project. Used under the Apache License, Version 2.0. See
// THIRD_PARTY_NOTICES.md for both. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#pragma once

#include "motion/animationcontroller.h"
#include "motion/motionclock.h"
#include "spring/springsimulation.h"

#include <QtQml/qqmlparserstatus.h>
#include <QtQml/qqmlregistration.h>
#include <QtCore/QObject>
#include <QtCore/QSizeF>

#include <memory>
#include <optional>

namespace Material3 {

// The size of a dialog on the way to another one, when its contents are others: width and height
// go from what they are to target. Not for apps: DatePickerDialog has its size from it.
//
// Both sides are on one clock, 200 ms along easeIn. Another target on the way begins it anew from
// the size there is then, for a side that keeps its target too, as in the source. The same target
// again changes nothing, and the first one is a size and no change of one.
//
// With Material 3 Expressive a dialog whose contents move by springs changes them between
// beginChange() and endChange(): another target that comes meanwhile is gone to by the default
// spatial spring of the motion scheme, both sides from where they are with the velocity they have,
// as the SizeTransform of Compose's DatePicker does (compose material3 1.5.0: DatePicker.kt:
// 1495-1496, 1530-1535).
// Another target at any other time, as that of a window that is turned, is gone to in the 200 ms,
// also in the middle of a spring, from the size there is then. With Material 3 the two calls do
// nothing.
//
// target is the size as it is to be. How much of it follows Theme.textScale is the dialog's own
// matter, since it is not the same in the two dialogs of the source (date_picker.dart:788-795,
// time_picker.dart:2585-2625).
class DialogSizeMotion : public QObject, public QQmlParserStatus, private MotionClock::Client
{
    Q_OBJECT
    Q_INTERFACES(QQmlParserStatus)
    Q_PROPERTY(QSizeF target READ target WRITE setTarget NOTIFY targetChanged REQUIRED FINAL)
    // Whether the dialog is shown: while it is not, another target is the size at once
    Q_PROPERTY(bool shown READ isShown WRITE setShown NOTIFY shownChanged REQUIRED FINAL)
    Q_PROPERTY(qreal width READ width NOTIFY widthChanged FINAL)
    Q_PROPERTY(qreal height READ height NOTIFY heightChanged FINAL)
    // Whether it is on its way
    Q_PROPERTY(bool moving READ isMoving NOTIFY movingChanged FINAL)
    QML_ELEMENT

public:
    explicit DialogSizeMotion(QObject *parent = nullptr);
    ~DialogSizeMotion() override;

    QSizeF target() const { return m_target; }
    void setTarget(const QSizeF &target);
    bool isShown() const { return m_shown; }
    void setShown(bool shown);
    qreal width() const { return m_size.width(); }
    qreal height() const { return m_size.height(); }

    bool isMoving() const { return m_moving; }

    Q_INVOKABLE void beginChange();
    Q_INVOKABLE void endChange();
    // The target is the size at once
    Q_INVOKABLE void land();

    void classBegin() override { }
    void componentComplete() override;

signals:
    void targetChanged();
    void shownChanged();
    void widthChanged();
    void heightChanged();
    void movingChanged();

private:
    struct Sides;

    void tellMoving();
    void setSize(const QSizeF &size);
    void advance(double milliseconds) override;
    bool isRunning() const override { return m_springs || m_controller.running; }

    AnimationController m_controller;
    // While it goes by a spring
    std::unique_ptr<Sides> m_springs;
    // From beginChange() to endChange()
    std::optional<SpringDescription> m_spring;
    bool m_moving = false;
    QSizeF m_target { 0.0, 0.0 };
    QSizeF m_from { 0.0, 0.0 };
    QSizeF m_size { 0.0, 0.0 };
    bool m_shown = false;
    bool m_complete = false;
};

} // namespace Material3
