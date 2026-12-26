// SPDX-License-Identifier: BSD-3-Clause
#include "polygon/materialshapeborder.h"
#include "polygon/materialshapes.h"

#include <QtTest/QSignalSpy>
#include <QtTest/QTest>

#include <cmath>

using Material3::CubicBezier;
using Material3::MaterialShapePath;
using Material3::MaterialShapes;
using Material3::Morph;
using Material3::RoundedPolygon;
using namespace Material3::MaterialShapeBorder;

// A shape in the rectangle of an item, by the source's rules (material_shape_border.dart):
// which curves a border between two shapes has, where they lie in a rectangle, which morphs
// are kept, and the path the item draws.
class tst_MaterialShapeBorder : public QObject
{
    Q_OBJECT

private slots:
    void curvesOfABorder();
    void inASquare();
    void squash_data();
    void squash();
    void noSize();
    void keepsTwentyMorphs();
    void pathOfSvg();
    void objectDefaults();
    void objectPath();
    void objectNotifies();
    void objectWaitsForItsProperties();
    void objectWarnsOnceOfNoShape();
};

namespace {

RoundedPolygon shape(MaterialShapes::Shape which)
{
    return MaterialShapes::polygon(which);
}

// The box of the anchors and the control points
Material3::ShapeBounds boxOf(const QList<CubicBezier> &cubics)
{
    Material3::ShapeBounds box = cubics.first().calculateApproximateBounds();
    for (const CubicBezier &cubic : cubics)
        box = box.expandedToInclude(cubic.calculateApproximateBounds());
    return box;
}

bool near(double a, double b, double tolerance = 1e-9)
{
    return std::abs(a - b) <= tolerance;
}

} // namespace

// material_shape_border.dart:93-108, 196-206
void tst_MaterialShapeBorder::curvesOfABorder()
{
    const RoundedPolygon heart = shape(MaterialShapes::Heart);
    const RoundedPolygon bun = shape(MaterialShapes::Bun);
    // the ends are the shapes themselves, not a morph cut into more curves
    QVERIFY(cubics(heart, bun, 0) == heart.cubics());
    QVERIFY(cubics(heart, bun, 1) == bun.cubics());
    // one shape: itself at every progress
    QVERIFY(cubics(heart, heart, 0.4) == heart.cubics());
    // between them the morph, also beyond its ends
    const Morph morph(heart, bun);
    QVERIFY(cubics(heart, bun, 0.4) == morph.toCubics(0.4));
    QVERIFY(cubics(heart, bun, 1.1) == morph.toCubics(1.1));
    QVERIFY(cubics(heart, bun, -0.1) == morph.toCubics(-0.1));
    QVERIFY(morph.cubicCount() > heart.cubics().size());
}

// material_shape_border.dart:379-397: the unit square becomes the rectangle
void tst_MaterialShapeBorder::inASquare()
{
    const QList<CubicBezier> unit { CubicBezier { 0, 0, 0.25, 0, 0.75, 0, 1, 0 },
                                    CubicBezier { 1, 0, 1, 0.5, 1, 0.5, 1, 1 } };
    const QList<CubicBezier> placed = cubicsInRect(unit, 0, 40, 40);
    QCOMPARE(placed.size(), 2);
    QVERIFY(placed[0] == (CubicBezier { 0, 0, 10, 0, 30, 0, 40, 0 }));
    QVERIFY(placed[1] == (CubicBezier { 40, 0, 40, 20, 40, 20, 40, 40 }));
    // the squash says nothing in a square
    QVERIFY(cubicsInRect(unit, 1, 40, 40) == placed);
}

void tst_MaterialShapeBorder::squash_data()
{
    QTest::addColumn<double>("width");
    QTest::addColumn<double>("height");
    QTest::addColumn<double>("squash");
    QTest::addColumn<double>("left");
    QTest::addColumn<double>("top");
    QTest::addColumn<double>("right");
    QTest::addColumn<double>("bottom");

    // a square of the shorter side in the middle (material_shape_border.dart:382-386, 390-391)
    QTest::newRow("wide, none") << 100.0 << 40.0 << 0.0 << 30.0 << 0.0 << 70.0 << 40.0;
    QTest::newRow("tall, none") << 40.0 << 100.0 << 0.0 << 0.0 << 30.0 << 40.0 << 70.0;
    // the sides of the rectangle
    QTest::newRow("wide, all") << 100.0 << 40.0 << 1.0 << 0.0 << 0.0 << 100.0 << 40.0;
    QTest::newRow("tall, all") << 40.0 << 100.0 << 1.0 << 0.0 << 0.0 << 40.0 << 100.0;
    // between them: 0.5 * 100 + 0.5 * 40 = 70 wide
    QTest::newRow("wide, half") << 100.0 << 40.0 << 0.5 << 15.0 << 0.0 << 85.0 << 40.0;
    QTest::newRow("tall, quarter") << 40.0 << 100.0 << 0.25 << 0.0 << 22.5 << 40.0 << 77.5;
}

