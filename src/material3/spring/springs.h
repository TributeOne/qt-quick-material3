// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the constants below are those of its class Springs
// (generated/motion_defaults_m3e.g.dart), with the same names.
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#pragma once

#include "springsimulation.h"
#include "theme/theme.h"

#include <QtQml/qqmlregistration.h>
#include <QtCore/QObject>
#include <QtCore/qlogging.h>

#include <optional>

namespace Material3 {

// The singleton Springs: the springs of Material 3 Expressive, which move its components in
// the place of a duration and a curve (docs/decisions/0032). Two motion schemes, standard and
// expressive, each with a spring for what moves in space (a position, a size, a rotation, a
// corner radius) and one for effects that must not overshoot (a color, an opacity), in three
// speeds (motion_defaults_m3e.g.dart:10-26). Each is a springDescription with mass,
// stiffness and damping:
//
//     Springs.expressiveFastSpatial.stiffness
//
// A component does not name a scheme. It asks for a role under the scheme of its theme:
//
//     Springs.spring(Theme.motionScheme, Springs.FastSpatial)
//
// C++ code reads the same constants, Material3::Springs::expressiveFastSpatial, and asks in
// the same way, Springs::spring(scheme, Springs::FastSpatial).
//
// The damping is the coefficient of a spring of the mass 1, as the source writes it: the
// damping ratio of the Material token times 2 sqrt(stiffness), each constant what
// SpringDescription::withDampingRatio() gives (motion_defaults_m3e.g.dart:28-34).
class Springs : public QObject
{
    Q_OBJECT
    Q_PROPERTY(Material3::SpringDescription standardDefaultSpatial MEMBER standardDefaultSpatial
               CONSTANT FINAL)
    Q_PROPERTY(Material3::SpringDescription standardFastSpatial MEMBER standardFastSpatial
               CONSTANT FINAL)
    Q_PROPERTY(Material3::SpringDescription standardSlowSpatial MEMBER standardSlowSpatial
               CONSTANT FINAL)
    Q_PROPERTY(Material3::SpringDescription standardDefaultEffects MEMBER standardDefaultEffects
               CONSTANT FINAL)
    Q_PROPERTY(Material3::SpringDescription standardFastEffects MEMBER standardFastEffects
               CONSTANT FINAL)
    Q_PROPERTY(Material3::SpringDescription standardSlowEffects MEMBER standardSlowEffects
               CONSTANT FINAL)
    Q_PROPERTY(Material3::SpringDescription expressiveDefaultSpatial
               MEMBER expressiveDefaultSpatial CONSTANT FINAL)
    Q_PROPERTY(Material3::SpringDescription expressiveFastSpatial MEMBER expressiveFastSpatial
               CONSTANT FINAL)
    Q_PROPERTY(Material3::SpringDescription expressiveSlowSpatial MEMBER expressiveSlowSpatial
               CONSTANT FINAL)
    Q_PROPERTY(Material3::SpringDescription expressiveDefaultEffects
               MEMBER expressiveDefaultEffects CONSTANT FINAL)
    Q_PROPERTY(Material3::SpringDescription expressiveFastEffects MEMBER expressiveFastEffects
               CONSTANT FINAL)
    Q_PROPERTY(Material3::SpringDescription expressiveSlowEffects MEMBER expressiveSlowEffects
               CONSTANT FINAL)
    QML_ELEMENT
    QML_SINGLETON

public:
    // The six springs of a motion scheme: what moves, and how fast. The source has no such
    // enumeration: it names the twelve springs one by one. The words are those of its names
    // (motion_defaults_m3e.g.dart:17-26).
    enum Role {
        DefaultSpatial,
        FastSpatial,
        SlowSpatial,
        DefaultEffects,
        FastEffects,
        SlowEffects,
    };
    Q_ENUM(Role)

