// SPDX-License-Identifier: BSD-3-Clause
#include "animatedicon/animatedicondata_p.h"
#include "animatedicon/animatediconframe.h"
#include "animatedicon/animatedicons.h"
#include "animatedicon/playpause.h"
#include "icons/icondata.h"

#include <QtGui/QFont>
#include <QtGui/QImage>
#include <QtGui/QPainter>
#include <QtGui/QRawFont>
#include <QtTest/QTest>

#include <cmath>
#include <functional>

using namespace Material3;
using namespace Qt::StringLiterals;

using Forms = std::function<QList<QPainterPath>(double)>;
Q_DECLARE_METATYPE(Forms)

// The forms of the play and pause sign that the source does not have: their ends against the
// glyphs of Material Symbols Rounded and against the source's sign, and that nothing jumps on
// the way between them
class tst_PlayPause : public QObject
{
    Q_OBJECT

private slots:
    void endsAreTheGlyphs_data();
    void endsAreTheGlyphs();
    void sharpEndsAreTheSources();
    void nothingJumps_data();
    void nothingJumps();
    void frameChoosesTheForms();
};

static constexpr int scale = 10;

static QImage drawn(const QList<QPainterPath> &forms)
{
    QImage image(int(PlayPause::side) * scale, int(PlayPause::side) * scale,
                 QImage::Format_Grayscale8);
    image.fill(Qt::white);
    QPainter painter(&image);
    painter.scale(scale, scale);
    for (const QPainterPath &form : forms)
        painter.fillPath(form, Qt::black);
    return image;
}

// The pixels that are black in one image and white in the other, as a share of the square
static double difference(const QImage &a, const QImage &b)
{
    int count = 0;
    for (int y = 0; y < a.height(); ++y) {
        for (int x = 0; x < a.width(); ++x)
            count += std::abs(qGray(a.pixel(x, y)) - qGray(b.pixel(x, y))) > 127 ? 1 : 0;
    }
    return double(count) / (a.width() * a.height());
}

static QPainterPath glyph(const QString &name)
{
    QFont font(IconData::fontFamily(name, true));
    font.setPixelSize(int(PlayPause::side));
    const QRawFont raw = QRawFont::fromFont(font);
    // the lines of the font are one em high, above the baseline
    return raw.pathForGlyph(raw.glyphIndexesForString(IconData::glyph(name, true)).first())
            .translated(0, PlayPause::side);
}

void tst_PlayPause::endsAreTheGlyphs_data()
{
    QTest::addColumn<Forms>("forms");
    QTest::newRow("turn") << Forms(PlayPause::roundedTurn);
    QTest::newRow("morph") << Forms(PlayPause::roundedMorph);
}

void tst_PlayPause::endsAreTheGlyphs()
{
#ifndef MATERIAL3_TEST_HAS_SYMBOLS
    QSKIP("built without Material Symbols Rounded");
#endif
    QFETCH(Forms, forms);
    QCOMPARE_LT(difference(drawn(forms(0.0)), drawn({ glyph(u"play_arrow_filled"_s) })), 0.001);
    QCOMPARE_LT(difference(drawn(forms(1.0)), drawn({ glyph(u"pause_filled"_s) })), 0.001);
}

void tst_PlayPause::sharpEndsAreTheSources()
{
    const AnimatedIconData &data = animatedIconData()[AnimatedIcons::PlayPause];
    for (const double progress : { 0.0, 1.0 }) {
        QList<QPainterPath> source;
        for (int i = 0; i < 2; ++i) {
            QPainterPath path;
            const auto contours = AnimatedIconMotion::contours(data.paths[i], progress);
            for (const CubicBezier &curve : contours.first()) {
                const QPointF from(curve.anchor0X, curve.anchor0Y);
                if (path.elementCount() == 0)
                    path.moveTo(from);
                path.lineTo(curve.anchor1X, curve.anchor1Y);
            }
            source.append(path);
        }
        QCOMPARE_LT(difference(drawn(PlayPause::morph(progress)), drawn(source)), 0.001);
    }
}

void tst_PlayPause::nothingJumps_data()
{
    QTest::addColumn<Forms>("forms");
    // the share of the square that may change in one of the steps: the largest there is, 0.026
    // of the turn and 0.005 of the morphs, and a little
    QTest::addColumn<double>("limit");
    QTest::newRow("turn") << Forms(PlayPause::roundedTurn) << 0.03;
    QTest::newRow("morph") << Forms(PlayPause::roundedMorph) << 0.007;
    QTest::newRow("sharp morph") << Forms(PlayPause::morph) << 0.007;
}

void tst_PlayPause::nothingJumps()
{
    QFETCH(Forms, forms);
    QFETCH(double, limit);
    constexpr int steps = 50;
    QImage last = drawn(forms(0.0));
    for (int i = 1; i <= steps; ++i) {
        const QList<QPainterPath> now = forms(double(i) / steps);
        QCOMPARE(now.size(), 2);
        for (const QPainterPath &form : now) {
            QVERIFY(!form.isEmpty());
            QVERIFY2(QRectF(4, 4, 40, 40).contains(form.boundingRect()), qPrintable(QString::number(i)));
        }
        const QImage image = drawn(now);
        QVERIFY2(difference(last, image) < limit, qPrintable(QString::number(i)));
        last = image;
    }
}

void tst_PlayPause::frameChoosesTheForms()
{
    AnimatedIconFrame frame;
    frame.setSize(48);
    frame.setProgress(0.5);
    // the source's three paths, untouched
    QCOMPARE(frame.paths().size(), 3);
    const QStringList source = frame.paths();
    // one path of both halves, which lie over each other here
    const auto path = [](const QList<QPainterPath> &forms) {
        return PlayPause::svgPath(forms[0], 48) + u' ' + PlayPause::svgPath(forms[1], 48);
    };
    frame.setRounded(true);
    QCOMPARE(frame.paths(), QStringList({ path(PlayPause::roundedTurn(0.5)) }));
    QCOMPARE(frame.opacities(), QList<qreal>({ 1.0 }));
    frame.setIcon(AnimatedIcons::PlayPauseMorph);
    QCOMPARE(frame.paths(), QStringList({ path(PlayPause::roundedMorph(0.5)) }));
    frame.setRounded(false);
    QCOMPARE(frame.paths(), QStringList({ path(PlayPause::morph(0.5)) }));
    frame.setIcon(AnimatedIcons::PlayPause);
    QCOMPARE(frame.paths(), source);
}

QTEST_MAIN(tst_PlayPause)
#include "tst_playpause.moc"