void tst_MaterialShapeBorder::squash()
{
    QFETCH(double, width);
    QFETCH(double, height);
    QFETCH(double, squash);
    // the corners of the unit square
    const QList<CubicBezier> unit { CubicBezier::straightLine({ 0, 0 }, { 1, 0 }),
                                    CubicBezier::straightLine({ 1, 0 }, { 1, 1 }),
                                    CubicBezier::straightLine({ 1, 1 }, { 0, 1 }),
                                    CubicBezier::straightLine({ 0, 1 }, { 0, 0 }) };
    const Material3::ShapeBounds box = boxOf(cubicsInRect(unit, squash, width, height));
    QTEST(box.left, "left");
    QTEST(box.top, "top");
    QTEST(box.right, "right");
    QTEST(box.bottom, "bottom");
}

// material_shape_border.dart:375-377
void tst_MaterialShapeBorder::noSize()
{
    const QList<CubicBezier> circle = shape(MaterialShapes::Circle).cubics();
    QVERIFY(cubicsInRect(circle, 0, 0, 10).isEmpty());
    QVERIFY(cubicsInRect(circle, 0, 10, 0).isEmpty());
    QVERIFY(cubicsInRect(circle, 0, -5, 10).isEmpty());
    QVERIFY(svgPath({}).isEmpty());
}

// material_shape_border.dart:61-76, 453-486: the last twenty that were asked for
void tst_MaterialShapeBorder::keepsTwentyMorphs()
{
    QCOMPARE(morphCacheSize, 20);
    const RoundedPolygon circle = shape(MaterialShapes::Circle);
    const auto other = [](int i) {
        return shape(MaterialShapes::Shape(MaterialShapes::Square + i));
    };

    QVERIFY(!isMorphCached(circle, other(0)));
    const Morph first = morphBetween(circle, other(0));
    QVERIFY(first == Morph(circle, other(0)));
    QVERIFY(isMorphCached(circle, other(0)));
    // not the other way round
    QVERIFY(!isMorphCached(other(0), circle));

    for (int i = 1; i < 20; ++i)
        morphBetween(circle, other(i));
    for (int i = 0; i < 20; ++i)
        QVERIFY(isMorphCached(circle, other(i)));

    // asked for again, the first is the newest: the twenty-first drops the second
    morphBetween(circle, other(0));
    morphBetween(circle, other(20));
    QVERIFY(isMorphCached(circle, other(0)));
    QVERIFY(!isMorphCached(circle, other(1)));
    QVERIFY(isMorphCached(circle, other(2)));
    QVERIFY(isMorphCached(circle, other(20)));

    // a border between two shapes asks for its morph, and its ends do not
    QVERIFY(!isMorphCached(other(3), other(4)));
    cubics(other(3), other(4), 0);
    cubics(other(3), other(4), 1);
    QVERIFY(!isMorphCached(other(3), other(4)));
    cubics(other(3), other(4), 0.5);
    QVERIFY(isMorphCached(other(3), other(4)));
}

// shapes/cubic.dart:454-471, 492-494
void tst_MaterialShapeBorder::pathOfSvg()
{
    const QList<CubicBezier> two { CubicBezier { 0, 0, 0.25, 0, 0.75, 0, 1, 0 },
                                   CubicBezier { 1, 0, 1, 0.5, 0.5, 1, 0, 0 } };
    QCOMPARE(svgPath(two),
             QStringLiteral("M 0.000000 0.000000"
                            " C 0.250000 0.000000 0.750000 0.000000 1.000000 0.000000"
                            " C 1.000000 0.500000 0.500000 1.000000 0.000000 0.000000 Z"));
    // scaled, then moved
    QCOMPARE(svgPath(two, 10, 1, -2),
             QStringLiteral("M 1.000000 -2.000000"
                            " C 3.500000 -2.000000 8.500000 -2.000000 11.000000 -2.000000"
                            " C 11.000000 3.000000 6.000000 8.000000 1.000000 -2.000000 Z"));
}

void tst_MaterialShapeBorder::objectDefaults()
{
    MaterialShapePath path;
    QCOMPARE(path.shape(), int(MaterialShapes::Circle));
    QCOMPARE(path.endShape(), int(MaterialShapes::Circle));
    QCOMPARE(path.progress(), 0.0);
    QCOMPARE(path.squash(), 0.0); // material_shape_border.dart:30
    QVERIFY(path.path().isEmpty());
}