    // motion_defaults_m3e.g.dart:67-71
    static constexpr SpringDescription standardDefaultSpatial { 1.0, 700.0, 47.62352359916263 };
    // motion_defaults_m3e.g.dart:80-84
    static constexpr SpringDescription standardFastSpatial { 1.0, 1400.0, 67.34983296193096 };
    // motion_defaults_m3e.g.dart:93-97
    static constexpr SpringDescription standardSlowSpatial { 1.0, 300.0, 31.176914536239796 };
    // motion_defaults_m3e.g.dart:106-110
    static constexpr SpringDescription standardDefaultEffects { 1.0, 1600.0, 80.0 };
    // motion_defaults_m3e.g.dart:119-123
    static constexpr SpringDescription standardFastEffects { 1.0, 3800.0, 123.28828005937953 };
    // motion_defaults_m3e.g.dart:132-136
    static constexpr SpringDescription standardSlowEffects { 1.0, 800.0, 56.568542494923804 };
    // motion_defaults_m3e.g.dart:145-149
    static constexpr SpringDescription expressiveDefaultSpatial { 1.0, 380.0,
                                                                  31.189741903388683 };
    // motion_defaults_m3e.g.dart:158-162
    static constexpr SpringDescription expressiveFastSpatial { 1.0, 800.0, 33.94112549695428 };
    // motion_defaults_m3e.g.dart:171-175
    static constexpr SpringDescription expressiveSlowSpatial { 1.0, 200.0, 22.627416997969522 };
    // motion_defaults_m3e.g.dart:184-188
    static constexpr SpringDescription expressiveDefaultEffects { 1.0, 1600.0, 80.0 };
    // motion_defaults_m3e.g.dart:197-201
    static constexpr SpringDescription expressiveFastEffects { 1.0, 3800.0, 123.28828005937953 };
    // motion_defaults_m3e.g.dart:210-214
    static constexpr SpringDescription expressiveSlowEffects { 1.0, 800.0, 56.568542494923804 };

    // The spring of a role under a motion scheme (Theme.motionScheme): the constant above
    // whose name is the scheme's word and the role's. Always one of the twelve: a scheme that
    // is not StandardMotion counts as ExpressiveMotion, the default of Theme.motionScheme,
    // and a number that is no role, which QML can hand over, gets a warning and the scheme's
    // DefaultSpatial.
    Q_INVOKABLE static Material3::SpringDescription spring(Material3::Theme::MotionScheme scheme,
                                                           Material3::Springs::Role role)
    {
        const bool standard = scheme == Theme::StandardMotion;
        switch (role) {
        case DefaultSpatial:
            return standard ? standardDefaultSpatial : expressiveDefaultSpatial;
        case FastSpatial:
            return standard ? standardFastSpatial : expressiveFastSpatial;
        case SlowSpatial:
            return standard ? standardSlowSpatial : expressiveSlowSpatial;
        case DefaultEffects:
            return standard ? standardDefaultEffects : expressiveDefaultEffects;
        case FastEffects:
            return standard ? standardFastEffects : expressiveFastEffects;
        case SlowEffects:
            return standard ? standardSlowEffects : expressiveSlowEffects;
        }
        qWarning("Material3: Springs.spring(): %d is no role, DefaultSpatial is taken", int(role));
        return standard ? standardDefaultSpatial : expressiveDefaultSpatial;
    }

    // For the motion object of a component, and nothing an app uses: the motion scheme by
    // which what belongs to the object moves, when its theme has Material 3 Expressive, and
    // none with Material 3, where a component moves by its durations and curves. The theme
    // is that of the nearest object around it that has one: the object itself, the objects it
    // is a child of and the items those lie in (a control reads its Theme for its colors, so
    // it has one). Nothing is made for the answer, and nothing is listened to: a motion
    // object asks when a way begins, so a component of Material 3 pays nothing for the other
    // level while it is made, and a level or a scheme that changes holds from the next way on.
    static std::optional<Theme::MotionScheme> expressiveScheme(const QObject *object);
    // The spring of a role under that scheme; none with Material 3
    static std::optional<SpringDescription> expressiveSpring(const QObject *object, Role role)
    {
        const std::optional<Theme::MotionScheme> scheme = expressiveScheme(object);
        if (!scheme)
            return std::nullopt;
        return spring(*scheme, role);
    }

    // For a component that has no form without springs, one that Material 3 Expressive
    // brought and that looks and moves the same in both levels (a MaterialButtonGroup, a
    // SplitButton): the motion scheme of the theme around the object, found as above. With
    // Material 3 Expressive it is Theme.motionScheme, as for every component of that level.
    // With Material 3 it is Theme.motionScheme where an app has set it, on that theme or on
    // one it inherits from, and the standard scheme where nobody has: the origin of these
    // components, Compose Material 3, gives its plain theme the standard scheme and only its
    // expressive theme the expressive one (compose material3: MaterialTheme.kt:178, 257),
    // where Theme.motionScheme has one default for both levels. An object that no theme is
    // around is in the default theme. Asked when a way begins.
    static Theme::MotionScheme motionScheme(const QObject *object);
};

} // namespace Material3
