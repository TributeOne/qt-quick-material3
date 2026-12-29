// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the roles below are the colors of the same names of
// its ColorScheme, and Variant is its DynamicSchemeVariant (color_scheme.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#pragma once

#include <QtQml/qqmlregistration.h>
#include <QtGui/QColor>
#include <QtCore/QObject>
#include <QtCore/QSharedDataPointer>
#include <QtCore/QStringView>
#include <QtCore/QVariantMap>

namespace Material3 {

class ColorSchemeData;

// The colors of a theme, one per role: the source's ColorScheme. A value; copies share
// their data, so handing a scheme to every item costs a pointer. In QML it is what
// Theme.colorScheme gives: Theme.colorScheme.primary.
//
// Three roles of the source are left out because the source marks them as deprecated:
// background (color_scheme.dart:1170, use surface), onBackground (color_scheme.dart:1183,
// use onSurface) and surfaceVariant (color_scheme.dart:1055, use surfaceContainerHighest).
class ColorScheme
{
    Q_GADGET
    Q_PROPERTY(Brightness brightness READ brightness FINAL)
    Q_PROPERTY(QColor primary READ primary FINAL)
    Q_PROPERTY(QColor onPrimary READ onPrimary FINAL)
    Q_PROPERTY(QColor primaryContainer READ primaryContainer FINAL)
    Q_PROPERTY(QColor onPrimaryContainer READ onPrimaryContainer FINAL)
    Q_PROPERTY(QColor primaryFixed READ primaryFixed FINAL)
    Q_PROPERTY(QColor primaryFixedDim READ primaryFixedDim FINAL)
    Q_PROPERTY(QColor onPrimaryFixed READ onPrimaryFixed FINAL)
    Q_PROPERTY(QColor onPrimaryFixedVariant READ onPrimaryFixedVariant FINAL)
    Q_PROPERTY(QColor secondary READ secondary FINAL)
    Q_PROPERTY(QColor onSecondary READ onSecondary FINAL)
    Q_PROPERTY(QColor secondaryContainer READ secondaryContainer FINAL)
    Q_PROPERTY(QColor onSecondaryContainer READ onSecondaryContainer FINAL)
    Q_PROPERTY(QColor secondaryFixed READ secondaryFixed FINAL)
    Q_PROPERTY(QColor secondaryFixedDim READ secondaryFixedDim FINAL)
    Q_PROPERTY(QColor onSecondaryFixed READ onSecondaryFixed FINAL)
    Q_PROPERTY(QColor onSecondaryFixedVariant READ onSecondaryFixedVariant FINAL)
    Q_PROPERTY(QColor tertiary READ tertiary FINAL)
    Q_PROPERTY(QColor onTertiary READ onTertiary FINAL)
    Q_PROPERTY(QColor tertiaryContainer READ tertiaryContainer FINAL)
    Q_PROPERTY(QColor onTertiaryContainer READ onTertiaryContainer FINAL)
    Q_PROPERTY(QColor tertiaryFixed READ tertiaryFixed FINAL)
    Q_PROPERTY(QColor tertiaryFixedDim READ tertiaryFixedDim FINAL)
    Q_PROPERTY(QColor onTertiaryFixed READ onTertiaryFixed FINAL)
    Q_PROPERTY(QColor onTertiaryFixedVariant READ onTertiaryFixedVariant FINAL)
    Q_PROPERTY(QColor error READ error FINAL)
    Q_PROPERTY(QColor onError READ onError FINAL)
    Q_PROPERTY(QColor errorContainer READ errorContainer FINAL)
    Q_PROPERTY(QColor onErrorContainer READ onErrorContainer FINAL)
    Q_PROPERTY(QColor surface READ surface FINAL)
    Q_PROPERTY(QColor onSurface READ onSurface FINAL)
    Q_PROPERTY(QColor surfaceDim READ surfaceDim FINAL)
    Q_PROPERTY(QColor surfaceBright READ surfaceBright FINAL)
    Q_PROPERTY(QColor surfaceContainerLowest READ surfaceContainerLowest FINAL)
    Q_PROPERTY(QColor surfaceContainerLow READ surfaceContainerLow FINAL)
    Q_PROPERTY(QColor surfaceContainer READ surfaceContainer FINAL)
    Q_PROPERTY(QColor surfaceContainerHigh READ surfaceContainerHigh FINAL)
    Q_PROPERTY(QColor surfaceContainerHighest READ surfaceContainerHighest FINAL)
    Q_PROPERTY(QColor onSurfaceVariant READ onSurfaceVariant FINAL)
    Q_PROPERTY(QColor outline READ outline FINAL)
    Q_PROPERTY(QColor outlineVariant READ outlineVariant FINAL)
    Q_PROPERTY(QColor shadow READ shadow FINAL)
    Q_PROPERTY(QColor scrim READ scrim FINAL)
    Q_PROPERTY(QColor inverseSurface READ inverseSurface FINAL)
    Q_PROPERTY(QColor onInverseSurface READ onInverseSurface FINAL)
    Q_PROPERTY(QColor inversePrimary READ inversePrimary FINAL)
    Q_PROPERTY(QColor surfaceTint READ surfaceTint FINAL)
    QML_VALUE_TYPE(colorScheme)

public:
    // The source's Brightness (color_scheme.dart:862). The values are those of
    // Theme::Light and Theme::Dark, so that Theme.colorScheme.brightness compares with
    // Theme.Light and Theme.Dark in QML; theme.cpp holds the two together. Theme has its own
    // enumeration because it also knows System, which a color scheme never is.
    enum Brightness {
        Light = 1,
        Dark = 2,
    };
    Q_ENUM(Brightness)

