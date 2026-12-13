// SPDX-License-Identifier: BSD-3-Clause
#include "scrollbar/scrollbargeometry.h"

#include <QtTest/QTest>

#include <cmath>
#include <limits>

using namespace Material3;

// The places and sizes of a scroll bar against what the original's ScrollbarPainter paints
// (flutter 3.47.9: widgets/scrollbar.dart), recorded by a program that gives it the same
// metrics.
class tst_ScrollbarGeometry : public QObject
{
    Q_OBJECT

private slots:
    void shapes();
    void painted_data();
    void painted();
    void nothingToScroll();
    void areas();
    void dragged();
    void paged();
    void colors();
};

static const Scrollbar::Shape desktop = Scrollbar::shape(Theme::MacOS);
static const Scrollbar::Shape android = Scrollbar::shape(Theme::Android);
static const Scrollbar::Shape ios = Scrollbar::shape(Theme::IOS);
static const Scrollbar::Shape iosDragged { 8.0, 4.0, 3.0, 3.0, 36.0, 8.0 };
static const Scrollbar::Shape desktopTrackHovered { 12.0, 8.0, 2.0, 0.0, 48.0, 18.0 };

void tst_ScrollbarGeometry::shapes()
{
    const Scrollbar::Shape pointer { 8.0, 8.0, 2.0, 0.0, 48.0, 18.0 };
    for (const auto platform : { Theme::MacOS, Theme::Windows, Theme::Linux, Theme::Fuchsia })
        QVERIFY(Scrollbar::shape(platform) == pointer);
    QVERIFY((android == Scrollbar::Shape { 4.0, 0.0, 0.0, 0.0, 48.0, 18.0 }));
    QVERIFY((ios == Scrollbar::Shape { 3.0, 1.5, 3.0, 3.0, 36.0, 8.0 }));
}

struct Painted
{
    const char *name;
    const Scrollbar::Shape &shape;
    QSizeF size;
    Qt::Edge edge;
    QMarginsF insets;
    double viewport;
    double content;
    double place;
    bool shown;
    QRectF track;
    QRectF thumb;
    QLineF border;
};

