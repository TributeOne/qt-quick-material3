// SPDX-License-Identifier: BSD-3-Clause
import QtQuick
import QtTest
import Material3

// ElevationShadow as QML uses it: its properties, and that it draws beyond its own bounds.
// The pixels of the shadow are tested against its model in tst_elevationshadow.cpp.
TestCase {
    id: testCase

    function test_defaults() {
        const shadow = createTemporaryObject(shadowComponent, testCase) as ElevationShadow;
        verify(shadow);
        compare(shadow.elevation, 0);
        compare(shadow.color, Qt.rgba(0, 0, 0, 0));
        compare(shadow.radius, 0);
        compare(shadow.topLeftRadius, 0);
    }

    function test_cornersFollowRadius() {
        const shadow = createTemporaryObject(shadowComponent, testCase, {
            radius: Shapes.medium,
            topLeftRadius: 2
        }) as ElevationShadow;
        compare(shadow.topLeftRadius, 2);
        compare(shadow.topRightRadius, 12);
        compare(shadow.bottomLeftRadius, 12);
        compare(shadow.bottomRightRadius, 12);
    }

    // The red of an item's picture at a point given in the item's units; the picture has the
    // pixels of the screen.
    function redAt(item: Item, x: real, y: real): int {
        const image = grabImage(item);
        return image.red(Math.floor(x * image.width / item.width), Math.floor(y * image.height / item.height));
    }

    // The shadow lies around the item, most of it below: the frame around the item is
    // grabbed, which is as large as the shadow may get at this elevation.
    function test_drawsOutsideOfItsBounds() {
        if (Qt.platform.pluginName === "offscreen")
            skip("needs a window that draws with the graphics card: offscreen, the shadow is not drawn");
        // in the window itself: a TestCase is not visible, nor is what lies below it
        const frame = createTemporaryObject(frameComponent, testCase.parent) as Item;
        const shadow = frame.children[0] as ElevationShadow;
        compare(redAt(frame, 70, 90), 255);

        shadow.elevation = Elevations.level3;
        // 3 below the bottom edge, and 3 above the top edge: darker below
        verify(redAt(frame, 70, 83) < 250);
        verify(redAt(frame, 70, 83) < redAt(frame, 70, 17));
        // beside the item
        verify(redAt(frame, 17, 50) < 255);
        // the corners of the frame are beyond the shadow
        compare(redAt(frame, 1, 1), 255);
        compare(redAt(frame, 138, 98), 255);

        shadow.elevation = Elevations.level0;
        compare(redAt(frame, 70, 83), 255);
    }

    name: "ElevationShadow"
    when: windowShown
    width: 200
    height: 200

    Component {
        id: shadowComponent

        ElevationShadow {
            width: 100
            height: 60
        }
    }

    Component {
        id: frameComponent

        Item {
            width: 140
            height: 100

            ElevationShadow {
                x: 20
                y: 20
                width: 100
                height: 60
                radius: Shapes.medium
                color: "#000000"
            }
        }
    }
}
