// SPDX-License-Identifier: BSD-3-Clause
#include "carousel/carouselgeometry.h"

#include <QtTest/QTest>

#include <cmath>
#include <limits>

using Material3::CarouselGeometry;

// Where the items of a CarouselView lie, against the source: seen() are the places that the
// CarouselView of material_ui 1.14.0 gave its items in a view of 800 at these scroll positions,
// read from their render boxes (Flutter 3.47.9). The lines named are those of carousel.dart.
class tst_CarouselGeometry : public QObject
{
    Q_OBJECT

private slots:
    void seen_data();
    void seen();
    void maxPosition();
    void infinite();
    void infiniteWeights();
    void nothingToShow();
    void tiny();
    void positionOf();
    void positionToRestOn();
    void itemAfter();
};

struct Seen
{
    int item;
    double place;
    double extent;
};

struct Row
{
    const char *name;
    QList<int> weights;
    double itemExtent;
    double shrinkExtent;
    bool consumeMaxWeight;
    int count;
    double position;
    int leadingItem;
    QList<Seen> seen;
};

static const QList<Row> &rows()
{
    static const QList<Row> all {
        { "fixed 250, 0", {  }, 250, 0, true, 10, 0, 0,
          { { 0, 0, 250 }, { 1, 250, 250 }, { 2, 500, 250 }, { 3, 750, 50 } } },
        { "fixed 250, 40", {  }, 250, 0, true, 10, 40, 0,
          { { 0, 0, 210 }, { 1, 210, 250 }, { 2, 460, 250 }, { 3, 710, 90 } } },
        { "fixed 250, 50", {  }, 250, 0, true, 10, 50, 0,
          { { 0, 0, 200 }, { 1, 200, 250 }, { 2, 450, 250 }, { 3, 700, 100 } } },
        { "fixed 250, 199", {  }, 250, 0, true, 10, 199, 0,
          { { 0, 0, 51 }, { 1, 51, 250 }, { 2, 301, 250 }, { 3, 551, 249 } } },
        { "fixed 250, 249", {  }, 250, 0, true, 10, 249, 0,
          { { 0, -49, 50 }, { 1, 1, 250 }, { 2, 251, 250 }, { 3, 501, 250 }, { 4, 751, 50 } } },
        { "fixed 250, 250", {  }, 250, 0, true, 10, 250, 1,
          { { 1, 0, 250 }, { 2, 250, 250 }, { 3, 500, 250 }, { 4, 750, 50 } } },
        { "fixed 250, 625", {  }, 250, 0, true, 10, 625, 2,
          { { 2, 0, 125 }, { 3, 125, 250 }, { 4, 375, 250 }, { 5, 625, 175 } } },
        { "fixed 250, 1650", {  }, 250, 0, true, 10, 1650, 6,
          { { 6, 0, 100 }, { 7, 100, 250 }, { 8, 350, 250 }, { 9, 600, 200 } } },
        { "fixed 250, 1700", {  }, 250, 0, true, 10, 1700, 6,
          { { 6, 0, 50 }, { 7, 50, 250 }, { 8, 300, 250 }, { 9, 550, 250 } } },
        { "fixed 250, -30", {  }, 250, 0, true, 10, -30, 0,
          { { 0, 30, 250 }, { 1, 280, 250 }, { 2, 530, 250 }, { 3, 780, 20 } } },
        { "fixed 250, 1730", {  }, 250, 0, true, 10, 1730, 6,
          { { 6, -30, 50 }, { 7, 20, 250 }, { 8, 270, 250 }, { 9, 520, 250 } } },
        { "fixed 350, shrink 300, 0", {  }, 350, 300, true, 10, 0, 0,
          { { 0, 0, 350 }, { 1, 350, 350 }, { 2, 700, 300 } } },
        { "fixed 350, shrink 300, 50", {  }, 350, 300, true, 10, 50, 0,
          { { 0, 0, 300 }, { 1, 300, 350 }, { 2, 650, 300 } } },
        { "fixed 350, shrink 300, 100", {  }, 350, 300, true, 10, 100, 0,
          { { 0, -50, 300 }, { 1, 250, 350 }, { 2, 600, 300 } } },
        { "fixed 350, shrink 300, 340", {  }, 350, 300, true, 10, 340, 0,
          { { 0, -290, 300 }, { 1, 10, 350 }, { 2, 360, 350 }, { 3, 710, 300 } } },
        { "fixed 350, shrink 300, 700", {  }, 350, 300, true, 10, 700, 2,
          { { 2, 0, 350 }, { 3, 350, 350 }, { 4, 700, 300 } } },
        { "fixed 300, shrink 200, 0", {  }, 300, 200, true, 5, 0, 0,
          { { 0, 0, 300 }, { 1, 300, 300 }, { 2, 600, 200 } } },
        { "fixed 300, shrink 200, 90", {  }, 300, 200, true, 5, 90, 0,
          { { 0, 0, 210 }, { 1, 210, 300 }, { 2, 510, 290 } } },
        { "fixed 300, shrink 200, 150", {  }, 300, 200, true, 5, 150, 0,
          { { 0, -50, 200 }, { 1, 150, 300 }, { 2, 450, 300 }, { 3, 750, 200 } } },
        { "fixed 300, shrink 200, 299", {  }, 300, 200, true, 5, 299, 0,
          { { 0, -199, 200 }, { 1, 1, 300 }, { 2, 301, 300 }, { 3, 601, 200 } } },
        { "fixed 300, shrink 200, 700", {  }, 300, 200, true, 5, 700, 2,
          { { 2, 0, 200 }, { 3, 200, 300 }, { 4, 500, 300 } } },
        { "fixed, longer than the view, 0", {  }, 2000, 0, true, 3, 0, 0,
          { { 0, 0, 800 } } },
        { "fixed, longer than the view, 400", {  }, 2000, 0, true, 3, 400, 0,
          { { 0, 0, 400 }, { 1, 400, 400 } } },
        { "fixed, longer than the view, 1600", {  }, 2000, 0, true, 3, 1600, 2,
          { { 2, 0, 800 } } },
        { "fixed, two items, 0", {  }, 200, 0, true, 2, 0, 0,
          { { 0, 0, 200 }, { 1, 200, 200 } } },
        { "4 3 2 1, 0", { 4, 3, 2, 1 }, 0, 0, true, 10, 0, 0,
          { { 0, 0, 320 }, { 1, 320, 240 }, { 2, 560, 160 }, { 3, 720, 80 } } },
        { "4 3 2 1, 100", { 4, 3, 2, 1 }, 0, 0, true, 10, 100, 0,
          { { 0, 0, 220 }, { 1, 220, 265 }, { 2, 485, 185 }, { 3, 670, 105 }, { 4, 775, 25 } } },
        { "4 3 2 1, 320", { 4, 3, 2, 1 }, 0, 0, true, 10, 320, 1,
          { { 1, 0, 320 }, { 2, 320, 240 }, { 3, 560, 160 }, { 4, 720, 80 } } },
        { "4 3 2 1, 2000", { 4, 3, 2, 1 }, 0, 0, true, 10, 2000, 6,
          { { 6, 0, 240 }, { 7, 240, 260 }, { 8, 500, 180 }, { 9, 680, 100 } } },
        { "4 3 2 1, 2880", { 4, 3, 2, 1 }, 0, 0, true, 10, 2880, 9,
          { { 9, 0, 320 } } },
        { "4 3 2 1, -25", { 4, 3, 2, 1 }, 0, 0, true, 10, -25, 0,
          { { 0, 25, 320 }, { 1, 345, 240 }, { 2, 585, 160 }, { 3, 745, 80 } } },
        { "1 2 4 2 1, 0", { 1, 2, 4, 2, 1 }, 0, 0, true, 10, 0, 0,
          { { 0, 240, 320 }, { 1, 560, 160 }, { 2, 720, 80 } } },
        { "1 2 4 2 1, 40", { 1, 2, 4, 2, 1 }, 0, 0, true, 10, 40, 0,
          { { 0, 160, 240 }, { 1, 400, 240 }, { 2, 640, 120 }, { 3, 760, 40 } } },
        { "1 2 4 2 1, 80", { 1, 2, 4, 2, 1 }, 0, 0, true, 10, 80, 0,
          { { 0, 80, 160 }, { 1, 240, 320 }, { 2, 560, 160 }, { 3, 720, 80 } } },
        { "1 2 4 2 1, 160", { 1, 2, 4, 2, 1 }, 0, 0, true, 10, 160, 0,
          { { 0, 0, 80 }, { 1, 80, 160 }, { 2, 240, 320 }, { 3, 560, 160 }, { 4, 720, 80 } } },
        { "1 2 4 2 1, 400", { 1, 2, 4, 2, 1 }, 0, 0, true, 10, 400, 3,
          { { 3, 0, 80 }, { 4, 80, 160 }, { 5, 240, 320 }, { 6, 560, 160 }, { 7, 720, 80 } } },
        { "1 2 4 2 1, 700", { 1, 2, 4, 2, 1 }, 0, 0, true, 10, 700, 6,
          { { 6, 0, 20 }, { 7, 20, 100 }, { 8, 120, 200 }, { 9, 320, 280 } } },
        { "1 2 4 2 1, 720", { 1, 2, 4, 2, 1 }, 0, 0, true, 10, 720, 7,
          { { 7, 0, 80 }, { 8, 80, 160 }, { 9, 240, 320 } } },
        { "1 2 4 2 1, -20", { 1, 2, 4, 2, 1 }, 0, 0, true, 10, -20, 0,
          { { 0, 260, 320 }, { 1, 580, 160 }, { 2, 740, 80 } } },
        { "1 2 4 2 1, shrink 30, 200", { 1, 2, 4, 2, 1 }, 0, 30, true, 10, 200, 0,
          { { 0, 0, 40 }, { 1, 40, 120 }, { 2, 160, 240 }, { 3, 400, 240 }, { 4, 640, 120 },
            { 5, 760, 40 } } },
        { "1 2 4 2 1, shrink 30, 220", { 1, 2, 4, 2, 1 }, 0, 30, true, 10, 220, 0,
          { { 0, -10, 30 }, { 1, 20, 100 }, { 2, 120, 200 }, { 3, 320, 280 }, { 4, 600, 140 },
            { 5, 740, 60 } } },
        { "1 2 4 2 1, shrink 30, 235", { 1, 2, 4, 2, 1 }, 0, 30, true, 10, 235, 0,
          { { 0, -25, 30 }, { 1, 5, 85 }, { 2, 90, 170 }, { 3, 260, 310 }, { 4, 570, 155 }, { 5,
            725, 75 } } },
        { "1 2 4 2 1, shrink 200, 200", { 1, 2, 4, 2, 1 }, 0, 200, true, 10, 200, 0,
          { { 0, -40, 80 }, { 1, 40, 120 }, { 2, 160, 240 }, { 3, 400, 240 }, { 4, 640, 120 },
            { 5, 760, 80 } } },
        { "1 2 4 2 1, shrink 200, 220", { 1, 2, 4, 2, 1 }, 0, 200, true, 10, 220, 0,
          { { 0, -60, 80 }, { 1, 20, 100 }, { 2, 120, 200 }, { 3, 320, 280 }, { 4, 600, 140 },
            { 5, 740, 80 } } },
        { "1 2 4 2 1, not consumed, 0", { 1, 2, 4, 2, 1 }, 0, 0, false, 10, 0, 0,
          { { 0, 0, 80 }, { 1, 80, 160 }, { 2, 240, 320 }, { 3, 560, 160 }, { 4, 720, 80 } } },
        { "1 2 4 2 1, not consumed, 40", { 1, 2, 4, 2, 1 }, 0, 0, false, 10, 40, 0,
          { { 0, 0, 40 }, { 1, 40, 120 }, { 2, 160, 240 }, { 3, 400, 240 }, { 4, 640, 120 },
            { 5, 760, 40 } } },
        { "1 2 4 2 1, not consumed, 400", { 1, 2, 4, 2, 1 }, 0, 0, false, 10, 400, 5,
          { { 5, 0, 80 }, { 6, 80, 160 }, { 7, 240, 320 }, { 8, 560, 160 }, { 9, 720, 80 } } },
        { "1 8 1, 0", { 1, 8, 1 }, 0, 0, true, 10, 0, 0,
          { { 0, 80, 640 }, { 1, 720, 80 } } },
        { "1 8 1, 24", { 1, 8, 1 }, 0, 0, true, 10, 24, 0,
          { { 0, 56, 472 }, { 1, 528, 248 }, { 2, 776, 24 } } },
        { "1 8 1, 400", { 1, 8, 1 }, 0, 0, true, 10, 400, 4,
          { { 4, 0, 80 }, { 5, 80, 640 }, { 6, 720, 80 } } },
        { "1 8 1, 720", { 1, 8, 1 }, 0, 0, true, 10, 720, 8,
          { { 8, 0, 80 }, { 9, 80, 640 } } },
        { "7 1, three items, 0", { 7, 1 }, 0, 0, true, 3, 0, 0,
          { { 0, 0, 700 }, { 1, 700, 100 } } },
        { "7 1, three items, 350", { 7, 1 }, 0, 0, true, 3, 350, 0,
          { { 0, 0, 350 }, { 1, 350, 400 }, { 2, 750, 50 } } },
        { "7 1, three items, 1400", { 7, 1 }, 0, 0, true, 3, 1400, 2,
          { { 2, 0, 700 } } },
        { "1 7, not consumed, 0", { 1, 7 }, 0, 0, false, 5, 0, 0,
          { { 0, 0, 100 }, { 1, 100, 700 } } },
        { "1 7, not consumed, 50", { 1, 7 }, 0, 0, false, 5, 50, 0,
          { { 0, 0, 50 }, { 1, 50, 400 }, { 2, 450, 350 } } },
        { "1 7, not consumed, 300", { 1, 7 }, 0, 0, false, 5, 300, 3,
          { { 3, 0, 100 }, { 4, 100, 700 } } },
        // more than one largest weight: the last item comes to the last of them
        { "3 3 3 2 1, the end", { 3, 3, 3, 2, 1 }, 0, 0, true, 10, 1400, 7,
          { { 7, 0, 200 }, { 8, 200, 200 }, { 9, 400, 200 } } },
        { "1 1, the end", { 1, 1 }, 0, 0, true, 10, 3200, 8,
          { { 8, 0, 400 }, { 9, 400, 400 } } },
        { "3 3 1, the end", { 3, 3, 1 }, 0, 0, true, 10, 19200.0 / 7, 8,
          { { 8, 0, 2400.0 / 7 }, { 9, 2400.0 / 7, 2400.0 / 7 } } },
        { "2 2 2, the end", { 2, 2, 2 }, 0, 0, true, 10, 5600.0 / 3, 7,
          { { 7, 0, 800.0 / 3 }, { 8, 800.0 / 3, 800.0 / 3 }, { 9, 1600.0 / 3, 800.0 / 3 } } },
        { "1 2 1 2 1, the end", { 1, 2, 1, 2, 1 }, 0, 0, true, 10, 800, 6,
          { { 6, 0, 800.0 / 7 }, { 7, 800.0 / 7, 1600.0 / 7 }, { 8, 2400.0 / 7, 800.0 / 7 },
            { 9, 3200.0 / 7, 1600.0 / 7 } } },
    };
    return all;
}

