// SPDX-License-Identifier: BSD-3-Clause
#include "theme/theme.h"

#include <QtGui/QColor>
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

QTEST_MAIN(tst_Theme)

#include "tst_theme.moc"
