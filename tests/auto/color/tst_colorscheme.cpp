// SPDX-License-Identifier: BSD-3-Clause
#include "color/colorscheme.h"

#include <QtCore/QFile>
#include <QtCore/QHash>
#include <QtCore/QMetaProperty>
#include <QtCore/QSet>
#include <QtGui/QColor>
#include <QtTest/QTest>

using Material3::ColorScheme;

// ColorScheme as a C++ value: the two baseline schemes against the values of the source,
// and the schemes computed from a seed color against the reference data that the Dart
// program in tools/color_reference printed from the source's own color package.
class tst_ColorScheme : public QObject
{
    Q_OBJECT

private slots:
    void roles();
    void baseline_data();
    void baseline();
    void baselineBrightness();
    void defaultIsTheLightBaseline();
    void equality();
    void copyWithSetsOneRole();
    void copyWithLeavesTheRest();
    void fromSeedBrightness();
    void fromSeedDefaults();
    void fromSeedMatchesTheReference();
};

// A role of the baseline schemes: its value in _colorSchemeLightM3 and in
// _colorSchemeDarkM3, each with its line in generated/color_scheme_defaults.g.dart.
struct BaselineRole
{
    const char *name;
    QRgb light;
    QRgb dark;
};

static const BaselineRole baselineRoles[] = {
    { "primary", 0xFF6750A4, 0xFFD0BCFF }, // :12, :64
    { "onPrimary", 0xFFFFFFFF, 0xFF381E72 }, // :13, :65
    { "primaryContainer", 0xFFEADDFF, 0xFF4F378B }, // :14, :66
    { "onPrimaryContainer", 0xFF4F378B, 0xFFEADDFF }, // :15, :67
    { "primaryFixed", 0xFFEADDFF, 0xFFEADDFF }, // :16, :68
    { "primaryFixedDim", 0xFFD0BCFF, 0xFFD0BCFF }, // :17, :69
    { "onPrimaryFixed", 0xFF21005D, 0xFF21005D }, // :18, :70
    { "onPrimaryFixedVariant", 0xFF4F378B, 0xFF4F378B }, // :19, :71
    { "secondary", 0xFF625B71, 0xFFCCC2DC }, // :20, :72
    { "onSecondary", 0xFFFFFFFF, 0xFF332D41 }, // :21, :73
    { "secondaryContainer", 0xFFE8DEF8, 0xFF4A4458 }, // :22, :74
    { "onSecondaryContainer", 0xFF4A4458, 0xFFE8DEF8 }, // :23, :75
    { "secondaryFixed", 0xFFE8DEF8, 0xFFE8DEF8 }, // :24, :76
    { "secondaryFixedDim", 0xFFCCC2DC, 0xFFCCC2DC }, // :25, :77
    { "onSecondaryFixed", 0xFF1D192B, 0xFF1D192B }, // :26, :78
    { "onSecondaryFixedVariant", 0xFF4A4458, 0xFF4A4458 }, // :27, :79
    { "tertiary", 0xFF7D5260, 0xFFEFB8C8 }, // :28, :80
    { "onTertiary", 0xFFFFFFFF, 0xFF492532 }, // :29, :81
    { "tertiaryContainer", 0xFFFFD8E4, 0xFF633B48 }, // :30, :82
    { "onTertiaryContainer", 0xFF633B48, 0xFFFFD8E4 }, // :31, :83
    { "tertiaryFixed", 0xFFFFD8E4, 0xFFFFD8E4 }, // :32, :84
    { "tertiaryFixedDim", 0xFFEFB8C8, 0xFFEFB8C8 }, // :33, :85
    { "onTertiaryFixed", 0xFF31111D, 0xFF31111D }, // :34, :86
    { "onTertiaryFixedVariant", 0xFF633B48, 0xFF633B48 }, // :35, :87
    { "error", 0xFFB3261E, 0xFFF2B8B5 }, // :36, :88
    { "onError", 0xFFFFFFFF, 0xFF601410 }, // :37, :89
    { "errorContainer", 0xFFF9DEDC, 0xFF8C1D18 }, // :38, :90
    { "onErrorContainer", 0xFF8C1D18, 0xFFF9DEDC }, // :39, :91
    { "surface", 0xFFFEF7FF, 0xFF141218 }, // :42, :94
    { "onSurface", 0xFF1D1B20, 0xFFE6E0E9 }, // :50, :102
    { "surfaceDim", 0xFFDED8E1, 0xFF141218 }, // :49, :101
    { "surfaceBright", 0xFFFEF7FF, 0xFF3B383E }, // :43, :95
    { "surfaceContainerLowest", 0xFFFFFFFF, 0xFF0F0D13 }, // :44, :96
    { "surfaceContainerLow", 0xFFF7F2FA, 0xFF1D1B20 }, // :45, :97
    { "surfaceContainer", 0xFFF3EDF7, 0xFF211F26 }, // :46, :98
    { "surfaceContainerHigh", 0xFFECE6F0, 0xFF2B2930 }, // :47, :99
    { "surfaceContainerHighest", 0xFFE6E0E9, 0xFF36343B }, // :48, :100
    { "onSurfaceVariant", 0xFF49454F, 0xFFCAC4D0 }, // :52, :104
    { "outline", 0xFF79747E, 0xFF938F99 }, // :53, :105
    { "outlineVariant", 0xFFCAC4D0, 0xFF49454F }, // :54, :106
    { "shadow", 0xFF000000, 0xFF000000 }, // :55, :107
    { "scrim", 0xFF000000, 0xFF000000 }, // :56, :108
    { "inverseSurface", 0xFF322F35, 0xFFE6E0E9 }, // :57, :109
    { "onInverseSurface", 0xFFF5EFF7, 0xFF322F35 }, // :58, :110
    { "inversePrimary", 0xFFD0BCFF, 0xFF6750A4 }, // :59, :111
    // Not given in the baseline schemes: the getter falls back to primary
    // (color_scheme.dart:1165), so the values of :12 and :64
    { "surfaceTint", 0xFF6750A4, 0xFFD0BCFF },
};

