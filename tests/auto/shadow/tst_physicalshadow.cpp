// SPDX-License-Identifier: BSD-3-Clause
#include "shadow/physicalshadow.h"

#include <QtTest/QTest>

using Material3::PhysicalShadow;

// The shadow of a surface at an elevation as numbers, against values worked out from the
// engine's and Skia's formulas for a directional light (physicalshadow.h says where each
// one is).
class tst_PhysicalShadow : public QObject
{
    Q_OBJECT

private slots:
    void constants();
    void geometry_data();
    void geometry();
    void geometryFollowsThePixelRatio();
    void nothingWithoutElevation();
    void colors_data();
    void colors();
    void falloff();
    void coverage();
};

static bool near(double actual, double expected)
{
    return qAbs(actual - expected) < 1e-9;
}

void tst_PhysicalShadow::constants()
{
    // flutter 3.47.9: engine/src/flutter/display_list/skia/dl_sk_dispatcher.cc:338-339
    QCOMPARE(PhysicalShadow::ambientAlpha, 0.039);
    QCOMPARE(PhysicalShadow::spotAlpha, 0.25);
    // flutter 3.47.9: engine/src/flutter/display_list/dl_canvas.h:215-216
    QCOMPARE(PhysicalShadow::lightHeight, 600.0);
    QCOMPARE(PhysicalShadow::lightRadius, 800.0);
    // flutter 3.47.9: engine/src/flutter/display_list/dl_canvas.cc:17-18, 22-23
    QCOMPARE(PhysicalShadow::ambientHeightFactor, 1.0 / 128.0);
    QCOMPARE(PhysicalShadow::ambientGeomFactor, 64.0);
    QCOMPARE(PhysicalShadow::maxAmbientRadius, 150.0);
}

void tst_PhysicalShadow::geometry_data()
{
    QTest::addColumn<double>("elevation");
    QTest::addColumn<double>("ambientOutset");
    QTest::addColumn<double>("ambientInset");
    QTest::addColumn<double>("spotRadius");
    QTest::addColumn<double>("spotOffset");

    // With one pixel of the screen for a unit, the height of the surface is its elevation
    // e (dl_sk_dispatcher.cc:353):
    //   ambient outset  = e / 128 * 64 = e / 2                 (dl_canvas.cc:25-28)
    //   ambient inset   = outset * (1 + e / 128) - outset      (SkShadowTessellator.cpp:932,
    //                   = e * e / 256                           SkDrawShadowInfo.h:55-57)
    //   spot radius     = 800 / 600 * e = 4 e / 3              (dl_canvas.cc:50, 133)
    //   spot offset     = e / 1 * 1 = e, downward              (dl_canvas.cc:54-57, 132)
    QTest::newRow("level1") << 1.0 << 0.5 << 0.00390625 << 4.0 / 3.0 << 1.0;
    QTest::newRow("level2") << 3.0 << 1.5 << 0.03515625 << 4.0 << 3.0;
    QTest::newRow("level3") << 6.0 << 3.0 << 0.140625 << 8.0 << 6.0;
    QTest::newRow("level4") << 8.0 << 4.0 << 0.25 << 32.0 / 3.0 << 8.0;
    QTest::newRow("level5") << 12.0 << 6.0 << 0.5625 << 16.0 << 12.0;
}

void tst_PhysicalShadow::geometry()
{
    QFETCH(double, elevation);
    QFETCH(double, ambientOutset);
    QFETCH(double, ambientInset);
    QFETCH(double, spotRadius);
    QFETCH(double, spotOffset);

    const PhysicalShadow::Geometry geometry = PhysicalShadow::geometry(elevation, 1.0);
    QVERIFY(near(geometry.ambientOutset, ambientOutset));
    QVERIFY(near(geometry.ambientInset, ambientInset));
    QVERIFY(near(geometry.spotRadius, spotRadius));
    QCOMPARE(geometry.spotOffset.x(), 0.0);
    QVERIFY(near(geometry.spotOffset.y(), spotOffset));

    // How far the shadow reaches beyond the surface: to the sides the spot shadow's
    // radius, above what is left of it after its offset or the ambient outset, whichever
    // is more (e / 2 against e / 3), below the radius and the offset (7 e / 3)
    QVERIFY(near(geometry.margins.left(), spotRadius));
    QVERIFY(near(geometry.margins.right(), spotRadius));
    QVERIFY(near(geometry.margins.top(), ambientOutset));
    QVERIFY(near(geometry.margins.bottom(), spotRadius + spotOffset));
}

