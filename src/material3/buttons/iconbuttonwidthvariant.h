// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): its enumeration IconButtonWidthVariant
// (button_style.dart:57-66).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#pragma once

#include <QtQml/qqmlregistration.h>
#include <QtCore/QObject>

namespace Material3 {

// The widths of an IconButton of Material 3 Expressive, the source's IconButtonWidthVariant:
// what an IconButton's iconButtonWidth is one of.
//
//     IconButton { icon.name: "add"; iconButtonWidth: IconButtonWidthVariant.Wide }
//
// A type of its own as ButtonSizeVariant is one (buttonsizevariant.h), so that the values
// read the same wherever a width is given (ButtonStyle.iconButtonWidth,
// button_style.dart:508).
class IconButtonWidthVariant : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("IconButtonWidthVariant has the values of an IconButton's iconButtonWidth.")

public:
    // The enumerators of IconButtonWidthVariant, in its order (button_style.dart:57-66)
    enum Value {
        Narrow, // less room at the left and the right of the icon
        Standard, // the default
        Wide, // more room at the left and the right
    };
    Q_ENUM(Value)
};

} // namespace Material3
