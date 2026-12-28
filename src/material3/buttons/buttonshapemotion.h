// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): how its Material moves from one shape to the next
// (material.dart, _MaterialInterior), and from the Flutter framework 3.47.9
// (https://github.com/flutter/flutter): what lies between a stadium and a rounded rectangle
// (painting/stadium_border.dart, painting/rounded_rectangle_border.dart,
// painting/borders.dart) and the tween of an implicitly animated widget
// (widgets/implicit_animations.dart, animation/tween.dart).
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the
// BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are
// part of this project (BSD-3-Clause, see LICENSE).
//
// Short references: M is material.dart, SB flutter: painting/stadium_border.dart, RR
// flutter: painting/rounded_rectangle_border.dart, BO flutter: painting/borders.dart, BR
// flutter: painting/border_radius.dart, IA flutter: widgets/implicit_animations.dart, TW
// flutter: animation/tween.dart.

#pragma once

#include "motion/motionclock.h"

#include <QtQml/qqmlparserstatus.h>
#include <QtQml/qqmlregistration.h>
#include <QtCore/QObject>

namespace Material3 {

// The shape of a button at a moment: a stadium, a rounded rectangle, or what the framework
// draws between the two, its _StadiumToRoundedRectangleBorder (SB:302-447): a rounded
// rectangle with a radius of its own that is a stadium by the share 1 - rectilinearity. All
// four corners are the same.
struct ButtonShape
{
    enum Kind { Stadium, RoundedRectangle, Between };

    Kind kind = Stadium;
    // borderRadius, of a rounded rectangle and of what lies between
    double radius = 0.0;
    // 0 a stadium, 1 the rounded rectangle; only of what lies between
    double rectilinearity = 0.0;

    // A shape as a control of the style has it, by its corner radius: Shapes.full and above
    // is a stadium
    static ButtonShape fromRadius(double radius);

    // ShapeBorder.lerp for these shapes (BO:514-521), t between 0 and 1 and neither of them:
    // - two stadiums: a stadium (SB:38-40)
    // - two rounded rectangles: their radii (RR:53-57, BR:203-210)
    // - a stadium to a rounded rectangle: that rectangle's radius, and t of it (SB:70-76)
    // - a rounded rectangle to a stadium: its radius, and 1 - t of it (SB:48-54)
    // - from between to a stadium: what it has of the rectangle goes (SB:349-355)
    // - from between to a rounded rectangle: what it lacks of a rectangle comes, and the
    //   radius it has stays (SB:357-362) where that rectangle has the same. Where it has
    //   another one the source keeps the radius too and steps to the new one at the end;
    //   here the drawn corner goes straight to it, on purpose (docs/decisions/0034)
    static ButtonShape lerp(const ButtonShape &a, const ButtonShape &b, double t);

    // The corner radius the shape is drawn with in a box whose shorter side is shortestSide:
    // half of that for a stadium (SB:87-96), and from the radius towards it for what lies
    // between (_adjustBorderRadius, SB:374-380). A radius beyond half of the shorter side is
    // drawn as that half, here as there, by what draws it.
    double radiusIn(double shortestSide) const;

    friend bool operator==(const ButtonShape &a, const ButtonShape &b)
    {
        return a.kind == b.kind && (a.kind == Stadium || a.radius == b.radius)
                && (a.kind != Between || a.rectilinearity == b.rectilinearity);
    }
};

// The shape of a button's container on its way, and nothing an app uses: a ButtonContainer
// makes one when its shape first changes (ButtonContainer.qml) and draws the radius it says.
//
// It is the ShapeBorderTween of the source's Material (M:870-927), which the button gives
// ButtonStyle.shape for its state (button_style_button.dart:631):
// - a new shape is gone to over 200 ms (kThemeChangeDuration, constants.dart:39) along
//   Curves.fastOutSlowIn (M:544), which is Easings.legacy
// - from the shape that is shown at that moment, which may lie between two (IA:394-405):
//   there is no velocity, the way begins anew
// - the ends are themselves, at 0 and from 200 ms on (TW:362-368). No way ends with a step:
//   where the source's does, from between to a rounded rectangle of another radius, this one
//   differs from it (see ButtonShape::lerp).
// - the same shape again changes nothing (IA:428-431)
//
// What the source's Material moves in the same tween, the elevation and the side, moves here
// by the container's own animations of the same duration and curve; a change of one of them
// does not begin the way of the shape anew, as it does there.
//
// Time comes from the clock of all small motions (motion/motionclock.h), one animation of
// Qt, which an animation driver steps: a button at rest has no clock. A way begins at the
// moment its shape is set, so the first picture after that shows what the time since then
// made of it, up to one picture's time, as every animation of Qt Quick does that begins
// between two pictures; the source's begins with the picture, which shows the shape the way
// began with.
class ButtonShapeMotion : public QObject, public QQmlParserStatus, private MotionClock::Client
{
    Q_OBJECT
    Q_INTERFACES(QQmlParserStatus)
    Q_PROPERTY(qreal shape READ shape WRITE setShape NOTIFY shapeChanged FINAL)
    Q_PROPERTY(qreal shortestSide READ shortestSide WRITE setShortestSide
               NOTIFY shortestSideChanged FINAL)
    Q_PROPERTY(qreal radius READ radius NOTIFY radiusChanged FINAL)
    QML_ELEMENT

public:
    static constexpr double duration = 200.0; // constants.dart:39

    explicit ButtonShapeMotion(QObject *parent = nullptr);
    ~ButtonShapeMotion() override;

    // What is shown of the way from begin to end after a time in milliseconds: Tween.transform
    // of the curve (TW:362-368, M:544)
    static ButtonShape shapeAt(const ButtonShape &begin, const ButtonShape &end,
                               double milliseconds);

    // The shape to go to, as a corner radius; Shapes.full a stadium. What is set while the
    // object is made is there at once.
    qreal shape() const { return m_shape; }
    void setShape(qreal shape);

    // The shorter side of the container
    qreal shortestSide() const { return m_shortestSide; }
    void setShortestSide(qreal shortestSide);

    // The corner radius to draw now; Shapes.full while the shape is a stadium
    qreal radius() const;

    void classBegin() override { }
    void componentComplete() override { m_complete = true; }

signals:
    void shapeChanged();
    void shortestSideChanged();
    void radiusChanged();

private:
    void advance(double milliseconds) override;
    bool isRunning() const override;
    ButtonShape shown() const { return shapeAt(m_begin, m_end, m_elapsed); }

    bool m_complete = false;
    qreal m_shape;
    qreal m_shortestSide = 0.0;
    ButtonShape m_begin;
    ButtonShape m_end;
    // since the way began; at its end from the start
    double m_elapsed = duration;
};

} // namespace Material3
