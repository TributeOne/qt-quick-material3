// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Shapes
import QtTest
import Material3
import "../pixels.js" as Pixels

// MaterialShape as QML uses it: a shape of MaterialShapes filled with a color in the box of
// the item, on its way to another shape, and squashed. Where its curves lie is tested in
// tst_materialshapeborder.cpp, the shapes against the original in tst_roundedpolygon.cpp.
TestCase {
    id: testCase

    component Scene: Rectangle {
        property alias shape: shapeItem

        width: 120
        height: 80
        color: "#ffffff"

        MaterialShape {
            id: shapeItem

            width: 40
            height: 40
            color: "#ff0000"
        }
    }

    function createScene(): Scene {
        return createTemporaryObject(sceneComponent, testCase.parent) as Scene;
    }

    // Its outline, a path of SVG
    function pathOf(item: MaterialShape): string {
        const shapePath = (item.children[0] as Shape).data[0] as ShapePath;
        return (shapePath.pathElements[0] as PathSvg).path;
    }

    function colorAt(scene: Scene, x: real, y: real): color {
        return Pixels.at(grabImage(scene), scene, x, y);
    }

    function test_defaults() {
        const scene = createScene();
        const shape = scene.shape;
        compare(shape.shape, MaterialShapes.Circle);
        compare(shape.endShape, MaterialShapes.Circle);
        compare(shape.progress, 0);
        compare(shape.squash, 0); // material_shape_border.dart:30
        compare(shape.color, "#ff0000");
        // no size of its own: a border has the size of what it is on
        compare(shape.implicitWidth, 0);
        compare(shape.implicitHeight, 0);
        verify(testCase.pathOf(shape).startsWith("M "));
    }

    // material_shapes.dart:376-412
    function test_namesOfTheShapes() {
        compare(MaterialShapes.Circle, 0);
        compare(MaterialShapes.Square, 1);
        compare(MaterialShapes.SoftBurst, 24);
        compare(MaterialShapes.Heart, 34);
    }

    function test_drawsTheShape() {
        const scene = createScene();
        const shape = scene.shape;
        waitForRendering(scene);
        // a circle of 40: its middle, and not the corner of its box
        compare(colorAt(scene, 20, 20), "#ff0000");
        compare(colorAt(scene, 2, 2), "#ffffff");
        compare(colorAt(scene, 37, 37), "#ffffff");
        // a square with rounded corners reaches nearer to the corner
        shape.shape = MaterialShapes.Square;
        waitForRendering(scene);
        compare(colorAt(scene, 5, 5), "#ff0000");
        shape.color = "#0000ff";
        waitForRendering(scene);
        compare(colorAt(scene, 20, 20), "#0000ff");
    }

    // material_shape_border.dart:93-108: on its way to another shape
    function test_morphs() {
        const scene = createScene();
        const shape = scene.shape;
        const circle = testCase.pathOf(shape);
        // the end shape follows the shape until it is set
        shape.shape = MaterialShapes.Square;
        compare(shape.endShape, MaterialShapes.Square);
        const square = testCase.pathOf(shape);
        verify(square !== circle);

        shape.shape = MaterialShapes.Circle;
        shape.endShape = MaterialShapes.Square;
        compare(testCase.pathOf(shape), circle);
        shape.progress = 1;
        compare(testCase.pathOf(shape), square);
        shape.progress = 0.5;
        const halfway = testCase.pathOf(shape);
        verify(halfway !== circle);
        verify(halfway !== square);
        waitForRendering(scene);
        compare(colorAt(scene, 20, 20), "#ff0000");
        // between the circle, which is not there, and the square, which is
        compare(colorAt(scene, 2, 2), "#ffffff");
    }

    // The source's Path fills what its outline winds around, whichever way and however
    // often (PathFillType.nonZero, the default: flutter 3.47.9:
    // engine/src/flutter/lib/ui/painting.dart:2785, and nothing in the shapes sets another).
    // Far beyond the ends of a morph an outline can cross itself; where it lies twice over
    // itself there is no hole. From the bun to the puffy at -0.5, on 200 by 200: around
    // (46, 99).
    function test_fillsWhereTheOutlineLiesOverItself() {
        const scene = createTemporaryObject(largeComponent, testCase.parent) as Scene;
        const shape = scene.shape;
        const shapePath = (shape.children[0] as Shape).data[0] as ShapePath;
        compare(shapePath.fillRule, ShapePath.WindingFill);
        waitForRendering(scene);
        for (const x of [44, 46, 48]) {
            for (const y of [97, 99, 101])
                compare(colorAt(scene, x, y), "#ff0000");
        }
        // the corner of the box is outside either way
        compare(colorAt(scene, 2, 2), "#ffffff");
    }

    // material_shape_border.dart:379-391: a square of the shorter side in the middle, or
    // with the squash the sides of the item
    function test_squash() {
        const scene = createScene();
        const shape = scene.shape;
        shape.shape = MaterialShapes.Square;
        shape.width = 100;
        waitForRendering(scene);
        compare(colorAt(scene, 50, 20), "#ff0000");
        compare(colorAt(scene, 20, 20), "#ffffff");
        compare(colorAt(scene, 80, 20), "#ffffff");
        shape.squash = 1;
        waitForRendering(scene);
        compare(colorAt(scene, 20, 20), "#ff0000");
        compare(colorAt(scene, 80, 20), "#ff0000");
    }

    Component {
        id: sceneComponent

        Scene {}
    }

    Component {
        id: largeComponent

        Scene {
            width: 200
            height: 200
            shape.width: 200
            shape.height: 200
            shape.shape: MaterialShapes.Bun
            shape.endShape: MaterialShapes.Puffy
            shape.progress: -0.5
        }
    }
}
