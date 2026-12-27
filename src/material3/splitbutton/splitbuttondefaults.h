// SPDX-License-Identifier: BSD-3-Clause
// Derived from Material's library for Jetpack Compose, Compose Material 3 1.5.0
// (https://developer.android.com/jetpack/androidx/releases/compose-material3): what its
// SplitButtonDefaults has per size (commonMain/androidx/compose/material3/SplitButton.kt),
// the numbers of the tokens of its split button
// (commonMain/androidx/compose/material3/tokens/SplitButtonXSmallTokens.kt,
// SplitButtonSmallTokens.kt, SplitButtonMediumTokens.kt, SplitButtonLargeTokens.kt,
// SplitButtonXLargeTokens.kt) and what its ButtonDefaults has for a height
// (commonMain/androidx/compose/material3/Button.kt). Copyright 2024 The Android Open Source
// Project. Copyright 2025 The Android Open Source Project. Copyright 2021 The Android Open
// Source Project. Used under the Apache License, Version 2.0, see THIRD_PARTY_NOTICES.md. The
// Qt integration and all changes are part of this project (BSD-3-Clause, see LICENSE).
//
// Short references: SB is compose material3: SplitButton.kt, B compose material3: Button.kt,
// XS, S, M, L and XL compose material3: tokens/SplitButtonXSmallTokens.kt,
// tokens/SplitButtonSmallTokens.kt, tokens/SplitButtonMediumTokens.kt,
// tokens/SplitButtonLargeTokens.kt and tokens/SplitButtonXLargeTokens.kt, SH compose
// material3: tokens/ShapeTokens.kt.

#pragma once

#include "buttons/buttonsizevariant.h"
#include "typography/textstyle.h"
#include "typography/texttheme.h"

#include <QtQml/qqmlregistration.h>
#include <QtCore/QObject>

namespace Material3 {

// The singleton SplitButtonDefaults, and nothing an app uses: the numbers of a split button
// that follow from its size, as functions. The origin has them as functions of the height of
// the button, which an app gives it with the height itself (SB:509-650); here the size is a
// value of ButtonSizeVariant, as with the buttons of the original, and any other number
// counts as the small one, the origin's default (SB:685-689).
class SplitButtonDefaults : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    // The four kinds of the two buttons: LeadingButton and TrailingButton, and their tonal,
    // elevated and outlined ones (SB:681, 993, 1227, 1110). The values of SplitButton.Variant.
    enum Variant {
        Filled,
        Tonal,
        Elevated,
        Outlined,
    };
    Q_ENUM(Variant)

    // SplitButtonDefaults.Spacing: BetweenSpace, the same in every size (SB:212; S:25-26)
    static constexpr qreal spacing = 2.0;
    // LeadingButtonMinWidth and TrailingButtonMinWidth (SB:397, 418)
    static constexpr qreal minimumWidth = 48.0;
    // CenterOpticallyCoefficient (compose material3: HorizontalCenterOptically.kt:93)
    static constexpr qreal centerOpticallyCoefficient = 0.11;

    // ContainerHeight (SB:403-415; line 28 of each of the five token files)
    Q_INVOKABLE static qreal containerHeight(int sizeVariant)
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

    // leadingButtonContentPaddingFor: LeadingButtonLeadingSpace (SB:294-326, 591-603)
    Q_INVOKABLE static qreal leadingStartPadding(int sizeVariant)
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

    // LeadingButtonTrailingSpace (SB:294-326)
    Q_INVOKABLE static qreal leadingEndPadding(int sizeVariant)
    {
        switch (sizeVariant) {
        case ButtonSizeVariant::XSmall:
            return 10.0;
        case ButtonSizeVariant::Medium:
            return 24.0;
        case ButtonSizeVariant::Large:
            return 48.0;
        case ButtonSizeVariant::XLarge:
            return 64.0;
        default:
            return 12.0;
        }
    }

    // trailingButtonContentPaddingFor: TrailingButtonLeadingSpace and
    // TrailingButtonTrailingSpace, the same number (SB:329-361, 610-622)
    Q_INVOKABLE static qreal trailingPadding(int sizeVariant)
    {
        switch (sizeVariant) {
        case ButtonSizeVariant::Medium:
            return 15.0;
        case ButtonSizeVariant::Large:
            return 29.0;
        case ButtonSizeVariant::XLarge:
            return 43.0;
        default:
            return 13.0;
        }
    }

    // trailingButtonIconSizeFor: TrailingIconSize (SB:366-380, 638-650)
    Q_INVOKABLE static qreal trailingIconSize(int sizeVariant)
    {
        switch (sizeVariant) {
        case ButtonSizeVariant::Medium:
            return 26.0;
        case ButtonSizeVariant::Large:
            return 38.0;
        case ButtonSizeVariant::XLarge:
            return 50.0;
        default:
            return 22.0;
        }
    }

    // leadingButtonIconSizeFor: ButtonDefaults.iconSizeFor (SB:629-631; B:1601-1613)
    Q_INVOKABLE static qreal leadingIconSize(int sizeVariant)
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

    // The gap between the icon and the label of the leading button, whose content is the
    // app's in the origin: ButtonDefaults.iconSpacingFor (B:1620-1632)
    Q_INVOKABLE static qreal iconSpacing(int sizeVariant)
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

    // The style of the label: ButtonDefaults.textStyleFor (B:1640-1650); the origin's
    // leading button has labelLarge until an app gives it another one (SB:715)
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

    // InnerCornerCornerSize, the corners between the two buttons at rest (SB:225-239; line
    // 34 of each of the five token files; SH:76, 79, 81)
    Q_INVOKABLE static qreal innerCorner(int sizeVariant)
    {
        switch (sizeVariant) {
        case ButtonSizeVariant::Large:
            return 8.0;
        case ButtonSizeVariant::XLarge:
            return 12.0;
        default:
            return 4.0;
        }
    }

    // InnerPressedCornerCornerSize, the same corners of the button that is pressed
    // (SB:245-274; line 36 of each of the five token files; SH:78, 79, 81)
    Q_INVOKABLE static qreal pressedInnerCorner(int sizeVariant)
    {
        switch (sizeVariant) {
        case ButtonSizeVariant::XSmall:
            return 8.0;
        case ButtonSizeVariant::Large:
        case ButtonSizeVariant::XLarge:
            return 20.0;
        default:
            return 12.0;
        }
    }
};

} // namespace Material3
