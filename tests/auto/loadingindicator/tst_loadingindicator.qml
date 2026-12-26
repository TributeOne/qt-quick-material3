// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Shapes
import QtTest
import Material3
import "../pixels.js" as Pixels

// LoadingIndicator as QML uses it: the defaults of the source, the boxes of its parts, its
// colors in both themes and both levels, the value through from and to, what it tells
// assistive technology, and that it stands still while nobody sees it. The numbers of its
// shapes and of its motion are tested against the original in
// tst_loadingindicatormotion.cpp.
TestCase {
    id: testCase

    // The reference scenes loading_indicator/*: a box of 96 by 96 with the indicator in its
    // middle (tools/golden/lib/scenes/loading_indicator.dart)
    component Scene: Rectangle {
        property alias indicator: indicatorItem

        width: 96
        height: 96
        color: "#ffffff"
        Theme.brightness: Theme.Light

        LoadingIndicator {
            id: indicatorItem

            anchors.centerIn: parent
            anchors.alignWhenCentered: false
        }
    }

    function createScene(): Scene {
        return createTemporaryObject(sceneComponent, testCase.parent) as Scene;
    }

    function rectOf(scene: Item, part: Item): rect {
        return part.mapToItem(scene, Qt.rect(0, 0, part.width, part.height));
    }

    // The container of a contained indicator
    function containerOf(indicator: LoadingIndicator): Rectangle {
        return indicator.background as Rectangle;
    }

    // The shape as it is drawn: the first child of the active indicator's box, turned
    function shapeOf(indicator: LoadingIndicator): Shape {
        return indicator.indicatorItem.children[0] as Shape;
    }

    function turnOf(indicator: LoadingIndicator): real {
        return testCase.shapeOf(indicator).rotation;
    }

    function turned(indicator: LoadingIndicator, from: real): bool {
        return testCase.shapeOf(indicator).rotation !== from;
    }

    // Its outline, a path of SVG
    function pathOf(indicator: LoadingIndicator): string {
        const shapePath = testCase.shapeOf(indicator).data[0] as ShapePath;
        return (shapePath.pathElements[0] as PathSvg).path;
    }

    function test_defaults() {
        const scene = createScene();
        const indicator = scene.indicator;
        // generated/loading_indicator_defaults_m3e.g.dart:20
        compare(indicator.implicitWidth, 48);
        compare(indicator.implicitHeight, 48);
        compare(indicator.width, 48);
        compare(indicator.height, 48);
        verify(!indicator.contained);
        // generated/loading_indicator_defaults_m3e.g.dart:17
        compare(indicator.color, scene.Theme.colorScheme.primary);
        compare(indicator.polygons.length, 0);
        // Qt's ProgressBar
        compare(indicator.value, 0);
        compare(indicator.from, 0);
        compare(indicator.to, 1);
        verify(!indicator.indeterminate);
        // no container (loading_indicator.dart:528)
        verify(!indicator.background.visible);
        // the active indicator: 38 of 48, in the middle
        // (generated/loading_indicator_defaults_m3e.g.dart:24, loading_indicator.dart:587-592)
        compare(indicator.indicatorItem.width, 38);
        compare(indicator.indicatorItem.height, 38);
        compare(rectOf(scene, indicator.indicatorItem), Qt.rect(29, 29, 38, 38));
        compare(turnOf(indicator), 0);
    }

    // generated/loading_indicator_defaults_m3e.g.dart:17, 35, 38
    function test_colorsFollowTheTheme() {
        const scene = createScene();
        const indicator = scene.indicator;
        compare(indicator.color, "#6750a4");
        indicator.contained = true;
        compare(indicator.color, "#4f378b");
        compare(indicator.containerColor, "#eaddff");
        compare(indicator.color, scene.Theme.colorScheme.onPrimaryContainer);
        compare(indicator.containerColor, scene.Theme.colorScheme.primaryContainer);
        scene.Theme.brightness = Theme.Dark;
        compare(indicator.color, scene.Theme.colorScheme.onPrimaryContainer);
        compare(indicator.containerColor, scene.Theme.colorScheme.primaryContainer);
        compare(indicator.color, "#eaddff");
        compare(indicator.containerColor, "#4f378b");
        indicator.contained = false;
        compare(indicator.color, "#d0bcff");
    }

    // The source has one set of defaults, those of Material 3 Expressive, whatever the
    // variant of the theme (loading_indicator.dart:513-515): the indicator is the same in
    // both levels
    function test_bothLevels() {
        const scene = createScene();
        const indicator = scene.indicator;
        const path = testCase.pathOf(indicator);
        for (const level of [Theme.Material3, Theme.Material3Expressive]) {
            scene.Theme.styleVariant = level;
            compare(indicator.width, 48);
            compare(indicator.height, 48);
            compare(indicator.indicatorItem.width, 38);
            compare(indicator.color, "#6750a4");
            compare(testCase.pathOf(indicator), path);
            indicator.contained = true;
            compare(indicator.color, "#4f378b");
            compare(indicator.containerColor, "#eaddff");
            compare(testCase.containerOf(indicator).radius, 24);
            indicator.contained = false;
        }
    }

    // loading_indicator.dart:528-536, generated/loading_indicator_defaults_m3e.g.dart:29
    function test_contained() {
        const scene = createScene();
        const indicator = scene.indicator;
        indicator.contained = true;
        verify(indicator.background.visible);
        compare(rectOf(scene, indicator.background), Qt.rect(24, 24, 48, 48));
        // a StadiumBorder: a circle at the default size
        compare(testCase.containerOf(indicator).radius, 24);
        compare(testCase.containerOf(indicator).color, scene.Theme.colorScheme.primaryContainer);
        // the active indicator is where it is without the container
        compare(rectOf(scene, indicator.indicatorItem), Qt.rect(29, 29, 38, 38));
        indicator.containerColor = "#00ff00";
        compare(testCase.containerOf(indicator).color, "#00ff00");

        // not a square: the container fills it, its ends half circles, and the shape keeps
        // its share of the shorter side in the middle (loading_indicator.dart:587-592)
        indicator.anchors.centerIn = undefined;
        indicator.x = 0;
        indicator.y = 0;
        indicator.width = 96;
        indicator.height = 64;
        compare(indicator.background.width, 96);
        compare(indicator.background.height, 64);
        compare(testCase.containerOf(indicator).radius, 32);
        const side = 64 * 38 / 48;
        fuzzyCompare(indicator.indicatorItem.width, side, 1e-9);
        fuzzyCompare(indicator.indicatorItem.height, side, 1e-9);
        fuzzyCompare(indicator.indicatorItem.x, (96 - side) / 2, 1e-9);
        fuzzyCompare(indicator.indicatorItem.y, (64 - side) / 2, 1e-9);
    }

    // loading_indicator.dart:313: half a turn against the clock over the range
    function test_determinateValues_data() {
        return [
            {
                tag: "0",
                value: 0,
                turn: 0
            },
            {
                tag: "0.25",
                value: 0.25,
                turn: -45
            },
            {
                tag: "0.5",
                value: 0.5,
                turn: -90
            },
            {
                tag: "1",
                value: 1,
                turn: -180
            },
            // clamped (loading_indicator.dart:285)
            {
                tag: "beyond",
                value: 7,
                turn: -180
            }
        ];
    }

    function test_determinateValues(data) {
        const scene = createScene();
        const indicator = scene.indicator;
        const atRest = testCase.pathOf(indicator);
        indicator.value = data.value;
        fuzzyCompare(turnOf(indicator), data.turn, 1e-9);
        // the circle on its way to the soft burst (loading_indicator.dart:262-270)
        compare(testCase.pathOf(indicator) !== atRest, data.value !== 0);
    }

    function test_valueThroughFromAndTo() {
        const scene = createScene();
        const indicator = scene.indicator;
        indicator.from = 10;
        indicator.to = 30;
        indicator.value = 15;
        fuzzyCompare(turnOf(indicator), -45, 1e-9);
        indicator.value = 30;
        fuzzyCompare(turnOf(indicator), -180, 1e-9);
    }

    function colorAt(scene: Scene, x: real, y: real): color {
        return Pixels.at(grabImage(scene), scene, x, y);
    }

    // The shape is drawn in its color around the middle of the indicator, and the container
    // below it
    function test_drawsTheShape() {
        const scene = createScene();
        const indicator = scene.indicator;
        indicator.color = "#ff0000";
        indicator.containerColor = "#00ff00";
        waitForRendering(scene);
        compare(colorAt(scene, 48, 48), "#ff0000");
        // 12 from the middle: inside the circle of 32.9 across
        compare(colorAt(scene, 60, 48), "#ff0000");
        // outside the active indicator, 38 across: nothing without a container
        compare(colorAt(scene, 27, 48), "#ffffff");
        compare(colorAt(scene, 48, 69), "#ffffff");
        indicator.contained = true;
        waitForRendering(scene);
        compare(colorAt(scene, 48, 48), "#ff0000");
        compare(colorAt(scene, 27, 48), "#00ff00");
        compare(colorAt(scene, 48, 69), "#00ff00");
        // the corner of its box is outside of the circle
        compare(colorAt(scene, 25, 25), "#ffffff");
        // another shape: the triangle, its tip at the top, about 33 wide and 29 high around
        // the middle. 8 above the middle it is no 8 wide, so 10 to either side of that is
        // free, where the circle was; 10 below the middle it is some 28 wide.
        indicator.contained = false;
        indicator.polygons = [MaterialShapes.Triangle, MaterialShapes.Square];
        waitForRendering(scene);
        compare(colorAt(scene, 48, 48), "#ff0000");
        compare(colorAt(scene, 38, 40), "#ffffff");
        compare(colorAt(scene, 58, 40), "#ffffff");
        compare(colorAt(scene, 38, 58), "#ff0000");
        compare(colorAt(scene, 58, 58), "#ff0000");
        // and the circle is back with the default shapes
        indicator.polygons = [];
        waitForRendering(scene);
        compare(colorAt(scene, 38, 40), "#ff0000");
        compare(colorAt(scene, 58, 40), "#ff0000");
    }

    // What lies inside the outline is filled, also where an outline lies over itself: the
    // source's Path fills by PathFillType.nonZero (flutter 3.47.9:
    // engine/src/flutter/lib/ui/painting.dart:2785)
    function test_fillRule() {
        const scene = createScene();
        const shapePath = testCase.shapeOf(scene.indicator).data[0] as ShapePath;
        compare(shapePath.fillRule, ShapePath.WindingFill);
    }

    function test_polygons() {
        const scene = createScene();
        const indicator = scene.indicator;
        const defaults = testCase.pathOf(indicator);
        indicator.polygons = [MaterialShapes.Heart, MaterialShapes.Bun, MaterialShapes.Gem];
        verify(testCase.pathOf(indicator) !== defaults);
        const hearts = testCase.pathOf(indicator);
        // the value 1 of three shapes is the last of them
        indicator.value = 1;
        verify(testCase.pathOf(indicator) !== hearts);
        indicator.value = 0;
        compare(testCase.pathOf(indicator), hearts);
        indicator.polygons = [];
        compare(testCase.pathOf(indicator), defaults);
    }

    // loading_indicator.dart:541-547: a progress bar with a value, a spinner without one. Qt
    // has no role of a spinner; as the other progress indicators, it is then an indicator.
    // What a screen reader gets of it, the role, the name and the value with its range, is
    // asked of Qt's accessibility in tst_loadingindicatoranimation.cpp.
    function test_accessibility() {
        const scene = createScene();
        const indicator = scene.indicator;
        compare(indicator.Accessible.role, Accessible.ProgressBar);
        indicator.indeterminate = true;
        compare(indicator.Accessible.role, Accessible.Indicator);
        indicator.indeterminate = false;
        compare(indicator.Accessible.role, Accessible.ProgressBar);
        // contained or not, the same
        indicator.contained = true;
        compare(indicator.Accessible.role, Accessible.ProgressBar);
        // no name of its own: the source's semanticsLabel is null (loading_indicator.dart:238)
        compare(indicator.Accessible.name, "");
        // no stop of the keyboard focus, and nothing for the pointer
        compare(indicator.focusPolicy, Qt.NoFocus);
        verify(!indicator.activeFocusOnTab);
        verify(!indicator.Accessible.focusable);
    }

    // The clock of the shape runs only while the indicator is indeterminate and visible, also
    // of a disabled one, and goes on where it was
    function test_standsStillWhileHidden() {
        const scene = createScene();
        const indicator = scene.indicator;
        compare(turnOf(indicator), 0);
        wait(60);
        // a value does not move
        compare(turnOf(indicator), 0);

        indicator.indeterminate = true;
        tryVerify(() => testCase.turned(indicator, 0));

        indicator.visible = false;
        const hidden = turnOf(indicator);
        wait(80);
        compare(turnOf(indicator), hidden);
        indicator.visible = true;
        tryVerify(() => testCase.turned(indicator, hidden));
        // on from where it was, not from its start: a turn takes seconds
        verify(turnOf(indicator) > hidden);
        verify(turnOf(indicator) < hidden + 120);

        // hidden with what it is in
        scene.visible = false;
        const hiddenWithScene = turnOf(indicator);
        wait(80);
        compare(turnOf(indicator), hiddenWithScene);
        scene.visible = true;
        tryVerify(() => testCase.turned(indicator, hiddenWithScene));

        // disabled, by itself or by what it is in, it goes on: the source has no disabled
        // indicator, and a page that is disabled while it loads still shows that it does
        indicator.enabled = false;
        const disabled = turnOf(indicator);
        tryVerify(() => testCase.turned(indicator, disabled));
        indicator.enabled = true;
        scene.enabled = false;
        const disabledWithScene = turnOf(indicator);
        tryVerify(() => testCase.turned(indicator, disabledWithScene));
        scene.enabled = true;

        indicator.indeterminate = false;
        const determinate = turnOf(indicator);
        wait(80);
        compare(turnOf(indicator), determinate);
    }

    // loading_indicator.dart:412-414: from a value to indeterminate, on from the value's turn
    function test_keepsItsTurn() {
        const scene = createScene();
        const indicator = scene.indicator;
        indicator.visible = false;
        indicator.value = 0.5;
        fuzzyCompare(turnOf(indicator), -90, 1e-9);
        indicator.indeterminate = true;
        fuzzyCompare(turnOf(indicator), -90, 1e-9);
    }

    Component {
        id: sceneComponent

        Scene {}
    }
}
