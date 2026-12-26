// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): its enumeration ButtonSizeVariant
// (button_style.dart:39-54).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#pragma once

#include <QtQml/qqmlregistration.h>
#include <QtCore/QObject>

namespace Material3 {

// The sizes of a button of Material 3 Expressive, the source's ButtonSizeVariant: what a
// button's sizeVariant is one of.
//
//     FilledButton { sizeVariant: ButtonSizeVariant.Large }
//
// It is a type of its own, and not an enumeration of each button, because all buttons with
// an Expressive form share it, as they share it in the source (ButtonStyle.sizeVariant,
// button_style.dart:496).
class ButtonSizeVariant : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("ButtonSizeVariant has the values of a button's sizeVariant.")

public:
    // The enumerators of ButtonSizeVariant, in its order (button_style.dart:39-54)
    enum Value {
        XSmall, // the smallest
        Small, // the default of every button
        Medium,
        Large,
        XLarge, // the largest
    };
    Q_ENUM(Value)
};

} // namespace Material3
