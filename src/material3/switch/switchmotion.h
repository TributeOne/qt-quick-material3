// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the animations of its Switch and what they paint
// (switch.dart, the state _MaterialSwitchState and the painter _SwitchPainter) with the
// defaults of Material 3 (generated/switch_defaults_m3.g.dart), on the framework's
// ToggleableStateMixin, AnimationController and CurvedAnimation (Flutter 3.47.9,
// https://github.com/flutter/flutter: widgets/toggleable.dart,
// animation/animation_controller.dart, animation/animations.dart).
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the
// BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are
// part of this project (BSD-3-Clause, see LICENSE).
//
// With Material 3 Expressive, which the Material library does not have for its Switch: which
// spring of the motion scheme moves the thumb, from Material's library for Jetpack Compose,
// Compose Material 3 1.5.0
// (https://developer.android.com/jetpack/androidx/releases/compose-material3,
// commonMain/androidx/compose/material3/Switch.kt). Copyright 2022 The Android Open Source
// Project. Used under the Apache License, Version 2.0, see THIRD_PARTY_NOTICES.md.
//
// Short references: SD is generated/switch_defaults_m3.g.dart, TG flutter:
// widgets/toggleable.dart, CS compose material3: Switch.kt.

#pragma once

#include "color/colorscheme.h"
#include "motion/animationcontroller.h"
#include "spring/springcontroller.h"
#include "switchinput.h"

#include <QtQml/qqmlparserstatus.h>
#include <QtQml/qqmlregistration.h>
#include <QtQuick/QQuickItem>
#include <QtGui/QColor>
#include <QtCore/QObject>
#include <QtCore/QSizeF>

#include <memory>

