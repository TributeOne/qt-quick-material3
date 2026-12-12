// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtTest
import Material3
import "../pixels.js" as Pixels

// The pixels of the style's Menu that a shader draws: the hover layer of an entry. In a
// real window only; the offscreen platform draws no shaders, so this file skips there.
// The states of the layers themselves are tested offscreen in tst_menu.qml.
TestCase {
    id: testCase

    // A press in a real window is given up when another application becomes active
    // meanwhile (the window loses its activation and with it the grab): a disturbance of
    // the test, not a wrong result. The state is watched from the start of each test; a
    // test that presses or types calls skipIfActivationLost() after it, before what it
    // asserts about it. Offscreen the application stays active.
    property bool activationLost: false

    function skipIfActivationLost() {
        if (testCase.activationLost)
            skip("The application lost the activation during the press; rerun.");
    }

    // The scene of the reference (tools/golden/lib/scenes/popup_menu.dart): 240 x 240
    // inside the window, a button's box at 16, 16, three entries of which the third is
    // disabled
    component TestScene: Item {
        id: sceneRoot

        property int brightness: Theme.Light
        readonly property Item root: sceneRoot.Window.contentItem

        property alias anchor: anchorItem
        property alias menu: sceneMenu
        property alias first: item0
        property alias second: item1

        anchors.fill: parent
        Theme.platform: Theme.MacOS
        Theme.brightness: sceneRoot.brightness
        Theme.fontFamily: roboto.name

        Rectangle {
            anchors.fill: parent
            color: "white"
        }

        Item {
            id: anchorItem

            x: 16
            y: 16
            width: 40
            height: 40
        }

        // A popup takes its theme from its parent item (docs/decisions/0017): the menu has
        // the scene's
        Menu {
            id: sceneMenu

            MenuItem {
                id: item0

                text: "Item 1"
            }

            MenuItem {
                id: item1

                text: "Item 2"
            }

            MenuItem {
                text: "Item 3"
                enabled: false
            }
        }
    }

    // Qt Quick Test runs the test functions after a skip in initTestCase (Qt 6.11.3,
    // QtTest/TestCase.qml: only a failure there stops them), so init() skips each one too
    function initTestCase() {
        if (Qt.platform.pluginName === "offscreen")
            skip("needs a window that draws with the graphics card");
    }

    function init() {
        if (Qt.platform.pluginName === "offscreen")
            skip("needs a window that draws with the graphics card");
        testCase.activationLost = Application.state !== Qt.ApplicationActive;
        mouseMove(testCase, 395, 395);
    }

    function closeTo(actual: color, expected: color): bool {
        const limit = 1.5 / 255;
        return Math.abs(actual.r - expected.r) <= limit && Math.abs(actual.g - expected.g) <= limit && Math.abs(actual.b - expected.b) <= limit;
    }

    function test_hoverLayerPixels_data(): var {
        return [
            {
                tag: "light",
                brightness: Theme.Light,
                // 4 % of black over #f3edf7 (theme_data.dart:562), the pixel of
                // tools/golden/reference/popup_menu/menu.item_hovered.macos.light.png
                hovered: Qt.rgba(0xf3 * 0.96 / 255, 0xed * 0.96 / 255, 0xf7 * 0.96 / 255, 1),
                surface: "#f3edf7"
            },
            {
                tag: "dark",
                brightness: Theme.Dark,
                // 4 % of white over #211f26
                hovered: Qt.rgba((0x21 + (255 - 0x21) * 0.04) / 255, (0x1f + (255 - 0x1f) * 0.04) / 255, (0x26 + (255 - 0x26) * 0.04) / 255, 1),
                surface: "#211f26"
            }
        ];
    }

    // The state item_hovered of the reference: the mouse on the mapped middle of the
    // second entry hovers it and shows the layer over all of the entry
    function test_hoverLayerPixels(data: var) {
        const scene = createTemporaryObject(sceneComponent, testCase, {
            brightness: data.brightness
        }) as TestScene;
        verify(scene);
        waitForRendering(scene);
        // without an item: popup() with one moves the menu so that the item lies at the
        // point (Qt's template; the source's menu stays at its position)
        scene.menu.popup(scene.anchor, 0, 0);
        tryCompare(scene.menu, "opened", true);
        // no entry shows anything
        wait(100);
        verify(Qt.colorEqual(Pixels.at(grabImage(scene.root), scene.root, 16 + 100, 24 + 8), data.surface));

        const center = scene.second.mapToItem(scene.root, scene.second.width / 2, scene.second.height / 2);
        compare(center, Qt.point(72, 96));
        mouseMove(scene.root, center.x - 1, center.y);
        mouseMove(scene.root, center.x, center.y);
        tryCompare(scene.second, "hovered", true);
        testCase.skipIfActivationLost();
        // the layer fades in over 50 ms (ink_well.dart:1038-1039)
        tryVerify(() => closeTo(Pixels.at(grabImage(scene.root), scene.root, 16 + 100, 72 + 8), data.hovered), 1000, "hovered pixel " + Pixels.at(grabImage(scene.root), scene.root, 116, 80) + ", expected " + data.hovered);
        const image = grabImage(scene.root);
        // across the whole entry, and not on its neighbors
        verify(closeTo(Pixels.at(image, scene.root, 16 + 2, 72 + 2), data.hovered));
        verify(closeTo(Pixels.at(image, scene.root, 16 + 109, 72 + 45), data.hovered));
        verify(Qt.colorEqual(Pixels.at(image, scene.root, 16 + 100, 24 + 40), data.surface));
        verify(Qt.colorEqual(Pixels.at(image, scene.root, 16 + 100, 120 + 8), data.surface));

        // a disabled entry shows no layer under the mouse, and the second entry, which is
        // still the current one, shows nothing now
        mouseMove(scene.root, 72, 144);
        tryCompare(scene.second, "hovered", false);
        wait(150);
        const after = grabImage(scene.root);
        verify(Qt.colorEqual(Pixels.at(after, scene.root, 16 + 100, 120 + 8), data.surface));
        verify(Qt.colorEqual(Pixels.at(after, scene.root, 16 + 100, 72 + 8), data.surface));
    }

    name: "MenuPixels"
    when: windowShown
    width: 400
    height: 400
    visible: true

    FontLoader {
        id: roboto

        // the font of the reference pictures; labelLarge is its Medium
        source: "../../../tools/golden/fonts/Roboto-Medium.ttf"
    }

    Component {
        id: sceneComponent

        TestScene {}
    }

    Connections {
        function onStateChanged() {
            if (Application.state !== Qt.ApplicationActive)
                testCase.activationLost = true;
        }

        target: Application
    }
}