static CarouselGeometry fixed(int count, double extent)
{
    CarouselGeometry geometry;
    geometry.viewport = 800;
    geometry.count = count;
    geometry.itemExtent = extent;
    return geometry;
}

static CarouselGeometry weighted(int count, const QList<int> &weights)
{
    CarouselGeometry geometry = fixed(count, 0);
    geometry.weights = weights;
    return geometry;
}

static bool near(double a, double b)
{
    return std::abs(a - b) < 0.0002;
}

void tst_CarouselGeometry::seen_data()
{
    QTest::addColumn<int>("index");
    for (qsizetype i = 0; i < rows().size(); ++i)
        QTest::newRow(rows().at(i).name) << int(i);
}

void tst_CarouselGeometry::seen()
{
    QFETCH(int, index);
    const Row &row = rows().at(index);
    CarouselGeometry geometry = weighted(row.count, row.weights);
    geometry.itemExtent = row.itemExtent;
    geometry.shrinkExtent = row.shrinkExtent;
    geometry.consumeMaxWeight = row.consumeMaxWeight;

    CarouselGeometry::Places places;
    geometry.place(row.position, places);
    QStringList found;
    for (const CarouselGeometry::Place &place : places) {
        found.append(QStringLiteral("%1: %2 %3").arg(place.number).arg(place.offset)
                             .arg(place.extent));
    }
    QVERIFY2(places.size() == row.seen.size(), qPrintable(found.join(u", ")));
    for (qsizetype i = 0; i < places.size(); ++i) {
        const Seen &seen = row.seen.at(i);
        QVERIFY2(places.at(i).number == seen.item && near(places.at(i).offset, seen.place)
                         && near(places.at(i).extent, seen.extent),
                 qPrintable(found.join(u", ")));
    }
    QCOMPARE(geometry.leadingItem(row.position), row.leadingItem);
}

