// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the values of its baseline color schemes
// (generated/color_scheme_defaults.g.dart) and the role mapping of ColorScheme.fromSeed
// (color_scheme.dart), see colorscheme.h.
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#include "colorscheme.h"

#include <QtCore/QMetaProperty>
#include <QtCore/QSharedData>

// material-color-utilities, the copy in third_party/ (Apache-2.0)
#include "cpp/cam/hct.h"
#include "cpp/dynamiccolor/dynamic_scheme.h"
#include "cpp/dynamiccolor/material_dynamic_colors.h"
#include "cpp/scheme/scheme_content.h"
#include "cpp/scheme/scheme_expressive.h"
#include "cpp/scheme/scheme_fidelity.h"
#include "cpp/scheme/scheme_fruit_salad.h"
#include "cpp/scheme/scheme_monochrome.h"
#include "cpp/scheme/scheme_neutral.h"
#include "cpp/scheme/scheme_rainbow.h"
#include "cpp/scheme/scheme_tonal_spot.h"
#include "cpp/scheme/scheme_vibrant.h"

#include <algorithm>
#include <iterator>

namespace Material3 {

class ColorSchemeData : public QSharedData
{
public:
    ColorScheme::Brightness brightness = ColorScheme::Light;
    // every role is opaque in the baseline schemes and in what the color library computes;
    // a color of copyWith() keeps its alpha
    QRgb argb[ColorScheme::RoleCount] = {};

