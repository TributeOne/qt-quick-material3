// SPDX-License-Identifier: BSD-3-Clause
#include "theme/theme.h"

#include <QtGui/QColor>
#include <QtGui/QGuiApplication>
#include <QtGui/QRawFont>
#include <QtGui/QStyleHints>
#include <QtTest/QSignalSpy>
#include <QtTest/QTest>
#include <QtCore/QRegularExpression>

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
    void styleVariantChangesNothingElse();
    void motionSchemeChangesNothingElse();
    void textScale();
    void textScaleRefusesValues_data();
    void textScaleRefusesValues();
    void textScaleScalesTheTextTheme();
    void densityAndTapTargetSet();
    void textScaleHasAMaximum_data();
    void textScaleHasAMaximum();
    void nativeTracking();
    void nativeTrackingOnlyForTheSystemFont();
    void nativeLineHeight();
    void nativeLineHeightOnlyForTheSystemFont();
    void tooltips();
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
    QCOMPARE(theme->textScale(), 1.0);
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

// The style variant is no input of the colors, the text styles, the density, the platform or
// the motion scheme: default Material3, set, reset (theme_data.dart:201-215)
void tst_Theme::styleVariantChangesNothingElse()
{
    QObject object;
    Theme *theme = Theme::qmlAttachedProperties(&object);
    QCOMPARE(theme->styleVariant(), Theme::Material3);
    QSignalSpy variantSpy(theme, &Theme::styleVariantChanged);
    QSignalSpy motionSpy(theme, &Theme::motionSchemeChanged);
    QSignalSpy colorSchemeSpy(theme, &Theme::colorSchemeChanged);
    QSignalSpy textThemeSpy(theme, &Theme::textThemeChanged);
    QSignalSpy densitySpy(theme, &Theme::visualDensityChanged);
    QSignalSpy platformSpy(theme, &Theme::platformChanged);

    theme->setStyleVariant(Theme::Material3Expressive);
    theme->setStyleVariant(Theme::Material3Expressive);
    QCOMPARE(theme->styleVariant(), Theme::Material3Expressive);
    QCOMPARE(variantSpy.count(), 1);
    theme->resetStyleVariant();
    QCOMPARE(theme->styleVariant(), Theme::Material3);
    QCOMPARE(variantSpy.count(), 2);
    // set to the default: its own from then on, and no change
    theme->setStyleVariant(Theme::Material3);
    QCOMPARE(variantSpy.count(), 2);

    QCOMPARE(motionSpy.count(), 0);
    QCOMPARE(colorSchemeSpy.count(), 0);
    QCOMPARE(textThemeSpy.count(), 0);
    QCOMPARE(densitySpy.count(), 0);
    QCOMPARE(platformSpy.count(), 0);
}

// The motion scheme is no input of anything else either: default ExpressiveMotion, set, reset
void tst_Theme::motionSchemeChangesNothingElse()
{
    QObject object;
    Theme *theme = Theme::qmlAttachedProperties(&object);
    QCOMPARE(theme->motionScheme(), Theme::ExpressiveMotion);
    QSignalSpy motionSpy(theme, &Theme::motionSchemeChanged);
    QSignalSpy variantSpy(theme, &Theme::styleVariantChanged);
    QSignalSpy colorSchemeSpy(theme, &Theme::colorSchemeChanged);
    QSignalSpy textThemeSpy(theme, &Theme::textThemeChanged);
    QSignalSpy densitySpy(theme, &Theme::visualDensityChanged);
    QSignalSpy platformSpy(theme, &Theme::platformChanged);

    theme->setMotionScheme(Theme::StandardMotion);
    theme->setMotionScheme(Theme::StandardMotion);
    QCOMPARE(theme->motionScheme(), Theme::StandardMotion);
    QCOMPARE(motionSpy.count(), 1);
    theme->resetMotionScheme();
    QCOMPARE(theme->motionScheme(), Theme::ExpressiveMotion);
    QCOMPARE(motionSpy.count(), 2);

    QCOMPARE(variantSpy.count(), 0);
    QCOMPARE(colorSchemeSpy.count(), 0);
    QCOMPARE(textThemeSpy.count(), 0);
    QCOMPARE(densitySpy.count(), 0);
    QCOMPARE(platformSpy.count(), 0);
}

