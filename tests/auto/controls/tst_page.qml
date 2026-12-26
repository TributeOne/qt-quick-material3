// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtTest
import Material3

// Page, taken from QtQuick.Controls, is this module's: the surface color of the theme
// (scaffold.dart:3427, theme_data.dart:549) behind its content, the content between the
// header and the footer.
TestCase {
    id: testCase

    function createPage(): TestPage {
        const page = createTemporaryObject(pageComponent, testCase.parent) as TestPage;
        verify(page);
        return page;
    }

    component TestPage: Page {
        property alias content: contentChild

        header: Item {
            implicitWidth: 90
            implicitHeight: 56
        }
        footer: Item {
            implicitWidth: 120
            implicitHeight: 80
        }

        Item {
            id: contentChild

            implicitWidth: 50
            implicitHeight: 30
        }
    }

    function test_colorIsTheSurface() {
        const page = createPage();
        const background = page.background as Rectangle;
        verify(background);
        page.Theme.brightness = Theme.Light;
        // color_scheme_defaults.g.dart:42
        verify(Qt.colorEqual(background.color, "#fef7ff"), "light: " + background.color);
        page.Theme.brightness = Theme.Dark;
        // color_scheme_defaults.g.dart:94
        verify(Qt.colorEqual(background.color, "#141218"), "dark: " + background.color);
    }

    function test_sizes() {
        const page = createPage();
        compare(page.implicitWidth, 120);
        compare(page.implicitHeight, 56 + 30 + 80);

        page.width = 360;
        page.height = 400;
        compare(page.background.width, 360);
        compare(page.background.height, 400);
        compare(page.header.width, 360);
        compare(page.contentItem.y, 56);
        tryCompare(page.contentItem, "height", 400 - 56 - 80);
        compare(page.footer.y, 320);

        page.spacing = 10;
        compare(page.implicitHeight, 56 + 30 + 80 + 20);
        page.header.visible = false;
        compare(page.implicitHeight, 30 + 80 + 10);
    }

    name: "Page"
    when: windowShown

    Component {
        id: pageComponent

        TestPage {}
    }
}