namespace Material3 {

using SwitchController = AnimationController;

// What a switch shows at a moment, and nothing an app uses: SwitchIndicator.qml gives it the
// states and a clock and draws what it computes. It may change with SwitchIndicator at any
// time.
//
// The clocks of the source (switch.dart:728-784, 931; TG:152-181):
// - the position, 300 ms along easeOutBack, the way back along the same curve flipped. A
//   drag moves it by hand, without a curve.
// - the reaction to a press, 100 ms along fastOutSlowIn. It begins when the source's
//   onTapDown comes: 100 ms after the press, because the tap competes with the drag
//   (flutter: gestures/tap.dart:212, 343-354), or with the drag. A shorter tap shows none.
// - the fades of the hover and of the focus, 50 ms along fastOutSlowIn.
//
// Time comes in through the property clock, in whole milliseconds, which an animation of
// SwitchIndicator.qml writes while animating is set. Between two values of it nothing moves.
//
// Nothing moves when a switch is made: until the events that wait at its creation have been
// worked off, a new value of checked is shown at once, also one that comes from
// Component.onCompleted. settle() does the same for a switch that a list gives to another
// row.
//
// Material 3 Expressive (docs/decisions/0032). The source's switch has no form of that level;
// Compose's moves its thumb by the fast spatial spring of the motion scheme, the place and
// the size by the same one (CS:188, 309, 315). Here, when the theme around the switch has
// that level at the moment a way begins (Springs::expressiveScheme()):
// - the place is that spring's, from where the thumb is to 0 or 1, with the numbers of
//   Springs for Theme.motionScheme. It replaces the 300 ms along easeOutBack. Nothing keeps
//   it between the ends, as nothing does in Compose (CS:325): the expressive spring goes
//   beyond by a tenth of the way.
// - the size goes from what the thumb has to that of the thumb at its end, 24 on and 16 off,
//   by the same spring on its own (CS:286-309), also beyond it. It replaces the way over 34
//   by 22. A thumb that a press or a drag held at 28 so goes to the size of its end while it
//   moves. The sizes at the ends stay the source's, with the thumb of a press that is held,
//   which grows to 28 in 100 ms; Compose's is 28 at once (CS:309, SnapSpec while pressed).
// - a value that changes on the way bends the motion: the spring goes on with the velocity
//   it has (springcontroller.h).
// - both rest on their ends themselves (snapToEnd), which the radii of the ends and the next
//   way read; the size, which counts pixels, some milliseconds after the place.
// - the colors stay the source's, 300 ms along easeOut: Compose changes them at once
//   (CS:109-112), so its motion scheme says nothing of them. The reaction, the fades of the
//   hover and of the focus stay too.
// - a drag stays the source's: the thumb follows the finger, between the ends, and the
//   spring takes it from there, at rest, when the finger lets go; the source hands over no
//   velocity, and Compose's switch has no drag (CS:136). A finger that takes the thumb on
//   its way has it where it is shown, and the colors where they are: both go by the way of
//   the finger from there, so they need not be at the same share during such a drag.
// - a press that is held while the thumb is on its way makes it 28, as at rest, and puts
//   the size's spring there (CS:307-311); when the press ends, the size goes on from 28.
// Compose's thumb is placed and sized in whole pixels of the screen (CS:293, 325); here it is
// where the spring is. With Material 3 nothing of this exists: no spring is made. A theme
// that goes back to Material 3 while the springs are on their way leaves them the thumb until
// they rest: a way that began with springs ends with them.
class SwitchMotion : public QObject, public QQmlParserStatus
{
    Q_OBJECT
    Q_INTERFACES(QQmlParserStatus)
    Q_PROPERTY(QQuickItem *control READ control WRITE setControl NOTIFY inputsChanged FINAL)
    Q_PROPERTY(QQuickItem *area READ area WRITE setArea NOTIFY inputsChanged FINAL)
    Q_PROPERTY(bool enabled READ isEnabled WRITE setEnabled NOTIFY inputsChanged FINAL)
    Q_PROPERTY(bool checked READ isChecked WRITE setChecked NOTIFY inputsChanged FINAL)
    Q_PROPERTY(bool mirrored READ isMirrored WRITE setMirrored NOTIFY inputsChanged FINAL)
    Q_PROPERTY(bool pressed READ isPressed WRITE setPressed NOTIFY inputsChanged FINAL)
    Q_PROPERTY(bool hovered READ isHovered WRITE setHovered NOTIFY inputsChanged FINAL)
    Q_PROPERTY(bool focused READ isFocused WRITE setFocused NOTIFY inputsChanged FINAL)
    Q_PROPERTY(Material3::ColorScheme colorScheme READ colorScheme WRITE setColorScheme
               NOTIFY inputsChanged FINAL)
    Q_PROPERTY(qreal clock READ clock WRITE setClock NOTIFY clockChanged FINAL)
    Q_PROPERTY(bool animating READ isAnimating NOTIFY animatingChanged FINAL)
    Q_PROPERTY(qreal position READ position NOTIFY shapeChanged FINAL)
    Q_PROPERTY(qreal thumbWidth READ thumbWidth NOTIFY shapeChanged FINAL)
    Q_PROPERTY(qreal thumbHeight READ thumbHeight NOTIFY shapeChanged FINAL)
    Q_PROPERTY(QColor trackColor READ trackColor NOTIFY colorsChanged FINAL)
    Q_PROPERTY(QColor outlineColor READ outlineColor NOTIFY colorsChanged FINAL)
    Q_PROPERTY(QColor thumbColor READ thumbColor NOTIFY colorsChanged FINAL)
    Q_PROPERTY(bool reactionShown READ isReactionShown NOTIFY reactionChanged FINAL)
    Q_PROPERTY(qreal reactionRadius READ reactionRadius NOTIFY reactionChanged FINAL)
    Q_PROPERTY(QColor reactionColor READ reactionColor NOTIFY reactionChanged FINAL)
    Q_PROPERTY(bool pressOnSwitch READ isPressOnSwitch NOTIFY pressChanged FINAL)
    Q_PROPERTY(bool tapDown READ isTapDown NOTIFY pressChanged FINAL)
    Q_PROPERTY(bool tapLost READ isTapLost NOTIFY pressChanged FINAL)
    QML_ELEMENT

public:
    // _SwitchConfigM3 and the shared constants
    static constexpr double toggleDuration = 300.0; // SD:221
    static constexpr double reactionDuration = 100.0; // constants.dart:45, switch.dart:772
    static constexpr double fadeDuration = 50.0; // TG:24
    static constexpr double pressTimeout = PressTimer::timeout;
    static constexpr double trackLength = 20.0; // 52 - 32, SD:210, 213, switch.dart:834-837
    static constexpr double offRadius = 8.0; // SD:189
    static constexpr double onRadius = 12.0; // SD:152
    static constexpr double pressedRadius = 14.0; // SD:192
    static constexpr double splashRadius = 20.0; // SD:137

    explicit SwitchMotion(QObject *parent = nullptr);

    // What is drawn, as functions of the controllers' values in [0, 1].

    // position.value: the share of the way from off to on, beyond both ends on the way
    // (switch.dart:774-784), or the value itself along the linear curve of a drag
    // (switch.dart:847-858)
    static double positionAt(double value, bool reverseCurve, bool linear);
    // _colorAnimation: easeOut, and easeIn for the way back (switch.dart:1131-1135)
    static double colorShareAt(double value, bool reverseCurve);
    // The size of the thumb: from that of the thumb that is off over 34 by 22 to that of the
    // thumb that is on, in the shares 11, 72 and 17 of the time, the way back in the same
    // shares from the other end (switch.dart:1550-1591)
    static QSizeF thumbSizeAt(double value, bool back, const QSizeF &off, const QSizeF &on);
    // reaction.value and the fades (TG:163, 169-181)
    static double reactionAt(double value);
    // Color.lerp (color/colormath.h)
    static QColor mix(const QColor &a, const QColor &b, double share);