void tst_MaterialShapeBorder::objectPath()
{
    MaterialShapePath path;
    path.setWidth(100);
    path.setHeight(40);
    path.setShape(MaterialShapes::Heart);
    path.setEndShape(MaterialShapes::Heart);
    const RoundedPolygon heart = shape(MaterialShapes::Heart);
    QCOMPARE(path.path(), svgPath(cubicsInRect(heart.cubics(), 0, 100, 40)));

    path.setSquash(1);
    QCOMPARE(path.path(), svgPath(cubicsInRect(heart.cubics(), 1, 100, 40)));
    // within 0 and 1 (material_shape_border.dart:31, 95)
    path.setSquash(4);
    QCOMPARE(path.squash(), 1.0);
    path.setSquash(-1);
    QCOMPARE(path.squash(), 0.0);

    path.setEndShape(MaterialShapes::Bun);
    QCOMPARE(path.path(), svgPath(cubicsInRect(heart.cubics(), 0, 100, 40)));
    path.setProgress(0.5);
    const RoundedPolygon bun = shape(MaterialShapes::Bun);
    QCOMPARE(path.path(),
             svgPath(cubicsInRect(Morph(heart, bun).toCubics(0.5), 0, 100, 40)));
    path.setProgress(1);
    QCOMPARE(path.path(), svgPath(cubicsInRect(bun.cubics(), 0, 100, 40)));

    path.setHeight(0);
    QVERIFY(path.path().isEmpty());
}

void tst_MaterialShapeBorder::objectNotifies()
{
    MaterialShapePath path;
    QSignalSpy shapeSpy(&path, &MaterialShapePath::shapeChanged);
    QSignalSpy endShape(&path, &MaterialShapePath::endShapeChanged);
    QSignalSpy progress(&path, &MaterialShapePath::progressChanged);
    QSignalSpy squashSpy(&path, &MaterialShapePath::squashChanged);
    QSignalSpy width(&path, &MaterialShapePath::widthChanged);
    QSignalSpy height(&path, &MaterialShapePath::heightChanged);
    QSignalSpy changed(&path, &MaterialShapePath::pathChanged);

    path.setWidth(30);
    QCOMPARE(width.size(), 1);
    QCOMPARE(changed.size(), 0);
    path.setHeight(30);
    QCOMPARE(height.size(), 1);
    QCOMPARE(changed.size(), 1);
    path.setShape(MaterialShapes::Gem);
    QCOMPARE(shapeSpy.size(), 1);
    QCOMPARE(changed.size(), 2);
    path.setShape(MaterialShapes::Gem);
    QCOMPARE(shapeSpy.size(), 1);
    // the end shape draws nothing at the progress 0
    path.setEndShape(MaterialShapes::Fan);
    QCOMPARE(endShape.size(), 1);
    QCOMPARE(changed.size(), 2);
    path.setProgress(0.3);
    QCOMPARE(progress.size(), 1);
    QCOMPARE(changed.size(), 3);
    // nor the squash in a square
    path.setSquash(0.5);
    QCOMPARE(squashSpy.size(), 1);
    QCOMPARE(changed.size(), 3);
    path.setWidth(60);
    QCOMPARE(changed.size(), 4);
}

// Declared in QML, the object gets its properties one after the other; it makes one path,
// when it has all of them
void tst_MaterialShapeBorder::objectWaitsForItsProperties()
{
    MaterialShapePath path;
    QSignalSpy changed(&path, &MaterialShapePath::pathChanged);
    path.classBegin();
    path.setShape(MaterialShapes::Heart);
    path.setEndShape(MaterialShapes::Heart);
    path.setWidth(40);
    path.setHeight(40);
    QVERIFY(path.path().isEmpty());
    QCOMPARE(changed.size(), 0);

    path.componentComplete();
    QCOMPARE(changed.size(), 1);
    QCOMPARE(path.path(), svgPath(cubicsInRect(shape(MaterialShapes::Heart).cubics(), 0, 40, 40)));
    path.setWidth(60);
    QCOMPARE(changed.size(), 2);
}

// A number that is no shape is the circle, with a warning when it is set, and not with
// every path that is made of it, which is one for each frame of a morph
void tst_MaterialShapeBorder::objectWarnsOnceOfNoShape()
{
    MaterialShapePath path;
    path.setWidth(40);
    path.setHeight(40);
    const QString circle = path.path();
    QVERIFY(!circle.isEmpty());

    QTest::ignoreMessage(QtWarningMsg,
                         "Material3: MaterialShape: 99 is no shape of MaterialShapes");
    path.setShape(99);
    QTest::failOnWarning();
    QCOMPARE(path.path(), circle);
    path.setEndShape(MaterialShapes::Heart);
    for (int i = 1; i <= 10; ++i)
        path.setProgress(i / 10.0);
    path.setWidth(60);

    QTest::ignoreMessage(QtWarningMsg,
                         "Material3: MaterialShape: -1 is no shape of MaterialShapes");
    path.setEndShape(-1);
    path.setProgress(0.5);
    QCOMPARE(path.path(),
             svgPath(cubicsInRect(shape(MaterialShapes::Circle).cubics(), 0, 60, 40)));
}

QTEST_APPLESS_MAIN(tst_MaterialShapeBorder)
#include "tst_materialshapeborder.moc"
