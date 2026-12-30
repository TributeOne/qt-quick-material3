// SPDX-License-Identifier: BSD-3-Clause
// Derived from Compose Material 3 1.5.0
// (https://developer.android.com/jetpack/androidx/releases/compose-material3): the switch between
// the calendar and the field of its DatePicker (DatePicker.kt:1472-1535), and from Compose
// Animation 1.12.0: what its AnimatedContent does with a switch that turns back on its way
// (AnimatedVisibility.kt:942-978, EnterExitTransition.kt:1175-1189, 1416-1430).
// Copyright 2022 The Android Open Source Project. Used under the Apache License, Version 2.0, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#pragma once

#include "dialog/pointermask.h"
#include "motion/motionclock.h"

#include <QtQml/qqmlparserstatus.h>
#include <QtQml/qqmlregistration.h>
#include <QtCore/QObject>
#include <QtCore/QPointer>
#include <QtQuick/QQuickItem>

#include <memory>

namespace Material3 {

// One of the two contents of a DatePickerDialog, the calendar or the field, on its way in or out.
// Not for apps: the dialog has one for each.
//
// With Material 3 a content is there or not, as in the source (date_picker.dart:743-772): nothing
// here moves and no spring is made. With Material 3 Expressive it comes and goes by the springs of
// the motion scheme (DatePicker.kt:1489-1528):
// - in: its place by the default spatial spring, its opacity by the default effects spring;
// - out: its place by the default spatial spring, its opacity by the fast effects spring;
// - in again while it still goes out: both by the spring that AnimatedContent has where no
//   other is given, of the stiffness 400 without a bounce (EnterExitTransition.kt:1253-1261),
//   from where it is and with the velocity it has. Out again while it still comes in is out, by
//   the springs of that, with the velocity too.
// The scheme is asked for at each change of shown (springs.h). So a way goes on by springs when the
// theme becomes Material 3 meanwhile, and ends at once with the next change.
//
// A content that goes keeps its looks, so it is not disabled, and answers nothing any more: the
// pointer finds nothing in it, what it holds of the pointer is taken from it, it gives up the
// focus, and the Tab key does not come to it.
//
// - shown: whether it is the content of the moment. The first value is no change.
// - there: whether it exists: shown, or still on its way out. It is false for a moment where
//   a content comes back that still goes out, so that a Loader makes it anew: which contents
//   are new does not depend on how fast somebody switches.
// - away: how far it is out, as a share of the way, 0 at its place and 1 where it comes from
//   and goes to; it goes below 0 before it rests with the expressive scheme. A share, so that the
//   way may become another length meanwhile.
// - content: the Loader that has it, a scope of the focus.
class DatePickerSlide : public QObject, public QQmlParserStatus, private MotionClock::Client
{
    Q_OBJECT
    Q_INTERFACES(QQmlParserStatus)
    Q_PROPERTY(bool shown READ isShown WRITE setShown NOTIFY shownChanged REQUIRED FINAL)
    Q_PROPERTY(QQuickItem *content READ content WRITE setContent NOTIFY contentChanged FINAL)
    Q_PROPERTY(bool there READ isThere NOTIFY thereChanged FINAL)
    Q_PROPERTY(bool moving READ isMoving NOTIFY movingChanged FINAL)
    Q_PROPERTY(qreal away READ away NOTIFY awayChanged FINAL)
    Q_PROPERTY(qreal opacity READ opacity NOTIFY opacityChanged FINAL)
    QML_ELEMENT

public:
    explicit DatePickerSlide(QObject *parent = nullptr);
    ~DatePickerSlide() override;

    bool isShown() const { return m_shown; }
    void setShown(bool shown);
    QQuickItem *content() const { return m_content; }
    void setContent(QQuickItem *content);
    bool isThere() const { return m_there; }
    bool isMoving() const { return m_way != nullptr; }
    qreal away() const { return m_away; }
    qreal opacity() const { return m_opacity; }

    void classBegin() override { }
    void componentComplete() override;

signals:
    void shownChanged();
    void contentChanged();
    void thereChanged();
    void movingChanged();
    void awayChanged();
    void opacityChanged();

private:
    // Two springs, while it moves
    struct Way;

    void change();
    void silence();
    void setThere(bool there);
    void setPlace(qreal away, qreal opacity);
    void settle(bool anew);
    void advance(double milliseconds) override;
    bool isRunning() const override { return m_way != nullptr; }

    std::unique_ptr<Way> m_way;
    QPointer<QQuickItem> m_content;
    PointerMask m_mask;
    qreal m_away = 1.0;
    qreal m_opacity = 0.0;
    bool m_shown = false;
    bool m_there = false;
    bool m_complete = false;
};

} // namespace Material3
