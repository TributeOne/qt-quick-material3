// SPDX-License-Identifier: BSD-3-Clause
#include "color/elevationoverlay.h"

#include <QtGui/QColor>
#include <QtTest/QTest>

using Material3::ElevationOverlay;

// ElevationOverlay::applySurfaceTint against values worked out from the source
// (elevation_overlay.dart:31-67 and its table, :163-170).
//
// How an expected value comes about, for a tint T over an opaque color C at an opacity o:
//   a = round(255 * o) / 255          the source's withOpacity() keeps 8 bits of alpha
//   channel = a * T + (1 - a) * C     flutter: Color.alphaBlend, dart:ui painting.dart:480
// The tests read the result as 8 bits per channel, rounded.
class tst_ElevationOverlay : public QObject
{
    Q_OBJECT

private slots:
    void opaqueColor_data();
    void opaqueColor();
    void translucentColor();
    void alphaOfTheTintIsReplaced();
    void withoutTint();
};

// the baseline light scheme: surface (color_scheme_defaults.g.dart:42) and primary, which
// is its surfaceTint (color_scheme_defaults.g.dart:12)
static const QRgb surface = 0xFFFEF7FF; // 254, 247, 255
static const QRgb tint = 0xFF6750A4; // 103, 80, 164

static QString hex(const QColor &color)
{
    return color.name(QColor::HexArgb);
}

void tst_ElevationOverlay::opaqueColor_data()
{
    QTest::addColumn<double>("elevation");
    QTest::addColumn<QRgb>("expected");

    // Per channel: C + a * (T - C), with T - C = -151, -167, -91.

    // :164, opacity 0: the alpha is 0 and the blend returns the color itself
    QTest::newRow("0") << 0.0 << surface;
    // :165, opacity 0.05: a = round(12.75) / 255 = 13 / 255
    // 254 - 7.698 = 246.302, 247 - 8.514 = 238.486, 255 - 4.639 = 250.361
    QTest::newRow("1") << 1.0 << QRgb(0xFFF6EEFA);
    // :166, opacity 0.08: a = round(20.4) / 255 = 20 / 255
    // 254 - 11.843 = 242.157, 247 - 13.098 = 233.902, 255 - 7.137 = 247.863
    QTest::newRow("3") << 3.0 << QRgb(0xFFF2EAF8);
    // :167, opacity 0.11: a = round(28.05) / 255 = 28 / 255
    // 254 - 16.580 = 237.420, 247 - 18.337 = 228.663, 255 - 9.992 = 245.008
    QTest::newRow("6") << 6.0 << QRgb(0xFFEDE5F5);
    // :168, opacity 0.12: a = round(30.6) / 255 = 31 / 255
    // 254 - 18.357 = 235.643, 247 - 20.302 = 226.698, 255 - 11.063 = 243.937
    QTest::newRow("8") << 8.0 << QRgb(0xFFECE3F4);
    // :169, opacity 0.14: a = round(35.7) / 255 = 36 / 255
    // 254 - 21.318 = 232.682, 247 - 23.576 = 223.424, 255 - 12.847 = 242.153
    QTest::newRow("12") << 12.0 << QRgb(0xFFE9DFF2);

    // between :165 and :166 (:63-66): t = (2 - 1) / (3 - 1) = 0.5,
    // opacity 0.05 + 0.5 * (0.08 - 0.05) = 0.065, a = round(16.575) / 255 = 17 / 255
    // 254 - 10.067 = 243.933, 247 - 11.133 = 235.867, 255 - 6.067 = 248.933
    QTest::newRow("2, interpolated") << 2.0 << QRgb(0xFFF4ECF9);
    // between :166 and :167: t = (4.5 - 3) / (6 - 3) = 0.5,
    // opacity 0.08 + 0.5 * (0.11 - 0.08) = 0.095, a = round(24.225) / 255 = 24 / 255
    // 254 - 14.212 = 239.788, 247 - 15.718 = 231.282, 255 - 8.565 = 246.435
    QTest::newRow("4.5, interpolated") << 4.5 << QRgb(0xFFF0E7F6);

    // below the first entry (:46-49): the first opacity, 0
    QTest::newRow("-1, below the table") << -1.0 << surface;
    // above the last entry (:55-58): the last opacity, 0.14, as at 12
    QTest::newRow("24, above the table") << 24.0 << QRgb(0xFFE9DFF2);
}

void tst_ElevationOverlay::opaqueColor()
{
    QFETCH(double, elevation);
    QFETCH(QRgb, expected);
    const QColor result = ElevationOverlay::applySurfaceTint(QColor::fromRgba(surface),
                                                             QColor::fromRgba(tint), elevation);
    QCOMPARE(hex(result), hex(QColor::fromRgba(expected)));
}

// A color that is not opaque takes the general case of the blend
// (flutter: dart:ui painting.dart:488-498).
void tst_ElevationOverlay::translucentColor()
{
    // White at alpha 128 / 255 under a black tint at elevation 12 (a = 36 / 255 = 0.141176):
    //   alpha of the color under the tint: 0.501961 * (1 - 0.141176) = 0.431096
    //   alpha of the result: 0.141176 + 0.431096 = 0.572272, times 255 = 145.93 -> 146
    //   channel: (0 * 0.141176 + 1 * 0.431096) / 0.572272 = 0.753306, times 255 = 192.09 -> 192
    const QColor result = ElevationOverlay::applySurfaceTint(QColor::fromRgba(0x80FFFFFF),
                                                             QColor::fromRgba(0xFF000000), 12.0);
    QCOMPARE(hex(result), hex(QColor::fromRgba(0x92C0C0C0)));
}

// withOpacity() replaces the alpha of the tint (elevation_overlay.dart:34), whatever it was
void tst_ElevationOverlay::alphaOfTheTintIsReplaced()
{
    const QColor color = QColor::fromRgba(surface);
    const QColor expected = QColor::fromRgba(0xFFF6EEFA); // as "1" above
    QCOMPARE(hex(ElevationOverlay::applySurfaceTint(color, QColor::fromRgba(0x806750A4), 1.0)),
             hex(expected));
    // Also at alpha 0: the source leaves the color alone only for Colors.transparent, which
    // is transparent black (elevation_overlay.dart:32)
    QCOMPARE(hex(ElevationOverlay::applySurfaceTint(color, QColor::fromRgba(0x006750A4), 1.0)),
             hex(expected));
}

// No tint (null in the source) and the transparent tint return the color unchanged
// (elevation_overlay.dart:32, :38)
void tst_ElevationOverlay::withoutTint()
{
    const QColor color = QColor::fromRgba(surface);
    QCOMPARE(ElevationOverlay::applySurfaceTint(color, QColor(), 12.0), color);
    QCOMPARE(ElevationOverlay::applySurfaceTint(color, QColor(Qt::transparent), 12.0), color);
    const QColor translucent = QColor::fromRgba(0x80FFFFFF);
    QCOMPARE(ElevationOverlay::applySurfaceTint(translucent, QColor(Qt::transparent), 12.0),
             translucent);
}

QTEST_APPLESS_MAIN(tst_ElevationOverlay)

#include "tst_elevationoverlay.moc"