// The roles ColorScheme.fromSeed fills that the source marks as deprecated
// (color_scheme.dart:430-432); this port leaves them out.
static const char *const deprecatedRoles[] = { "background", "onBackground", "surfaceVariant" };

static QColor role(const ColorScheme &scheme, const char *name)
{
    const QMetaObject &metaObject = ColorScheme::staticMetaObject;
    const int index = metaObject.indexOfProperty(name);
    if (index < 0)
        return QColor();
    return metaObject.property(index).readOnGadget(&scheme).value<QColor>();
}

static QString hex(const QColor &color)
{
    return color.isValid() ? color.name(QColor::HexArgb) : QStringLiteral("(no such role)");
}

// The gadget has the roles of the source, by their names, and nothing else but brightness.
void tst_ColorScheme::roles()
{
    QSet<QByteArray> expected { "brightness" };
    for (const BaselineRole &baselineRole : baselineRoles)
        expected.insert(baselineRole.name);
    QCOMPARE(expected.size(), 47);

    const QMetaObject &metaObject = ColorScheme::staticMetaObject;
    QSet<QByteArray> actual;
    for (int i = 0; i < metaObject.propertyCount(); ++i) {
        const QMetaProperty property = metaObject.property(i);
        actual.insert(property.name());
        QVERIFY2(!property.isWritable(), property.name());
        if (qstrcmp(property.name(), "brightness") != 0)
            QCOMPARE(property.metaType(), QMetaType::fromType<QColor>());
    }
    QCOMPARE(actual, expected);
    for (const char *name : deprecatedRoles)
        QVERIFY2(!actual.contains(name), name);
}

void tst_ColorScheme::baseline_data()
{
    QTest::addColumn<QByteArray>("name");
    QTest::addColumn<QRgb>("light");
    QTest::addColumn<QRgb>("dark");
    for (const BaselineRole &baselineRole : baselineRoles) {
        QTest::newRow(baselineRole.name)
                << QByteArray(baselineRole.name) << baselineRole.light << baselineRole.dark;
    }
}

void tst_ColorScheme::baseline()
{
    QFETCH(QByteArray, name);
    QFETCH(QRgb, light);
    QFETCH(QRgb, dark);
    QCOMPARE(hex(role(ColorScheme::light(), name.constData())), hex(QColor::fromRgba(light)));
    QCOMPARE(hex(role(ColorScheme::dark(), name.constData())), hex(QColor::fromRgba(dark)));
}

void tst_ColorScheme::baselineBrightness()
{
    // color_scheme_defaults.g.dart:11 and :63
    QCOMPARE(ColorScheme::light().brightness(), ColorScheme::Light);
    QCOMPARE(ColorScheme::dark().brightness(), ColorScheme::Dark);
}