    QQuickItem *control() const { return m_input.control(); }
    void setControl(QQuickItem *control);
    // The box of the switch in the control: a press in it is one on the switch
    QQuickItem *area() const { return m_input.area(); }
    void setArea(QQuickItem *area);
    bool isEnabled() const { return m_enabled; }
    void setEnabled(bool enabled);
    bool isChecked() const { return m_checked; }
    void setChecked(bool checked);
    bool isMirrored() const { return m_mirrored; }
    void setMirrored(bool mirrored);
    // The pressed of the control, which tells that another item took the press
    bool isPressed() const { return m_pressed; }
    void setPressed(bool pressed);
    bool isHovered() const { return m_hovered; }
    void setHovered(bool hovered);
    bool isFocused() const { return m_focused; }
    void setFocused(bool focused);
    ColorScheme colorScheme() const { return m_colors; }
    void setColorScheme(const ColorScheme &colors);
    qreal clock() const { return m_clock; }
    void setClock(qreal milliseconds);

    bool isAnimating() const { return m_animating; }
    qreal position() const { return m_shownPosition; }
    qreal thumbWidth() const { return m_thumbSize.width(); }
    qreal thumbHeight() const { return m_thumbSize.height(); }
    QColor trackColor() const { return m_trackColor; }
    QColor outlineColor() const { return m_outlineColor; }
    QColor thumbColor() const { return m_thumbColor; }
    bool isReactionShown() const { return m_reactionShown; }
    qreal reactionRadius() const { return m_reactionRadius; }
    QColor reactionColor() const { return m_reactionColor; }

    // For the list tile around a switch. Whether the last press began on the switch:
    bool isPressOnSwitch() const { return m_pressOnSwitch; }
    // whether it is held there longer than the press timeout, as a tap,
    bool isTapDown() const { return m_tapDown; }
    // and whether a press in the control is no tap any more, because it became a drag or
    // moved too far.
    bool isTapLost() const { return m_tapLost; }

    // What SwitchInput tells. A press in the control began; _handleTapDown follows after the
    // press timeout (TG:228-235)
    void beginPress(bool onSwitch);
    // The press ended as a tap (_handleTapEnd, TG:252-259)
    void endPress();
    // The press is no tap any more
    void loseTap();
    // _handleDragStart, _handleDragUpdate (the way in pixels) and _handleDragEnd
    // (switch.dart:841-874). endDrag() tells whether the value is to change; the thumb runs
    // to the value the switch has after that.
    void beginDrag();
    void moveDrag(double pixels);
    bool endDrag();
    // The press was taken away
    void abortPress();

    // Shows the value of the moment at rest, without a press
    Q_INVOKABLE void settle();

    // Whether a spring has the thumb (Material 3 Expressive, see above); for tests
    bool usesSpring() const { return m_springs != nullptr; }

    void classBegin() override { }
    void componentComplete() override;

signals:
    void inputsChanged();
    void clockChanged();
    void animatingChanged();
    void shapeChanged();
    void colorsChanged();
    void reactionChanged();
    void pressChanged();

private:
    double curvedPosition() const;
    // Where the thumb is shown: the spring's place, or the curve's
    double shownPosition() const;
    void restSprings();
    bool prepareSprings();
    void animateToValue();
    void setPress(bool onSwitch, bool down, bool lost);
    void advance(double elapsed);
    void update();

    SwitchInput m_input;

    bool m_complete = false;
    bool m_ready = false;
    bool m_enabled = true;
    bool m_checked = false;
    bool m_mirrored = false;
    bool m_pressed = false;
    bool m_hovered = false;
    bool m_focused = false;
    ColorScheme m_colors;

    qreal m_clock = 0.0;
    SwitchController m_position { toggleDuration };
    // The place of the thumb and its size, the diameter, with Material 3 Expressive, made
    // with the first way of that level and gone with the first way of the other (see above)
    struct ThumbSprings
    {
        SpringController place;
        SpringController size;
    };
    std::unique_ptr<ThumbSprings> m_springs;
    // The press that is held has the size of the thumb, and its spring is on that size
    bool m_sizeHeld = false;
    SwitchController m_reaction { reactionDuration };
    SwitchController m_hoverFade { fadeDuration };
    SwitchController m_focusFade { fadeDuration };
    // The position has the curve of a drag
    bool m_linear = false;
    // A drag ended that changes the value, and the value has not changed yet
    // (_needsPositionAnimation, switch.dart:860-870)
    bool m_dragSettles = false;
    PressTimer m_pressTimer;
    // The radii the thumb has at the two ends (_pressedInactiveThumbRadius and
    // _pressedActiveThumbRadius, switch.dart:1484-1534)
    double m_offRadius = offRadius;
    double m_onRadius = onRadius;

    bool m_animating = false;
    double m_shownPosition = 0.0;
    QSizeF m_thumbSize { 2.0 * offRadius, 2.0 * offRadius };
    QColor m_trackColor;
    QColor m_outlineColor;
    QColor m_thumbColor;
    bool m_reactionShown = false;
    double m_reactionRadius = 0.0;
    QColor m_reactionColor;
    bool m_pressOnSwitch = false;
    bool m_tapDown = false;
    bool m_tapLost = false;
};

} // namespace Material3
