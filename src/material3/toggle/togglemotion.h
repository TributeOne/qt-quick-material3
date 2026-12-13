// SPDX-License-Identifier: BSD-3-Clause
// Derived from the Flutter framework 3.47.9 (https://github.com/flutter/flutter): the
// animations of its ToggleableStateMixin and the radial reaction of its ToggleablePainter
// (widgets/toggleable.dart); and from Flutter's Material library (the package material_ui
// 1.13.0, https://github.com/flutter/packages): the colors of that reaction as its Checkbox
// and its Radio resolve them (checkbox.dart, radio.dart, generated/checkbox_defaults_m3.g.dart,
// generated/radio_defaults_m3.g.dart).
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the
// BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are
// part of this project (BSD-3-Clause, see LICENSE).
//
// Short references: TG is flutter: widgets/toggleable.dart, CB checkbox.dart, CBD
// generated/checkbox_defaults_m3.g.dart, RD radio.dart, RDD generated/radio_defaults_m3.g.dart.

#pragma once

#include "color/colorscheme.h"
#include "motion/animationcontroller.h"

#include <QtQml/qqmlparserstatus.h>
#include <QtQml/qqmlregistration.h>
#include <QtGui/QColor>
#include <QtCore/QObject>

namespace Material3 {

class ToggleClock;

// What moves in a check box and in a radio button, and nothing an app uses:
// CheckBoxIndicator.qml and RadioLook (radio/radiolook.h) give it the states and draw what it
// says. It may change with them at any time.
//
// The four clocks of the source (TG:152-181), each an AnimationController:
// - the position, 200 ms along easeIn from off to on, and easeOut on the way back
// - the reaction to a press, 100 ms along fastOutSlowIn
// - the fades of the hover and of the focus, 50 ms along fastOutSlowIn
//
// Time comes from one animation of the program for all toggles, which is made with the first
// movement and runs only while something moves: a toggle at rest has no clock, and choosing
// another radio button moves two of them with one.
//
// The curves are evaluated by QEasingCurve, which solves them exactly; the source's Cubic ends
// its search within 0.001 of the time (flutter: animation/curves.dart:396-427), so on the way a
// value differs from the source's by up to 0.003 of the whole way.
//
// What is set before the component is complete is shown at once, without a way to it: initState
// (TG:150-182).
class ToggleMotion : public QObject, public QQmlParserStatus
{
    Q_OBJECT
    Q_INTERFACES(QQmlParserStatus)
    Q_PROPERTY(Qt::CheckState checkState READ checkState WRITE setCheckState
               NOTIFY inputsChanged FINAL)
    Q_PROPERTY(bool hovered READ isHovered WRITE setHovered NOTIFY inputsChanged FINAL)
    Q_PROPERTY(bool focused READ isFocused WRITE setFocused NOTIFY inputsChanged FINAL)
    Q_PROPERTY(bool pressed READ isPressed WRITE setPressed NOTIFY inputsChanged FINAL)
    Q_PROPERTY(bool isError READ isError WRITE setError NOTIFY inputsChanged FINAL)
    Q_PROPERTY(Material3::ColorScheme colorScheme READ colorScheme WRITE setColorScheme
               NOTIFY inputsChanged FINAL)
    Q_PROPERTY(qreal position READ position NOTIFY positionChanged FINAL)
    Q_PROPERTY(bool reactionShown READ isReactionShown NOTIFY reactionChanged FINAL)
    Q_PROPERTY(qreal reactionRadius READ reactionRadius NOTIFY reactionChanged FINAL)
    Q_PROPERTY(QColor reactionColor READ reactionColor NOTIFY reactionChanged FINAL)
    QML_ELEMENT

public:
    static constexpr double toggleDuration = 200.0; // TG:21
    static constexpr double reactionDuration = 100.0; // TG:106
    static constexpr double fadeDuration = 50.0; // TG:24
    // CBD:124; kRadialReactionRadius (constants.dart:42, RD:757)
    static constexpr double splashRadius = 20.0;

    explicit ToggleMotion(QObject *parent = nullptr);
    ~ToggleMotion() override;

    // What is shown, as functions of the controllers' values in [0, 1]: position.value and
    // reaction.value, which is that of the fades too (TG:157-181)
    static double positionAt(double value, bool reverseCurve);
    static double reactionAt(double value);
    // The overlay color (CBD:85-121; RDD:52-77, which has the same without an error), resolved
    // for the given states
    static QColor overlayColor(const ColorScheme &colors, bool selected, bool hovered,
                               bool focused, bool pressed, bool error);

    // The source's value, with Qt::PartiallyChecked for null
    Qt::CheckState checkState() const { return m_checkState; }
    void setCheckState(Qt::CheckState checkState);
    bool isHovered() const { return m_hovered; }
    void setHovered(bool hovered);
    bool isFocused() const { return m_focused; }
    void setFocused(bool focused);
    // A press that is down (downPosition, TG:225-235)
    bool isPressed() const { return m_pressed; }
    void setPressed(bool pressed);
    bool isError() const { return m_error; }
    void setError(bool error);
    ColorScheme colorScheme() const { return m_colors; }
    void setColorScheme(const ColorScheme &colors);

    // position.value of the source, which the painters draw with
    qreal position() const { return m_shownPosition; }
    // The circle around the middle of the toggle (TG:620-647)
    bool isReactionShown() const { return m_reactionShown; }
    qreal reactionRadius() const { return m_reactionRadius; }
    QColor reactionColor() const { return m_reactionColor; }

    void classBegin() override { }
    void componentComplete() override;

signals:
    void inputsChanged();
    void positionChanged();
    void reactionChanged();

private:
    friend class ToggleClock;

    void changeInput();
    void advance(double milliseconds);
    bool isRunning() const;
    void update();

    bool m_complete = false;
    Qt::CheckState m_checkState = Qt::Unchecked;
    bool m_hovered = false;
    bool m_focused = false;
    bool m_pressed = false;
    bool m_error = false;
    ColorScheme m_colors;

    AnimationController m_position { toggleDuration };
    AnimationController m_reaction { reactionDuration };
    AnimationController m_hoverFade { fadeDuration };
    AnimationController m_focusFade { fadeDuration };
    // The time of the clock this has been moved to, while it moves
    int m_time = 0;

    double m_shownPosition = 0.0;
    bool m_reactionShown = false;
    double m_reactionRadius = 0.0;
    QColor m_reactionColor;
};

} // namespace Material3
