// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtTest
import Material3

// Outline as a type: its defaults, the corner radii that follow radius, and that it has no
// draw call while it draws nothing. Its pixels are tested in tst_outline.cpp, its coverage
// as numbers in tst_outlinecoverage.cpp.
TestCase {
    id: testCase

    // a window of its own, so that the effect's visible is its own and not that of a
    // test case outside of any window
    component Scene: Window {
        property alias outline: outlineItem

        width: 160
        height: 80
        visible: true

        Outline {
            id: outlineItem

            x: 20.3
            y: 20
            width: 120
            height: 40
        }
    }

    Component {
        id: sceneComponent

        Scene {}
    }

    function createOutline(): Outline {
        const scene = createTemporaryObject(sceneComponent, testCase) as Scene;
        verify(scene);
        return scene.outline;
    }

    // The ShaderEffect that draws: the item's one child
    function effectOf(outline: Outline): Item {
        compare(outline.children.length, 1);
        return outline.children[0];
    }

    name: "Outline"
    when: windowShown
    width: 200
    height: 120

    function test_defaults() {
        const outline = createOutline();
        // BorderSide's width (flutter: painting/borders.dart:71) and the outline color
        compare(outline.strokeWidth, 1);
        verify(Qt.colorEqual(outline.color, outline.Theme.colorScheme.outline));
        compare(outline.radius, 0);
        compare(outline.gapStart, 0);
        compare(outline.gapExtent, 0);
    }

    function test_cornerRadiiFollowRadius() {
        const outline = createOutline();
        outline.radius = 6;
        compare(outline.topLeftRadius, 6);
        compare(outline.topRightRadius, 6);
        compare(outline.bottomLeftRadius, 6);
        compare(outline.bottomRightRadius, 6);
        outline.bottomRightRadius = 2;
        outline.radius = 8;
        compare(outline.topLeftRadius, 8);
        compare(outline.bottomRightRadius, 2);
    }

    function test_colorFollowsTheTheme() {
        const outline = createOutline();
        outline.Theme.brightness = Theme.Light;
        // a copy: a color read from a property follows the property
        const light = outline.color.toString();
        outline.Theme.brightness = Theme.Dark;
        verify(!Qt.colorEqual(outline.color, light));
        verify(Qt.colorEqual(outline.color, outline.Theme.colorScheme.outline));
    }

    function test_noDrawCallWhileNothingIsDrawn() {
        const outline = createOutline();
        const effect = effectOf(outline);
        verify(effect.visible);
        // a width of 0 draws nothing (the source's hairline is a named deviation)
        outline.strokeWidth = 0;
        verify(!effect.visible);
        outline.strokeWidth = 1.5;
        verify(effect.visible);
        // a transparent color draws nothing; a translucent one draws
        outline.color = "transparent";
        verify(!effect.visible);
        outline.color = Qt.rgba(0.1, 0.1, 0.1, 0.12);
        verify(effect.visible);
        // an empty box draws nothing
        outline.width = 0;
        verify(!effect.visible);
    }

    function test_effectCoversTheBoxEdgePixels() {
        // the effect reaches past the box, so that the pixels the box's edge cuts through at
        // a fractional place get a fragment
        const outline = createOutline();
        const effect = effectOf(outline);
        verify(effect.x < 0 && effect.y < 0);
        verify(effect.width > outline.width + 1 && effect.height > outline.height + 1);
    }
}
