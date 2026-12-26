// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the styles below are those of the same names of its
// TextTheme (text_theme.dart), the emphasized ones as its Typography.material2025 fills them
// (typography.dart:304-332).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#pragma once

#include "textstyle.h"

#include <QtQml/qqmlregistration.h>
#include <QtCore/QObject>
#include <QtCore/QSharedDataPointer>

namespace Material3 {

class TextThemeData;

// The text styles of a theme, one per role: the source's TextTheme. A value; copies share
// their data, so handing a text theme to every item costs a pointer and not fifteen fonts.
// In QML it is what Theme.textTheme gives: Theme.textTheme.bodyMedium.font. A theme with
// styles is made by Typography::textTheme() (typography.h).
//
// Beside the fifteen styles stand their emphasized variants, the type styles of Material 3
// Expressive for "bold, selected, or otherwise emphasized text" (text_theme.dart:88-92):
// Theme.textTheme.titleMediumEmphasized. Each is its baseline style in a heavier weight and
// in nothing else (typography.h). No component of the source uses one by default
// (text_theme.dart:89-90), so none does here, in either level of Theme.styleVariant: they
// are for an app's own texts. They are made when the first of them is read, so a theme
// whose emphasized styles nobody reads builds fifteen fonts as before.
class TextTheme
{
    Q_GADGET
    Q_PROPERTY(Material3::TextStyle displayLarge READ displayLarge FINAL)
    Q_PROPERTY(Material3::TextStyle displayMedium READ displayMedium FINAL)
    Q_PROPERTY(Material3::TextStyle displaySmall READ displaySmall FINAL)
    Q_PROPERTY(Material3::TextStyle headlineLarge READ headlineLarge FINAL)
    Q_PROPERTY(Material3::TextStyle headlineMedium READ headlineMedium FINAL)
    Q_PROPERTY(Material3::TextStyle headlineSmall READ headlineSmall FINAL)
    Q_PROPERTY(Material3::TextStyle titleLarge READ titleLarge FINAL)
    Q_PROPERTY(Material3::TextStyle titleMedium READ titleMedium FINAL)
    Q_PROPERTY(Material3::TextStyle titleSmall READ titleSmall FINAL)
    Q_PROPERTY(Material3::TextStyle bodyLarge READ bodyLarge FINAL)
    Q_PROPERTY(Material3::TextStyle bodyMedium READ bodyMedium FINAL)
    Q_PROPERTY(Material3::TextStyle bodySmall READ bodySmall FINAL)
    Q_PROPERTY(Material3::TextStyle labelLarge READ labelLarge FINAL)
    Q_PROPERTY(Material3::TextStyle labelMedium READ labelMedium FINAL)
    Q_PROPERTY(Material3::TextStyle labelSmall READ labelSmall FINAL)
    Q_PROPERTY(Material3::TextStyle displayLargeEmphasized READ displayLargeEmphasized FINAL)
    Q_PROPERTY(Material3::TextStyle displayMediumEmphasized READ displayMediumEmphasized FINAL)
    Q_PROPERTY(Material3::TextStyle displaySmallEmphasized READ displaySmallEmphasized FINAL)
    Q_PROPERTY(Material3::TextStyle headlineLargeEmphasized READ headlineLargeEmphasized FINAL)
    Q_PROPERTY(Material3::TextStyle headlineMediumEmphasized READ headlineMediumEmphasized FINAL)
    Q_PROPERTY(Material3::TextStyle headlineSmallEmphasized READ headlineSmallEmphasized FINAL)
    Q_PROPERTY(Material3::TextStyle titleLargeEmphasized READ titleLargeEmphasized FINAL)
    Q_PROPERTY(Material3::TextStyle titleMediumEmphasized READ titleMediumEmphasized FINAL)
    Q_PROPERTY(Material3::TextStyle titleSmallEmphasized READ titleSmallEmphasized FINAL)
    Q_PROPERTY(Material3::TextStyle bodyLargeEmphasized READ bodyLargeEmphasized FINAL)
    Q_PROPERTY(Material3::TextStyle bodyMediumEmphasized READ bodyMediumEmphasized FINAL)
    Q_PROPERTY(Material3::TextStyle bodySmallEmphasized READ bodySmallEmphasized FINAL)
    Q_PROPERTY(Material3::TextStyle labelLargeEmphasized READ labelLargeEmphasized FINAL)
    Q_PROPERTY(Material3::TextStyle labelMediumEmphasized READ labelMediumEmphasized FINAL)
    Q_PROPERTY(Material3::TextStyle labelSmallEmphasized READ labelSmallEmphasized FINAL)
    QML_VALUE_TYPE(textTheme)

public:
    // The empty theme: fifteen empty styles, and as many empty emphasized ones
    TextTheme();
    TextTheme(const TextTheme &other);
    TextTheme &operator=(const TextTheme &other);
    ~TextTheme();

