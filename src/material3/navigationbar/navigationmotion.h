// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.13.0,
// https://github.com/flutter/packages): the motion of a destination of its NavigationBar
// (navigation_bar.dart), and from the Flutter framework 3.47.9
// (https://github.com/flutter/flutter): its curve ThreePointCubic with the constant
// Curves.easeInOutCubicEmphasized and its FlippedCurve (animation/curves.dart).
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the
// BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are
// part of this project (BSD-3-Clause, see LICENSE).
//
// Short references: NB is navigation_bar.dart, CV flutter: animation/curves.dart, PB
// flutter: rendering/proxy_box.dart.

#pragma once

#include "motion/animationcontroller.h"
#include "motion/easings.h"
#include "motion/motionclock.h"

#include <QtQml/qqmlparserstatus.h>
#include <QtQml/qqmlregistration.h>
#include <QtCore/QObject>
#include <QtCore/QPointF>

namespace Material3 {

// Two cubic curves that meet in a point: the framework's ThreePointCubic (CV:453-528). Each
// half is a Cubic of its own, scaled into its part of the square, and evaluated as the
// source evaluates it.
struct ThreePointCubic
{
    QPointF a1;
    QPointF b1;
    QPointF midpoint;
    QPointF a2;
    QPointF b2;

    // The value at t; 0 and 1 are themselves (CV:93-95)
    double transform(double t) const;
};

// What moves in one destination of a NavigationBar, and nothing an app uses:
// NavigationDestination.qml gives it whether the destination is selected and the bar's label
// behavior, and draws what it says. It may change with them at any time.
//
// The two clocks of the source, each an AnimationController:
// - the selection, 500 ms (NB:329) from 0, not selected, to 1, selected, and back; a change
//   on the way goes back from where the value is (NB:1288-1301)
// - the fade of the indicator, 100 ms, which always runs the whole way, from 0 or from 1,
//   when the selection turns its direction (NB:887-896, 1294-1299)
//
// What follows from them:
// - the indicator's width is scaled by 0.4 to 1 along Curves.easeInOutCubicEmphasized of the
//   selection, and by 0 while the selection is dismissed (NB:863-870)
// - the indicator is shown while the fade is above 0, and then whole: it is an Ink, drawn on
//   the bar's Material, which a FadeTransition around it does not make translucent; the
//   opacity only decides whether it is drawn at all (NB:897-906; material.dart:714-740,
//   PB:1068-1072)
// - forwardOrCompleted, while the selection runs to 1 or is there: then the destination has
//   its selected icon and colors (NB:494-499, 519-523)
// - the layout's value, by which the icon and the label move and the label fades: 1 for
//   NavigationBar.AlwaysShow (0), 0 for NavigationBar.AlwaysHide (1), and for
//   NavigationBar.OnlyShowSelected (2) the selection along Curves.easeInOutCubicEmphasized, on
//   the way back along its flipped form, the curve of the direction in which the way began
//   until the selection rests (NB:995-1007, 1344-1397)
//
// Time comes from the clock of all small motions (motion/motionclock.h): a destination at rest
// has none. What is set while the destination is made, and until the events of the moment in
// which it is done are handled, is shown at once, without a way to it: initState
// (NB:1280-1286). The destination is done with its Component.onCompleted, which calls
// completed(): the objects made together with it have all had their componentComplete then, the
// bar's among them, in which it chooses its destination, also when they are made over several
// frames (an asynchronous Loader).
class NavigationMotion : public QObject, public QQmlParserStatus, private MotionClock::Client
{
    Q_OBJECT
    Q_INTERFACES(QQmlParserStatus)
    Q_PROPERTY(bool selected READ isSelected WRITE setSelected NOTIFY inputsChanged FINAL)
    Q_PROPERTY(int labelBehavior READ labelBehavior WRITE setLabelBehavior NOTIFY inputsChanged
               FINAL)
    Q_PROPERTY(qreal value READ value NOTIFY changed FINAL)
    Q_PROPERTY(bool forwardOrCompleted READ isForwardOrCompleted NOTIFY changed FINAL)
    Q_PROPERTY(bool indicatorShown READ isIndicatorShown NOTIFY changed FINAL)
    Q_PROPERTY(qreal indicatorScale READ indicatorScale NOTIFY changed FINAL)
    Q_PROPERTY(qreal layoutValue READ layoutValue NOTIFY changed FINAL)
    Q_PROPERTY(qreal indicatorWidth MEMBER indicatorWidth CONSTANT FINAL)
    Q_PROPERTY(qreal indicatorHeight MEMBER indicatorHeight CONSTANT FINAL)
    QML_ELEMENT

public:
    // The values of NavigationBar.labelBehavior (NB:363-380)
    enum LabelBehavior { AlwaysShow = 0, AlwaysHide = 1, OnlyShowSelected = 2 };

    static constexpr double selectionDuration = 500.0; // NB:329
    static constexpr double fadeDuration = 100.0; // NB:894
    static constexpr qreal indicatorWidth = 64.0; // _kIndicatorWidth (NB:32)
    static constexpr qreal indicatorHeight = 32.0; // _kIndicatorHeight (NB:31)

    // Curves.easeInOutCubicEmphasized (CV:1781-1787)
    static constexpr ThreePointCubic easeInOutCubicEmphasized {
        { 0.05, 0.0 }, { 0.133333, 0.06 }, { 0.166666, 0.4 }, { 0.208333, 0.82 }, { 0.25, 1.0 }
    };

    explicit NavigationMotion(QObject *parent = nullptr);
    ~NavigationMotion() override;

    // What is shown, as functions of the selection's value in [0, 1]
    // The scale of the indicator's width while the selection is not dismissed (NB:866-870)
    static double indicatorScaleAt(double value);
    // The layout's value for a label behavior (see above); reverseCurve: the flipped curve
    // (CV:1239-1250)
    static double layoutValueAt(int labelBehavior, double value, bool reverseCurve);

    bool isSelected() const { return m_selected; }
    void setSelected(bool selected);
    int labelBehavior() const { return m_labelBehavior; }
    void setLabelBehavior(int labelBehavior);

    // The selection's value
    qreal value() const { return m_selection.value; }
    bool isForwardOrCompleted() const;
    bool isIndicatorShown() const;
    qreal indicatorScale() const;
    qreal layoutValue() const;

    void classBegin() override { }
    void componentComplete() override;
    // The destination is made (see above)
    Q_INVOKABLE void completed();

signals:
    void inputsChanged();
    void changed();

private:
    void advance(double milliseconds) override;
    bool isRunning() const override;

    bool m_complete = false;
    bool m_ready = false;
    bool m_selected = false;
    int m_labelBehavior = AlwaysShow;

    AnimationController m_selection { selectionDuration };
    AnimationController m_fade { fadeDuration };
};

} // namespace Material3