// clang-format off
static const Painted originals[] = {
    { "desktop start", desktop, { 12, 400 }, Qt::RightEdge, { 0, 0, 0, 0 }, 400, 1000, 0, true, { 0, 0, 12, 400 }, { 2, 0, 8, 160 }, { 0, 0, 0, 400 } },
    { "desktop middle", desktop, { 12, 400 }, Qt::RightEdge, { 0, 0, 0, 0 }, 400, 1000, 250, true, { 0, 0, 12, 400 }, { 2, 100, 8, 160 }, { 0, 0, 0, 400 } },
    { "desktop end", desktop, { 12, 400 }, Qt::RightEdge, { 0, 0, 0, 0 }, 400, 1000, 600, true, { 0, 0, 12, 400 }, { 2, 240, 8, 160 }, { 0, 0, 0, 400 } },
    { "desktop long list", desktop, { 12, 400 }, Qt::RightEdge, { 0, 0, 0, 0 }, 400, 40000, 12345.5, true, { 0, 0, 12, 400 }, { 2, 109.737777778, 8, 48 }, { 0, 0, 0, 400 } },
    { "desktop past the start", desktop, { 12, 400 }, Qt::RightEdge, { 0, 0, 0, 0 }, 400, 1000, -30, true, { 0, 0, 12, 400 }, { 2, 0, 8, 148 }, { 0, 0, 0, 400 } },
    { "desktop far past the start", desktop, { 12, 400 }, Qt::RightEdge, { 0, 0, 0, 0 }, 400, 1000, -200, true, { 0, 0, 12, 400 }, { 2, 0, 8, 80 }, { 0, 0, 0, 400 } },
    { "desktop past the end", desktop, { 12, 400 }, Qt::RightEdge, { 0, 0, 0, 0 }, 400, 1000, 625, true, { 0, 0, 12, 400 }, { 2, 250, 8, 150 }, { 0, 0, 0, 400 } },
    { "desktop long list past the start", desktop, { 12, 400 }, Qt::RightEdge, { 0, 0, 0, 0 }, 400, 40000, -37, true, { 0, 0, 12, 400 }, { 2, 0, 8, 25.8 }, { 0, 0, 0, 400 } },
    { "desktop long list past the end", desktop, { 12, 400 }, Qt::RightEdge, { 0, 0, 0, 0 }, 400, 40000, 39637, true, { 0, 0, 12, 400 }, { 2, 374.2, 8, 25.8 }, { 0, 0, 0, 400 } },
    { "desktop long list far past the end", desktop, { 12, 400 }, Qt::RightEdge, { 0, 0, 0, 0 }, 400, 40000, 39700, true, { 0, 0, 12, 400 }, { 2, 382, 8, 18 }, { 0, 0, 0, 400 } },
    { "desktop wholly past the end", desktop, { 12, 400 }, Qt::RightEdge, { 0, 0, 0, 0 }, 400, 40000, 40100, true, { 0, 0, 12, 400 }, { 2, 382, 8, 18 }, { 0, 0, 0, 400 } },
    { "desktop insets", desktop, { 12, 400 }, Qt::RightEdge, { 5, 59, 7, 34 }, 400, 1000, 250, true, { -7, 59, 12, 307 }, { -5, 143.619625138, 8, 103.912899669 }, { -7, 59, -7, 366 } },
    { "desktop insets past the end", desktop, { 12, 400 }, Qt::RightEdge, { 5, 59, 7, 34 }, 400, 1000, 640, true, { -7, 59, 12, 307 }, { -5, 275.626240353, 8, 90.373759647 }, { -7, 59, -7, 366 } },
    { "desktop short view", desktop, { 12, 30 }, Qt::RightEdge, { 0, 0, 0, 0 }, 30, 300, 100, true, { 0, 0, 12, 30 }, { 2, 0, 8, 30 }, { 0, 0, 0, 30 } },
    { "desktop fits", desktop, { 12, 400 }, Qt::RightEdge, { 0, 0, 0, 0 }, 400, 400, 0, false, { 0, 0, 0, 0 }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 } },
    { "desktop no room", desktop, { 12, 6 }, Qt::RightEdge, { 0, 6, 0, 0 }, 6, 300, 100, false, { 0, 0, 0, 0 }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 } },
    { "desktop upwards", desktop, { 12, 400 }, Qt::RightEdge, { 0, 0, 0, 0 }, 400, 1000, 250, true, { 0, 0, 12, 400 }, { 2, 100, 8, 160 }, { 0, 0, 0, 400 } },
    { "desktop upwards past the start", desktop, { 12, 400 }, Qt::RightEdge, { 0, 0, 0, 0 }, 400, 1000, -30, true, { 0, 0, 12, 400 }, { 2, 0, 8, 148 }, { 0, 0, 0, 400 } },
    { "desktop left", desktop, { 12, 400 }, Qt::LeftEdge, { 5, 59, 7, 34 }, 400, 1000, 250, true, { 5, 59, 12, 307 }, { 7, 143.619625138, 8, 103.912899669 }, { 17, 59, 17, 366 } },
    { "desktop bottom", desktop, { 400, 12 }, Qt::BottomEdge, { 5, 59, 7, 34 }, 400, 1000, 250, true, { 5, -34, 388, 12 }, { 103.178137652, -32, 152.372469636, 8 }, { 5, -34, 393, -34 } },
    { "desktop top", desktop, { 400, 12 }, Qt::TopEdge, { 5, 59, 7, 34 }, 400, 1000, 250, true, { 5, 59, 388, 12 }, { 103.178137652, 61, 152.372469636, 8 }, { 5, 71, 393, 71 } },
    { "desktop barely scrolls", desktop, { 12, 400 }, Qt::RightEdge, { 0, 0, 0, 0 }, 400, 400.5, 0.25, true, { 0, 0, 12, 400 }, { 2, 0.24968789, 8, 399.50062422 }, { 0, 0, 0, 400 } },
    { "android start", android, { 4, 400 }, Qt::RightEdge, { 0, 0, 0, 0 }, 400, 1000, 0, true, { 0, 0, 4, 400 }, { 0, 0, 4, 160 }, { 0, 0, 0, 400 } },
    { "android middle", android, { 4, 400 }, Qt::RightEdge, { 0, 0, 0, 0 }, 400, 1000, 250, true, { 0, 0, 4, 400 }, { 0, 100, 4, 160 }, { 0, 0, 0, 400 } },
    { "android end", android, { 4, 400 }, Qt::RightEdge, { 0, 0, 0, 0 }, 400, 1000, 600, true, { 0, 0, 4, 400 }, { 0, 240, 4, 160 }, { 0, 0, 0, 400 } },
    { "android long list", android, { 4, 400 }, Qt::RightEdge, { 0, 0, 0, 0 }, 400, 40000, 12345.5, true, { 0, 0, 4, 400 }, { 0, 109.737777778, 4, 48 }, { 0, 0, 0, 400 } },
    { "android past the start", android, { 4, 400 }, Qt::RightEdge, { 0, 0, 0, 0 }, 400, 1000, -30, true, { 0, 0, 4, 400 }, { 0, 0, 4, 148 }, { 0, 0, 0, 400 } },
    { "android far past the start", android, { 4, 400 }, Qt::RightEdge, { 0, 0, 0, 0 }, 400, 1000, -200, true, { 0, 0, 4, 400 }, { 0, 0, 4, 80 }, { 0, 0, 0, 400 } },
    { "android past the end", android, { 4, 400 }, Qt::RightEdge, { 0, 0, 0, 0 }, 400, 1000, 625, true, { 0, 0, 4, 400 }, { 0, 250, 4, 150 }, { 0, 0, 0, 400 } },
    { "android long list past the start", android, { 4, 400 }, Qt::RightEdge, { 0, 0, 0, 0 }, 400, 40000, -37, true, { 0, 0, 4, 400 }, { 0, 0, 4, 25.8 }, { 0, 0, 0, 400 } },
    { "android long list past the end", android, { 4, 400 }, Qt::RightEdge, { 0, 0, 0, 0 }, 400, 40000, 39637, true, { 0, 0, 4, 400 }, { 0, 374.2, 4, 25.8 }, { 0, 0, 0, 400 } },
    { "android long list far past the end", android, { 4, 400 }, Qt::RightEdge, { 0, 0, 0, 0 }, 400, 40000, 39700, true, { 0, 0, 4, 400 }, { 0, 382, 4, 18 }, { 0, 0, 0, 400 } },
    { "android wholly past the end", android, { 4, 400 }, Qt::RightEdge, { 0, 0, 0, 0 }, 400, 40000, 40100, true, { 0, 0, 4, 400 }, { 0, 382, 4, 18 }, { 0, 0, 0, 400 } },
    { "android insets", android, { 4, 400 }, Qt::RightEdge, { 5, 59, 7, 34 }, 400, 1000, 250, true, { -7, 59, 4, 307 }, { -7, 143.619625138, 4, 103.912899669 }, { -7, 59, -7, 366 } },
    { "android insets past the end", android, { 4, 400 }, Qt::RightEdge, { 5, 59, 7, 34 }, 400, 1000, 640, true, { -7, 59, 4, 307 }, { -7, 275.626240353, 4, 90.373759647 }, { -7, 59, -7, 366 } },
    { "android short view", android, { 4, 30 }, Qt::RightEdge, { 0, 0, 0, 0 }, 30, 300, 100, true, { 0, 0, 4, 30 }, { 0, 0, 4, 30 }, { 0, 0, 0, 30 } },
    { "android fits", android, { 4, 400 }, Qt::RightEdge, { 0, 0, 0, 0 }, 400, 400, 0, false, { 0, 0, 0, 0 }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 } },
    { "android no room", android, { 4, 6 }, Qt::RightEdge, { 0, 6, 0, 0 }, 6, 300, 100, false, { 0, 0, 0, 0 }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 } },
    { "android upwards", android, { 4, 400 }, Qt::RightEdge, { 0, 0, 0, 0 }, 400, 1000, 250, true, { 0, 0, 4, 400 }, { 0, 100, 4, 160 }, { 0, 0, 0, 400 } },
    { "android upwards past the start", android, { 4, 400 }, Qt::RightEdge, { 0, 0, 0, 0 }, 400, 1000, -30, true, { 0, 0, 4, 400 }, { 0, 0, 4, 148 }, { 0, 0, 0, 400 } },
    { "android left", android, { 4, 400 }, Qt::LeftEdge, { 5, 59, 7, 34 }, 400, 1000, 250, true, { 5, 59, 4, 307 }, { 5, 143.619625138, 4, 103.912899669 }, { 9, 59, 9, 366 } },
    { "android bottom", android, { 400, 4 }, Qt::BottomEdge, { 5, 59, 7, 34 }, 400, 1000, 250, true, { 5, -34, 388, 4 }, { 103.178137652, -34, 152.372469636, 4 }, { 5, -34, 393, -34 } },
    { "android top", android, { 400, 4 }, Qt::TopEdge, { 5, 59, 7, 34 }, 400, 1000, 250, true, { 5, 59, 388, 4 }, { 103.178137652, 59, 152.372469636, 4 }, { 5, 63, 393, 63 } },
    { "android barely scrolls", android, { 4, 400 }, Qt::RightEdge, { 0, 0, 0, 0 }, 400, 400.5, 0.25, true, { 0, 0, 4, 400 }, { 0, 0.24968789, 4, 399.50062422 }, { 0, 0, 0, 400 } },
    { "ios start", ios, { 9, 400 }, Qt::RightEdge, { 0, 0, 0, 0 }, 400, 1000, 0, true, { 0, 0, 9, 400 }, { 3, 3, 3, 157.6 }, { 0, 0, 0, 400 } },
    { "ios middle", ios, { 9, 400 }, Qt::RightEdge, { 0, 0, 0, 0 }, 400, 1000, 250, true, { 0, 0, 9, 400 }, { 3, 101.5, 3, 157.6 }, { 0, 0, 0, 400 } },
    { "ios end", ios, { 9, 400 }, Qt::RightEdge, { 0, 0, 0, 0 }, 400, 1000, 600, true, { 0, 0, 9, 400 }, { 3, 239.4, 3, 157.6 }, { 0, 0, 0, 400 } },
    { "ios long list", ios, { 9, 400 }, Qt::RightEdge, { 0, 0, 0, 0 }, 400, 40000, 12345.5, true, { 0, 0, 9, 400 }, { 3, 114.608308081, 3, 36 }, { 0, 0, 0, 400 } },
    { "ios past the start", ios, { 9, 400 }, Qt::RightEdge, { 0, 0, 0, 0 }, 400, 1000, -30, true, { 0, 0, 9, 400 }, { 3, 3, 3, 145.78 }, { 0, 0, 0, 400 } },
    { "ios far past the start", ios, { 9, 400 }, Qt::RightEdge, { 0, 0, 0, 0 }, 400, 1000, -200, true, { 0, 0, 9, 400 }, { 3, 3, 3, 78.8 }, { 0, 0, 0, 400 } },
    { "ios past the end", ios, { 9, 400 }, Qt::RightEdge, { 0, 0, 0, 0 }, 400, 1000, 625, true, { 0, 0, 9, 400 }, { 3, 249.25, 3, 147.75 }, { 0, 0, 0, 400 } },
    { "ios long list past the start", ios, { 9, 400 }, Qt::RightEdge, { 0, 0, 0, 0 }, 400, 40000, -37, true, { 0, 0, 9, 400 }, { 3, 3, 3, 19.35 }, { 0, 0, 0, 400 } },
    { "ios long list past the end", ios, { 9, 400 }, Qt::RightEdge, { 0, 0, 0, 0 }, 400, 40000, 39637, true, { 0, 0, 9, 400 }, { 3, 377.65, 3, 19.35 }, { 0, 0, 0, 400 } },
    { "ios long list far past the end", ios, { 9, 400 }, Qt::RightEdge, { 0, 0, 0, 0 }, 400, 40000, 39700, true, { 0, 0, 9, 400 }, { 3, 389, 3, 8 }, { 0, 0, 0, 400 } },
    { "ios wholly past the end", ios, { 9, 400 }, Qt::RightEdge, { 0, 0, 0, 0 }, 400, 40000, 40100, true, { 0, 0, 9, 400 }, { 3, 389, 3, 8 }, { 0, 0, 0, 400 } },
    { "ios insets", ios, { 9, 400 }, Qt::RightEdge, { 5, 59, 7, 34 }, 400, 1000, 250, true, { -7, 59, 9, 307 }, { -4, 144.965821389, 3, 101.882028666 }, { -7, 59, -7, 366 } },
    { "ios insets past the end", ios, { 9, 400 }, Qt::RightEdge, { 5, 59, 7, 34 }, 400, 1000, 640, true, { -7, 59, 9, 307 }, { -4, 274.392502756, 3, 88.607497244 }, { -7, 59, -7, 366 } },
    { "ios short view", ios, { 9, 30 }, Qt::RightEdge, { 0, 0, 0, 0 }, 30, 300, 100, true, { 0, 0, 9, 30 }, { 3, 3, 3, 24 }, { 0, 0, 0, 30 } },
    { "ios fits", ios, { 9, 400 }, Qt::RightEdge, { 0, 0, 0, 0 }, 400, 400, 0, false, { 0, 0, 0, 0 }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 } },
    { "ios no room", ios, { 9, 6 }, Qt::RightEdge, { 0, 6, 0, 0 }, 6, 300, 100, false, { 0, 0, 0, 0 }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 } },
    { "ios upwards", ios, { 9, 400 }, Qt::RightEdge, { 0, 0, 0, 0 }, 400, 1000, 250, true, { 0, 0, 9, 400 }, { 3, 101.5, 3, 157.6 }, { 0, 0, 0, 400 } },
    { "ios upwards past the start", ios, { 9, 400 }, Qt::RightEdge, { 0, 0, 0, 0 }, 400, 1000, -30, true, { 0, 0, 9, 400 }, { 3, 3, 3, 145.78 }, { 0, 0, 0, 400 } },
    { "ios left", ios, { 9, 400 }, Qt::LeftEdge, { 5, 59, 7, 34 }, 400, 1000, 250, true, { 5, 59, 9, 307 }, { 8, 144.965821389, 3, 101.882028666 }, { 14, 59, 14, 366 } },
    { "ios bottom", ios, { 400, 9 }, Qt::BottomEdge, { 5, 59, 7, 34 }, 400, 1000, 250, true, { 5, -34, 388, 9 }, { 104.659919028, -31, 150.016194332, 3 }, { 5, -34, 393, -34 } },
    { "ios top", ios, { 400, 9 }, Qt::TopEdge, { 5, 59, 7, 34 }, 400, 1000, 250, true, { 5, 59, 388, 9 }, { 104.659919028, 62, 150.016194332, 3 }, { 5, 68, 393, 68 } },
    { "ios barely scrolls", ios, { 9, 400 }, Qt::RightEdge, { 0, 0, 0, 0 }, 400, 400.5, 0.25, true, { 0, 0, 9, 400 }, { 3, 3.245942572, 3, 393.508114856 }, { 0, 0, 0, 400 } },
    { "thick thumb in its item", iosDragged, { 9, 400 }, Qt::RightEdge, { 0, 0, 0, 0 }, 400, 1000, 250, true, { -5, 0, 14, 400 }, { -2, 101.5, 8, 157.6 }, { -5, 0, -5, 400 } },
    { "thick thumb at the left", iosDragged, { 9, 400 }, Qt::LeftEdge, { 0, 0, 0, 0 }, 400, 1000, 250, true, { 0, 0, 14, 400 }, { 3, 101.5, 8, 157.6 }, { 14, 0, 14, 400 } },
    { "wide thumb in its item", desktopTrackHovered, { 12, 400 }, Qt::RightEdge, { 0, 0, 0, 0 }, 400, 1000, 250, true, { -4, 0, 16, 400 }, { -2, 100, 12, 160 }, { -4, 0, -4, 400 } },
    { "wide thumb at the bottom", desktopTrackHovered, { 400, 12 }, Qt::BottomEdge, { 0, 0, 0, 0 }, 400, 1000, 250, true, { 0, -4, 400, 16 }, { 100, -2, 160, 12 }, { 0, -4, 400, -4 } },
};
// clang-format on