void tst_PhysicalShadow::geometryFollowsThePixelRatio()
{
    // The engine works in pixels of the screen at the height ratio * elevation
    // (dl_sk_dispatcher.cc:353). In units of the scene everything is as at the ratio 1,
    // but for the ambient inset, whose factor 1 + height / 128 has no unit: at the ratio 2
    // and the elevation 12 the height is 24, the outset 12 pixels (6 units), the inset
    // 12 * 24 / 128 = 2.25 pixels (1.125 units).
    const PhysicalShadow::Geometry geometry = PhysicalShadow::geometry(12.0, 2.0);
    QVERIFY(near(geometry.ambientOutset, 6.0));
    QVERIFY(near(geometry.ambientInset, 1.125));
    QVERIFY(near(geometry.spotRadius, 16.0));
    QVERIFY(near(geometry.spotOffset.y(), 12.0));

    // The ambient outset ends at 150 pixels (dl_canvas.cc:22-28): at the ratio 3 and the
    // elevation 200 it is 150 / 3 units, not 300
    QVERIFY(near(PhysicalShadow::geometry(200.0, 3.0).ambientOutset, 50.0));
}

void tst_PhysicalShadow::nothingWithoutElevation()
{
    for (double elevation : { 0.0, -3.0 }) {
        const PhysicalShadow::Geometry geometry = PhysicalShadow::geometry(elevation, 2.0);
        QCOMPARE(geometry.ambientOutset, 0.0);
        QCOMPARE(geometry.ambientInset, 0.0);
        QCOMPARE(geometry.spotRadius, 0.0);
        QCOMPARE(geometry.spotOffset, QPointF());
        QCOMPARE(geometry.margins, QMarginsF());
    }
}

void tst_PhysicalShadow::colors_data()
{
    QTest::addColumn<QColor>("color");
    QTest::addColumn<QColor>("ambient");
    QTest::addColumn<QColor>("spot");

    // The ambient shadow is black with (0.039 * alpha) cut to a whole number: 9 for an
    // opaque color (dl_sk_dispatcher.cc:338, 345-346; SkShadowUtils.cpp:493).
    // The spot shadow starts from (0.25 * alpha) cut to a whole number, 63 for an opaque
    // color (dl_sk_dispatcher.cc:339, 347-348), and goes through
    // SkShadowUtils::ComputeTonalColors (SkShadowUtils.cpp:496-540). With a = 63 / 255
    // and the luminance l = (max + min) / 2 / 255 of the color:
    //   colorAlpha = clamp((2.6 + (-2.66667 + 1.06667 a) a) a               :514, :516
    //                      * (3.544762 + (-4.891428 + 2.3466 l) l) l)       :515
    //   greyAlpha  = clamp(a (1 - 0.4 l))                                   :522
    //   scale = colorAlpha (1 - greyAlpha), alpha = scale + greyAlpha       :533-534
    //   result = (alpha * 255.999, scale / alpha * red, ...), each cut to a whole number
    //                                                                       :535-539
    // Black, l = 0: colorAlpha = 0, alpha = a: 63.25 -> 63
    QTest::newRow("black") << QColor(0, 0, 0) << QColor(0, 0, 0, 9) << QColor(0, 0, 0, 63);
    // Half transparent black: (0.039 * 128) = 4.99 -> 4; (0.25 * 128) = 32, alpha 32.13
    QTest::newRow("half black") << QColor(0, 0, 0, 128) << QColor(0, 0, 0, 4)
                                << QColor(0, 0, 0, 32);
    // Red, l = 0.5: colorAlpha = 0.495667 * 0.842849 = 0.417773, greyAlpha = 0.197647,
    // scale = 0.335202, alpha = 0.532849 -> 136.41; red = 0.629075 * 255 = 160.41
    QTest::newRow("red") << QColor(255, 0, 0) << QColor(0, 0, 0, 9) << QColor(160, 0, 0, 136);
    // The baseline primary #6750a4: alpha 135.75, (64.20, 49.86, 102.22)
    QTest::newRow("primary") << QColor(103, 80, 164) << QColor(0, 0, 0, 9)
                             << QColor(64, 49, 102, 135);
    // White, l = 1: alpha 146.02, 188.73 each
    QTest::newRow("white") << QColor(255, 255, 255) << QColor(0, 0, 0, 9)
                           << QColor(188, 188, 188, 146);
    // A transparent color gives no shadow
    QTest::newRow("transparent") << QColor(0, 0, 0, 0) << QColor(0, 0, 0, 0)
                                 << QColor(0, 0, 0, 0);
}