// The text scale: default 1, set once per change, reset without a parent to 1
void tst_Theme::textScale()
{
    QObject object;
    Theme *theme = Theme::qmlAttachedProperties(&object);
    QSignalSpy scaleSpy(theme, &Theme::textScaleChanged);
    QSignalSpy platformSpy(theme, &Theme::platformChanged);
    QSignalSpy colorSchemeSpy(theme, &Theme::colorSchemeChanged);

    theme->setTextScale(1.3);
    theme->setTextScale(1.3);
    QCOMPARE(theme->textScale(), 1.3);
    QCOMPARE(scaleSpy.count(), 1);
    theme->setTextScale(0.0);
    QCOMPARE(theme->textScale(), 0.0);
    QCOMPARE(scaleSpy.count(), 2);

    theme->resetTextScale();
    theme->resetTextScale();
    QCOMPARE(theme->textScale(), 1.0);
    QCOMPARE(scaleSpy.count(), 3);
    QCOMPARE(platformSpy.count(), 0);
    QCOMPARE(colorSchemeSpy.count(), 0);
}

void tst_Theme::textScaleRefusesValues_data()
{
    QTest::addColumn<qreal>("value");
    QTest::newRow("negative") << -0.5;
    QTest::newRow("nan") << qQNaN();
    QTest::newRow("infinite") << qInf();
}

// TextScaler.linear asserts a factor of at least 0 (flutter 3.47.9:
// painting/text_scaler.dart:79); the scale of a font is finite (:87)
void tst_Theme::textScaleRefusesValues()
{
    QFETCH(qreal, value);
    QObject object;
    Theme *theme = Theme::qmlAttachedProperties(&object);
    theme->setTextScale(1.5);
    QSignalSpy scaleSpy(theme, &Theme::textScaleChanged);
    QTest::ignoreMessage(QtWarningMsg, QRegularExpression(QStringLiteral("textScale")));
    theme->setTextScale(value);
    QCOMPARE(theme->textScale(), 1.5);
    QCOMPARE(scaleSpy.count(), 0);
}

// The text theme in effect carries the scale; the text theme changes once per change
void tst_Theme::textScaleScalesTheTextTheme()
{
    QObject object;
    Theme *theme = Theme::qmlAttachedProperties(&object);
    theme->setPlatform(Theme::Android);
    QSignalSpy textThemeSpy(theme, &Theme::textThemeChanged);
    QCOMPARE(theme->textTheme().bodyMedium().textScale(), 1.0);
    theme->setTextScale(2.0);
    QCOMPARE(textThemeSpy.count(), 1);
    QCOMPARE(theme->textTheme().bodyMedium().textScale(), 2.0);
    QCOMPARE(theme->textTheme().bodyMedium().fontSize(), 14.0);
    QCOMPARE(theme->textTheme().bodyMedium().font().pixelSize(), 28);
    theme->resetTextScale();
    QCOMPARE(textThemeSpy.count(), 2);
    QCOMPARE(theme->textTheme().bodyMedium().font().pixelSize(), 14);
}

// The density and the tap target size are what the platform gets until set
// (theme_data.dart:481-493), and the platform's again after a reset
void tst_Theme::densityAndTapTargetSet()
{
    QObject object;
    Theme *theme = Theme::qmlAttachedProperties(&object);
    theme->setPlatform(Theme::Android);
    QSignalSpy densitySpy(theme, &Theme::visualDensityChanged);
    QSignalSpy tapTargetSpy(theme, &Theme::tapTargetSizeChanged);

    theme->setVisualDensity(Material3::VisualDensity::compact());
    theme->setVisualDensity(Material3::VisualDensity::compact());
    QCOMPARE(theme->visualDensity(), Material3::VisualDensity::compact());
    QCOMPARE(densitySpy.count(), 1);
    theme->setTapTargetSize(Theme::ShrinkWrap);
    theme->setTapTargetSize(Theme::ShrinkWrap);
    QCOMPARE(theme->tapTargetSize(), Theme::ShrinkWrap);
    QCOMPARE(tapTargetSpy.count(), 1);

    // the platform no longer decides
    theme->setPlatform(Theme::IOS);
    QCOMPARE(theme->visualDensity(), Material3::VisualDensity::compact());
    QCOMPARE(theme->tapTargetSize(), Theme::ShrinkWrap);
    QCOMPARE(densitySpy.count(), 1);
    QCOMPARE(tapTargetSpy.count(), 1);

    theme->resetVisualDensity();
    theme->resetTapTargetSize();
    QCOMPARE(theme->visualDensity(), Material3::VisualDensity::standard());
    QCOMPARE(theme->tapTargetSize(), Theme::Padded);
    QCOMPARE(densitySpy.count(), 2);
    QCOMPARE(tapTargetSpy.count(), 2);

    // a value equal to the platform's is set all the same, and reports nothing
    theme->setTapTargetSize(Theme::Padded);
    QCOMPARE(tapTargetSpy.count(), 2);
    theme->setPlatform(Theme::MacOS);
    QCOMPARE(theme->tapTargetSize(), Theme::Padded);
    QCOMPARE(theme->visualDensity(), Material3::VisualDensity::compact());
    QCOMPARE(tapTargetSpy.count(), 2);
    QCOMPARE(densitySpy.count(), 3);
}