void tst_ScrollbarGeometry::painted_data()
{
    QTest::addColumn<int>("row");
    for (int i = 0; i < int(std::size(originals)); ++i)
        QTest::newRow(originals[i].name) << i;
}

static bool same(double a, double b)
{
    return std::abs(a - b) < 1e-6;
}

static bool same(const QRectF &a, const QRectF &b)
{
    return same(a.x(), b.x()) && same(a.y(), b.y()) && same(a.width(), b.width())
            && same(a.height(), b.height());
}

void tst_ScrollbarGeometry::painted()
{
    QFETCH(const int, row);
    const Painted &original = originals[row];
    const Scrollbar::Geometry geometry =
            Scrollbar::geometry(original.size, original.edge, original.insets,
                                { original.viewport, original.content, original.place },
                                original.shape);
    QCOMPARE(geometry.shown, original.shown);
    if (!original.shown)
        return;
    if (!same(geometry.track, original.track) || !same(geometry.thumb, original.thumb)) {
        qWarning() << geometry.track << geometry.thumb << "instead of" << original.track
                   << original.thumb;
        QFAIL("another place or size");
    }
    QVERIFY(same(QRectF(geometry.border.p1(), geometry.border.p2()),
                 QRectF(original.border.p1(), original.border.p2())));
    const bool vertical = original.edge == Qt::LeftEdge || original.edge == Qt::RightEdge;
    const double length = vertical ? geometry.thumb.height() : geometry.thumb.width();
    const double insets = vertical ? original.insets.top() + original.insets.bottom()
                                   : original.insets.left() + original.insets.right();
    QVERIFY(same(geometry.travel + length,
                 original.viewport - insets - 2 * original.shape.mainAxisMargin));
    QVERIFY(geometry.offset >= 0.0 && geometry.offset <= geometry.travel);
}

