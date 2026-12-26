// SPDX-License-Identifier: BSD-3-Clause
#include "density/visualdensity.h"
#include "theme/theme.h"

#include <QtTest/QSignalSpy>
#include <QtTest/QTest>
#include <QtCore/QMetaProperty>
#include <QtCore/QPointF>
#include <QtCore/QRegularExpression>

using Material3::Theme;
using Material3::VisualDensity;

// The visual density and the tap target size: the source's constants, its arithmetic, and
// what each platform gets. That items inherit both is tested in tst_themedensity.qml.
class tst_VisualDensity : public QObject
{
    Q_OBJECT

private slots:
    void constants();
    void baseSizeAdjustment();
    void adjustedHeight_data();
    void adjustedHeight();
    void adjustedWidth();
    void neverNegative();
    void densityOfPlatform_data();
    void densityOfPlatform();
    void tapTargetSizeOfPlatform_data();
    void tapTargetSizeOfPlatform();
    void themeFollowsPlatform();
    void minInteractiveDimension();
    void fromName_data();
    void fromName();
    void unknownName();
    void settersClamp();
    void writableOnTheTheme();
    void unknownNameIsRefused();
};

void tst_VisualDensity::constants()
{
    // theme_data.dart:3345
    QCOMPARE(VisualDensity().horizontal(), 0.0);
    QCOMPARE(VisualDensity().vertical(), 0.0);
    // theme_data.dart:3362
    QCOMPARE(VisualDensity::standard(), VisualDensity(0.0, 0.0));
    // theme_data.dart:3372
    QCOMPARE(VisualDensity::comfortable(), VisualDensity(-1.0, -1.0));
    // theme_data.dart:3382
    QCOMPARE(VisualDensity::compact(), VisualDensity(-2.0, -2.0));
    // theme_data.dart:3352 and :3355
    QCOMPARE(VisualDensity::minimumDensity, -4.0);
    QCOMPARE(VisualDensity::maximumDensity, 4.0);

    QVERIFY(VisualDensity::standard() != VisualDensity::compact());
    QCOMPARE(VisualDensity(-2.0, 1.0).horizontal(), -2.0);
    QCOMPARE(VisualDensity(-2.0, 1.0).vertical(), 1.0);
}

// theme_data.dart:3464-3471: four logical pixels per step of density
void tst_VisualDensity::baseSizeAdjustment()
{
    QCOMPARE(VisualDensity::standard().baseSizeAdjustment(), QPointF(0.0, 0.0));
    QCOMPARE(VisualDensity::comfortable().baseSizeAdjustment(), QPointF(-4.0, -4.0));
    QCOMPARE(VisualDensity::compact().baseSizeAdjustment(), QPointF(-8.0, -8.0));
    QCOMPARE(VisualDensity(-2.0, 1.0).baseSizeAdjustment(), QPointF(-8.0, 4.0));
    QCOMPARE(VisualDensity(4.0, -4.0).baseSizeAdjustment(), QPointF(16.0, -16.0));
}

void tst_VisualDensity::adjustedHeight_data()
{
    QTest::addColumn<qreal>("base");
    QTest::addColumn<qreal>("compact");
    QTest::addColumn<qreal>("comfortable");

    // The minimum heights of effectiveConstraints (theme_data.dart:3497-3501) for the base
    // heights the first controls have
    QTest::newRow("40") << 40.0 << 32.0 << 36.0;
    QTest::newRow("48") << 48.0 << 40.0 << 44.0;
    QTest::newRow("56") << 56.0 << 48.0 << 52.0;
    QTest::newRow("72") << 72.0 << 64.0 << 68.0;
    QTest::newRow("88") << 88.0 << 80.0 << 84.0;
}

void tst_VisualDensity::adjustedHeight()
{
    QFETCH(qreal, base);
    QFETCH(qreal, compact);
    QFETCH(qreal, comfortable);

    QCOMPARE(VisualDensity::standard().adjustedHeight(base), base);
    QCOMPARE(VisualDensity::compact().adjustedHeight(base), compact);
    QCOMPARE(VisualDensity::comfortable().adjustedHeight(base), comfortable);
}

// theme_data.dart:3492-3496
void tst_VisualDensity::adjustedWidth()
{
    QCOMPARE(VisualDensity::standard().adjustedWidth(64.0), 64.0);
    QCOMPARE(VisualDensity::compact().adjustedWidth(64.0), 56.0);
    QCOMPARE(VisualDensity::comfortable().adjustedWidth(64.0), 60.0);
    // each direction by its own density
    QCOMPARE(VisualDensity(-2.0, 0.0).adjustedWidth(64.0), 56.0);
    QCOMPARE(VisualDensity(-2.0, 0.0).adjustedHeight(40.0), 40.0);
    QCOMPARE(VisualDensity(0.0, -2.0).adjustedWidth(64.0), 64.0);
    QCOMPARE(VisualDensity(0.0, -2.0).adjustedHeight(40.0), 32.0);
}

