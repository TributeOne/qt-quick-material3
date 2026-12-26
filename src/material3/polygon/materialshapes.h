// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): its MaterialShapes (material_shapes.dart), which is
// itself a port of the shape catalog of Material's library for Jetpack Compose
// (MaterialShapes.kt, The Android Open Source Project, Apache License 2.0), as the file says.
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).
//
// A line without a file name is one of material_shapes.dart.

#pragma once

#include "roundedpolygon.h"

#include <QtQml/qqmlregistration.h>
#include <QtCore/QList>
#include <QtCore/QObject>

namespace Material3 {

// The shapes of Material 3 Expressive, the source's MaterialShapes (:39-473): what the
// shape of a MaterialShape is one of, and what a LoadingIndicator morphs between.
//
//     MaterialShape { shape: MaterialShapes.Heart }
//
// For C++ code each is a RoundedPolygon in the unit square, made when it is first asked for
// and kept:
//
//     const RoundedPolygon heart = MaterialShapes::polygon(MaterialShapes::Heart);
class MaterialShapes : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("MaterialShapes has the shapes of Material 3 Expressive.")

public:
    // The shapes in the order of the source's MaterialShapes.all (:376-412)
    enum Shape {
        Circle, // :51
        Square, // :58
        Slanted, // :66
        Arch, // :72
        SemiCircle, // :86
        Oval, // :93
        Pill, // :103
        Triangle, // :114
        Arrow, // :119
        Fan, // :127
        Diamond, // :135
        ClamShell, // :141
        Pentagon, // :148
        Gem, // :159
        Sunny, // :171
        VerySunny, // :178
        Cookie4Sided, // :184
        Cookie6Sided, // :190
        Cookie7Sided, // :196
        Cookie9Sided, // :202
        Cookie12Sided, // :208
        Clover4Leaf, // :214
        Clover8Leaf, // :224
        Burst, // :230
        SoftBurst, // :236
        Boom, // :242
        SoftBoom, // :248
        Flower, // :260
        Puffy, // :271
        PuffyDiamond, // :290
        Ghostish, // :301
        PixelCircle, // :313
        PixelTriangle, // :329
        Bun, // :350
        Heart, // :362
    };
    Q_ENUM(Shape)

    // How many there are
    static constexpr int count = Heart + 1;

    // The shape. Another number than one of the enumeration gives the circle, with a
    // warning.
    static RoundedPolygon polygon(Shape shape);
    // All of them, in the order of the enumeration (:376-412)
    static QList<RoundedPolygon> all();
};

} // namespace Material3
