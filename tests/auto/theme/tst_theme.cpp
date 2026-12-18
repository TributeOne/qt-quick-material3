// SPDX-License-Identifier: BSD-3-Clause
#include "theme/theme.h"

#include <QtGui/QColor>
#include <QtGui/QGuiApplication>
#include <QtGui/QStyleHints>
#include <QtTest/QSignalSpy>
#include <QtTest/QTest>

using Material3::Theme;

// Theme as a C++ object, without an item tree: its defaults, and that a change is reported
// once and only when a value changes. Inheritance is tested in tst_theme.qml.
class tst_Theme : public QObject
{
    Q_OBJECT

private slots:
    void defaults();
    void changeSignals();
    void resetWithoutParent();
    void darkOfExplicitBrightness();
    void systemChangesItsScheme();
    void selectionControlsChangeNothingElse();
    void selectionLookChangesNothingElse();
};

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

void tst_Theme::defaults()
{
    QObject object;
    const Theme *theme = Theme::qmlAttachedProperties(&object);
    QVERIFY(theme);
    QCOMPARE(theme->parent(), &object);
    QCOMPARE(theme->brightness(), Theme::System);
    QCOMPARE(theme->platform(), hostPlatform());
    QCOMPARE(theme->fontFamily(), QString());
    QVERIFY(!theme->colorSchemeSeed().isValid());
}

void tst_Theme::changeSignals()
{
    QObject object;
    Theme *theme = Theme::qmlAttachedProperties(&object);
    QSignalSpy brightnessSpy(theme, &Theme::brightnessChanged);
    QSignalSpy platformSpy(theme, &Theme::platformChanged);
    QSignalSpy fontFamilySpy(theme, &Theme::fontFamilyChanged);
    QSignalSpy seedSpy(theme, &Theme::colorSchemeSeedChanged);

    theme->setBrightness(Theme::Dark);
    theme->setBrightness(Theme::Dark);
    QCOMPARE(brightnessSpy.count(), 1);

    theme->setPlatform(Theme::Fuchsia);
    theme->setPlatform(Theme::Fuchsia);
    QCOMPARE(platformSpy.count(), 1);

    theme->setFontFamily(QStringLiteral("Family A"));
    theme->setFontFamily(QStringLiteral("Family A"));
    QCOMPARE(fontFamilySpy.count(), 1);

    theme->setColorSchemeSeed(QColor(0x33, 0x66, 0x99));
    theme->setColorSchemeSeed(QColor(0x33, 0x66, 0x99));
    QCOMPARE(seedSpy.count(), 1);

    // one property changing does not report the others
    QCOMPARE(brightnessSpy.count(), 1);
    QCOMPARE(platformSpy.count(), 1);
    QCOMPARE(fontFamilySpy.count(), 1);
}

void tst_Theme::resetWithoutParent()
{
    QObject object;
    Theme *theme = Theme::qmlAttachedProperties(&object);
    theme->setBrightness(Theme::Dark);
    theme->setPlatform(Theme::Fuchsia);
    theme->setFontFamily(QStringLiteral("Family A"));
    theme->setColorSchemeSeed(QColor(0x33, 0x66, 0x99));

    QSignalSpy brightnessSpy(theme, &Theme::brightnessChanged);
    theme->resetBrightness();
    theme->resetBrightness();
    theme->resetPlatform();
    theme->resetFontFamily();
    theme->resetColorSchemeSeed();

    QCOMPARE(brightnessSpy.count(), 1);
    QCOMPARE(theme->brightness(), Theme::System);
    QCOMPARE(theme->platform(), hostPlatform());
    QCOMPARE(theme->fontFamily(), QString());
    QVERIFY(!theme->colorSchemeSeed().isValid());
}

void tst_Theme::darkOfExplicitBrightness()
{
    QObject object;
    Theme *theme = Theme::qmlAttachedProperties(&object);
    theme->setBrightness(Theme::Light);
    QVERIFY(!theme->isDark());

    QSignalSpy darkSpy(theme, &Theme::darkChanged);
    theme->setBrightness(Theme::Dark);
    QVERIFY(theme->isDark());
    QCOMPARE(theme->disabledColor(), QColor(255, 255, 255, 0x62)); // colors.dart:465
    QCOMPARE(darkSpy.count(), 1);
    theme->setBrightness(Theme::Light);
    QVERIFY(!theme->isDark());
    QCOMPARE(darkSpy.count(), 2);
}

