// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtTest
import Material3
import "../pixels.js" as Pixels

// MaterialBanner: its parts against the measures of the original (the scenes material_banner/* in
// tools/golden), that it follows its actions, and the presses beside them
TestCase {
    id: testCase

    function createBanner(properties: var): BannerOf {
        const banner = createTemporaryObject(bannerComponent, stage, properties) as BannerOf;
        verify(banner);
        settle(banner);
        return banner;
    }

    // The actions are placed before the next frame
    function settle(banner: BannerOf) {
        const bar = banner.action(0).parent;
        tryVerify(() => !isPolishScheduled(bar));
    }

    // The letter spacing 0.1 of the buttons' labels leaves their widths a few tenths off
    function compareBox(part: Item, expected: var, what: string) {
        const box = part.mapToItem(stage, Qt.rect(0, 0, part.width, part.height));
        for (const [i, name] of ["x", "y", "width", "height"].entries())
            fuzzyCompare([box.x, box.y, box.width, box.height][i], expected[i], 0.5, what + " " + name);
    }

    width: 400
    height: 400
    visible: true
    when: windowShown
    name: "MaterialBanner"

    FontLoader {
        source: "../../../tools/golden/fonts/Roboto-Regular.ttf"
    }
    FontLoader {
        source: "../../../tools/golden/fonts/Roboto-Medium.ttf"
    }
    SignalSpy {
        id: pressed

        signalName: "pressed"
        target: behind
    }

    Item {
        id: stage

        width: 360
        height: 200
        Theme.brightness: Theme.Light
        Theme.fontFamily: "Roboto"
        Theme.platform: Theme.MacOS

        MouseArea {
            id: behind

            anchors.fill: parent
        }
    }

    component BannerOf: MaterialBanner {
        property list<string> labels: ["Action"]

        function action(i: int): TextButton {
            return buttons.itemAt(i) as TextButton;
        }

        width: 360
        text: "Supporting text"

        Repeater {
            id: buttons

            model: parent.parent.labels // qmllint disable missing-property

            TextButton {
                required property string modelData

                text: modelData
            }
        }
    }

    Component {
        id: bannerComponent

        BannerOf {}
    }

    Component {
        id: iconComponent

        Icon {
            name: "cloud_off"
        }
    }

    // material_banner/single.enabled.macos.light.json
    function test_oneAction() {
        const banner = createBanner({});
        compare(banner.implicitHeight, 54);
        compareBox(banner.background, [0, 0, 360, 54], "surface");
        compareBox(banner.labelItem, [16, 18, 262.767, 20], "text");
        compareBox(banner.action(0).background, [286.767, 12, 65.233, 32], "action");
        compare((banner.labelItem as Label).font.pixelSize, 14);
        // the line in the lowest row
        const image = grabImage(stage);
        compare(Pixels.at(image, stage, 8, 52), banner.Theme.colorScheme.surfaceContainerLow);
        compare(Pixels.at(image, stage, 8, 53), banner.Theme.colorScheme.outlineVariant);
    }

    // material_banner/actions.enabled.macos.light.json, and the same mirrored
    function test_moreActionsAndLeading() {
        const banner = createBanner({
            "labels": ["Dismiss", "Try again"],
            "text": "A supporting text that is too long for one line of the banner",
            "leading": iconComponent.createObject(null)
        });
        compareBox(banner.background, [0, 0, 360, 120], "surface");
        compareBox(banner.leading, [16, 32, 24, 24], "leading");
        compareBox(banner.labelItem, [56, 24, 288, 40], "text");
        compareBox(banner.action(0).background, [186.399, 78, 74.855, 32], "first action");
        compareBox(banner.action(1).background, [269.254, 78, 82.746, 32], "second action");

        banner.LayoutMirroring.enabled = true;
        settle(banner);
        compareBox(banner.leading, [320, 32, 24, 24], "leading, mirrored");
        compareBox(banner.labelItem, [16, 24, 288, 40], "text, mirrored");
        compareBox(banner.action(0).background, [98.746, 78, 74.855, 32], "first action, mirrored");

        // an item in place of another, or none
        const other = iconComponent.createObject(null) as Icon;
        const first = banner.leading;
        banner.leading = other;
        compare(first.parent, null);
        banner.leading = null;
        compare(other.parent, null);
        compareBox(banner.labelItem, [16, 24, 328, 40], "text alone, mirrored");
        first.destroy();
        other.destroy();
    }

    // material_banner/column.enabled.macos.light.json
    function test_actionsBelowEachOther() {
        const banner = createBanner({
            "labels": ["Do not ask for this again", "Open the settings now"]
        });
        compareBox(banner.background, [0, 0, 360, 112], "surface");
        compareBox(banner.action(0).background, [172.901, 48, 179.099, 32], "first action");
        compareBox(banner.action(1).background, [185.921, 80, 166.079, 32], "second action");
    }

    // An action that is hidden is none: one is left, and stands beside the text
    function test_hiddenAction() {
        const banner = createBanner({
            "labels": ["Dismiss", "Action"]
        });
        compare(banner.implicitHeight, 24 + 20 + 4 + 52);
        banner.action(0).visible = false;
        tryCompare(banner, "implicitHeight", 54);
        compareBox(banner.action(1).background, [286.767, 12, 65.233, 32], "the action left");
    }

    // The text and the one action beside it have a text scale of at most 1.5
    // (_kMaxContentTextScaleFactor, banner.dart:28, :428-443); actions below the text are not
    // clamped (:446)
    function test_textScale() {
        const banner = createBanner({});
        const label = banner.labelItem as Label;
        try {
            stage.Theme.textScale = 2;
            settle(banner);
            // bodyMedium 14 * 1.5 = 21, its line 21 * 20 / 14 = 30
            compare(label.font.pixelSize, 21);
            compare(label.height, 30);
            compare(banner.action(0).Theme.textScale, 1.5);
            // labelLarge 14 * 1.5
            compare(banner.action(0).font.pixelSize, 21);

            banner.labels = ["Dismiss", "Action"];
            settle(banner);
            compare(label.font.pixelSize, 21);
            compare(banner.action(0).Theme.textScale, 2);
            compare(banner.action(0).font.pixelSize, 28);

            stage.Theme.textScale = 1.2;
            compare(banner.action(0).Theme.textScale, 1.2);
            compare(label.font.pixelSize, 17);
            banner.labels = ["Action"];
            settle(banner);
            compare(banner.action(0).Theme.textScale, 1.2);
        } finally {
            stage.Theme.textScale = undefined;
        }
        compare(label.font.pixelSize, 14);
        compare(label.height, 20);
        compare(banner.action(0).Theme.textScale, 1);
    }

    // material_banner/raised.enabled.macos.light.json: no line, and the room below the surface
    function test_elevation() {
        const banner = createBanner({
            "elevation": 1
        });
        compare(banner.implicitHeight, 64);
        compareBox(banner.background, [0, 0, 360, 54], "surface");
        const image = grabImage(stage);
        compare(Pixels.at(image, stage, 8, 53), banner.Theme.colorScheme.surfaceContainerLow);
    }

    // The bare surface and the text take no press, an action keeps its own
    function test_pressesGoThrough() {
        const banner = createBanner({});
        pressed.clear();
        mouseClick(banner, 8, 8);
        compare(pressed.count, 1);
        mouseClick(banner.labelItem);
        compare(pressed.count, 2);
        mouseClick(banner.action(0));
        compare(pressed.count, 2);
    }
}