void tst_ScrollbarGeometry::nothingToScroll()
{
    const auto shown = [](const Scrollbar::Metrics &metrics) {
        return Scrollbar::geometry({ 12, 400 }, Qt::RightEdge, {}, metrics, desktop).shown;
    };
    QVERIFY(shown({ 400, 1000, 0 }));
    QVERIFY(!shown({ 400, 400, 0 }));
    QVERIFY(!shown({ 400, 100, 0 }));
    QVERIFY(!shown({ 400, 0, 0 }));
    QVERIFY(!shown({ 0, 1000, 0 }));
    QVERIFY(!shown({ 400, std::numeric_limits<double>::infinity(), 0 }));
    QVERIFY(!shown({ 400, 1000, std::numeric_limits<double>::quiet_NaN() }));
}

void tst_ScrollbarGeometry::areas()
{
    const auto geometry = Scrollbar::geometry({ 12, 400 }, Qt::RightEdge, {}, { 400, 1000, 250 },
                                              desktop);
    // the thumb is at 2, 100, 8 x 160
    QCOMPARE(Scrollbar::touchArea(geometry.thumb), QRectF(-18, 100, 48, 160));
    QCOMPARE(Scrollbar::hoverArea(geometry), QRectF(-18, 0, 48, 400));
    QCOMPARE(Scrollbar::touchArea(QRectF(0, 0, 3, 8)), QRectF(-22.5, -20, 48, 48));
}

