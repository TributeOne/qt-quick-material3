// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import QtTest
import Material3

// The buttons of a ListItemRevealLayout under Theme.Material3Expressive: the strip is as wide,
// and each button stands where it stands and measures what it measures, as with
// Theme.Material3, for IconButtons of the default size (ListItemRevealLayout.qml). With two
// and with three buttons, where the theme pads tap targets and where it does not, made in
// either level and switched to the other and back, and in a row. The buttons are those of
// the layout's own sample (an implicit width of 64 and margins of 2), plain ones, and ones
// with a padding or an icon size of the app's.
TestCase {
    id: testCase

    component Stage: Item {
        width: 600
        height: 200
        Theme.brightness: Theme.Light
    }

    // An icon button with what an app may give one, by the kind of its strip
    component Action: IconButton {
        required property string kind

        variant: kind === "sample" ? IconButton.Filled : IconButton.Standard
        icon.name: "delete"
        Layout.leftMargin: kind === "sample" ? 2 : 0
        Layout.rightMargin: kind === "sample" ? 2 : 0
        Component.onCompleted: {
            if (kind === "sample")
                implicitWidth = 64;
            // an implicit width of the app's that is the padded tap target's
            if (kind === "tapTargetWide")
                implicitWidth = 48;
            if (kind === "padding") {
                leftPadding = 20;
                rightPadding = 12;
            }
            if (kind === "iconSize")
                iconSize = 30;
        }
    }

    component Strip: ListItemRevealLayout {
        id: strip

        property string kind: "plain"
        property int count: 2

        height: 68

        Action {
            kind: strip.kind
        }

        Action {
            kind: strip.kind
        }

        Action {
            kind: strip.kind
            visible: strip.count > 2
        }
    }

    function createStage(platform: int, expressive: bool): Stage {
        const stage = createTemporaryObject(stageComponent, testCase.parent) as Stage;
        verify(stage);
        stage.Theme.platform = platform;
        stage.Theme.styleVariant = expressive ? Theme.Material3Expressive : Theme.Material3;
        return stage;
    }

    function buttonsOf(strip: ListItemRevealLayout): list<IconButton> {
        const buttons = [];
        for (const child of strip.children) {
            const button = child as IconButton;
            if (button !== null && button.visible)
                buttons.push(button);
        }
        return buttons;
    }

    // The strip at rest: its width, and of each button the place, the size, the drawn
    // container and the icon's size
    function measures(strip: ListItemRevealLayout): var {
        strip.width = strip.intrinsicWidth;
        const values = [strip.intrinsicWidth];
        for (const button of testCase.buttonsOf(strip))
            values.push([button.x, button.y, button.width, button.height, button.background.x, button.background.width, button.background.height, button.iconSize]);
        return values;
    }

    function test_stripIsTheSameInBothLevels_data(): list<var> {
        // the width of one button with its margins, where tap targets are padded and where
        // they are not: the sample 2 + 64 + 2; a plain button its tap target or its container
        // of 40; with paddings 20 + 20 + 12; with an icon of 30, 8 + 30 + 8 or the tap target;
        // an implicit width of 48 that the app gives
        const kinds = [["sample", 68, 68], ["plain", 48, 40], ["padding", 52, 52], ["iconSize", 48, 46], ["tapTargetWide", 48, 48]];
        const rows = [];
        for (const kind of kinds) {
            for (const count of [2, 3]) {
                for (const platform of [["android", Theme.Android], ["macos", Theme.MacOS]]) {
                    for (const expressive of [false, true]) {
                        rows.push({
                            "tag": kind[0] + ", " + count + ", " + platform[0] + (expressive ? ", made with Expressive" : ", made with Material 3"),
                            "kind": kind[0],
                            "count": count,
                            "platform": platform[1],
                            "expressive": expressive,
                            "width": count * (platform[1] === Theme.Android ? kind[1] : kind[2])
                        });
                    }
                }
            }
        }
        return rows;
    }

    function test_stripIsTheSameInBothLevels(data) {
        const stage = createStage(data.platform, data.expressive);
        compare(stage.Theme.tapTargetSize, data.platform === Theme.Android ? Theme.Padded : Theme.ShrinkWrap);
        const strip = createTemporaryObject(stripComponent, stage, {
            "kind": data.kind,
            "count": data.count
        }) as ListItemRevealLayout;
        verify(strip);
        compare(buttonsOf(strip).length, data.count);

        // what a strip that was made with Material 3 and never left it measures
        const plainStage = createStage(data.platform, false);
        const plain = createTemporaryObject(stripComponent, plainStage, {
            "kind": data.kind,
            "count": data.count
        }) as ListItemRevealLayout;
        const reference = measures(plain);
        compare(reference[0], data.width);
        compare(reference.length, data.count + 1);

        let expressive = data.expressive;
        for (let round = 0; round < 3; ++round) {
            const what = "round " + round + (expressive ? ", Expressive" : ", Material 3");
            compare(strip.intrinsicWidth, data.width, what);
            compare(measures(strip), reference, what);
            for (const button of buttonsOf(strip))
                compare((button.background as ButtonContainer).expressive, expressive, what);
            expressive = !expressive;
            stage.Theme.styleVariant = expressive ? Theme.Material3Expressive : Theme.Material3;
        }
    }

    // In a row: the strip of the sample's two buttons is 136 wide in both levels, and the
    // content opens that far
    function test_rowOpensAsFar_data(): list<var> {
        return [
            {
                "tag": "android",
                "platform": Theme.Android
            },
            {
                "tag": "macos",
                "platform": Theme.MacOS
            }
        ];
    }

    function test_rowOpensAsFar(data) {
        const stage = createStage(data.platform, false);
        const row = createTemporaryObject(rowComponent, stage) as SwipeableListItem;
        verify(row);
        compare(row.endRevealLayout.intrinsicWidth, 136);
        stage.Theme.styleVariant = Theme.Material3Expressive;
        compare(row.endRevealLayout.intrinsicWidth, 136);
        row.setSwipeState(SwipeableListItem.Open, row.endRevealLayout, false);
        tryCompare(row, "swipeState", SwipeableListItem.Open);
        tryCompare(row.endRevealLayout, "width", 136);
        const buttons = buttonsOf(row.endRevealLayout);
        compare([buttons[0].x, buttons[0].width, buttons[1].x, buttons[1].width], [2, 64, 70, 64]);
        stage.Theme.styleVariant = Theme.Material3;
        compare(row.endRevealLayout.width, 136);
        compare([buttons[0].x, buttons[0].width, buttons[1].x, buttons[1].width], [2, 64, 70, 64]);
    }

    name: "RevealExpressive"
    when: windowShown
    width: 620
    height: 220

    Component {
        id: stageComponent

        Stage {}
    }

    Component {
        id: stripComponent

        Strip {}
    }

    Component {
        id: rowComponent

        SwipeableListItem {
            width: 400
            height: 68

            swipeableItem: ListTile {
                title: "Title"
            }
            endRevealLayout: ListItemRevealLayout {
                Action {
                    kind: "sample"
                }

                Action {
                    kind: "sample"
                }
            }
        }
    }
}
