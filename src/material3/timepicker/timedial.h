// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the dial of its time picker (time_picker.dart,
// _DialState and _DialPainter), and from the Flutter framework 3.47.9
// (https://github.com/flutter/flutter): how its tap and its pan share a press
// (gestures/recognizer.dart, gestures/monodrag.dart).
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the BSD
// 3-Clause License, see THIRD_PARTY_NOTICES.md.
// With Material 3 Expressive the way of its selector is derived from Material's library for Jetpack
// Compose, Compose Material 3 1.5.0
// (https://developer.android.com/jetpack/androidx/releases/compose-material3): its time picker
// (commonMain/androidx/compose/material3/TimePicker.kt). Copyright 2023 The Android Open
// Source Project. Used under the Apache License, Version 2.0, see THIRD_PARTY_NOTICES.md.
// The Qt integration and all changes are part of this project (BSD-3-Clause, see LICENSE).
//
// The references T are lines of time_picker.dart, D of gestures/monodrag.dart.

#pragma once

#include "motion/animationcontroller.h"
#include "motion/motionclock.h"
#include "spring/springcontroller.h"
#include "timepickermodel.h"

#include <QtQml/qqmlregistration.h>
#include <QtQuick/QQuickItem>
#include <QtCore/QPointer>

#include <optional>
#include <vector>

QT_BEGIN_NAMESPACE
class QEventPoint;
QT_END_NAMESPACE

namespace Material3 {

// The dial of a TimePicker, and nothing an app uses: where its selector is, and what a finger or a
// mouse does on it. What is seen are the items in it (TimePickerDial.qml).
//
// Sizes. The circle has half of the shorter side as its radius, at least 74; the numbers stand 28
// inside of it, those of the inner ring another 28, at least 50 from the middle (T:1040-1059).
//
// Motion. The selector goes in 200 ms along Curves.fastOutSlowIn to another time or mode, the
// shorter way (T:1189-1246), and at once to the other ring. Under a finger it does not move by
// itself.
//
// With Material 3 Expressive it goes by the default spatial spring of the motion scheme, the shorter
// way too, half a turn against the clock, and from rest also where it was on its way to another place;
// the same place again changes nothing (compose material3: TimePicker.kt:1741-1788, 3293-3302). To the
// other ring it goes at once there too (:1939-1957). A tap on a minute goes there by the spring too
// (:1912-1927); one on an hour is there at once and goes on to the minutes, for which it waits in
// Compose, and 100 ms more. Which it is, is read when a way begins; a change while the spring is on
// its way bends that way, also when the theme has gone back to Material 3.
//
// Input. A press anywhere on the item counts, also outside of the circle. A tap chooses the nearest
// number, of the minutes the nearest of five (T:1375-1395, 1291-1297); a drag every number it goes
// over, the minutes one by one, with the selector right at the finger's angle (T:1346-1361). Both
// go on from the hour to the minutes at their end. In two rings a place nearer to the inner one is the
// inner one: the border is half way between them (T:1322-1326, 1283-1285).
//
// A press is a tap until it has gone 18 pixels from its beginning (flutter:
// gestures/recognizer.dart:721-737), and then the drag, which has the press alone, begins. Where a
// Flickable around may want the press too the source's drag waits for a way of 36 pixels, and a
// scroller takes the press before that with 18 along its own direction (D:1085-1091,
// gestures/constants.dart:65, 76). So one that goes at less than 30 degrees to the scroller's
// direction across it is the dial's. Qt's Flickable takes a press after its own distance, about 10,
// so the direction is looked at there. A mouse drags from 2 pixels on (gestures/constants.dart:106)
// and scrolls nothing.
//
// Several fingers. A drag has one place: that of the first finger at its beginning, moved by what
// the fingers move from then on. On iOS and macOS that is the mean of all fingers, elsewhere the
// finger that came last alone, and when that one is lifted the first of the others (flutter:
// widgets/scroll_configuration.dart:127-136; D:450-460, 637-651, 738-745, 772-784; measured with
// two fingers). The drag ends with the last finger. Where the first finger was a tap while a second
// one rested, that one still drags: once it has gone 36 pixels, from the place at which the first
// one was pressed, moved by its own way (measured). A third finger that comes then does nothing; in
// the source its tap begins that drag.
//
// Known deviation: 18 pixels, and 36 beside a scroller, on every device, where the source's
// recognizers take the touch slop that Android tells for the device (flutter:
// gestures/events.dart:2561, 2576) and fall back to 18.
class TimeDial : public QQuickItem, private MotionClock::Client
{
    Q_OBJECT
    Q_PROPERTY(Material3::TimePickerModel *model READ model WRITE setModel NOTIFY modelChanged FINAL)
    // Whether several fingers count as one in their middle
    Q_PROPERTY(bool averagesFingers MEMBER m_averages NOTIFY averagesFingersChanged FINAL)
    // The sizes, in the coordinates of the item
    Q_PROPERTY(QPointF middle READ middle NOTIFY layoutChanged FINAL)
    Q_PROPERTY(qreal dialRadius READ dialRadius NOTIFY layoutChanged FINAL)
    Q_PROPERTY(qreal numberRadius READ numberRadius NOTIFY layoutChanged FINAL)
    Q_PROPERTY(qreal innerNumberRadius READ innerNumberRadius NOTIFY layoutChanged FINAL)
    // The selector: its middle, how far that is from the middle of the dial, and the angle of its
    // hand in degrees clockwise from the right
    Q_PROPERTY(QPointF selector READ selector NOTIFY selectorChanged FINAL)
    Q_PROPERTY(qreal selectorDistance READ selectorDistance NOTIFY selectorChanged FINAL)
    Q_PROPERTY(qreal handAngle READ handAngle NOTIFY selectorChanged FINAL)
    // Whether it stands between two numbers and shows its small dot
    Q_PROPERTY(bool betweenNumbers READ isBetweenNumbers NOTIFY selectorChanged FINAL)
    // The number it covers most, -1 for none
    Q_PROPERTY(int coveredNumber READ coveredNumber NOTIFY selectorChanged FINAL)
    QML_ELEMENT

public:
    static constexpr double selectorRadius = 24.0; // generated/time_picker_defaults_m3.g.dart:130