void tst_Theme::textScaleHasAMaximum_data()
{
    QTest::addColumn<qreal>("value");
    QTest::newRow("above the maximum") << Theme::maximumTextScale + 0.5;
    QTest::newRow("1e9") << 1e9;
    QTest::newRow("1e300") << 1e300;
}

// A scale above maximumTextScale is refused with a warning, as a negative one is; the maximum
// itself is taken
void tst_Theme::textScaleHasAMaximum()
{
    QFETCH(qreal, value);
    QCOMPARE(Theme::maximumTextScale, 100.0);
    QObject object;
    Theme *theme = Theme::qmlAttachedProperties(&object);
    theme->setTextScale(1.5);
    QSignalSpy scaleSpy(theme, &Theme::textScaleChanged);
    QTest::ignoreMessage(QtWarningMsg, QRegularExpression(QStringLiteral("textScale")));
    theme->setTextScale(value);
    QCOMPARE(theme->textScale(), 1.5);
    QCOMPARE(scaleSpy.count(), 0);

    theme->setTextScale(Theme::maximumTextScale);
    QCOMPARE(theme->textScale(), 100.0);
    QCOMPARE(theme->textTheme().displayLarge().font().pixelSize(), 5700);
}

// Native tracking: default false, reported once per change, reset without a parent to false
void tst_Theme::nativeTracking()
{
    QObject object;
    Theme *theme = Theme::qmlAttachedProperties(&object);
    QCOMPARE(theme->nativeTracking(), false);
    QSignalSpy trackingSpy(theme, &Theme::nativeTrackingChanged);
    QSignalSpy scaleSpy(theme, &Theme::textScaleChanged);
    QSignalSpy platformSpy(theme, &Theme::platformChanged);

    theme->setNativeTracking(true);
    theme->setNativeTracking(true);
    QCOMPARE(theme->nativeTracking(), true);
    QCOMPARE(trackingSpy.count(), 1);
    theme->setNativeTracking(false);
    QCOMPARE(theme->nativeTracking(), false);
    QCOMPARE(trackingSpy.count(), 2);
    theme->setNativeTracking(true);
    theme->resetNativeTracking();
    theme->resetNativeTracking();
    QCOMPARE(theme->nativeTracking(), false);
    QCOMPARE(trackingSpy.count(), 4);
    QCOMPARE(scaleSpy.count(), 0);
    QCOMPARE(platformSpy.count(), 0);
}

// The text theme changes only where the first family is Apple's system font: another family
// keeps the source's spacing, and its styles stay equal
void tst_Theme::nativeTrackingOnlyForTheSystemFont()
{
    QObject object;
    Theme *theme = Theme::qmlAttachedProperties(&object);
    theme->setPlatform(Theme::MacOS);
    theme->setFontFamily(QStringLiteral("Roboto"));
    QSignalSpy textThemeSpy(theme, &Theme::textThemeChanged);
    const Material3::TextTheme roboto = theme->textTheme();
    theme->setNativeTracking(true);
    QCOMPARE(textThemeSpy.count(), 0);
    QCOMPARE(theme->textTheme(), roboto);
    QVERIFY(!theme->textTheme().bodyLarge().nativeTracking());
    QCOMPARE(theme->textTheme().bodyLarge().font().letterSpacing(), 0.5);

    // the system font by its name: with the platform plugin offscreen the system font is
    // another one
    const QString systemFont = QStringLiteral(".AppleSystemUIFont");
    const QRawFont raw = QRawFont::fromFont(QFont(systemFont));
    if (raw.familyName() != systemFont || raw.fontTable("trak").isEmpty())
        QSKIP("not an Apple system, or its font has no spacing of its own");
    theme->setFontFamily(systemFont);
    const Material3::TextTheme native = theme->textTheme();
    QVERIFY(native.bodyLarge().nativeTracking());
    QCOMPARE(native.bodyLarge().letterSpacing(), 0.5);
    textThemeSpy.clear();
    theme->setNativeTracking(false);
    QCOMPARE(textThemeSpy.count(), 1);
    QVERIFY(theme->textTheme() != native);
    QVERIFY(!theme->textTheme().bodyLarge().nativeTracking());
    QVERIFY(theme->textTheme().bodyLarge().font().letterSpacing()
            != native.bodyLarge().font().letterSpacing());
}

