// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.13.0,
// https://github.com/flutter/packages), see theme.h.
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#include "theme.h"

#include "typography/typography.h"

#include <QtGui/QGuiApplication>
#include <QtGui/QStyleHints>
#include <QtCore/QList>
#include <QtCore/QMutex>

#include <utility>

namespace Material3 {

// What the source's defaultTargetPlatform answers (theme_data.dart:478), decided when the
// library is compiled. A system the source does not know counts as Linux.
static Theme::Platform hostPlatform()
{
#if defined(Q_OS_ANDROID)
    return Theme::Android;
#elif defined(Q_OS_MACOS)
    return Theme::MacOS;
#elif defined(Q_OS_DARWIN)
    return Theme::IOS;
#elif defined(Q_OS_WIN)
    return Theme::Windows;
#else
    return Theme::Linux;
#endif
}

static bool systemIsDark()
{
    return QGuiApplication::styleHints()->colorScheme() == Qt::ColorScheme::Dark;
}

// ColorScheme has the two brightnesses a scheme can have, with the values of Theme's, so
// that Theme.colorScheme.brightness compares with Theme.Light and Theme.Dark.
static_assert(int(ColorScheme::Light) == int(Theme::Light));
static_assert(int(ColorScheme::Dark) == int(Theme::Dark));

// The scheme of a seed color as ThemeData(colorSchemeSeed:) computes it
// (theme_data.dart:532-536): ColorScheme.fromSeed with its default variant, tonal spot, and
// ThemeData's default contrast level, 0 (theme_data.dart:500).
//
// Every item with a Theme object resolves its own scheme, and all items below the one that
// sets the seed ask for the same: the last few results are kept, so that a change of the
// theme computes a scheme once and not once per item.
static ColorScheme seedColorScheme(const QColor &seed, bool dark)
{
    struct Entry
    {
        QRgb seed;
        bool dark;
        ColorScheme scheme;
    };
    static QBasicMutex mutex;
    static QList<Entry> entries; // the most recently used first
    const int maxEntries = 8;

    // what goes into the computation: 8 bits per channel, no alpha
    const QRgb rgb = seed.rgb();
    const QMutexLocker locker(&mutex);
    for (int i = 0; i < entries.size(); ++i) {
        if (entries.at(i).seed == rgb && entries.at(i).dark == dark) {
            if (i > 0)
                entries.move(i, 0);
            return entries.first().scheme;
        }
    }
    const ColorScheme scheme = ColorScheme::fromSeed(QColor::fromRgb(rgb),
                                                     dark ? ColorScheme::Dark
                                                          : ColorScheme::Light);
    if (entries.size() == maxEntries)
        entries.removeLast();
    entries.prepend({ rgb, dark, scheme });
    return scheme;
}

Theme::Inputs::Inputs()
    : platform(hostPlatform())
{
}

bool Theme::Inputs::operator==(const Inputs &other) const
{
    return brightness == other.brightness && platform == other.platform
            && fontFamily == other.fontFamily && colorSchemeSeed == other.colorSchemeSeed;
}

Theme::Theme(QObject *parent)
    : QQuickAttachedPropertyPropagator(parent)
{
    connect(QGuiApplication::styleHints(), &QStyleHints::colorSchemeChanged, this,
            &Theme::resolve);
    resolve();
    // finds the attached parent, which calls attachedParentChange()
    initialize();
}

Theme *Theme::qmlAttachedProperties(QObject *object)
{
    return new Theme(object);
}

void Theme::setBrightness(Brightness brightness)
{
    Inputs inputs = m_inputs;
    inputs.brightness = brightness;
    setExplicit(BrightnessInput, inputs);
}

void Theme::resetBrightness()
{
    resetInput(BrightnessInput);
}

void Theme::setPlatform(Platform platform)
{
    Inputs inputs = m_inputs;
    inputs.platform = platform;
    setExplicit(PlatformInput, inputs);
}

void Theme::resetPlatform()
{
    resetInput(PlatformInput);
}

void Theme::setFontFamily(const QString &fontFamily)
{
    Inputs inputs = m_inputs;
    inputs.fontFamily = fontFamily;
    setExplicit(FontFamilyInput, inputs);
}

void Theme::resetFontFamily()
{
    resetInput(FontFamilyInput);
}

void Theme::setColorSchemeSeed(const QColor &colorSchemeSeed)
{
    Inputs inputs = m_inputs;
    inputs.colorSchemeSeed = colorSchemeSeed;
    setExplicit(ColorSchemeSeedInput, inputs);
}

void Theme::resetColorSchemeSeed()
{
    resetInput(ColorSchemeSeedInput);
}

VisualDensity Theme::defaultDensityForPlatform(Platform platform)
{
    // theme_data.dart:3375-3378
    switch (platform) {
    case Android:
    case IOS:
    case Fuchsia:
        return VisualDensity::standard();
    case Linux:
    case MacOS:
    case Windows:
        return VisualDensity::compact();
    }
    return VisualDensity::standard();
}

Theme::TapTargetSize Theme::defaultTapTargetSize(Platform platform)
{
    // theme_data.dart:479-488
    switch (platform) {
    case Android:
    case Fuchsia:
    case IOS:
        return Padded;
    case Linux:
    case MacOS:
    case Windows:
        return ShrinkWrap;
    }
    return Padded;
}

void Theme::attachedParentChange(QQuickAttachedPropertyPropagator *newParent,
                                 QQuickAttachedPropertyPropagator *oldParent)
{
    Q_UNUSED(oldParent);
    // Without a new parent the values stay as they are, as in Qt's own styles.
    if (const Theme *parent = qobject_cast<Theme *>(newParent))
        setInputs(inheritedInputs(parent));
}

// The values of this object when it follows parent in everything not set on it. Without a
// parent the rest are the defaults.
Theme::Inputs Theme::inheritedInputs(const Theme *parent) const
{
    Inputs inputs = parent ? parent->m_inputs : Inputs();
    if (m_explicit & BrightnessInput)
        inputs.brightness = m_inputs.brightness;
    if (m_explicit & PlatformInput)
        inputs.platform = m_inputs.platform;
    if (m_explicit & FontFamilyInput)
        inputs.fontFamily = m_inputs.fontFamily;
    if (m_explicit & ColorSchemeSeedInput)
        inputs.colorSchemeSeed = m_inputs.colorSchemeSeed;
    return inputs;
}

void Theme::setExplicit(Input input, const Inputs &inputs)
{
    // Also when the value is the one already inherited: from now on it is this object's
    // own and no longer follows the parent.
    m_explicit |= input;
    setInputs(inputs);
}

void Theme::resetInput(Input input)
{
    if (!(m_explicit & input))
        return;
    m_explicit &= ~input;
    setInputs(inheritedInputs(qobject_cast<Theme *>(attachedParent())));
}

// The one path every change of an input takes: a setter, a reset, a new attached parent
// and a change inherited from the parent.
void Theme::setInputs(const Inputs &inputs)
{
    if (inputs == m_inputs)
        return;
    const Inputs old = std::exchange(m_inputs, inputs);

    // first everything derived, so that a binding that runs on any of the signals below
    // reads values that fit together
    resolve();

    if (old.brightness != m_inputs.brightness)
        emit brightnessChanged();
    if (old.platform != m_inputs.platform)
        emit platformChanged();
    if (old.fontFamily != m_inputs.fontFamily)
        emit fontFamilyChanged();
    if (old.colorSchemeSeed != m_inputs.colorSchemeSeed)
        emit colorSchemeSeedChanged();

    const auto children = attachedChildren();
    for (QQuickAttachedPropertyPropagator *child : children) {
        if (Theme *theme = qobject_cast<Theme *>(child))
            theme->setInputs(theme->inheritedInputs(this));
    }
}

// Computes what is derived from the inputs and reports what changed. Also runs when the
// system's color scheme changes, which every Theme object hears by itself.
void Theme::resolve()
{
    const bool dark = m_inputs.brightness == System ? systemIsDark()
                                                    : m_inputs.brightness == Dark;
    // theme_data.dart:530-538
    const ColorScheme colorScheme = m_inputs.colorSchemeSeed.isValid()
            ? seedColorScheme(m_inputs.colorSchemeSeed, dark)
            : dark ? ColorScheme::dark() : ColorScheme::light();

    // theme_data.dart:599-606
    const TextTheme textTheme = Typography::textTheme(m_inputs.platform, colorScheme,
                                                      m_inputs.fontFamily);
    // theme_data.dart:491
    const VisualDensity visualDensity = defaultDensityForPlatform(m_inputs.platform);
    // theme_data.dart:479-488
    const TapTargetSize tapTargetSize = defaultTapTargetSize(m_inputs.platform);

    // first all values, so that a binding that runs on one signal reads values that fit
    // together: a scheme of the brightness, text in the scheme's color
    const bool darkChanges = dark != m_dark;
    const bool colorSchemeChanges = colorScheme != m_colorScheme;
    const bool textThemeChanges = textTheme != m_textTheme;
    const bool visualDensityChanges = visualDensity != m_visualDensity;
    const bool tapTargetSizeChanges = tapTargetSize != m_tapTargetSize;
    m_dark = dark;
    m_colorScheme = colorScheme;
    m_textTheme = textTheme;
    m_visualDensity = visualDensity;
    m_tapTargetSize = tapTargetSize;
    if (darkChanges)
        emit darkChanged();
    if (colorSchemeChanges)
        emit colorSchemeChanged();
    if (textThemeChanges)
        emit textThemeChanged();
    if (visualDensityChanges)
        emit visualDensityChanged();
    if (tapTargetSizeChanges)
        emit tapTargetSizeChanged();
}

} // namespace Material3