    // The styles. The lines are those of the fields in text_theme.dart.
    TextStyle displayLarge() const { return style(DisplayLarge); } // :191
    TextStyle displayMedium() const { return style(DisplayMedium); } // :197
    TextStyle displaySmall() const { return style(DisplaySmall); } // :203
    TextStyle headlineLarge() const { return style(HeadlineLarge); } // :209
    TextStyle headlineMedium() const { return style(HeadlineMedium); } // :215
    TextStyle headlineSmall() const { return style(HeadlineSmall); } // :221
    TextStyle titleLarge() const { return style(TitleLarge); } // :227
    TextStyle titleMedium() const { return style(TitleMedium); } // :233
    TextStyle titleSmall() const { return style(TitleSmall); } // :239
    TextStyle bodyLarge() const { return style(BodyLarge); } // :244
    TextStyle bodyMedium() const { return style(BodyMedium); } // :251
    TextStyle bodySmall() const { return style(BodySmall); } // :256
    TextStyle labelLarge() const { return style(LabelLarge); } // :265
    TextStyle labelMedium() const { return style(LabelMedium); } // :272
    TextStyle labelSmall() const { return style(LabelSmall); } // :279

    // The emphasized variants, in the same order (text_theme.dart:289-429)
    TextStyle displayLargeEmphasized() const { return emphasized(DisplayLarge); } // :289
    TextStyle displayMediumEmphasized() const { return emphasized(DisplayMedium); } // :299
    TextStyle displaySmallEmphasized() const { return emphasized(DisplaySmall); } // :309
    TextStyle headlineLargeEmphasized() const { return emphasized(HeadlineLarge); } // :319
    TextStyle headlineMediumEmphasized() const { return emphasized(HeadlineMedium); } // :329
    TextStyle headlineSmallEmphasized() const { return emphasized(HeadlineSmall); } // :339
    TextStyle titleLargeEmphasized() const { return emphasized(TitleLarge); } // :349
    TextStyle titleMediumEmphasized() const { return emphasized(TitleMedium); } // :359
    TextStyle titleSmallEmphasized() const { return emphasized(TitleSmall); } // :369
    TextStyle bodyLargeEmphasized() const { return emphasized(BodyLarge); } // :379
    TextStyle bodyMediumEmphasized() const { return emphasized(BodyMedium); } // :389
    TextStyle bodySmallEmphasized() const { return emphasized(BodySmall); } // :399
    TextStyle labelLargeEmphasized() const { return emphasized(LabelLarge); } // :409
    TextStyle labelMediumEmphasized() const { return emphasized(LabelMedium); } // :419
    TextStyle labelSmallEmphasized() const { return emphasized(LabelSmall); } // :429

    friend bool operator==(const TextTheme &a, const TextTheme &b) { return a.equals(b); }
    friend bool operator!=(const TextTheme &a, const TextTheme &b) { return !a.equals(b); }

private:
    friend class TextThemeData;
    friend class Typography;

    // in the order of the fields in text_theme.dart
    enum Style {
        DisplayLarge,
        DisplayMedium,
        DisplaySmall,
        HeadlineLarge,
        HeadlineMedium,
        HeadlineSmall,
        TitleLarge,
        TitleMedium,
        TitleSmall,
        BodyLarge,
        BodyMedium,
        BodySmall,
        LabelLarge,
        LabelMedium,
        LabelSmall,
        StyleCount,
    };

    explicit TextTheme(TextThemeData *data);
    TextStyle style(Style style) const;
    // the emphasized variant of a style, made with the first one that is read
    TextStyle emphasized(Style style) const;
    bool equals(const TextTheme &other) const;

    QSharedDataPointer<TextThemeData> d;
};

} // namespace Material3