    // The enumerators of DynamicSchemeVariant, in its order (color_scheme.dart:30-63)
    enum class Variant {
        TonalSpot,
        Fidelity,
        Monochrome,
        Neutral,
        Vibrant,
        Expressive,
        Content,
        Rainbow,
        FruitSalad,
    };

    // The light baseline scheme
    ColorScheme();
    ColorScheme(const ColorScheme &other);
    ColorScheme &operator=(const ColorScheme &other);
    ~ColorScheme();

    // The fixed schemes the source uses when no seed color is given: _colorSchemeLightM3
    // and _colorSchemeDarkM3 (generated/color_scheme_defaults.g.dart:10, :62)
    static ColorScheme light();
    static ColorScheme dark();

    // ColorScheme.fromSeed (color_scheme.dart:280-434), without its arguments that override
    // single roles, for which there is copyWith(). seed has to be valid, contrastLevel
    // between -1 and 1.
    static ColorScheme fromSeed(const QColor &seed, Brightness brightness,
                                Variant variant = Variant::TonalSpot, // color_scheme.dart:283
                                double contrastLevel = 0.0); // color_scheme.dart:284

    // ColorScheme.copyWith (color_scheme.dart:1191), with the roles by their names: this
    // scheme with the colors of the map in the place of its own. Every other role stays,
    // surfaceTint too, which does not follow a new primary (color_scheme.dart:1302). An
    // entry that names no role or holds no valid color changes nothing.
    ColorScheme copyWith(const QVariantMap &roles) const;
    // Whether a role has that name ("primary")
    static bool hasRole(QStringView name);

    Brightness brightness() const;