void tst_ScrollbarGeometry::dragged()
{
    const Scrollbar::Metrics metrics { 400, 1000, 250 };
    const auto geometry = Scrollbar::geometry({ 12, 400 }, Qt::RightEdge, {}, metrics, desktop);
    // 240 of the thumb for 600 of the list
    const Scrollbar::Drag drag { 150, 150, geometry.offset };
    QCOMPARE(Scrollbar::draggedPlace(geometry, metrics, drag, 150), 250.0);
    QCOMPARE(Scrollbar::draggedPlace(geometry, metrics, drag, 190), 350.0);
    QCOMPARE(Scrollbar::draggedPlace(geometry, metrics, drag, 110), 150.0);
    QCOMPARE(Scrollbar::draggedPlace(geometry, metrics, drag, 1000), 600.0);
    QCOMPARE(Scrollbar::draggedPlace(geometry, metrics, drag, -1000), 0.0);
    // the list is further than the way down would lead: on from the last move, at 160
    const Scrollbar::Drag behind { 150, 160, 20 };
    QCOMPARE(Scrollbar::draggedPlace(geometry, metrics, behind, 164), 260.0);
    QCOMPARE(Scrollbar::draggedPlace(geometry, metrics, behind, 164, false), 85.0);
}

void tst_ScrollbarGeometry::paged()
{
    QCOMPARE(Scrollbar::pagedPlace({ 400, 1000, 100 }, true), 420.0);
    QCOMPARE(Scrollbar::pagedPlace({ 400, 1000, 420 }, true), 600.0);
    QCOMPARE(Scrollbar::pagedPlace({ 400, 1000, 420 }, false), 100.0);
    QCOMPARE(Scrollbar::pagedPlace({ 400, 1000, 100 }, false), 0.0);
}

