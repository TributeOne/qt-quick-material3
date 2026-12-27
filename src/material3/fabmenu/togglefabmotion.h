// SPDX-License-Identifier: BSD-3-Clause
// Derived from Material's library for Jetpack Compose, Compose Material 3 1.5.0
// (https://developer.android.com/jetpack/androidx/releases/compose-material3): the checked
// progress of its ToggleFloatingActionButton
// (commonMain/androidx/compose/material3/FloatingActionButtonMenu.kt). Copyright 2024 The
// Android Open Source Project. Used under the Apache License, Version 2.0, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).
//
// Short references: FM is compose material3: FloatingActionButtonMenu.kt.

#pragma once

#include "motion/motionclock.h"
#include "spring/springcontroller.h"

#include <QtQml/qqmlparserstatus.h>
#include <QtQml/qqmlregistration.h>
#include <QtCore/QObject>

#include <optional>

namespace Material3 {

// The checked progress of a ToggleFloatingActionButton, and nothing an app uses:
// ToggleFloatingActionButton.qml makes one and reads its size, its corners, its color and
// its icon from progress.
//
// - progress goes to 1 when the button is checked and to 0 when it is not, by the fast
//   spatial spring of the motion scheme of the theme around it (FM:456-461;
//   Springs::motionScheme()), asked when a way begins, in both levels of the style.
// - It is kept in no range, as in the origin, whose functions of it are plain interpolations
//   (FM:584-624): a spring that goes beyond 1 makes the button smaller than its checked
//   size for a moment.
// - A new end on the way keeps the velocity: the origin's is an animateFloatAsState (compose
//   animation core 1.12.0: AnimateAsState.kt:429-443). It rests on the end itself.
// - What it is made with is there at once, and so is a change that nobody sees
//   (motion/itemseen.h). The spring is made with the first way.
class ToggleFabMotion : public QObject, public QQmlParserStatus, private MotionClock::Client
{
    Q_OBJECT
    Q_INTERFACES(QQmlParserStatus)
    Q_PROPERTY(bool checked READ isChecked WRITE setChecked NOTIFY checkedChanged FINAL)
    Q_PROPERTY(qreal progress READ progress NOTIFY progressChanged FINAL)
    Q_PROPERTY(bool running READ isMoving NOTIFY runningChanged FINAL)
    QML_ELEMENT

public:
    explicit ToggleFabMotion(QObject *parent = nullptr);
    ~ToggleFabMotion() override;

    bool isChecked() const { return m_checked; }
    void setChecked(bool checked);
    qreal progress() const { return m_spring ? m_spring->value() : (m_checked ? 1.0 : 0.0); }
    bool isMoving() const { return m_spring && m_spring->isRunning(); }

    void classBegin() override { }
    void componentComplete() override;

signals:
    void checkedChanged();
    void progressChanged();
    void runningChanged();

private:
    void advance(double milliseconds) override;
    bool isRunning() const override;

    bool m_complete = false;
    bool m_checked = false;
    // made with the first way
    std::optional<SpringController> m_spring;
};

} // namespace Material3
