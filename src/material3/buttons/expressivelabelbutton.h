// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): what the Material 3 Expressive defaults of its
// TextButton, FilledButton, OutlinedButton and ElevatedButton have per size variant and shape
// variant (generated/text_button_defaults_m3e.g.dart, generated/filled_button_defaults_m3e.g.dart,
// generated/filled_tonal_button_defaults_m3e.g.dart,
// generated/outlined_button_defaults_m3e.g.dart,
// generated/elevated_button_defaults_m3e.g.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).
//
// Short references: T is generated/text_button_defaults_m3e.g.dart, F
// generated/filled_button_defaults_m3e.g.dart, FT
// generated/filled_tonal_button_defaults_m3e.g.dart, O
// generated/outlined_button_defaults_m3e.g.dart. In
// generated/elevated_button_defaults_m3e.g.dart everything of this file stands in the lines
// of F.

#pragma once

#include "buttonshapevariant.h"
#include "buttonsizevariant.h"

#include "shape/shapes.h"
#include "typography/textstyle.h"
#include "typography/texttheme.h"

#include <QtQml/qqmlregistration.h>
#include <QtCore/QObject>

namespace Material3 {

// The singleton ExpressiveLabelButton, and nothing an app uses: the numbers of the label
// buttons of Material 3 Expressive that follow from sizeVariant and shapeVariant, as
// functions. The source writes them out in each of the five files of generated defaults, with
// the same values; TextButton.qml, FilledButton.qml, OutlinedButton.qml and
// ElevatedButton.qml read them here once. What differs between the buttons, the colors and
// the outline's color, is in their files. C++ code calls the same functions.
//
// A size variant is a value of ButtonSizeVariant, a shape variant one of ButtonShapeVariant;
// any other number counts as the default of the source, small and round (T:29, 32).
class ExpressiveLabelButton : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    // The height of minimumSize; it is 64 wide in every size, as in Material 3, which the
    // buttons say themselves (T:128-134, F:184-190, FT:184-190, O:187-193)
    Q_INVOKABLE static qreal minimumHeight(int sizeVariant)
    {
        switch (sizeVariant) {
        case ButtonSizeVariant::XSmall:
            return 32.0;
        case ButtonSizeVariant::Medium:
            return 56.0;
        case ButtonSizeVariant::Large:
            return 96.0;
        case ButtonSizeVariant::XLarge:
            return 136.0;
        default:
            return 40.0;
        }
    }

    // padding: to the left and the right, the same with and without an icon; none above and
    // below (T:118-125, F:174-181, FT:174-181, O:177-184)
    Q_INVOKABLE static qreal horizontalPadding(int sizeVariant)
    {
        switch (sizeVariant) {
        case ButtonSizeVariant::XSmall:
            return 12.0;
        case ButtonSizeVariant::Medium:
            return 24.0;
        case ButtonSizeVariant::Large:
            return 48.0;
        case ButtonSizeVariant::XLarge:
            return 64.0;
        default:
            return 16.0;
        }
    }

    // iconSize (T:140-146, F:196-202, FT:196-202, O:242-248)
    Q_INVOKABLE static qreal iconSize(int sizeVariant)
    {
        switch (sizeVariant) {
        case ButtonSizeVariant::Medium:
            return 24.0;
        case ButtonSizeVariant::Large:
            return 32.0;
        case ButtonSizeVariant::XLarge:
            return 40.0;
        default:
            return 20.0;
        }
    }

    // iconLabelSpace, the gap between the icon and the label (T:35-41, F:37-43, FT:37-43,
    // O:37-43)
    Q_INVOKABLE static qreal iconLabelSpace(int sizeVariant)
    {
        switch (sizeVariant) {
        case ButtonSizeVariant::XSmall:
            return 4.0;
        case ButtonSizeVariant::Large:
            return 12.0;
        case ButtonSizeVariant::XLarge:
            return 16.0;
        default:
            return 8.0;
        }
    }

    // textStyle: the style of a text theme (T:44-51, F:46-53, FT:46-53, O:46-53)
    Q_INVOKABLE static Material3::TextStyle textStyle(const Material3::TextTheme &textTheme,
                                                      int sizeVariant)
    {
        switch (sizeVariant) {
        case ButtonSizeVariant::Medium:
            return textTheme.titleMedium();
        case ButtonSizeVariant::Large:
            return textTheme.headlineSmall();
        case ButtonSizeVariant::XLarge:
            return textTheme.headlineLarge();
        default:
            return textTheme.labelLarge();
        }
    }

    // The width of the side of an OutlinedButton (O:204-210)
    Q_INVOKABLE static qreal outlineWidth(int sizeVariant)
    {
        switch (sizeVariant) {
        case ButtonSizeVariant::Large:
            return 2.0;
        case ButtonSizeVariant::XLarge:
            return 3.0;
        default:
            return 1.0;
        }
    }

    // shape for a state: the corner radius of its rounded rectangle, Shapes.full for a
    // stadium (T:167-215, F:247-323, FT:247-323, O:293-369). The pressed button comes first
    // (F:249-267), then the selected toggle button, which has the shape the other variant has
    // at rest (F:268-295), then the rest (F:296-322). A disabled button is none of its own.
    // selected: toggleable and selected; a TextButton never is (T:167-215).
    Q_INVOKABLE static qreal shape(int shapeVariant, int sizeVariant, bool pressed, bool selected)
    {
        if (pressed)
            return pressedRadius(sizeVariant);
        const bool square = shapeVariant == ButtonShapeVariant::Square;
        return square != selected ? squareRadius(sizeVariant) : Shapes::full;
    }

    // The rounded rectangle of the pressed button (T:169-187, F:249-267, O:295-313)
    static constexpr qreal pressedRadius(int sizeVariant)
    {
        switch (sizeVariant) {
        case ButtonSizeVariant::Medium:
            return 12.0;
        case ButtonSizeVariant::Large:
        case ButtonSizeVariant::XLarge:
            return 16.0;
        default:
            return 8.0;
        }
    }

    // The rounded rectangle of the square shape at rest (T:197-213, F:305-321, O:350-366)
    // and of the round one while selected (F:270-286, O:316-332)
    static constexpr qreal squareRadius(int sizeVariant)
    {
        switch (sizeVariant) {
        case ButtonSizeVariant::Medium:
            return 16.0;
        case ButtonSizeVariant::Large:
        case ButtonSizeVariant::XLarge:
            return 28.0;
        default:
            return 12.0;
        }
    }
};

} // namespace Material3