    // The roles. The lines are those of the getters in color_scheme.dart.
    QColor primary() const { return color(Primary); } // :865
    QColor onPrimary() const { return color(OnPrimary); } // :872
    QColor primaryContainer() const { return color(PrimaryContainer); } // :877
    QColor onPrimaryContainer() const { return color(OnPrimaryContainer); } // :887
    QColor primaryFixed() const { return color(PrimaryFixed); } // :893
    QColor primaryFixedDim() const { return color(PrimaryFixedDim); } // :898
    QColor onPrimaryFixed() const { return color(OnPrimaryFixed); } // :904
    QColor onPrimaryFixedVariant() const { return color(OnPrimaryFixedVariant); } // :910
    QColor secondary() const { return color(Secondary); } // :914
    QColor onSecondary() const { return color(OnSecondary); } // :921
    QColor secondaryContainer() const { return color(SecondaryContainer); } // :926
    QColor onSecondaryContainer() const { return color(OnSecondaryContainer); } // :936
    QColor secondaryFixed() const { return color(SecondaryFixed); } // :942
    QColor secondaryFixedDim() const { return color(SecondaryFixedDim); } // :947
    QColor onSecondaryFixed() const { return color(OnSecondaryFixed); } // :953
    QColor onSecondaryFixedVariant() const { return color(OnSecondaryFixedVariant); } // :959
    QColor tertiary() const { return color(Tertiary); } // :966
    QColor onTertiary() const { return color(OnTertiary); } // :975
    QColor tertiaryContainer() const { return color(TertiaryContainer); } // :980
    QColor onTertiaryContainer() const { return color(OnTertiaryContainer); } // :990
    QColor tertiaryFixed() const { return color(TertiaryFixed); } // :996
    QColor tertiaryFixedDim() const { return color(TertiaryFixedDim); } // :1001
    QColor onTertiaryFixed() const { return color(OnTertiaryFixed); } // :1007
    QColor onTertiaryFixedVariant() const { return color(OnTertiaryFixedVariant); } // :1013
    QColor error() const { return color(Error); } // :1017
    QColor onError() const { return color(OnError); } // :1024
    QColor errorContainer() const { return color(ErrorContainer); } // :1029
    QColor onErrorContainer() const { return color(OnErrorContainer); } // :1039
    QColor surface() const { return color(Surface); } // :1042
    QColor onSurface() const { return color(OnSurface); } // :1049
    QColor surfaceDim() const { return color(SurfaceDim); } // :1064
    QColor surfaceBright() const { return color(SurfaceBright); } // :1069
    QColor surfaceContainerLowest() const { return color(SurfaceContainerLowest); } // :1075
    QColor surfaceContainerLow() const { return color(SurfaceContainerLow); } // :1081
    QColor surfaceContainer() const { return color(SurfaceContainer); } // :1093
    QColor surfaceContainerHigh() const { return color(SurfaceContainerHigh); } // :1099
    QColor surfaceContainerHighest() const { return color(SurfaceContainerHighest); } // :1105
    QColor onSurfaceVariant() const { return color(OnSurfaceVariant); } // :1115
    QColor outline() const { return color(Outline); } // :1120
    QColor outlineVariant() const { return color(OutlineVariant); } // :1126
    QColor shadow() const { return color(Shadow); } // :1131
    QColor scrim() const { return color(Scrim); } // :1136
    QColor inverseSurface() const { return color(InverseSurface); } // :1143
    QColor onInverseSurface() const { return color(OnInverseSurface); } // :1153
    QColor inversePrimary() const { return color(InversePrimary); } // :1159
    QColor surfaceTint() const { return color(SurfaceTint); } // :1165

    friend bool operator==(const ColorScheme &a, const ColorScheme &b) { return a.equals(b); }
    friend bool operator!=(const ColorScheme &a, const ColorScheme &b) { return !a.equals(b); }

private:
    friend class ColorSchemeData;

    enum Role {
        Primary,
        OnPrimary,
        PrimaryContainer,
        OnPrimaryContainer,
        PrimaryFixed,
        PrimaryFixedDim,
        OnPrimaryFixed,
        OnPrimaryFixedVariant,
        Secondary,
        OnSecondary,
        SecondaryContainer,
        OnSecondaryContainer,
        SecondaryFixed,
        SecondaryFixedDim,
        OnSecondaryFixed,
        OnSecondaryFixedVariant,
        Tertiary,
        OnTertiary,
        TertiaryContainer,
        OnTertiaryContainer,
        TertiaryFixed,
        TertiaryFixedDim,
        OnTertiaryFixed,
        OnTertiaryFixedVariant,
        Error,
        OnError,
        ErrorContainer,
        OnErrorContainer,
        Surface,
        OnSurface,
        SurfaceDim,
        SurfaceBright,
        SurfaceContainerLowest,
        SurfaceContainerLow,
        SurfaceContainer,
        SurfaceContainerHigh,
        SurfaceContainerHighest,
        OnSurfaceVariant,
        Outline,
        OutlineVariant,
        Shadow,
        Scrim,
        InverseSurface,
        OnInverseSurface,
        InversePrimary,
        SurfaceTint,
        RoleCount,
    };

    explicit ColorScheme(ColorSchemeData *data);
    // The role of that name, or RoleCount
    static Role roleNamed(QStringView name);
    QColor color(Role role) const;
    bool equals(const ColorScheme &other) const;

    QSharedDataPointer<ColorSchemeData> d;
};

} // namespace Material3
