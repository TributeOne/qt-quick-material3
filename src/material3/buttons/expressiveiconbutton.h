// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): what the Material 3 Expressive defaults of the four
// kinds of its IconButton have per size variant, width variant and shape variant
// (generated/icon_button_defaults_m3e.g.dart, generated/filled_icon_button_defaults_m3e.g.dart,
// generated/filled_tonal_icon_button_defaults_m3e.g.dart,
// generated/outlined_icon_button_defaults_m3e.g.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).
//
// Short references: S is generated/icon_button_defaults_m3e.g.dart, F
// generated/filled_icon_button_defaults_m3e.g.dart, FT
// generated/filled_tonal_icon_button_defaults_m3e.g.dart, O
// generated/outlined_icon_button_defaults_m3e.g.dart.

#pragma once

#include "buttonsizevariant.h"
#include "expressivelabelbutton.h"
#include "iconbuttonwidthvariant.h"

#include <QtQml/qqmlregistration.h>
#include <QtCore/QObject>

namespace Material3 {

// The singleton ExpressiveIconButton, and nothing an app uses: the numbers of an IconButton
// of Material 3 Expressive that follow from sizeVariant, iconButtonWidth and shapeVariant, as
// functions. The source writes them out in each of the four files of generated defaults, with
// the same values; IconButton.qml reads them here once. What differs between the four kinds,
// the colors, is in that file. C++ code calls the same functions.
//
// The height, the shapes and the width of the outline are the numbers the label buttons have
// for a size (expressivelabelbutton.h), and are taken from there; what an icon button has of
// its own is its width, its paddings and the size of its icon.
//
// A size variant is a value of ButtonSizeVariant, a width one of IconButtonWidthVariant, a
// shape variant one of ButtonShapeVariant; any other number counts as the default of the
// source, small, standard and round (S:35, 38, 41).
class ExpressiveIconButton : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    // The width of minimumSize (S:142-168, F:167-193, FT:167-193, O:153-179)
    Q_INVOKABLE static qreal minimumWidth(int sizeVariant, int iconButtonWidth)
    {
        const bool narrow = iconButtonWidth == IconButtonWidthVariant::Narrow;
        const bool wide = iconButtonWidth == IconButtonWidthVariant::Wide;
        switch (sizeVariant) {
        case ButtonSizeVariant::XSmall:
            return narrow ? 28.0 : wide ? 40.0 : 32.0;
        case ButtonSizeVariant::Medium:
            return narrow ? 48.0 : wide ? 72.0 : 56.0;
        case ButtonSizeVariant::Large:
            return narrow ? 64.0 : wide ? 128.0 : 96.0;
        case ButtonSizeVariant::XLarge:
            return narrow ? 104.0 : wide ? 184.0 : 136.0;
        default:
            return narrow ? 32.0 : wide ? 52.0 : 40.0;
        }
    }

    // The height of minimumSize, whatever the width: that of a label button of the size
    // (S:142-168)
    Q_INVOKABLE static qreal minimumHeight(int sizeVariant)
    {
        return ExpressiveLabelButton::minimumHeight(sizeVariant);
    }

    // padding at the left and the right (S:98-140, F:123-165, FT:123-165, O:109-151)
    Q_INVOKABLE static qreal horizontalPadding(int sizeVariant, int iconButtonWidth)
    {
        const bool narrow = iconButtonWidth == IconButtonWidthVariant::Narrow;
        const bool wide = iconButtonWidth == IconButtonWidthVariant::Wide;
        switch (sizeVariant) {
        case ButtonSizeVariant::XSmall:
            return narrow ? 4.0 : wide ? 10.0 : 6.0;
        case ButtonSizeVariant::Medium:
            return narrow ? 12.0 : wide ? 24.0 : 16.0;
        case ButtonSizeVariant::Large:
            return narrow ? 16.0 : wide ? 48.0 : 32.0;
        case ButtonSizeVariant::XLarge:
            return narrow ? 32.0 : wide ? 72.0 : 48.0;
        default:
            return narrow ? 4.0 : wide ? 14.0 : 8.0;
        }
    }

    // padding above and below, whatever the width (S:98-140)
    Q_INVOKABLE static qreal verticalPadding(int sizeVariant)
    {
        switch (sizeVariant) {
        case ButtonSizeVariant::XSmall:
            return 6.0;
        case ButtonSizeVariant::Medium:
            return 16.0;
        case ButtonSizeVariant::Large:
            return 32.0;
        case ButtonSizeVariant::XLarge:
            return 48.0;
        default:
            return 8.0;
        }
    }

    // iconSize (S:174-180, F:199-205, FT:199-205, O:185-191); the small button's is 24,
    // where a small label button's icon is 20
    Q_INVOKABLE static qreal iconSize(int sizeVariant)
    {
        switch (sizeVariant) {
        case ButtonSizeVariant::XSmall:
            return 20.0;
        case ButtonSizeVariant::Large:
            return 32.0;
        case ButtonSizeVariant::XLarge:
            return 40.0;
        default:
            return 24.0;
        }
    }

    // The width of the side of the outlined kind (O:280-286, 291-297): that of an
    // OutlinedButton of the size
    Q_INVOKABLE static qreal outlineWidth(int sizeVariant)
    {
        return ExpressiveLabelButton::outlineWidth(sizeVariant);
    }

    // shape for a state: the corner radius of its rounded rectangle, Shapes.full for a
    // stadium (S:183-259, F:208-284, FT:208-284, O:194-270). The pressed button comes first
    // (S:185-203), then the selected toggle button, which has the shape the other variant
    // has at rest (S:204-231), then the rest (S:232-258): the rule and the radii of the
    // label buttons. selected: toggleable and selected.
    Q_INVOKABLE static qreal shape(int shapeVariant, int sizeVariant, bool pressed, bool selected)
    {
        return ExpressiveLabelButton::shape(shapeVariant, sizeVariant, pressed, selected);
    }
};

} // namespace Material3