void tst_ColorScheme::defaultIsTheLightBaseline()
{
    QCOMPARE(ColorScheme(), ColorScheme::light());
}

void tst_ColorScheme::equality()
{
    QCOMPARE(ColorScheme::light(), ColorScheme::light());
    QCOMPARE(ColorScheme::dark(), ColorScheme::dark());
    QVERIFY(ColorScheme::light() != ColorScheme::dark());

    const QColor seed(0x33, 0x66, 0x99);
    const ColorScheme first = ColorScheme::fromSeed(seed, ColorScheme::Light);
    const ColorScheme second = ColorScheme::fromSeed(seed, ColorScheme::Light);
    QCOMPARE(first, second);
    QVERIFY(first != ColorScheme::fromSeed(seed, ColorScheme::Dark));
    QVERIFY(first != ColorScheme::fromSeed(QColor(0x33, 0x66, 0x9a), ColorScheme::Light));
    QVERIFY(first != ColorScheme::light());
}

// Every role by its name, and no other one with it
void tst_ColorScheme::copyWithSetsOneRole()
{
    const QMetaObject &metaObject = ColorScheme::staticMetaObject;
    const QColor color(1, 2, 3, 4);
    const ColorScheme base = ColorScheme::light();
    for (const BaselineRole &role : baselineRoles) {
        const QString name = QString::fromLatin1(role.name);
        QVERIFY2(ColorScheme::hasRole(name), role.name);
        const ColorScheme scheme = base.copyWith({ { name, color } });
        for (const BaselineRole &other : baselineRoles) {
            const QMetaProperty property =
                    metaObject.property(metaObject.indexOfProperty(other.name));
            const QColor expected = &other == &role ? color : QColor::fromRgba(other.light);
            QCOMPARE(property.readOnGadget(&scheme).value<QColor>(), expected);
        }
    }
    QCOMPARE(base, ColorScheme::light());
}

void tst_ColorScheme::copyWithLeavesTheRest()
{
    const ColorScheme base = ColorScheme::dark();
    QCOMPARE(base.copyWith({}), base);
    QVERIFY(!ColorScheme::hasRole(u"brightness"));
    QVERIFY(!ColorScheme::hasRole(u"background"));
    QCOMPARE(base.copyWith({ { QStringLiteral("brightness"), QColor(Qt::red) },
                             { QStringLiteral("background"), QColor(Qt::red) },
                             { QStringLiteral("primary"), QColor() } }),
             base);
    // color_scheme.dart:1302: a new primary does not take surfaceTint along
    const ColorScheme scheme = base.copyWith({ { QStringLiteral("primary"), QColor(Qt::red) } });
    QCOMPARE(scheme.surfaceTint(), base.surfaceTint());
    QCOMPARE(scheme.brightness(), ColorScheme::Dark);
}

void tst_ColorScheme::fromSeedBrightness()
{
    const QColor seed(0x33, 0x66, 0x99);
    // color_scheme.dart:428
    QCOMPARE(ColorScheme::fromSeed(seed, ColorScheme::Light).brightness(), ColorScheme::Light);
    QCOMPARE(ColorScheme::fromSeed(seed, ColorScheme::Dark).brightness(), ColorScheme::Dark);
}

// Tonal spot and contrast level 0 when nothing else is said (color_scheme.dart:283-284)
void tst_ColorScheme::fromSeedDefaults()
{
    const QColor seed(0x33, 0x66, 0x99);
    QCOMPARE(ColorScheme::fromSeed(seed, ColorScheme::Light),
             ColorScheme::fromSeed(seed, ColorScheme::Light, ColorScheme::Variant::TonalSpot, 0.0));
    QVERIFY(ColorScheme::fromSeed(seed, ColorScheme::Light)
            != ColorScheme::fromSeed(seed, ColorScheme::Light, ColorScheme::Variant::Vibrant));
    QVERIFY(ColorScheme::fromSeed(seed, ColorScheme::Light)
            != ColorScheme::fromSeed(seed, ColorScheme::Light, ColorScheme::Variant::TonalSpot,
                                     1.0));
}

