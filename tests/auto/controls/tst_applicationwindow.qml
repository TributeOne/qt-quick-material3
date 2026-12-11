// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtTest
import Material3

// The style is the one in use: ApplicationWindow, taken from QtQuick.Controls, is this
// module's and has the color of the source's baseline surface.
TestCase {
    id: testCase

    component TestWindow: ApplicationWindow {
        property alias content: contentChild

        Item {
            id: contentChild
        }
    }

    function createWindow(): TestWindow {
        return createTemporaryObject(windowComponent, testCase) as TestWindow;
    }

    function test_colorIsTheBaselineSurface() {
        const window = createWindow();
        verify(window);

        window.Theme.brightness = Theme.Light;
        // color_scheme_defaults.g.dart:42
        verify(Qt.colorEqual(window.color, "#fef7ff"), "light: " + window.color);

        window.Theme.brightness = Theme.Dark;
        // color_scheme_defaults.g.dart:94
        verify(Qt.colorEqual(window.color, "#141218"), "dark: " + window.color);
    }

    function test_contentInheritsFromTheWindow() {
        const window = createWindow();
        window.Theme.brightness = Theme.Dark;
        window.Theme.platform = Theme.Fuchsia;
        compare(window.content.Theme.brightness, Theme.Dark);
        compare(window.content.Theme.platform, Theme.Fuchsia);
        compare(window.content.Theme.dark, true);

        window.Theme.brightness = Theme.Light;
        compare(window.content.Theme.dark, false);
    }

    name: "ApplicationWindow"

    Component {
        id: windowComponent

        TestWindow {}
    }
}