    static ColorSchemeData *baseline(ColorScheme::Brightness brightness, const QRgb *values);
    static ColorSchemeData *fromSeed(const QColor &seed, ColorScheme::Brightness brightness,
                                     ColorScheme::Variant variant, double contrastLevel);
};

// _colorSchemeLightM3, in the order of ColorScheme::Role. The lines are those of
// generated/color_scheme_defaults.g.dart.
static const QRgb lightBaseline[] = {
    0xFF6750A4, // primary, :12
    0xFFFFFFFF, // onPrimary, :13
    0xFFEADDFF, // primaryContainer, :14
    0xFF4F378B, // onPrimaryContainer, :15
    0xFFEADDFF, // primaryFixed, :16
    0xFFD0BCFF, // primaryFixedDim, :17
    0xFF21005D, // onPrimaryFixed, :18
    0xFF4F378B, // onPrimaryFixedVariant, :19
    0xFF625B71, // secondary, :20
    0xFFFFFFFF, // onSecondary, :21
    0xFFE8DEF8, // secondaryContainer, :22
    0xFF4A4458, // onSecondaryContainer, :23
    0xFFE8DEF8, // secondaryFixed, :24
    0xFFCCC2DC, // secondaryFixedDim, :25
    0xFF1D192B, // onSecondaryFixed, :26
    0xFF4A4458, // onSecondaryFixedVariant, :27
    0xFF7D5260, // tertiary, :28
    0xFFFFFFFF, // onTertiary, :29
    0xFFFFD8E4, // tertiaryContainer, :30
    0xFF633B48, // onTertiaryContainer, :31
    0xFFFFD8E4, // tertiaryFixed, :32
    0xFFEFB8C8, // tertiaryFixedDim, :33
    0xFF31111D, // onTertiaryFixed, :34
    0xFF633B48, // onTertiaryFixedVariant, :35
    0xFFB3261E, // error, :36
    0xFFFFFFFF, // onError, :37
    0xFFF9DEDC, // errorContainer, :38
    0xFF8C1D18, // onErrorContainer, :39
    0xFFFEF7FF, // surface, :42
    0xFF1D1B20, // onSurface, :50
    0xFFDED8E1, // surfaceDim, :49
    0xFFFEF7FF, // surfaceBright, :43
    0xFFFFFFFF, // surfaceContainerLowest, :44
    0xFFF7F2FA, // surfaceContainerLow, :45
    0xFFF3EDF7, // surfaceContainer, :46
    0xFFECE6F0, // surfaceContainerHigh, :47
    0xFFE6E0E9, // surfaceContainerHighest, :48
    0xFF49454F, // onSurfaceVariant, :52
    0xFF79747E, // outline, :53
    0xFFCAC4D0, // outlineVariant, :54
    0xFF000000, // shadow, :55
    0xFF000000, // scrim, :56
    0xFF322F35, // inverseSurface, :57
    0xFFF5EFF7, // onInverseSurface, :58
    0xFFD0BCFF, // inversePrimary, :59
    0xFF6750A4, // surfaceTint: not given, so primary (color_scheme.dart:1165), :12
};

// _colorSchemeDarkM3, the same way
static const QRgb darkBaseline[] = {
    0xFFD0BCFF, // primary, :64
    0xFF381E72, // onPrimary, :65
    0xFF4F378B, // primaryContainer, :66
    0xFFEADDFF, // onPrimaryContainer, :67
    0xFFEADDFF, // primaryFixed, :68
    0xFFD0BCFF, // primaryFixedDim, :69
    0xFF21005D, // onPrimaryFixed, :70
    0xFF4F378B, // onPrimaryFixedVariant, :71
    0xFFCCC2DC, // secondary, :72
    0xFF332D41, // onSecondary, :73
    0xFF4A4458, // secondaryContainer, :74
    0xFFE8DEF8, // onSecondaryContainer, :75
    0xFFE8DEF8, // secondaryFixed, :76
    0xFFCCC2DC, // secondaryFixedDim, :77
    0xFF1D192B, // onSecondaryFixed, :78
    0xFF4A4458, // onSecondaryFixedVariant, :79
    0xFFEFB8C8, // tertiary, :80
    0xFF492532, // onTertiary, :81
    0xFF633B48, // tertiaryContainer, :82
    0xFFFFD8E4, // onTertiaryContainer, :83
    0xFFFFD8E4, // tertiaryFixed, :84
    0xFFEFB8C8, // tertiaryFixedDim, :85
    0xFF31111D, // onTertiaryFixed, :86
    0xFF633B48, // onTertiaryFixedVariant, :87
    0xFFF2B8B5, // error, :88
    0xFF601410, // onError, :89
    0xFF8C1D18, // errorContainer, :90
    0xFFF9DEDC, // onErrorContainer, :91
    0xFF141218, // surface, :94
    0xFFE6E0E9, // onSurface, :102
    0xFF141218, // surfaceDim, :101
    0xFF3B383E, // surfaceBright, :95
    0xFF0F0D13, // surfaceContainerLowest, :96
    0xFF1D1B20, // surfaceContainerLow, :97
    0xFF211F26, // surfaceContainer, :98
    0xFF2B2930, // surfaceContainerHigh, :99
    0xFF36343B, // surfaceContainerHighest, :100
    0xFFCAC4D0, // onSurfaceVariant, :104
    0xFF938F99, // outline, :105
    0xFF49454F, // outlineVariant, :106
    0xFF000000, // shadow, :107
    0xFF000000, // scrim, :108
    0xFFE6E0E9, // inverseSurface, :109
    0xFF322F35, // onInverseSurface, :110
    0xFF6750A4, // inversePrimary, :111
    0xFFD0BCFF, // surfaceTint: not given, so primary (color_scheme.dart:1165), :64
};

ColorSchemeData *ColorSchemeData::baseline(ColorScheme::Brightness brightness,
                                           const QRgb *values)
{
    auto *data = new ColorSchemeData;
    data->brightness = brightness;
    std::copy(values, values + ColorScheme::RoleCount, data->argb);
    return data;
}

// _buildDynamicScheme (color_scheme.dart:2007-2067): the scheme class of the color library
// for each variant
static material_color_utilities::DynamicScheme
buildDynamicScheme(ColorScheme::Brightness brightness, const QColor &seed,
                   ColorScheme::Variant variant, double contrastLevel)
{
    using namespace material_color_utilities;
    // color_scheme.dart:2013-2017, with the framework's precisionErrorTolerance
    // (flutter: foundation/constants.dart)
    Q_ASSERT_X(contrastLevel + 1e-10 >= -1.0 && contrastLevel - 1e-10 <= 1.0,
               "ColorScheme::fromSeed", "contrastLevel must be between -1.0 and 1.0 inclusive.");
    const bool isDark = brightness == ColorScheme::Dark; // color_scheme.dart:2018
    // color_scheme.dart:2019: the seed as 8 bits per channel; its alpha does not go into
    // the computation
    const Hct sourceColor(seed.rgba());
    switch (variant) {
    case ColorScheme::Variant::TonalSpot: // color_scheme.dart:2021
        break;
    case ColorScheme::Variant::Fidelity: // color_scheme.dart:2026
        return SchemeFidelity(sourceColor, isDark, contrastLevel);
    case ColorScheme::Variant::Content: // color_scheme.dart:2031
        return SchemeContent(sourceColor, isDark, contrastLevel);
    case ColorScheme::Variant::Monochrome: // color_scheme.dart:2036
        return SchemeMonochrome(sourceColor, isDark, contrastLevel);
    case ColorScheme::Variant::Neutral: // color_scheme.dart:2041
        return SchemeNeutral(sourceColor, isDark, contrastLevel);
    case ColorScheme::Variant::Vibrant: // color_scheme.dart:2046
        return SchemeVibrant(sourceColor, isDark, contrastLevel);
    case ColorScheme::Variant::Expressive: // color_scheme.dart:2051
        return SchemeExpressive(sourceColor, isDark, contrastLevel);
    case ColorScheme::Variant::Rainbow: // color_scheme.dart:2056
        return SchemeRainbow(sourceColor, isDark, contrastLevel);
    case ColorScheme::Variant::FruitSalad: // color_scheme.dart:2061
        return SchemeFruitSalad(sourceColor, isDark, contrastLevel);
    }
    return SchemeTonalSpot(sourceColor, isDark, contrastLevel);
}

ColorSchemeData *ColorSchemeData::fromSeed(const QColor &seed,
                                           ColorScheme::Brightness brightness,
                                           ColorScheme::Variant variant, double contrastLevel)
{
    using Colors = material_color_utilities::MaterialDynamicColors;
    // color_scheme.dart:347-352
    const material_color_utilities::DynamicScheme scheme
            = buildDynamicScheme(brightness, seed, variant, contrastLevel);

    auto *data = new ColorSchemeData;
    data->brightness = brightness; // color_scheme.dart:428
    // The dynamic color of each role, as in the source; the lines are those of
    // color_scheme.dart. Note onInverseSurface, whose dynamic color is named the other way
    // round, and surfaceTint, which is primary.
    const auto set = [data, &scheme](ColorScheme::Role role,
                                     material_color_utilities::DynamicColor color) {
        data->argb[role] = color.GetArgb(scheme);
    };
    set(ColorScheme::Primary, Colors::Primary()); // :355
    set(ColorScheme::OnPrimary, Colors::OnPrimary()); // :356
    set(ColorScheme::PrimaryContainer, Colors::PrimaryContainer()); // :358
    set(ColorScheme::OnPrimaryContainer, Colors::OnPrimaryContainer()); // :360
    set(ColorScheme::PrimaryFixed, Colors::PrimaryFixed()); // :361
    set(ColorScheme::PrimaryFixedDim, Colors::PrimaryFixedDim()); // :363
    set(ColorScheme::OnPrimaryFixed, Colors::OnPrimaryFixed()); // :364
    set(ColorScheme::OnPrimaryFixedVariant, Colors::OnPrimaryFixedVariant()); // :367
    set(ColorScheme::Secondary, Colors::Secondary()); // :368
    set(ColorScheme::OnSecondary, Colors::OnSecondary()); // :369
    set(ColorScheme::SecondaryContainer, Colors::SecondaryContainer()); // :371
    set(ColorScheme::OnSecondaryContainer, Colors::OnSecondaryContainer()); // :373
    set(ColorScheme::SecondaryFixed, Colors::SecondaryFixed()); // :374
    set(ColorScheme::SecondaryFixedDim, Colors::SecondaryFixedDim()); // :376
    set(ColorScheme::OnSecondaryFixed, Colors::OnSecondaryFixed()); // :378
    set(ColorScheme::OnSecondaryFixedVariant, Colors::OnSecondaryFixedVariant()); // :381
    set(ColorScheme::Tertiary, Colors::Tertiary()); // :382
    set(ColorScheme::OnTertiary, Colors::OnTertiary()); // :383
    set(ColorScheme::TertiaryContainer, Colors::TertiaryContainer()); // :385
    set(ColorScheme::OnTertiaryContainer, Colors::OnTertiaryContainer()); // :387
    set(ColorScheme::TertiaryFixed, Colors::TertiaryFixed()); // :388
    set(ColorScheme::TertiaryFixedDim, Colors::TertiaryFixedDim()); // :390
    set(ColorScheme::OnTertiaryFixed, Colors::OnTertiaryFixed()); // :392
    set(ColorScheme::OnTertiaryFixedVariant, Colors::OnTertiaryFixedVariant()); // :395
    set(ColorScheme::Error, Colors::Error()); // :396
    set(ColorScheme::OnError, Colors::OnError()); // :397
    set(ColorScheme::ErrorContainer, Colors::ErrorContainer()); // :398
    set(ColorScheme::OnErrorContainer, Colors::OnErrorContainer()); // :400
    set(ColorScheme::Surface, Colors::Surface()); // :403
    set(ColorScheme::OnSurface, Colors::OnSurface()); // :418
    set(ColorScheme::SurfaceDim, Colors::SurfaceDim()); // :404
    set(ColorScheme::SurfaceBright, Colors::SurfaceBright()); // :405
    set(ColorScheme::SurfaceContainerLowest, Colors::SurfaceContainerLowest()); // :408
    set(ColorScheme::SurfaceContainerLow, Colors::SurfaceContainerLow()); // :410
    set(ColorScheme::SurfaceContainer, Colors::SurfaceContainer()); // :412
    set(ColorScheme::SurfaceContainerHigh, Colors::SurfaceContainerHigh()); // :414
    set(ColorScheme::SurfaceContainerHighest, Colors::SurfaceContainerHighest()); // :417
    set(ColorScheme::OnSurfaceVariant, Colors::OnSurfaceVariant()); // :420
    set(ColorScheme::Outline, Colors::Outline()); // :401
    set(ColorScheme::OutlineVariant, Colors::OutlineVariant()); // :402
    set(ColorScheme::Shadow, Colors::Shadow()); // :425
    set(ColorScheme::Scrim, Colors::Scrim()); // :426
    set(ColorScheme::InverseSurface, Colors::InverseSurface()); // :421
    set(ColorScheme::OnInverseSurface, Colors::InverseOnSurface()); // :423
    set(ColorScheme::InversePrimary, Colors::InversePrimary()); // :424
    set(ColorScheme::SurfaceTint, Colors::Primary()); // :427
    return data;
}

ColorScheme::ColorScheme()
    : ColorScheme(light())
{
}

ColorScheme::ColorScheme(ColorSchemeData *data)
    : d(data)
{
}

ColorScheme::ColorScheme(const ColorScheme &other) = default;
ColorScheme &ColorScheme::operator=(const ColorScheme &other) = default;
ColorScheme::~ColorScheme() = default;

ColorScheme ColorScheme::light()
{
    static_assert(std::size(lightBaseline) == RoleCount);
    // color_scheme_defaults.g.dart:11
    static const ColorScheme scheme(ColorSchemeData::baseline(Light, lightBaseline));
    return scheme;
}

ColorScheme ColorScheme::dark()
{
    static_assert(std::size(darkBaseline) == RoleCount);
    // color_scheme_defaults.g.dart:63
    static const ColorScheme scheme(ColorSchemeData::baseline(Dark, darkBaseline));
    return scheme;
}

ColorScheme ColorScheme::fromSeed(const QColor &seed, Brightness brightness, Variant variant,
                                  double contrastLevel)
{
    Q_ASSERT_X(seed.isValid(), "ColorScheme::fromSeed", "the seed color must be valid");
    return ColorScheme(ColorSchemeData::fromSeed(seed, brightness, variant, contrastLevel));
}

ColorScheme::Role ColorScheme::roleNamed(QStringView name)
{
    // the properties are brightness and then the roles in the order of Role
    const int property = staticMetaObject.indexOfProperty(name.toLatin1().constData());
    const int role = property - staticMetaObject.indexOfProperty("primary");
    return property >= 0 && role >= 0 && role < RoleCount ? Role(role) : RoleCount;
}

bool ColorScheme::hasRole(QStringView name)
{
    return roleNamed(name) != RoleCount;
}

ColorScheme ColorScheme::copyWith(const QVariantMap &roles) const
{
    ColorScheme scheme = *this;
    for (auto it = roles.cbegin(), end = roles.cend(); it != end; ++it) {
        const Role role = roleNamed(it.key());
        const QColor color = it.value().value<QColor>();
        if (role != RoleCount && color.isValid())
            scheme.d->argb[role] = color.rgba();
    }
    return scheme;
}

ColorScheme::Brightness ColorScheme::brightness() const
{
    return d->brightness;
}

QColor ColorScheme::color(Role role) const
{
    return QColor::fromRgba(d->argb[role]);
}

bool ColorScheme::equals(const ColorScheme &other) const
{
    if (d == other.d)
        return true;
    return d->brightness == other.d->brightness
            && std::equal(std::begin(d->argb), std::end(d->argb), std::begin(other.d->argb));
}

} // namespace Material3