// Every value of the reference data, exactly. A line of the file is one scheme: the seed,
// the brightness, the contrast level, the variant, then one column per role.
void tst_ColorScheme::fromSeedMatchesTheReference()
{
    // the enumerators of the source's DynamicSchemeVariant, in its order
    // (color_scheme.dart:30-63)
    static const QHash<QByteArray, ColorScheme::Variant> variants {
        { "tonalSpot", ColorScheme::Variant::TonalSpot },
        { "fidelity", ColorScheme::Variant::Fidelity },
        { "monochrome", ColorScheme::Variant::Monochrome },
        { "neutral", ColorScheme::Variant::Neutral },
        { "vibrant", ColorScheme::Variant::Vibrant },
        { "expressive", ColorScheme::Variant::Expressive },
        { "content", ColorScheme::Variant::Content },
        { "rainbow", ColorScheme::Variant::Rainbow },
        { "fruitSalad", ColorScheme::Variant::FruitSalad },
    };
    const int leadingColumns = 4;

    const QString path = QFINDTESTDATA("data/seed_schemes.csv");
    QVERIFY2(!path.isEmpty(), "data/seed_schemes.csv was not found");
    QFile file(path);
    QVERIFY2(file.open(QIODevice::ReadOnly | QIODevice::Text), qPrintable(file.errorString()));

    const QList<QByteArray> header = file.readLine().trimmed().split(',');
    QCOMPARE(header.mid(0, leadingColumns),
             (QList<QByteArray> { "seed", "brightness", "contrastLevel", "variant" }));

    // the columns are the roles of this port plus the three deprecated ones, no others
    QSet<QByteArray> columns;
    QSet<QByteArray> skipped;
    for (const QByteArray &name : header.mid(leadingColumns)) {
        columns.insert(name);
        if (ColorScheme::staticMetaObject.indexOfProperty(name.constData()) < 0)
            skipped.insert(name);
    }
    QCOMPARE(skipped, (QSet<QByteArray> { "background", "onBackground", "surfaceVariant" }));
    for (const BaselineRole &baselineRole : baselineRoles)
        QVERIFY2(columns.contains(baselineRole.name), baselineRole.name);

    int rows = 0;
    int values = 0;
    QSet<QByteArray> seeds;
    QSet<QByteArray> variantsSeen;
    while (!file.atEnd()) {
        const QByteArray line = file.readLine().trimmed();
        if (line.isEmpty())
            continue;
        const QList<QByteArray> fields = line.split(',');
        QCOMPARE(fields.size(), header.size());
        ++rows;

        bool ok = false;
        const QRgb seed = fields.at(0).toUInt(&ok, 16);
        QVERIFY2(ok, line.constData());
        QVERIFY2(fields.at(1) == "light" || fields.at(1) == "dark", line.constData());
        const ColorScheme::Brightness brightness = fields.at(1) == "dark" ? ColorScheme::Dark
                                                                           : ColorScheme::Light;
        const double contrastLevel = fields.at(2).toDouble(&ok);
        QVERIFY2(ok, line.constData());
        QVERIFY2(variants.contains(fields.at(3)), line.constData());
        seeds.insert(fields.at(0));
        variantsSeen.insert(fields.at(3));

        const ColorScheme scheme = ColorScheme::fromSeed(QColor::fromRgba(seed), brightness,
                                                         variants.value(fields.at(3)),
                                                         contrastLevel);
        QCOMPARE(scheme.brightness(), brightness);
        for (int column = leadingColumns; column < header.size(); ++column) {
            const QByteArray &name = header.at(column);
            if (skipped.contains(name))
                continue;
            const QRgb expected = fields.at(column).toUInt(&ok, 16);
            QVERIFY2(ok, line.constData());
            const QColor actual = role(scheme, name.constData());
            if (actual != QColor::fromRgba(expected)) {
                QFAIL(qPrintable(QStringLiteral("%1 of seed %2 %3 contrast %4 %5: %6, expected %7")
                                         .arg(QString::fromLatin1(name),
                                              QString::fromLatin1(fields.at(0)),
                                              QString::fromLatin1(fields.at(1)),
                                              QString::fromLatin1(fields.at(2)),
                                              QString::fromLatin1(fields.at(3)), hex(actual),
                                              hex(QColor::fromRgba(expected)))));
            }
            ++values;
        }
    }

    // 7 seeds, light and dark, 4 contrast levels, 9 variants; 46 roles each
    QCOMPARE(seeds.size(), 7);
    QCOMPARE(variantsSeen.size(), 9);
    QCOMPARE(rows, 7 * 2 * 4 * 9);
    QCOMPARE(values, rows * 46);
}

QTEST_GUILESS_MAIN(tst_ColorScheme)

#include "tst_colorscheme.moc"
