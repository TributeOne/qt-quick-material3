// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): its enumeration ButtonShapeVariant
// (button_style.dart:69-81).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#pragma once

#include <QtQml/qqmlregistration.h>
#include <QtCore/QObject>

namespace Material3 {

// The shapes of a button of Material 3 Expressive, the source's ButtonShapeVariant: what a
// button's shapeVariant is one of.
//
//     FilledButton { shapeVariant: ButtonShapeVariant.Square }
//
// A type of its own for the reason ButtonSizeVariant is one (buttonsizevariant.h;
// ButtonStyle.shapeVariant, button_style.dart:521).
class ButtonShapeVariant : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("ButtonShapeVariant has the values of a button's shapeVariant.")

public:
    // The enumerators of ButtonShapeVariant, in its order (button_style.dart:69-81)
    enum Value {
        Round, // the rounder shapes; the default of every button
        Square, // the more squared ones
    };
    Q_ENUM(Value)
};

} // namespace Material3
