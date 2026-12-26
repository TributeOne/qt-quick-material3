// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtTest
import Material3

// BottomAppBar (bottom_app_bar.dart, generated/bottom_app_bar_defaults_m3.g.dart): the
// height with the padding inside it and the window's insets outside it, the box the content
// gets, the color, the font, the bar of a page that slides, the bar as the footer of a
// window and of a page, and the presses it keeps from what lies under it. The role for
// assistive technology: tst_bottomappbaraccessible.cpp.
TestCase {
    id: testCase

    function createStage(): Stage {
        const stage = createTemporaryObject(stageComponent, testCase.Window.contentItem) as Stage;
        verify(stage);
        stage.Theme.platform = Theme.IOS;
        stage.Theme.brightness = Theme.Light;
        return stage;
    }

    // The rectangle of an item in the coordinates of another
    function rectOf(item: Item, inItem: Item): rect {
        const at = item.mapToItem(inItem, 0, 0);
        return Qt.rect(at.x, at.y, item.width, item.height);
    }

    // Insets of the safe area, on the window's content item
    function setInsets(item: Item, left: real, top: real, right: real, bottom: real) {
        item.SafeArea.additionalMargins.left = left;
        item.SafeArea.additionalMargins.top = top;
        item.SafeArea.additionalMargins.right = right;
        item.SafeArea.additionalMargins.bottom = bottom;
    }

    // also when a test has failed half way
    function cleanup() {
        setInsets(testCase.Window.contentItem, 0, 0, 0, 0);
    }

    // 80 high (generated/bottom_app_bar_defaults_m3.g.dart:14) with the padding of 12 and 16
    // inside (bottom_app_bar.dart:222-233): the content is 56 high and 32 narrower than the
    // bar, at 16, 12
    function test_geometry() {
        const bar = createStage().bar;
        compare(bar.barHeight, 80);
        compare(bar.position, ToolBar.Footer);
        compare(bar.implicitHeight, 80);
        compare(bar.height, 80);
        compare(bar.background.width, 360);
        compare(bar.background.height, 80);
        compare(rectOf(bar.contentItem, bar), Qt.rect(16, 12, 328, 56));
    }

    // The child has the box of the content (the tight constraints of the source's SizedBox
    // and Padding), whatever its own size
    function test_child() {
        const stage = createStage();
        compare(rectOf(stage.child, stage.bar), Qt.rect(16, 12, 328, 56));
        stage.child.implicitHeight = 200;
        stage.child.implicitWidth = 900;
        compare(stage.bar.implicitHeight, 80);
        compare(rectOf(stage.child, stage.bar), Qt.rect(16, 12, 328, 56));
        compare(stage.bar.implicitWidth, 900 + 32);
    }

    // The SafeArea lies around the 80 (bottom_app_bar.dart:235-239): the insets at the
    // bottom, the left and the right are added to the paddings, the one at the top is not
    // (the Scaffold takes it away, scaffold.dart:3350-3361). A mirrored layout has them at
    // the same sides.
    function test_insets_data(): var {
        return [
            {
                tag: "left to right",
                mirrored: false
            },
            {
                tag: "right to left",
                mirrored: true
            }
        ];
    }

    function test_insets(data: var) {
        const stage = createStage();
        const bar = stage.bar;
        bar.LayoutMirroring.enabled = data.mirrored;
        compare(bar.mirrored, data.mirrored);
        setInsets(testCase.Window.contentItem, 20, 24, 10, 34);
        compare(bar.implicitHeight, 80 + 34);
        compare(bar.height, 80 + 34);
        compare(bar.background.height, 80 + 34);
        compare(rectOf(stage.child, bar), Qt.rect(20 + 16, 12, 360 - 30 - 32, 56));
        setInsets(testCase.Window.contentItem, 0, 0, 0, 0);
        compare(bar.height, 80);
        compare(rectOf(stage.child, bar), Qt.rect(16, 12, 328, 56));
    }

    // The content's padding is the app's (padding, bottom_app_bar.dart:101-107); without it
    // the content still keeps out of the insets
    function test_contentPadding() {
        const stage = createStage();
        const bar = stage.bar;
        bar.horizontalContentPadding = 0;
        bar.verticalContentPadding = 0;
        compare(bar.height, 80);
        compare(rectOf(stage.child, bar), Qt.rect(0, 0, 360, 80));
        setInsets(testCase.Window.contentItem, 20, 24, 10, 34);
        compare(bar.height, 80 + 34);
        compare(rectOf(stage.child, bar), Qt.rect(20, 0, 330, 80));
        bar.horizontalContentPadding = 4;
        bar.verticalContentPadding = 8;
        compare(bar.height, 80 + 34);
        compare(rectOf(stage.child, bar), Qt.rect(24, 8, 322, 64));
    }

    // height (bottom_app_bar.dart:173-177), without the inset
    function test_barHeight() {
        const stage = createStage();
        const bar = stage.bar;
        bar.barHeight = 64;
        compare(bar.height, 64);
        compare(rectOf(stage.child, bar), Qt.rect(16, 12, 328, 40));
        setInsets(testCase.Window.contentItem, 0, 0, 0, 34);
        compare(bar.height, 64 + 34);
        compare(rectOf(stage.child, bar), Qt.rect(16, 12, 328, 40));
        // less than its padding: no room, as EdgeInsets.deflateSize
        bar.barHeight = 20;
        compare(bar.height, 20 + 34);
        compare(stage.child.height, 0);
    }

    // A bar that is not at the window's lower edge
    function test_notPrimary() {
        const stage = createStage();
        const bar = stage.bar;
        setInsets(testCase.Window.contentItem, 20, 24, 10, 34);
        verify(bar.primary);
        bar.primary = false;
        compare(bar.height, 80);
        compare(rectOf(stage.child, bar), Qt.rect(16, 12, 328, 56));
        bar.primary = true;
        compare(bar.height, 80 + 34);
    }

    // surfaceContainer (generated/bottom_app_bar_defaults_m3.g.dart:22) without a tint: the
    // elevation's is transparent (:25, elevation_overlay.dart:31-39). It follows the theme;
    // an app's color (bottom_app_bar.dart:119) stays.
    function test_color() {
        const stage = createStage();
        const bar = stage.bar;
        const fill = bar.background as Rectangle;
        verify(Qt.colorEqual(bar.color, "#f3edf7"), bar.color);
        verify(Qt.colorEqual(fill.color, "#f3edf7"), fill.color);
        stage.Theme.brightness = Theme.Dark;
        verify(Qt.colorEqual(fill.color, stage.Theme.colorScheme.surfaceContainer));
        verify(Qt.colorEqual(fill.color, "#211f26"), fill.color);
        bar.color = "#00ff00";
        verify(Qt.colorEqual(fill.color, "#00ff00"));
        stage.Theme.brightness = Theme.Light;
        verify(Qt.colorEqual(fill.color, "#00ff00"));
    }

    // The bar's Material gives its children bodyMedium (bottom_app_bar.dart:235-237,
    // material.dart:471-472), here in a window whose own font is another one
    function test_font() {
        const stage = createStage();
        const bodyMedium = stage.Theme.textTheme.bodyMedium;
        stage.outerFont.pixelSize = 30;
        compare(stage.labelOutside.font.pixelSize, 30);
        compare(stage.label.font.pixelSize, bodyMedium.font.pixelSize);
        compare(stage.label.font.weight, bodyMedium.font.weight);
        compare(stage.label.font.letterSpacing, bodyMedium.font.letterSpacing);
        compare(stage.label.height, bodyMedium.pixelLineHeight);
        verify(Qt.colorEqual(stage.label.color, stage.Theme.colorScheme.onSurface));
    }

    // The insets are the window's wherever the bar is at the moment, as those of the
    // source's MediaQuery: the bar of a page that slides in, from the side or from below,
    // has its height and its content's place from the start
    function test_pageThatSlides() {
        const root = testCase.Window.contentItem;
        const page = createTemporaryObject(pageComponent, root) as SlidingPage;
        verify(page);
        setInsets(root, 20, 24, 10, 34);
        for (const place of [Qt.point(0, 400), Qt.point(0, 100), Qt.point(0, 7), Qt.point(0, -200), Qt.point(360, 0), Qt.point(90, 0), Qt.point(5, 0), Qt.point(-90, 0), Qt.point(0, 0)]) {
            page.x = place.x;
            page.y = place.y;
            compare(page.bar.height, 80 + 34, "height at " + place);
            compare(rectOf(page.child, page.bar), Qt.rect(36, 12, 298, 56), "content at " + place);
        }
        compare(page.changes, 0);
    }

    function test_footerOfAWindow() {
        const window = createTemporaryObject(windowComponent, testCase) as FooterWindow;
        verify(window);
        tryVerify(() => testCase.isExposed(window));
        compare(window.bar.position, ToolBar.Footer);
        compare(rectOf(window.bar, window.root), Qt.rect(0, 320, 360, 80));
        compare(rectOf(window.child, window.root), Qt.rect(16, 332, 328, 56));
        compare(window.contentItem.height, 320);
        setInsets(window.root, 20, 0, 10, 34);
        compare(rectOf(window.bar, window.root), Qt.rect(0, 286, 360, 114));
        compare(rectOf(window.child, window.root), Qt.rect(36, 298, 298, 56));
        setInsets(window.root, 0, 0, 0, 0);
        compare(rectOf(window.bar, window.root), Qt.rect(0, 320, 360, 80));
    }

    function isExposed(window: FooterWindow): bool {
        return window.visible && window.root.height === 400;
    }

    function test_footerOfAPage() {
        const root = testCase.Window.contentItem;
        const page = createTemporaryObject(footerPageComponent, root) as FooterPage;
        verify(page);
        compare(page.bar.position, ToolBar.Footer);
        compare(rectOf(page.bar, page), Qt.rect(0, 220, 360, 80));
        compare(page.contentItem.height, 220);
        setInsets(root, 0, 0, 0, 34);
        compare(rectOf(page.bar, page), Qt.rect(0, 186, 360, 114));
        compare(rectOf(page.child, page), Qt.rect(16, 198, 328, 56));
        compare(page.contentItem.height, 186);
    }

    // A press that no item of the bar takes ends at the bar, over its padding, its content's
    // box and the inset
    function test_presses() {
        const stage = createStage();
        setInsets(testCase.Window.contentItem, 0, 0, 0, 34);
        compare(stage.bar.height, 114);
        for (const at of [Qt.point(4, 4), Qt.point(180, 40), Qt.point(180, 100)]) {
            mouseClick(stage.bar, at.x, at.y);
            compare(stage.pressesBelow, 0, "mouse at " + at);
            const touch = touchEvent(stage.bar);
            touch.press(0, stage.bar, at.x, at.y).commit();
            touch.release(0, stage.bar, at.x, at.y).commit();
            compare(stage.pressesBelow, 0, "finger at " + at);
        }
        // the area below would have had them
        stage.bar.visible = false;
        mouseClick(stage, 180, stage.height - 60);
        compare(stage.pressesBelow, 1);
    }

    // The typical uses of the bar (docs/components.md): what is in it gets its presses
    function test_uses() {
        const root = testCase.Window.contentItem;
        const row = createTemporaryObject(rowBarComponent, root) as ButtonBar;
        row.y = 100;
        waitForItemPolished(row.row);
        // 48 high on ios, in the middle of the 56
        compare(rectOf(row.first, row), Qt.rect(16, 16, 48, 48));
        compare(rectOf(row.last, row), Qt.rect(64, 16, 48, 48));
        mouseClick(row.first);
        compare(row.clicks, 1);

        const tap = createTemporaryObject(tapBarComponent, root) as TapBar;
        tap.y = 200;
        // the whole box of the content, to its corners
        for (const at of [Qt.point(17, 13), Qt.point(343, 67), Qt.point(180, 40)])
            mouseClick(tap, at.x, at.y);
        compare(tap.clicks, 3);
        mouseClick(tap, 8, 40);
        compare(tap.clicks, 3);
    }

    component Stage: Control {
        id: stage

        property alias bar: bar
        property alias child: child
        property alias label: label
        property alias labelOutside: labelOutside
        property alias outerFont: stage.font
        property int pressesBelow: 0

        width: 360
        height: 300

        MouseArea {
            anchors.fill: parent
            onPressed: ++stage.pressesBelow
        }

        Label {
            id: labelOutside

            text: "Outside"
        }

        BottomAppBar {
            id: bar

            anchors.bottom: parent.bottom
            width: parent.width

            Item {
                id: child

                anchors.fill: parent

                Label {
                    id: label

                    text: "Text"
                }
            }
        }
    }

    component SlidingPage: Item {
        id: slidingPage

        property alias bar: pageBar
        property alias child: pageChild
        // How often the bar or its content was laid out anew once the insets were set
        property int changes: -1

        width: 360
        height: 400
        onXChanged: slidingPage.changes = Math.max(slidingPage.changes, 0)
        onYChanged: slidingPage.changes = Math.max(slidingPage.changes, 0)

        BottomAppBar {
            id: pageBar

            anchors.bottom: parent.bottom
            width: slidingPage.width
            onHeightChanged: slidingPage.count()

            Item {
                id: pageChild

                anchors.fill: parent
                onXChanged: slidingPage.count()
                onYChanged: slidingPage.count()
                onWidthChanged: slidingPage.count()
                onHeightChanged: slidingPage.count()
            }
        }

        function count() {
            if (slidingPage.changes >= 0)
                ++slidingPage.changes;
        }
    }

    component FooterWindow: ApplicationWindow {
        id: footerWindow

        property alias bar: windowBar
        property alias child: windowChild
        readonly property Item root: windowBar.Window.contentItem

        width: 360
        height: 400
        visible: true

        footer: BottomAppBar {
            id: windowBar

            Item {
                id: windowChild

                anchors.fill: parent
            }
        }
    }

    component FooterPage: Page {
        property alias bar: footerBar
        property alias child: footerChild

        width: 360
        height: 300

        footer: BottomAppBar {
            id: footerBar

            Item {
                id: footerChild

                anchors.fill: parent
            }
        }
    }

    component ButtonBar: BottomAppBar {
        id: buttonBar

        property alias row: row
        property alias first: first
        property alias last: last
        property int clicks: 0

        width: 360
        Theme.platform: Theme.IOS

        Row {
            id: row

            anchors.verticalCenter: parent.verticalCenter

            IconButton {
                id: first

                icon.name: "menu"
                text: "Menu"
                onClicked: ++buttonBar.clicks
            }

            IconButton {
                id: last

                icon.name: "search"
                text: "Search"
            }
        }
    }

    component TapBar: BottomAppBar {
        id: tapBar

        property int clicks: 0

        width: 360

        AbstractButton {
            anchors.fill: parent
            text: "Queue"
            onClicked: ++tapBar.clicks

            contentItem: Item {
                Column {
                    anchors.centerIn: parent

                    Icon {
                        anchors.horizontalCenter: parent.horizontalCenter
                        name: "queue_music"
                    }

                    Label {
                        text: "Queue"
                    }
                }
            }
        }
    }

    Component {
        id: stageComponent

        Stage {}
    }

    Component {
        id: pageComponent

        SlidingPage {}
    }

    Component {
        id: windowComponent

        FooterWindow {}
    }

    Component {
        id: footerPageComponent

        FooterPage {}
    }

    Component {
        id: rowBarComponent

        ButtonBar {}
    }

    Component {
        id: tapBarComponent

        TapBar {}
    }

    name: "BottomAppBar"
    when: windowShown
    width: 360
    height: 400
}