// The lower bound of the source's clamp (theme_data.dart:3494, :3499)
void tst_VisualDensity::neverNegative()
{
    QCOMPARE(VisualDensity::compact().adjustedHeight(4.0), 0.0);
    QCOMPARE(VisualDensity::compact().adjustedWidth(0.0), 0.0);
    QCOMPARE(VisualDensity(-4.0, -4.0).adjustedHeight(16.0), 0.0);
    QCOMPARE(VisualDensity(-4.0, -4.0).adjustedHeight(17.0), 1.0);
}

void tst_VisualDensity::densityOfPlatform_data()
{
    QTest::addColumn<Theme::Platform>("platform");
    QTest::addColumn<VisualDensity>("density");

    // VisualDensity.defaultDensityForPlatform, theme_data.dart:3409-3414
    QTest::newRow("android") << Theme::Android << VisualDensity::standard();
    QTest::newRow("fuchsia") << Theme::Fuchsia << VisualDensity::standard();
    QTest::newRow("ios") << Theme::IOS << VisualDensity::standard();
    QTest::newRow("linux") << Theme::Linux << VisualDensity::compact();
    QTest::newRow("macos") << Theme::MacOS << VisualDensity::compact();
    QTest::newRow("windows") << Theme::Windows << VisualDensity::compact();
}

void tst_VisualDensity::densityOfPlatform()
{
    QFETCH(Theme::Platform, platform);
    QFETCH(VisualDensity, density);

    QCOMPARE(Theme::defaultDensityForPlatform(platform), density);

    QObject object;
    Theme *theme = Theme::qmlAttachedProperties(&object);
    theme->setPlatform(platform);
    QCOMPARE(theme->visualDensity(), density);
}

void tst_VisualDensity::tapTargetSizeOfPlatform_data()
{
    QTest::addColumn<Theme::Platform>("platform");
    QTest::addColumn<Theme::TapTargetSize>("tapTargetSize");

    // theme_data.dart:481-490
    QTest::newRow("android") << Theme::Android << Theme::Padded;
    QTest::newRow("fuchsia") << Theme::Fuchsia << Theme::Padded;
    QTest::newRow("ios") << Theme::IOS << Theme::Padded;
    QTest::newRow("linux") << Theme::Linux << Theme::ShrinkWrap;
    QTest::newRow("macos") << Theme::MacOS << Theme::ShrinkWrap;
    QTest::newRow("windows") << Theme::Windows << Theme::ShrinkWrap;
}

void tst_VisualDensity::tapTargetSizeOfPlatform()
{
    QFETCH(Theme::Platform, platform);
    QFETCH(Theme::TapTargetSize, tapTargetSize);

    QCOMPARE(Theme::defaultTapTargetSize(platform), tapTargetSize);

    QObject object;
    Theme *theme = Theme::qmlAttachedProperties(&object);
    theme->setPlatform(platform);
    QCOMPARE(theme->tapTargetSize(), tapTargetSize);
}

// A change is reported once, and only when the value changes
void tst_VisualDensity::themeFollowsPlatform()
{
    QObject object;
    Theme *theme = Theme::qmlAttachedProperties(&object);
    theme->setPlatform(Theme::Android);
    QSignalSpy densitySpy(theme, &Theme::visualDensityChanged);
    QSignalSpy tapTargetSpy(theme, &Theme::tapTargetSizeChanged);

    theme->setPlatform(Theme::Windows);
    QCOMPARE(theme->visualDensity(), VisualDensity::compact());
    QCOMPARE(theme->tapTargetSize(), Theme::ShrinkWrap);
    QCOMPARE(densitySpy.count(), 1);
    QCOMPARE(tapTargetSpy.count(), 1);

    // another desktop platform: the same values
    theme->setPlatform(Theme::Linux);
    QCOMPARE(densitySpy.count(), 1);
    QCOMPARE(tapTargetSpy.count(), 1);

    theme->setPlatform(Theme::IOS);
    QCOMPARE(theme->visualDensity(), VisualDensity::standard());
    QCOMPARE(theme->tapTargetSize(), Theme::Padded);
    QCOMPARE(densitySpy.count(), 2);
    QCOMPARE(tapTargetSpy.count(), 2);

    // inputs that do not go into either
    theme->setBrightness(Theme::Dark);
    theme->setFontFamily(QStringLiteral("Family A"));
    QCOMPARE(densitySpy.count(), 2);
    QCOMPARE(tapTargetSpy.count(), 2);
}

void tst_VisualDensity::minInteractiveDimension()
{
    // kMinInteractiveDimension, constants.dart:27
    QCOMPARE(Theme::minInteractiveDimension, 48.0);
    QObject object;
    const Theme *theme = Theme::qmlAttachedProperties(&object);
    QCOMPARE(theme->property("minInteractiveDimension").toDouble(), 48.0);
}

