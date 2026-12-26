// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the styles below are those of the same names of its
// TextTheme (text_theme.dart).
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
    QML_VALUE_TYPE(textTheme)

public:
    // The empty theme: fifteen empty styles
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
    bool equals(const TextTheme &other) const;

    QSharedDataPointer<TextThemeData> d;
};

} // namespace Material3
