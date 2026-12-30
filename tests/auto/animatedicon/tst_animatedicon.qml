// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Shapes
import QtTest
import Material3

// AnimatedIcon as QML uses it. What it draws at a progress is tested against the original in
// tst_animatediconframe.cpp, its pixels in tst_animatediconpixels.cpp, how it moves in
// tst_animatediconmotion.cpp, and the one in an
// IconButton in buttons/tst_iconbuttonanimatedicon.qml.
TestCase {
    id: testCase

    name: "AnimatedIcon"
    when: windowShown

    component Scene: Item {
        property alias icon: animatedIcon

        AnimatedIcon {
            id: animatedIcon

            icon: AnimatedIcons.PlayPause
            progress: 0
        }
    }

    function createScene(): Scene {
        return createTemporaryObject(sceneComponent, testCase.parent) as Scene;
    }

    function shapesOf(icon: AnimatedIcon): var {
        return icon.children.filter(child => child instanceof Shape);
    }

    function pathOf(shape: Shape): ShapePath {
        return shape.data[0] as ShapePath;
    }

    function test_defaults() {
        const scene = createScene();
        const icon = scene.icon;
        // flutter: widgets/icon_theme_data.dart:52
        compare(icon.size, 24);
        compare(icon.width, 24);
        compare(icon.height, 24);
        // theme_data.dart:622-624, constants.dart:63, 69
        scene.Theme.brightness = Theme.Light;
        compare(icon.color, "#dd000000");
        scene.Theme.brightness = Theme.Dark;
        compare(icon.color, "#ffffff");
        compare(icon.themeIcon, null);
        compare(testCase.shapesOf(icon).length, 3);
    }

    function test_colorAndOpacity() {
        const icon = createScene().icon;
        icon.color = "#80ff0000";
        const shapes = testCase.shapesOf(icon);
        for (const shape of shapes)
            compare(testCase.pathOf(shape).fillColor, "#80ff0000");
        // the third path has gone at the end, and the other two are what they were
        icon.progress = 1;
        compare(testCase.pathOf(shapes[0]).fillColor, "#80ff0000");
        compare(testCase.pathOf(shapes[1]).fillColor, "#80ff0000");
        compare(testCase.pathOf(shapes[2]).fillColor.a, 0);
        // the shapes are kept
        compare(testCase.shapesOf(icon)[0], shapes[0]);
    }

    // The set of icons changes the corners, and the item follows it while it is shown
    function test_iconSet() {
        const scene = createScene();
        const icon = scene.icon;
        const pathNow = () => (testCase.pathOf(testCase.shapesOf(icon)[0]).pathElements[0] as PathSvg).path;
        for (const sign of [AnimatedIcons.PlayPause, AnimatedIcons.PlayPauseMorph]) {
            icon.icon = sign;
            icon.progress = 0.5;
            const sharp = pathNow();
            scene.Theme.iconSet = Theme.MaterialSymbolsRounded;
            compare(testCase.shapesOf(icon).length, 1);
            verify(pathNow() !== sharp);
            scene.Theme.iconSet = undefined;
            compare(pathNow(), sharp);
        }
    }

    function test_size() {
        const icon = createScene().icon;
        icon.size = 40.5;
        compare(icon.width, 40.5);
        compare(testCase.shapesOf(icon)[0].height, 40.5);
        const path = testCase.pathOf(testCase.shapesOf(icon)[0]).pathElements[0] as PathSvg;
        // 16.046875 of 48
        verify(path.path.startsWith("M 13.539551 "), path.path);
    }

    function test_mirroredLayout() {
        const scene = createScene();
        const path = testCase.pathOf(testCase.shapesOf(scene.icon)[0]).pathElements[0] as PathSvg;
        const before = path.path;
        scene.LayoutMirroring.enabled = true;
        scene.LayoutMirroring.childrenInherit = true;
        verify(scene.icon.LayoutMirroring.enabled);
        compare(path.path, before);
    }

    function test_noElementForAssistiveTechnology() {
        const icon = createScene().icon;
        compare(icon.Accessible.name, "");
        compare(icon.Accessible.role, Accessible.NoRole);
    }

    // A number that is no icon, given while there is one, takes the shapes away without a word
    // but its own warning
    function test_noIconAtRunTime() {
        const icon = createScene().icon;
        failOnWarning(/undefined/);
        ignoreWarning("Material3: AnimatedIcon: 14 is no icon of AnimatedIcons");
        icon.icon = 14;
        compare(testCase.shapesOf(icon).length, 0);
        icon.icon = AnimatedIcons.PlayPause;
        compare(testCase.shapesOf(icon).length, 3);
    }

    Component {
        id: sceneComponent

        Scene {}
    }
}