    explicit TimeDial(QQuickItem *parent = nullptr);

    TimePickerModel *model() const { return m_model; }
    void setModel(TimePickerModel *model);

    QPointF middle() const { return { width() / 2, height() / 2 }; }
    double dialRadius() const;
    double numberRadius() const;
    double innerNumberRadius() const;
    QPointF selector() const { return at(m_theta, selectorDistance()); }
    double selectorDistance() const;
    double handAngle() const;
    bool isBetweenNumbers() const;
    int coveredNumber() const;
    // The middle of a number (T:1064-1081), of so many on the dial; without a count of those that
    // are chosen from now
    Q_INVOKABLE QPointF numberPlace(int index, int count = 0) const;
    // What a finger does, for pictures of it: a tap at a place, and a drag that is there now
    Q_INVOKABLE void tap(const QPointF &place);
    Q_INVOKABLE void dragTo(const QPointF &place);
    // The selector is on the chosen time, without a way to it
    Q_INVOKABLE void settle();

signals:
    void modelChanged();
    void averagesFingersChanged();
    void layoutChanged();
    void selectorChanged();

protected:
    void componentComplete() override;
    void geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void mouseDoubleClickEvent(QMouseEvent *event) override;
    void mouseUngrabEvent() override;
    void touchEvent(QTouchEvent *event) override;
    void touchUngrabEvent() override;

private slots:
    void timeOrModeChanged();
    void beginAgain();

private:
    enum class State { Idle, Pressed, Dragging };
    struct Finger
    {
        int id;
        QPointF place;
    };
    struct Scrollers
    {
        bool upAndDown = false;
        bool sideways = false;
        bool any() const { return upAndDown || sideways; }
    };

    void advance(double milliseconds) override;
    bool isRunning() const override { return m_animation.running || m_spring.isRunning(); }

    QPointF at(double theta, double distance) const;
    double currentTheta() const;
    double thetaOf(const TimeOfDay &time) const;
    double ringOf(const TimeOfDay &time) const;
    TimeOfDay timeAt(double theta, double ring, bool roundMinutes) const;
    bool hasTwoRings() const;
    void place(double theta, double ring);
    void goToTime();
    void springTo(double theta, double ring, const std::optional<SpringDescription> &spring);

    void press(int id, const QPointF &place, bool precise);
    void move(const std::vector<Finger> &fingers);
    void release(int id);
    void cancel();
    void beginDrag();
    void follow();
    void chosen();
    Scrollers scrollers() const;
    void keepGrab(bool keep);
    // Whether it is seen and can be used
    bool isThere() const;

    QPointer<TimePickerModel> m_model;
    // As the source has them: the angle in radians against the clock from the right, and the ring, 1
    // for the outer and 0 for the inner one
    double m_theta = 0.0;
    double m_ring = 1.0;
    double m_from = 0.0;
    double m_to = 0.0;
    AnimationController m_animation { 200.0 }; // _kDialAnimateDuration (T:46)
    // Of m_theta, with Material 3 Expressive
    SpringController m_spring { SpringDescription() };

    State m_state = State::Idle;
    // How often reset() was called
    int m_begun = 0;
    std::vector<Finger> m_fingers;
    // Whose way the drag follows where not all count
    int m_active = -1;
    // The one place of all fingers, and how long their way was
    QPointF m_place;
    double m_way = 0.0;
    QPointF m_start;
    int m_first = -1;
    bool m_isTap = false;
    // The first finger was lifted as a tap, and others are still down
    bool m_tapped = false;
    bool m_precise = false;
    bool m_mouse = false; // or a pen, whose events are those of a mouse
    bool m_averages = false;
    Scrollers m_scrollers;
};

} // namespace Material3