// The maximum at rest there: that of the render object while it moves is an estimate
void tst_CarouselGeometry::maxPosition()
{
    QCOMPARE(fixed(10, 250).maxPosition(), 1700.0);
    QCOMPARE(fixed(3, 2000).maxPosition(), 1600.0);
    QCOMPARE(fixed(2, 200).maxPosition(), 0.0);
    QCOMPARE(weighted(10, { 4, 3, 2, 1 }).maxPosition(), 2880.0);
    QCOMPARE(weighted(10, { 1, 2, 4, 2, 1 }).maxPosition(), 720.0);
    QCOMPARE(weighted(3, { 7, 1 }).maxPosition(), 1400.0);
    // more than one largest weight (:1393-1401)
    QCOMPARE(weighted(10, { 3, 3, 3, 2, 1 }).maxPosition(), 1400.0);
    QCOMPARE(weighted(10, { 1, 1 }).maxPosition(), 3200.0);
    QVERIFY(near(weighted(10, { 3, 3, 1 }).maxPosition(), 2742.8571));
    QVERIFY(near(weighted(10, { 2, 2, 2 }).maxPosition(), 1866.6667));
    QVERIFY(near(weighted(10, { 1, 2, 1, 2, 1 }).maxPosition(), 800.0));
    QCOMPARE(weighted(2, { 2, 2, 2 }).maxPosition(), 0.0);
    CarouselGeometry last = weighted(10, { 1, 2, 4, 2, 1 });
    last.consumeMaxWeight = false;
    QCOMPARE(last.maxPosition(), 400.0);
    last.count = 3;
    QCOMPARE(last.maxPosition(), 0.0);
    last = weighted(10, { 3, 3, 3, 2, 1 });
    last.consumeMaxWeight = false;
    QCOMPARE(last.maxPosition(), 1000.0);
}

