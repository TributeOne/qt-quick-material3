// SPDX-License-Identifier: BSD-3-Clause
#ifndef MATERIAL3_TEST_TOUCHTHEME_H
#define MATERIAL3_TEST_TOUCHTHEME_H

#include <QtGui/private/qguiapplication_p.h>
#include <qpa/qplatformtheme.h>

#include <utility>

// The platform's theme, with a field that takes the focus with the release of a finger, as on iOS
// (6.11.3: QStyleHints::setFocusOnTouchRelease()), for as long as it is there
struct TouchTheme : QPlatformTheme
{
    TouchTheme() : platform(std::exchange(QGuiApplicationPrivate::platform_theme, this)) { }
    ~TouchTheme() override { QGuiApplicationPrivate::platform_theme = platform; }
    const QPalette *palette(Palette type) const override
    {
        return platform ? platform->palette(type) : QPlatformTheme::palette(type);
    }
    const QFont *font(Font type) const override
    {
        return platform ? platform->font(type) : QPlatformTheme::font(type);
    }
    QVariant themeHint(ThemeHint hint) const override
    {
        if (hint == SetFocusOnTouchRelease)
            return true;
        return platform ? platform->themeHint(hint) : QPlatformTheme::themeHint(hint);
    }
    QPlatformTheme *platform;
};

#endif // MATERIAL3_TEST_TOUCHTHEME_H
