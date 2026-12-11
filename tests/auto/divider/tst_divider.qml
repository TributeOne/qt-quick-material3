// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtTest
import Material3

// Divider and VerticalDivider: their defaults from the source, the box of the line against
// the reference's measures, and what is drawn.
TestCase {
    id: testCase

    // The reference scenes divider/horizontal and divider/indented: a box of 240 by 48 with
    // a divider of 200 wide in its middle (tools/golden/lib/scenes/divider.dart)
    component HorizontalScene: Item {
        property alias divider: dividerItem

        width: 240
        height: 48

        Divider {
            id: dividerItem

            anchors.centerIn: parent
            anchors.alignWhenCentered: false
            width: 200
        }
    }

    // The reference scene divider/vertical: a box of 48 by 80 with a divider of 48 high
    component VerticalScene: Item {
        property alias divider: dividerItem

        width: 48
        height: 80

        VerticalDivider {
            id: dividerItem

            anchors.centerIn: parent
            anchors.alignWhenCentered: false
            height: 48
        }
    }

    // A divider with a thick black line, in the window, for the tests that look at pixels
    component Thick: Item {
        property alias divider: dividerItem
        property alias vertical: verticalItem

        width: 64
        height: 64

        Divider {
            id: dividerItem

            width: 32
            thickness: 8
            color: "#000000"
        }

        VerticalDivider {
            id: verticalItem

            x: 40
            height: 32
            thickness: 8
            color: "#000000"
        }
    }

    function lineRect(scene: Item, line: Item): rect {
        return line.mapToItem(scene, Qt.rect(0, 0, line.width, line.height));
    }

    function test_defaults() {
        const scene = createTemporaryObject(horizontalComponent, testCase) as HorizontalScene;
        const divider = scene.divider;
        // generated/divider_defaults_m3.g.dart:12
        compare(divider.implicitHeight, 16);
        compare(divider.thickness, 1);
        compare(divider.indent, 0);
        compare(divider.endIndent, 0);
        compare(divider.radius, 0);
        compare(divider.implicitWidth, 0);
        // generated/divider_defaults_m3.g.dart:17
        compare(divider.color, scene.Theme.colorScheme.outlineVariant);
        compare((divider.lineItem as Rectangle).color, divider.color);

        const verticalScene = createTemporaryObject(verticalComponent, testCase) as VerticalScene;
        const vertical = verticalScene.divider;
        compare(vertical.implicitWidth, 16);
        compare(vertical.thickness, 1);
        compare(vertical.indent, 0);
        compare(vertical.endIndent, 0);
        compare(vertical.radius, 0);
        compare(vertical.implicitHeight, 0);
        compare(vertical.color, verticalScene.Theme.colorScheme.outlineVariant);
    }

    function test_horizontalAgainstReference() {
        const scene = createTemporaryObject(horizontalComponent, testCase) as HorizontalScene;
        // the part line of
        // tools/golden/reference/divider/horizontal.enabled.macos.light.json
        compare(lineRect(scene, scene.divider.lineItem), Qt.rect(20, 23.5, 200, 1));
        // the same file's box of the divider itself: 16 high
        compare(scene.divider.height, 16);
        compare(scene.divider.y, 16);
    }

    function test_indentedAgainstReference() {
        const scene = createTemporaryObject(horizontalComponent, testCase) as HorizontalScene;
        scene.divider.indent = 16;
        scene.divider.endIndent = 24;
        // the part line of tools/golden/reference/divider/indented.enabled.macos.light.json
        compare(lineRect(scene, scene.divider.lineItem), Qt.rect(36, 23.5, 160, 1));
        // the indents are what the divider needs by itself
        compare(scene.divider.implicitWidth, 40);
    }

    function test_verticalAgainstReference() {
        const scene = createTemporaryObject(verticalComponent, testCase) as VerticalScene;
        // the part line of tools/golden/reference/divider/vertical.enabled.macos.light.json
        compare(lineRect(scene, scene.divider.lineItem), Qt.rect(23.5, 16, 1, 48));
        scene.divider.indent = 4;
        scene.divider.endIndent = 10;
        compare(lineRect(scene, scene.divider.lineItem), Qt.rect(23.5, 20, 1, 34));
        compare(scene.divider.implicitHeight, 14);
    }

    // EdgeInsetsDirectional (divider.dart:224): from right to left the start is the right
    function test_indentsFollowTheLayoutDirection() {
        const scene = createTemporaryObject(horizontalComponent, testCase) as HorizontalScene;
        scene.divider.indent = 16;
        scene.divider.endIndent = 24;
        scene.LayoutMirroring.enabled = true;
        scene.LayoutMirroring.childrenInherit = true;
        compare(lineRect(scene, scene.divider.lineItem), Qt.rect(44, 23.5, 160, 1));
        scene.LayoutMirroring.enabled = false;
        compare(lineRect(scene, scene.divider.lineItem), Qt.rect(36, 23.5, 160, 1));

        // top and bottom do not turn (divider.dart:365)
        const verticalScene = createTemporaryObject(verticalComponent, testCase) as VerticalScene;
        verticalScene.divider.indent = 4;
        verticalScene.LayoutMirroring.enabled = true;
        verticalScene.LayoutMirroring.childrenInherit = true;
        compare(lineRect(verticalScene, verticalScene.divider.lineItem), Qt.rect(23.5, 20, 1, 44));
    }

    function test_thicknessAndExtent() {
        const scene = createTemporaryObject(horizontalComponent, testCase) as HorizontalScene;
        scene.divider.thickness = 4;
        // the line stays in the middle of the divider's height
        compare(lineRect(scene, scene.divider.lineItem), Qt.rect(20, 22, 200, 4));
        // the source's height is the item's
        scene.divider.height = 40;
        compare(scene.divider.lineItem.y, 18);
        // indents longer than the divider leave no line
        scene.divider.indent = 150;
        scene.divider.endIndent = 100;
        compare(scene.divider.lineItem.width, 0);

        const verticalScene = createTemporaryObject(verticalComponent, testCase) as VerticalScene;
        verticalScene.divider.thickness = 4;
        compare(lineRect(verticalScene, verticalScene.divider.lineItem), Qt.rect(22, 16, 4, 48));
        verticalScene.divider.width = 40;
        compare(verticalScene.divider.lineItem.x, 18);
    }

    function test_colorFollowsTheTheme() {
        const scene = createTemporaryObject(horizontalComponent, testCase) as HorizontalScene;
        // the baseline scheme's outlineVariant, light and dark
        scene.Theme.brightness = Theme.Light;
        compare(scene.divider.color, "#cac4d0");
        scene.Theme.brightness = Theme.Dark;
        compare(scene.divider.color, "#49454f");
        compare(scene.divider.color, scene.Theme.colorScheme.outlineVariant);
        scene.divider.color = "#ff0000";
        scene.Theme.brightness = Theme.Light;
        compare((scene.divider.lineItem as Rectangle).color, "#ff0000");
    }

    // The hairline is one pixel of the screen (divider.dart:100-101)
    function test_hairline() {
        const scene = createTemporaryObject(thickComponent, testCase.parent) as Thick;
        waitForRendering(scene);
        const ratio = scene.Screen.devicePixelRatio;
        scene.divider.thickness = 0;
        scene.vertical.thickness = 0;
        compare(scene.divider.lineItem.height, 1 / ratio);
        compare(scene.divider.lineItem.width, 32);
        // in the middle of the divider
        compare(scene.divider.lineItem.y + scene.divider.lineItem.height / 2, 8);
        compare(scene.vertical.lineItem.width, 1 / ratio);
        compare(scene.vertical.lineItem.x + scene.vertical.lineItem.width / 2, 8);

        // a radius does not reach it (flutter: painting/box_border.dart:683-688, 741)
        scene.divider.radius = 4;
        compare((scene.divider.lineItem as Rectangle).radius, 0);

        const image = grabImage(scene);
        // down a column through the horizontal line: one row of pixels, fully black
        let rows = 0;
        const column = Math.floor(16 * ratio);
        for (let y = 0; y < image.height; ++y) {
            if (image.red(column, y) < 255) {
                ++rows;
                compare(image.red(column, y), 0);
            }
        }
        compare(rows, 1);
        // along a row through the vertical line: one column
        let columns = 0;
        const row = Math.floor(16 * ratio);
        for (let x = Math.floor(36 * ratio); x < image.width; ++x) {
            if (image.red(x, row) < 255) {
                ++columns;
                compare(image.red(x, row), 0);
            }
        }
        compare(columns, 1);
    }

    function test_drawsTheLine() {
        const scene = createTemporaryObject(thickComponent, testCase.parent) as Thick;
        waitForRendering(scene);
        const ratio = scene.Screen.devicePixelRatio;
        // the horizontal line: (0, 4) to (32, 12); the vertical one: (44, 0) to (52, 32)
        let image = grabImage(scene);
        const redAt = (picture, x, y) => picture.red(Math.floor(x * ratio), Math.floor(y * ratio));
        compare(redAt(image, 16, 8), 0);
        compare(redAt(image, 16, 2), 255);
        compare(redAt(image, 16, 14), 255);
        compare(redAt(image, 34, 8), 255);
        compare(redAt(image, 48, 16), 0);
        compare(redAt(image, 42, 16), 255);
        compare(redAt(image, 54, 16), 255);
        // square corners without a radius
        compare(redAt(image, 0.25, 4.25), 0);
        compare(redAt(image, 31.75, 11.75), 0);

        // with a radius the corners are cut; one that is too long ends at half the thickness
        scene.divider.radius = 100;
        scene.vertical.radius = 100;
        compare((scene.divider.lineItem as Rectangle).radius, 100);
        waitForRendering(scene);
        image = grabImage(scene);
        compare(redAt(image, 0.25, 4.25), 255);
        compare(redAt(image, 31.75, 11.75), 255);
        compare(redAt(image, 44.25, 0.25), 255);
        // a stadium: the middle of each end is drawn
        compare(redAt(image, 1.5, 8), 0);
        compare(redAt(image, 16, 5.5), 0);
        compare(redAt(image, 48, 1.5), 0);
    }

    // A divider is a separator for assistive technology and no stop of the keyboard focus
    function test_accessibility() {
        const scene = createTemporaryObject(thickComponent, testCase.parent) as Thick;
        compare(scene.divider.Accessible.role, Accessible.Separator);
        compare(scene.vertical.Accessible.role, Accessible.Separator);
        verify(!scene.divider.Accessible.focusable);
        verify(!scene.vertical.Accessible.focusable);
        verify(!scene.divider.activeFocusOnTab);
        verify(!scene.vertical.activeFocusOnTab);
    }

    Component {
        id: horizontalComponent

        HorizontalScene {}
    }

    Component {
        id: verticalComponent

        VerticalScene {}
    }

    Component {
        id: thickComponent

        Thick {}
    }
}