// Three items of 200 in 800: the first one is there twice (carousel_test.dart:2007)
void tst_CarouselGeometry::infinite()
{
    CarouselGeometry geometry = fixed(3, 200);
    geometry.infinite = true;
    CarouselGeometry::Places places;
    geometry.place(600, places);
    QCOMPARE(places.size(), 4);
    QList<int> items;
    for (const CarouselGeometry::Place &place : places)
        items.append(geometry.itemOf(place.number));
    QCOMPARE(items, (QList<int> { 0, 1, 2, 0 }));
    QCOMPARE(places.at(3).offset, 600.0);
    QCOMPARE(geometry.leadingItem(800), 1);
    QCOMPARE(geometry.itemOf(-1), 2);
}

void tst_CarouselGeometry::infiniteWeights()
{
    CarouselGeometry geometry = weighted(5, { 1, 8, 1 });
    geometry.infinite = true;
    CarouselGeometry::Places places;
    // one cycle and a half item further
    geometry.place(440, places);
    QCOMPARE(places.size(), 4);
    double end = 0;
    for (const CarouselGeometry::Place &place : places) {
        QVERIFY(near(place.offset, end));
        end = place.offset + place.extent;
    }
    QVERIFY(near(end, 800));
    QCOMPARE(geometry.itemOf(places.at(0).number), 4);
}

