// SPDX-License-Identifier: BSD-3-Clause
// Derived from the Flutter framework 3.47.9 (https://github.com/flutter/flutter): the
// animations of its ToggleableStateMixin and the radial reaction of its ToggleablePainter
// (widgets/toggleable.dart); and from Flutter's Material library (the package material_ui
// 1.14.0, https://github.com/flutter/packages): the colors of that reaction as its Checkbox
// and its Radio resolve them (checkbox.dart, radio.dart, generated/checkbox_defaults_m3.g.dart,
// generated/radio_defaults_m3.g.dart).
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the
// BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are
// part of this project (BSD-3-Clause, see LICENSE).
//
// With Material 3 Expressive, which the Material library does not have for its Checkbox and
// its Radio: which springs of the motion scheme move the mark, the dot and the colors, and
// the time a mark is held, from Material's library for Jetpack Compose, Compose Material 3
// 1.5.0 (https://developer.android.com/jetpack/androidx/releases/compose-material3,
// commonMain/androidx/compose/material3/Checkbox.kt and RadioButton.kt). Copyright 2021 The
// Android Open Source Project. Used under the Apache License, Version 2.0, see
// THIRD_PARTY_NOTICES.md.
//
// Short references: TG is flutter: widgets/toggleable.dart, CB checkbox.dart, CBD
// generated/checkbox_defaults_m3.g.dart, RD radio.dart, RDD generated/radio_defaults_m3.g.dart,
// CC compose material3: Checkbox.kt, CR compose material3: RadioButton.kt.

#pragma once

#include "color/colorscheme.h"
#include "motion/animationcontroller.h"
#include "motion/motionclock.h"
#include "spring/springcontroller.h"
#include "theme/theme.h"

#include <QtQml/qqmlparserstatus.h>
#include <QtQml/qqmlregistration.h>
#include <QtGui/QColor>
#include <QtCore/QObject>

#include <memory>

namespace Material3 {

// What moves in a check box and in a radio button, and nothing an app uses:
// CheckBoxIndicator.qml and RadioLook (radio/radiolook.h) give it the states and draw what it
// says. It may change with them at any time.
//
// The four clocks of the source (TG:152-181), each an AnimationController:
// - the position, 200 ms along easeIn from off to on, and easeOut on the way back
// - the reaction to a press, 100 ms along fastOutSlowIn
// - the fades of the hover and of the focus, 50 ms along fastOutSlowIn
//
// Time comes from the clock of all small motions (motion/motionclock.h): a toggle at rest has
// none.
//
// The curves are evaluated by QEasingCurve, which solves them exactly; the source's Cubic ends
// its search within 0.001 of the time (flutter: animation/curves.dart:396-427), so on the way a
// value differs from the source's by up to 0.003 of the whole way.
//
// What is set before the component is complete is shown at once, without a way to it: initState
// (TG:150-182).
//
// Material 3 Expressive (docs/decisions/0032). The source's Checkbox and Radio have no form of
// that level. When the theme around the toggle has that level at the moment its value changes
// (Springs::expressiveScheme()), numbers moved by springs stand beside the position, with the
// numbers of Springs for Theme.motionScheme, and who draws reads them in the place of the
// position (usesSprings). Each goes from what is shown, and a value that changes on the way
// bends the motion: a spring goes on with the velocity it has. They rest on the ends
// themselves (snapToEnd). The position, the reaction and the fades run as with Material 3:
// the box's shrinking by a pixel and the reaction's colors, which Compose does not move by
// its motion scheme, stay on them.
// - A check box (CC:530-582, 976-983), as Compose's has them: how much of the mark is drawn
//   (markValue), from 0 to 1 by the default spatial spring when the value leaves off; the mark
//   between the check, 0, and the dash, 1 (morphValue), by that spring between on and partly
//   checked, at once when the value leaves off; three colors, the box's, the side's and the
//   mark's, from 0, off, to 1 (boxValue, sideValue, checkValue), by the fast effects spring
//   when the value becomes off and by the default effects spring otherwise. A value that
//   becomes off holds the mark as it is drawn for 100 ms, while its color fades, and then it
//   is gone (CC:538, 556, 996). The three colors are one number unless the level changed on a
//   way, since each begins with what is shown.
// - A radio button (CR:105-121): the dot's share of its radius (markValue), by the fast
//   spatial spring, and the color (boxValue), by the default effects spring.
// A spatial number is not kept in range here: who draws it does that where the origin does
// (the path of the mark ends at its end, a dot has no radius below 0). The colors' numbers
// are kept between 0 and 1, as Compose's colors are kept in their range. With Material 3
// none is made, and the theme is not asked before a value changes. A theme that goes back to
// Material 3 while a spring or the position is on its way leaves the springs the toggle until
// all rest: a way that began with springs ends with them. A toggle that becomes enabled or
// disabled has the colors of its value at once (settleColors(); CC:568-585, CR:112-121).
class ToggleMotion : public QObject, public QQmlParserStatus, private MotionClock::Client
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
    Q_PROPERTY(bool springs READ usesSprings NOTIFY springsChanged FINAL)
    Q_PROPERTY(qreal markValue READ markValue NOTIFY springsChanged FINAL)
    Q_PROPERTY(qreal morphValue READ morphValue NOTIFY springsChanged FINAL)
    Q_PROPERTY(qreal boxValue READ boxValue NOTIFY springsChanged FINAL)
    Q_PROPERTY(qreal sideValue READ sideValue NOTIFY springsChanged FINAL)
    Q_PROPERTY(qreal checkValue READ checkValue NOTIFY springsChanged FINAL)
    QML_ELEMENT

public:
    static constexpr double toggleDuration = 200.0; // TG:21
    static constexpr double reactionDuration = 100.0; // TG:106
    static constexpr double fadeDuration = 50.0; // TG:24
    // CBD:124; kRadialReactionRadius (constants.dart:42, RD:757)
    static constexpr double splashRadius = 20.0;
    // SnapAnimationDelay (CC:996): how long the mark of a value that became off is held
    static constexpr double markHold = 100.0;