// The colors the original's painter has (a widget test), alpha and all
void tst_ScrollbarGeometry::colors()
{
    const ColorScheme light = ColorScheme::light();
    const ColorScheme dark = ColorScheme::dark();
    const auto thumb = [&](Theme::Platform platform, bool isDark, double hover, bool dragged,
                           bool track) {
        return Scrollbar::thumbColor(platform, isDark ? dark : light, isDark, hover, dragged,
                                     track);
    };
    const auto compare = [](const QColor &color, int red, int green, int blue, double alpha) {
        return color.red() == red && color.green() == green && color.blue() == blue
                && std::abs(color.alphaF() - alpha) < 0.002;
    };
    QVERIFY(compare(thumb(Theme::MacOS, false, 0, false, false), 0x1d, 0x1b, 0x20, 0.1));
    QVERIFY(compare(thumb(Theme::MacOS, false, 0.5, false, false), 0x1d, 0x1b, 0x20, 0.3));
    QVERIFY(compare(thumb(Theme::MacOS, false, 1, false, false), 0x1d, 0x1b, 0x20, 0.5));
    QVERIFY(compare(thumb(Theme::MacOS, false, 1, true, false), 0x1d, 0x1b, 0x20, 0.6));
    QVERIFY(compare(thumb(Theme::MacOS, false, 0, false, true), 0x1d, 0x1b, 0x20, 0.5));
    QVERIFY(compare(thumb(Theme::MacOS, true, 0, false, false), 0xe6, 0xe0, 0xe9, 0.3));
    QVERIFY(compare(thumb(Theme::MacOS, true, 1, false, false), 0xe6, 0xe0, 0xe9, 0.65));
    QVERIFY(compare(thumb(Theme::MacOS, true, 1, true, true), 0xe6, 0xe0, 0xe9, 0.75));
    QVERIFY(compare(thumb(Theme::Android, false, 0, false, false), 0xbc, 0xbc, 0xbc, 1));
    QVERIFY(compare(thumb(Theme::Android, true, 0, false, false), 0xcc, 0xcc, 0xcc, 1));
    QVERIFY(compare(thumb(Theme::Android, false, 1, false, false), 0x1d, 0x1b, 0x20, 0.5));
    QCOMPARE(thumb(Theme::IOS, false, 1, true, true), QColor(0, 0, 0, 0x59));
    QCOMPARE(thumb(Theme::IOS, true, 0, false, false), QColor(255, 255, 255, 0x80));
    QVERIFY(compare(Scrollbar::trackColor(light, false), 0x1d, 0x1b, 0x20, 0.03));
    QVERIFY(compare(Scrollbar::trackColor(dark, true), 0xe6, 0xe0, 0xe9, 0.05));
    QVERIFY(compare(Scrollbar::trackBorderColor(light, false), 0x1d, 0x1b, 0x20, 0.1));
    QVERIFY(compare(Scrollbar::trackBorderColor(dark, true), 0xe6, 0xe0, 0xe9, 0.25));
}

QTEST_APPLESS_MAIN(tst_ScrollbarGeometry)

#include "tst_scrollbargeometry.moc"