// Only a brightness that follows the system goes with it, also one that does so later
void tst_Theme::systemChangesItsScheme()
{
    QStyleHints *hints = QGuiApplication::styleHints();
    const auto unset = qScopeGuard([hints] { hints->unsetColorScheme(); });
    hints->setColorScheme(Qt::ColorScheme::Light);
    if (hints->colorScheme() != Qt::ColorScheme::Light)
        QSKIP("The platform has no color scheme that an app can set.");

    QObject followingObject;
    const Theme *following = Theme::qmlAttachedProperties(&followingObject);
    QObject fixedObject;
    Theme *fixed = Theme::qmlAttachedProperties(&fixedObject);
    fixed->setBrightness(Theme::Light);
    QSignalSpy fixedSpy(fixed, &Theme::colorSchemeChanged);
    QVERIFY(!following->isDark());

    hints->setColorScheme(Qt::ColorScheme::Dark);
    QTRY_VERIFY(following->isDark());
    QVERIFY(!fixed->isDark());
    QCOMPARE(fixedSpy.count(), 0);

    // the change it did not follow is there when it begins to
    fixed->resetBrightness();
    QVERIFY(fixed->isDark());
}

// The selection controls are no input of the colors or the text styles
void tst_Theme::selectionControlsChangeNothingElse()
{
    QObject object;
    Theme *theme = Theme::qmlAttachedProperties(&object);
    QSignalSpy selectionSpy(theme, &Theme::selectionControlsChanged);
    QSignalSpy colorSchemeSpy(theme, &Theme::colorSchemeChanged);
    QSignalSpy textThemeSpy(theme, &Theme::textThemeChanged);
    QSignalSpy platformSpy(theme, &Theme::platformChanged);

    theme->setSelectionControls(Theme::StyleControls);
    theme->setSelectionControls(Theme::StyleControls);
    QCOMPARE(theme->selectionControls(), Theme::StyleControls);
    QCOMPARE(selectionSpy.count(), 1);
    theme->resetSelectionControls();
    QCOMPARE(theme->selectionControls(), Theme::PlatformControls);
    QCOMPARE(selectionSpy.count(), 2);

    QCOMPARE(colorSchemeSpy.count(), 0);
    QCOMPARE(textThemeSpy.count(), 0);
    QCOMPARE(platformSpy.count(), 0);
}

// The look of the selection's parts is no input of the colors, the text styles, the platform
// or the selection controls: default PlatformLook, set, reset
void tst_Theme::selectionLookChangesNothingElse()
{
    QObject object;
    Theme *theme = Theme::qmlAttachedProperties(&object);
    QCOMPARE(theme->selectionLook(), Theme::PlatformLook);
    QSignalSpy lookSpy(theme, &Theme::selectionLookChanged);
    QSignalSpy controlsSpy(theme, &Theme::selectionControlsChanged);
    QSignalSpy colorSchemeSpy(theme, &Theme::colorSchemeChanged);
    QSignalSpy textThemeSpy(theme, &Theme::textThemeChanged);
    QSignalSpy platformSpy(theme, &Theme::platformChanged);

    theme->setSelectionLook(Theme::MaterialLook);
    theme->setSelectionLook(Theme::MaterialLook);
    QCOMPARE(theme->selectionLook(), Theme::MaterialLook);
    QCOMPARE(lookSpy.count(), 1);
    theme->resetSelectionLook();
    QCOMPARE(theme->selectionLook(), Theme::PlatformLook);
    QCOMPARE(lookSpy.count(), 2);

    QCOMPARE(controlsSpy.count(), 0);
    QCOMPARE(colorSchemeSpy.count(), 0);
    QCOMPARE(textThemeSpy.count(), 0);
    QCOMPARE(platformSpy.count(), 0);
}

QTEST_MAIN(tst_Theme)

#include "tst_theme.moc"