void tst_CarouselGeometry::nothingToShow()
{
    CarouselGeometry::Places places;
    for (const CarouselGeometry &geometry : { fixed(0, 200), fixed(5, 0), CarouselGeometry() }) {
        geometry.place(100, places);
        QVERIFY(places.isEmpty());
        QCOMPARE(geometry.maxPosition(), 0.0);
        QCOMPARE(geometry.positionOf(2, 0), 0.0);
        QCOMPARE(geometry.positionToRestOn(100, 0, 20), 0.0);
    }
    // one item at a time (carousel_test.dart:1498)
    fixed(5, std::numeric_limits<double>::infinity()).place(0, places);
    QCOMPARE(places.size(), 1);
    QCOMPARE(places.at(0).extent, 800.0);
}

// A view that is full has no further item of no extent, however many there are
void tst_CarouselGeometry::tiny()
{
    CarouselGeometry::Places places;
    for (int i = 0; i <= 700; ++i) {
        const double position = i * 0.37;
        weighted(100000, { 3, 7, 1 }).place(position, places);
        QVERIFY2(places.size() <= 4, qPrintable(QString::number(position)));
        weighted(100000, { 3, 7, 1 }).place(-position, places);
        QVERIFY2(places.size() <= 4, qPrintable(QString::number(-position)));
        fixed(100000, 251.3).place(position, places);
        QVERIFY2(places.size() <= 5, qPrintable(QString::number(position)));
    }
}