void tst_PhysicalShadow::colors()
{
    QFETCH(QColor, color);
    QFETCH(QColor, ambient);
    QFETCH(QColor, spot);
    QCOMPARE(PhysicalShadow::ambientColor(color), ambient);
    QCOMPARE(PhysicalShadow::spotColor(color), spot);
}

void tst_PhysicalShadow::falloff()
{
    // Skia's stand-in for exp(-4 (1 - t)^2) - 0.018, a polynomial of the fourth degree
    // (SkRasterPipeline_opts.h:5326-5336): c0 at 0, the sum of the five coefficients at 1,
    // which is 1, and by Horner's rule 0.088798771612 at 0.25, 0.351700022817 at 0.5 and
    // 0.741951803677 at 0.75
    QVERIFY(near(PhysicalShadow::falloff(0.0), 0.00030726194381713867)); // c0, :5335
    QVERIFY(near(PhysicalShadow::falloff(0.25), 0.088798771612));
    QVERIFY(near(PhysicalShadow::falloff(0.5), 0.351700022817));
    QVERIFY(near(PhysicalShadow::falloff(0.75), 0.741951803677));
    QVERIFY(near(PhysicalShadow::falloff(1.0), 1.0));
    // outside of the ramp it stays at its ends
    QCOMPARE(PhysicalShadow::falloff(-1.0), PhysicalShadow::falloff(0.0));
    QCOMPARE(PhysicalShadow::falloff(2.0), PhysicalShadow::falloff(1.0));
    // close to what it stands in for: exp(-1) - 0.018 = 0.349879 at 0.5
    QVERIFY(qAbs(PhysicalShadow::falloff(0.5) - 0.349879) < 0.002);
}

void tst_PhysicalShadow::coverage()
{
    // The ramp of a shadow goes from its outset outside of the outline (0) to its inset
    // inside (1), linear in the distance to the outline
    // (SkShadowTessellator.cpp:263-360). The spot shadow at the elevation 6: 8 to both
    // sides.
    QVERIFY(near(PhysicalShadow::coverage(8.0, 8.0, 8.0), PhysicalShadow::falloff(0.0)));
    QVERIFY(near(PhysicalShadow::coverage(4.0, 8.0, 8.0), PhysicalShadow::falloff(0.25)));
    QVERIFY(near(PhysicalShadow::coverage(0.0, 8.0, 8.0), PhysicalShadow::falloff(0.5)));
    QVERIFY(near(PhysicalShadow::coverage(-4.0, 8.0, 8.0), PhysicalShadow::falloff(0.75)));
    QVERIFY(near(PhysicalShadow::coverage(-8.0, 8.0, 8.0), 1.0));
    QVERIFY(near(PhysicalShadow::coverage(-50.0, 8.0, 8.0), 1.0));
    QVERIFY(near(PhysicalShadow::coverage(50.0, 8.0, 8.0), PhysicalShadow::falloff(0.0)));
    // The ambient shadow at the elevation 6: 3 outside, 0.140625 inside; on the outline
    // t = 3 / 3.140625
    QVERIFY(near(PhysicalShadow::coverage(0.0, 0.140625, 3.0),
                 PhysicalShadow::falloff(3.0 / 3.140625)));
    // no ramp, no shadow
    QCOMPARE(PhysicalShadow::coverage(0.0, 0.0, 0.0), 0.0);
}

QTEST_APPLESS_MAIN(tst_PhysicalShadow)
#include "tst_physicalshadow.moc"