// Native line height: default false, reported once per change, reset without a parent to false,
// and apart from native tracking
void tst_Theme::nativeLineHeight()
{
    QObject object;
    Theme *theme = Theme::qmlAttachedProperties(&object);
    QCOMPARE(theme->nativeLineHeight(), false);
    QSignalSpy linesSpy(theme, &Theme::nativeLineHeightChanged);
    QSignalSpy trackingSpy(theme, &Theme::nativeTrackingChanged);
    QSignalSpy scaleSpy(theme, &Theme::textScaleChanged);

    theme->setNativeLineHeight(true);
    theme->setNativeLineHeight(true);
    QCOMPARE(theme->nativeLineHeight(), true);
    QCOMPARE(theme->nativeTracking(), false);
    QCOMPARE(linesSpy.count(), 1);
    theme->setNativeLineHeight(false);
    QCOMPARE(theme->nativeLineHeight(), false);
    QCOMPARE(linesSpy.count(), 2);
    theme->setNativeLineHeight(true);
    theme->resetNativeLineHeight();
    theme->resetNativeLineHeight();
    QCOMPARE(theme->nativeLineHeight(), false);
    QCOMPARE(linesSpy.count(), 4);
    QCOMPARE(trackingSpy.count(), 0);
    QCOMPARE(scaleSpy.count(), 0);

    theme->setNativeTracking(true);
    QCOMPARE(theme->nativeLineHeight(), false);
    QCOMPARE(linesSpy.count(), 4);
}

// The text theme changes only where the first family is Apple's system font: another family
// keeps the source's lines, and its styles stay equal
void tst_Theme::nativeLineHeightOnlyForTheSystemFont()
{
    QObject object;
    Theme *theme = Theme::qmlAttachedProperties(&object);
    theme->setPlatform(Theme::MacOS);
    theme->setFontFamily(QStringLiteral("Roboto"));
    QSignalSpy textThemeSpy(theme, &Theme::textThemeChanged);
    const Material3::TextTheme roboto = theme->textTheme();
    theme->setNativeLineHeight(true);
    QCOMPARE(textThemeSpy.count(), 0);
    QCOMPARE(theme->textTheme(), roboto);
    QVERIFY(!theme->textTheme().bodyLarge().nativeLineHeight());
    QCOMPARE(theme->textTheme().bodyLarge().pixelLineHeight(), 24.0);

    const QString systemFont = QStringLiteral(".AppleSystemUIFont");
    if (QRawFont::fromFont(QFont(systemFont)).familyName() != systemFont)
        QSKIP("not an Apple system: no system font to take the lines of");
    theme->setFontFamily(systemFont);
    const Material3::TextTheme native = theme->textTheme();
    QVERIFY(native.bodyLarge().nativeLineHeight());
    QCOMPARE(native.bodyLarge().lineHeight(), 1.5);
    QVERIFY(native.bodyLarge().pixelLineHeight() != 24.0);
    textThemeSpy.clear();
    theme->setNativeLineHeight(false);
    QCOMPARE(textThemeSpy.count(), 1);
    QVERIFY(theme->textTheme() != native);
    QCOMPARE(theme->textTheme().bodyLarge().pixelLineHeight(), 24.0);

    // the platform's own family, without a fontFamily, where that is the system font (not with
    // the platform plugin offscreen)
    theme->resetFontFamily();
    theme->setNativeLineHeight(true);
    const bool system = theme->textTheme().bodyLarge().font().families().value(0) == systemFont;
    QCOMPARE(theme->textTheme().bodyLarge().nativeLineHeight(), system);
}

// The tooltips: default true, reported once per change, reset without a parent to true; they
// derive nothing
void tst_Theme::tooltips()
{
    QObject object;
    Theme *theme = Theme::qmlAttachedProperties(&object);
    QCOMPARE(theme->tooltips(), true);
    QSignalSpy tooltipsSpy(theme, &Theme::tooltipsChanged);
    QSignalSpy textThemeSpy(theme, &Theme::textThemeChanged);
    QSignalSpy colorSchemeSpy(theme, &Theme::colorSchemeChanged);
    QSignalSpy platformSpy(theme, &Theme::platformChanged);

    theme->setTooltips(false);
    theme->setTooltips(false);
    QCOMPARE(theme->tooltips(), false);
    QCOMPARE(tooltipsSpy.count(), 1);
    theme->setTooltips(true);
    QCOMPARE(theme->tooltips(), true);
    QCOMPARE(tooltipsSpy.count(), 2);
    theme->setTooltips(false);
    theme->resetTooltips();
    theme->resetTooltips();
    QCOMPARE(theme->tooltips(), true);
    QCOMPARE(tooltipsSpy.count(), 4);
    QCOMPARE(textThemeSpy.count(), 0);
    QCOMPARE(colorSchemeSpy.count(), 0);
    QCOMPARE(platformSpy.count(), 0);
}

QTEST_MAIN(tst_Theme)
#include "tst_theme.moc"
