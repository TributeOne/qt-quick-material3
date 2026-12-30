// SPDX-License-Identifier: BSD-3-Clause
// Derived from Google's material-color-utilities, the Dart package material_color_utilities
// 0.13.0 (https://github.com/material-foundation/material-color-utilities): its QuantizerCelebi
// with the two quantizers it is made of (lib/quantize/quantizer_celebi.dart, quantizer_wu.dart
// with quantizer_map.dart, quantizer_wsmeans.dart with src/point_provider_lab.dart), rewritten
// in C++. Copyright 2021 Google LLC. Used under the Apache License, Version 2.0, see
// THIRD_PARTY_NOTICES.md.
// And from the Dart SDK 3.13.7 (https://github.com/dart-lang/sdk): the numbers of its Random
// (sdk/lib/_internal/vm/lib/math_patch.dart). Copyright 2012, the Dart project authors. Used
// under the BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes
// are part of this project (BSD-3-Clause, see LICENSE).

#pragma once

#include <QtGui/QRgb>
#include <QtCore/QList>

namespace Material3 {

// The few colors that stand for the many of an image, and nothing an app uses:
// imageseedcolor.h finds the seed of a color scheme with it.
//
// Ported from Dart although third_party/material_color_utilities is the same project's C++:
// at the pinned commit upstream's C++ quantizers are ports of its Java ones and give other
// colors (docs/decisions/0039).

// A color and how many pixels of the image it stands for
struct ColorCount
{
    QRgb color;
    int count;

    friend bool operator==(const ColorCount &a, const ColorCount &b)
    {
        return a.color == b.color && a.count == b.count;
    }
};

// QuantizerWu: at most colorCount colors, made by cutting the cube of all colors where that
// parts the pixels best, without repetition. Pixels that are not opaque are left out.
QList<QRgb> quantizeWu(const QList<QRgb> &pixels, int colorCount);

// QuantizerCelebi: the colors of quantizeWu() moved to the middle of the pixels next to them, in
// a few rounds, and with more colors to start from where it found fewer than there are. In the
// order in which the source's Map has them, which decides between colors that score the same.
QList<ColorCount> quantizeCelebi(const QList<QRgb> &pixels, int colorCount);

// The Random of Dart's math library with a seed of its own, as the Dart VM computes it
class DartRandom
{
public:
    explicit DartRandom(qint64 seed);

    // From 0 up to max, without it; max is from 1 to 2^32
    qint64 nextInt(qint64 max);

private:
    void nextState();

    quint64 m_state;
};

} // namespace Material3