void tst_VisualDensity::fromName_data()
{
    QTest::addColumn<QString>("name");
    QTest::addColumn<VisualDensity>("density");
    // the source's named densities, theme_data.dart:3362, :3372, :3382
    QTest::newRow("standard") << QStringLiteral("standard") << VisualDensity::standard();
    QTest::newRow("comfortable") << QStringLiteral("comfortable") << VisualDensity::comfortable();
    QTest::newRow("compact") << QStringLiteral("compact") << VisualDensity::compact();
}

// The constructor QML takes a string with
void tst_VisualDensity::fromName()
{
    QFETCH(QString, name);
    QFETCH(VisualDensity, density);
    QCOMPARE(VisualDensity(name), density);
}

void tst_VisualDensity::unknownName()
{
    QTest::ignoreMessage(QtWarningMsg, QRegularExpression(QStringLiteral("\"dense\"")));
    QCOMPARE(VisualDensity(QStringLiteral("dense")), VisualDensity::standard());
}

// What QML writes is kept between minimumDensity and maximumDensity
// (theme_data.dart:3346-3349), with a warning
void tst_VisualDensity::settersClamp()
{
    VisualDensity density;
    density.setHorizontal(-1.0);
    density.setVertical(3.5);
    QCOMPARE(density, VisualDensity(-1.0, 3.5));

    QTest::ignoreMessage(QtWarningMsg, QRegularExpression(QStringLiteral("horizontal")));
    density.setHorizontal(-6.0);
    QCOMPARE(density.horizontal(), VisualDensity::minimumDensity);
    QTest::ignoreMessage(QtWarningMsg, QRegularExpression(QStringLiteral("vertical")));
    density.setVertical(5.0);
    QCOMPARE(density.vertical(), VisualDensity::maximumDensity);
    // not a number: standard
    QTest::ignoreMessage(QtWarningMsg, QRegularExpression(QStringLiteral("vertical")));
    density.setVertical(qQNaN());
    QCOMPARE(density.vertical(), 0.0);

    // the properties are what QML builds the value from, property by property
    const QMetaObject &type = VisualDensity::staticMetaObject;
    QVERIFY(type.property(type.indexOfProperty("horizontal")).isWritable());
    QVERIFY(type.property(type.indexOfProperty("vertical")).isWritable());
}

// Theme.visualDensity and Theme.tapTargetSize can be set and reset
void tst_VisualDensity::writableOnTheTheme()
{
    const QMetaObject &type = Theme::staticMetaObject;
    for (const char *name : { "visualDensity", "tapTargetSize" }) {
        const QMetaProperty property = type.property(type.indexOfProperty(name));
        QVERIFY2(property.isWritable(), name);
        QVERIFY2(property.isResettable(), name);
    }

    QObject object;
    Theme *theme = Theme::qmlAttachedProperties(&object);
    theme->setPlatform(Theme::Windows);
    theme->setVisualDensity(VisualDensity(1.0, -3.0));
    theme->setTapTargetSize(Theme::Padded);
    QCOMPARE(theme->visualDensity(), VisualDensity(1.0, -3.0));
    QCOMPARE(theme->tapTargetSize(), Theme::Padded);
    theme->resetVisualDensity();
    theme->resetTapTargetSize();
    QCOMPARE(theme->visualDensity(), VisualDensity::compact());
    QCOMPARE(theme->tapTargetSize(), Theme::ShrinkWrap);
}

// A density of a name the source does not have is marked, and the Theme refuses it with a
// warning: the density stays (decision 0027)
void tst_VisualDensity::unknownNameIsRefused()
{
    QVERIFY(VisualDensity().isValid());
    QVERIFY(VisualDensity::compact().isValid());
    QVERIFY(VisualDensity(QStringLiteral("comfortable")).isValid());
    QTest::ignoreMessage(QtWarningMsg, QRegularExpression(QStringLiteral("\"dense\"")));
    const VisualDensity unknown(QStringLiteral("dense"));
    QVERIFY(!unknown.isValid());
    // a copy keeps the mark
    const VisualDensity copy = unknown;
    QVERIFY(!copy.isValid());

    QObject object;
    Theme *theme = Theme::qmlAttachedProperties(&object);
    theme->setPlatform(Theme::Android);
    theme->setVisualDensity(VisualDensity::compact());
    QSignalSpy densitySpy(theme, &Theme::visualDensityChanged);
    QTest::ignoreMessage(QtWarningMsg, QRegularExpression(QStringLiteral("visualDensity")));
    theme->setVisualDensity(unknown);
    QCOMPARE(theme->visualDensity(), VisualDensity::compact());
    QCOMPARE(densitySpy.count(), 0);
    // not set, it stays not set
    theme->resetVisualDensity();
    QTest::ignoreMessage(QtWarningMsg, QRegularExpression(QStringLiteral("visualDensity")));
    theme->setVisualDensity(unknown);
    theme->setPlatform(Theme::MacOS);
    QCOMPARE(theme->visualDensity(), VisualDensity::compact());
    theme->setPlatform(Theme::Android);
    QCOMPARE(theme->visualDensity(), VisualDensity::standard());
}

QTEST_MAIN(tst_VisualDensity)

#include "tst_visualdensity.moc"