void tst_CarouselGeometry::positionOf()
{
    QCOMPARE(fixed(10, 250).positionOf(3, 0), 750.0);
    QCOMPARE(fixed(10, 250).positionOf(-3, 0), 0.0);
    // the end comes first
    QCOMPARE(fixed(10, 250).positionOf(20, 0), 1700.0);
    CarouselGeometry geometry = weighted(10, { 1, 8, 1 });
    QCOMPARE(geometry.positionOf(4, 0), 320.0);
    geometry.consumeMaxWeight = false;
    QCOMPARE(geometry.positionOf(4, 0), 240.0);
    QCOMPARE(geometry.positionOf(0, 0), 0.0);
    // always on, also to the one just behind (:2047)
    geometry = fixed(5, 200);
    geometry.infinite = true;
    QCOMPARE(geometry.positionOf(3, 2000), 2600.0);
    QCOMPARE(geometry.positionOf(1, 2400), 3200.0);
    QCOMPARE(geometry.positionOf(2, 2400), 2400.0);
}

void tst_CarouselGeometry::positionToRestOn()
{
    const CarouselGeometry geometry = fixed(8, 300);
    QCOMPARE(geometry.positionToRestOn(149, 0, 20), 0.0);
    QCOMPARE(geometry.positionToRestOn(151, 0, 20), 300.0);
    QCOMPARE(geometry.positionToRestOn(100, 19, 20), 0.0);
    QCOMPARE(geometry.positionToRestOn(100, 600, 20), 300.0);
    QCOMPARE(geometry.positionToRestOn(590, -600, 20), 300.0);
    QCOMPARE(geometry.positionToRestOn(1550, 600, 20), 1600.0);
    QCOMPARE(geometry.positionToRestOn(10, -600, 20), 0.0);
}

// The item on the largest weight stays there (:1755)
void tst_CarouselGeometry::itemAfter()
{
    CarouselGeometry before = weighted(10, { 1, 8, 1 });
    CarouselGeometry after = weighted(10, { 1, 2, 4, 2, 1 });
    QCOMPARE(CarouselGeometry::itemAfter(3.5, before, after), 3.5);
    after.consumeMaxWeight = false;
    QCOMPARE(CarouselGeometry::itemAfter(3.5, before, after), 1.5);
    before.consumeMaxWeight = false;
    QCOMPARE(CarouselGeometry::itemAfter(3.5, before, after), 2.5);
    QCOMPARE(CarouselGeometry::itemAfter(0, before, after), 0.0);
    QCOMPARE(CarouselGeometry::itemAfter(3.5, fixed(9, 100), fixed(9, 200)), 3.5);
}

QTEST_APPLESS_MAIN(tst_CarouselGeometry)

#include "tst_carouselgeometry.moc"
