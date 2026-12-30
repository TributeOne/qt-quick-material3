// SPDX-License-Identifier: BSD-3-Clause
// Derived from Google's material-color-utilities, the Dart package material_color_utilities
// 0.13.0 (https://github.com/material-foundation/material-color-utilities), see colorscore.h.
// Copyright 2021 Google LLC. Used under the Apache License, Version 2.0, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).
//
// Short references, all to material_color_utilities 0.13.0: S is lib/score/score.dart, C is
// lib/hct/cam16.dart, V is lib/hct/viewing_conditions.dart, U is lib/utils/color_utils.dart.

// No fused operations, as in spring/springsimulation.cpp
#if defined(__clang__)
#  pragma STDC FP_CONTRACT OFF
#elif defined(__GNUC__)
#  pragma GCC optimize("fp-contract=off")
#elif defined(_MSC_VER)
#  pragma fp_contract(off)
#endif

#include "colorscore.h"

#include "cpp/utils/utils.h"

#include <array>
#include <cmath>

namespace Material3 {

using material_color_utilities::kPi;
using material_color_utilities::Linearized;
using material_color_utilities::SanitizeDegreesInt;

// What the CAM16 color model needs to know about where the colors are seen, for sRGB
// (V:84-200 with the defaults)
struct Viewing
{
    double n;
    double aw;
    double nbb;
    double c;
    double nc;
    std::array<double, 3> rgbD;
    double fl;
    double z;
};

static Viewing makeViewing()
{
    // ColorUtils.yFromLstar(50.0), of the adapting light and of the background (U:178, U:244-249)
    const double ft = (50.0 + 16.0) / 116.0;
    const double middleY = 100.0 * (ft * ft * ft);
    const std::array<double, 3> white = { 95.047, 100.0, 108.883 }; // U:38
    const double adaptingLuminance = 200.0 / kPi * middleY / 100.0;

    const double rW = white[0] * 0.401288 + white[1] * 0.650173 + white[2] * -0.051461;
    const double gW = white[0] * -0.250268 + white[1] * 1.204414 + white[2] * 0.045854;
    const double bW = white[0] * -0.002079 + white[1] * 0.048952 + white[2] * 0.953127;

    const double f = 0.8 + (2.0 / 10.0);
    const double amount = (f - 0.9) * 10.0;
    const double d = f * (1.0 - ((1.0 / 3.6) * std::exp((-adaptingLuminance - 42.0) / 92.0)));

    Viewing viewing;
    viewing.c = (1.0 - amount) * 0.59 + amount * 0.69;
    viewing.nc = f;
    viewing.rgbD = { d * (100.0 / rW) + 1.0 - d, d * (100.0 / gW) + 1.0 - d,
                     d * (100.0 / bW) + 1.0 - d };
    const double k = 1.0 / (5.0 * adaptingLuminance + 1.0);
    const double k4 = k * k * k * k;
    const double k4F = 1.0 - k4;
    viewing.fl = (k4 * adaptingLuminance)
            + (0.1 * k4F * k4F * std::pow(5.0 * adaptingLuminance, 1.0 / 3.0));
    viewing.n = middleY / white[1];
    viewing.z = 1.48 + std::sqrt(viewing.n);
    viewing.nbb = 0.725 / std::pow(viewing.n, 0.2);

    const auto adapted = [&viewing](double discount, double cone) {
        const double factor = std::pow(viewing.fl * discount * cone / 100.0, 0.42);
        return (400.0 * factor) / (factor + 27.13);
    };
    const double rA = adapted(viewing.rgbD[0], rW);
    const double gA = adapted(viewing.rgbD[1], gW);
    const double bA = adapted(viewing.rgbD[2], bW);
    viewing.aw = (40.0 * rA + 20.0 * gA + bA) / 20.0 * viewing.nbb;
    return viewing;
}

struct HueAndChroma
{
    double hue;
    double chroma;
};

// Hct.fromInt() as far as the score reads it (C:114-206, U:91-96)
static HueAndChroma hueAndChroma(QRgb color)
{
    static const Viewing viewing = makeViewing();

    const double red = Linearized(qRed(color));
    const double green = Linearized(qGreen(color));
    const double blue = Linearized(qBlue(color));
    const double x = red * 0.41233895 + green * 0.35762064 + blue * 0.18051042; // U:26-30
    const double y = red * 0.2126 + green * 0.7152 + blue * 0.0722;
    const double z = red * 0.01932141 + green * 0.11916382 + blue * 0.95034478;

    const double rD = viewing.rgbD[0] * (0.401288 * x + 0.650173 * y - 0.051461 * z);
    const double gD = viewing.rgbD[1] * (-0.250268 * x + 1.204414 * y + 0.045854 * z);
    const double bD = viewing.rgbD[2] * (-0.002079 * x + 0.048952 * y + 0.953127 * z);

    const auto adapted = [](double cone) {
        const double factor = std::pow(viewing.fl * std::abs(cone) / 100.0, 0.42);
        const double sign = cone < 0 ? -1.0 : cone == 0 ? 0.0 : 1.0;
        return sign * 400.0 * factor / (factor + 27.13);
    };
    const double rA = adapted(rD);
    const double gA = adapted(gD);
    const double bA = adapted(bD);

    const double a = (11.0 * rA + -12.0 * gA + bA) / 11.0;
    const double b = (rA + gA - 2.0 * bA) / 9.0;
    const double u = (20.0 * rA + 20.0 * gA + 21.0 * bA) / 20.0;
    const double p2 = (40.0 * rA + 20.0 * gA + bA) / 20.0;

    const double degrees = std::atan2(b, a) * 180.0 / kPi;
    const double hue = degrees < 0 ? degrees + 360.0
                                   : degrees >= 360 ? degrees - 360 : degrees;

    const double ac = p2 * viewing.nbb;
    const double lightness = 100.0 * std::pow(ac / viewing.aw, viewing.c * viewing.z);
    const double huePrime = hue < 20.14 ? hue + 360 : hue;
    const double eHue = (1.0 / 4.0) * (std::cos(huePrime * kPi / 180.0 + 2.0) + 3.8);
    const double p1 = 50000.0 / 13.0 * eHue * viewing.nc * viewing.nbb;
    const double t = p1 * std::sqrt(a * a + b * b) / (u + 0.305);
    const double alpha
            = std::pow(t, 0.9) * std::pow(1.64 - std::pow(0.29, viewing.n), 0.73);
    return { hue, alpha * std::sqrt(lightness / 100.0) };
}

std::optional<QRgb> bestSeedColor(const QList<ColorCount> &colors)
{
    constexpr double targetChroma = 48.0; // S:45
    constexpr double weightProportion = 0.7; // S:46
    constexpr double weightChromaAbove = 0.3; // S:47
    constexpr double weightChromaBelow = 0.1; // S:48
    constexpr double cutoffChroma = 5.0; // S:49
    constexpr double cutoffExcitedProportion = 0.01; // S:50

    // how many pixels there are of each hue (S:75-86)
    QList<HueAndChroma> hues;
    hues.reserve(colors.size());
    std::array<qint64, 360> huePopulation = {};
    qint64 populationSum = 0;
    for (const ColorCount &entry : colors) {
        hues.append(hueAndChroma(entry.color));
        huePopulation[int(std::floor(hues.last().hue))] += entry.count;
        populationSum += entry.count;
    }

    // hues with more pixels in the 30 degrees around them get a larger number (S:89-96)
    std::array<double, 360> hueExcitedProportions = {};
    for (int hue = 0; hue < 360; ++hue) {
        const double proportion = double(huePopulation[hue]) / double(populationSum);
        for (int i = hue - 14; i < hue + 16; ++i)
            hueExcitedProportions[SanitizeDegreesInt(i)] += proportion;
    }

    // The source scores all, sorts them and goes through them for colors whose hues differ
    // (S:98-152); with one color asked for that is the first one of the sorted. Of several with
    // the highest score it is the first that came: so the source's sort has it up to 33 colors,
    // an insertion sort. Above, it is a quicksort that may put another one first; but no two
    // colors have the same chroma, so scores are as good as never equal.
    std::optional<QRgb> best;
    double bestScore = 0.0;
    for (qsizetype i = 0; i < hues.size(); ++i) {
        const double chroma = hues.at(i).chroma;
        const int hue = SanitizeDegreesInt(int(std::lround(hues.at(i).hue)));
        const double proportion = hueExcitedProportions[hue];
        if (chroma < cutoffChroma || proportion <= cutoffExcitedProportion)
            continue;

        const double proportionScore = proportion * 100.0 * weightProportion;
        const double chromaWeight
                = chroma < targetChroma ? weightChromaBelow : weightChromaAbove;
        const double chromaScore = (chroma - targetChroma) * chromaWeight;
        const double score = proportionScore + chromaScore;
        if (!best || score > bestScore) {
            best = colors.at(i).color;
            bestScore = score;
        }
    }
    return best;
}

} // namespace Material3