    // Whose springs it has with Material 3 Expressive (see above)
    enum Kind { CheckBox, Radio };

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

    // A check box's unless it is said otherwise, before the first change of the value
    Kind kind = CheckBox;
    // Whether springs move the toggle (Material 3 Expressive, see above), and their numbers:
    // those of the value at rest while there are none
    bool usesSprings() const { return m_springs != nullptr; }
    qreal markValue() const;
    qreal morphValue() const;
    qreal boxValue() const;
    qreal sideValue() const;
    qreal checkValue() const;

    // The toggle became enabled or disabled: the springs of the box's and the side's color
    // are on their ends, at rest (see above). Nothing without springs.
    Q_INVOKABLE void settleColors();

    void classBegin() override { }
    void componentComplete() override;

signals:
    void inputsChanged();
    void positionChanged();
    void reactionChanged();
    void springsChanged();

private:
    void changeInput();
    void springTo(Qt::CheckState before);
    void advance(double milliseconds) override;
    bool isRunning() const override;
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

    // The numbers of Material 3 Expressive (see above), made with the first change of the
    // value under that level and gone with the first under the other
    struct ToggleSprings
    {
        SpringController mark;
        SpringController morph;
        SpringController box;
        SpringController side;
        SpringController check;
        // The milliseconds for which the mark is still held; below 0 while it is not
        double hold = -1.0;
        // Theme.motionScheme when the last way of Material 3 Expressive began
        Theme::MotionScheme scheme = Theme::ExpressiveMotion;
        bool isRunning() const
        {
            return hold >= 0.0 || mark.isRunning() || morph.isRunning() || box.isRunning()
                    || side.isRunning() || check.isRunning();
        }
    };
    std::unique_ptr<ToggleSprings> m_springs;
    // The value before the last change, from which a check box draws (CB:448-463)
    Qt::CheckState m_previous = Qt::Unchecked;

    double m_shownPosition = 0.0;
    bool m_reactionShown = false;
    double m_reactionRadius = 0.0;
    QColor m_reactionColor;
};

} // namespace Material3
