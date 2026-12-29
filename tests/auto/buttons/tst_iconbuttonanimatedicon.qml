// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtTest
import Material3

// An AnimatedIcon in an IconButton (animatedIcon): the source's IconButton takes any widget as
// its icon and gives it its color and size (icon_button.dart:817-823). It stands where the
// button's named icon stands, in its color at every moment, so each function compares with a
// button that has a named icon.
TestCase {
    id: testCase

    name: "IconButtonAnimatedIcon"
    when: windowShown
    width: 400
    height: 300

    component Pair: Item {
        id: pair

        property alias named: namedButton
        property alias button: animatedButton
        property alias icon: animatedIcon
        property int level: Theme.Material3
        property int variant: IconButton.Filled
        property int sizeVariant: ButtonSizeVariant.Small
        property bool on: true

        Theme.styleVariant: pair.level

        IconButton {
            id: namedButton

            enabled: pair.on
            variant: pair.variant
            sizeVariant: pair.sizeVariant
            icon.name: "play_arrow"
        }

        IconButton {
            id: animatedButton

            y: 150
            enabled: pair.on
            variant: pair.variant
            sizeVariant: pair.sizeVariant
            text: "Play"
            animatedIcon: AnimatedIcon {
                id: animatedIcon

                icon: AnimatedIcons.PlayPause
                progress: 0
            }
        }
    }

    function createPair(): Pair {
        return createTemporaryObject(pairComponent, testCase) as Pair;
    }

    function colorOf(button: IconButton): color {
        return (button.iconItem as Icon).color;
    }

    // The place of the icon in its button
    function placeIn(button: IconButton, icon: Item): rect {
        return icon.mapToItem(button, 0, 0, icon.width, icon.height);
    }

    function test_none() {
        const button = createTemporaryObject(plainComponent, testCase) as IconButton;
        compare(button.animatedIcon, null);
        compare(button.iconItem, null);
    }

    function test_place_data() {
        return [
            {
                tag: "Material 3",
                level: Theme.Material3,
                sizeVariant: ButtonSizeVariant.Small,
                iconSize: 0
            },
            {
                tag: "Expressive, default size",
                level: Theme.Material3Expressive,
                sizeVariant: ButtonSizeVariant.Small,
                iconSize: 0
            },
            {
                tag: "Expressive, medium",
                level: Theme.Material3Expressive,
                sizeVariant: ButtonSizeVariant.Medium,
                iconSize: 0
            },
            {
                tag: "Expressive, extra large",
                level: Theme.Material3Expressive,
                sizeVariant: ButtonSizeVariant.XLarge,
                iconSize: 0
            },
            {
                tag: "a size that makes the button grow",
                level: Theme.Material3,
                sizeVariant: ButtonSizeVariant.Small,
                iconSize: 61.5
            }
        ];
    }

    function test_place(data) {
        const pair = createPair();
        pair.level = data.level;
        pair.sizeVariant = data.sizeVariant;
        if (data.iconSize > 0) {
            pair.named.iconSize = data.iconSize;
            pair.button.iconSize = data.iconSize;
        }
        compare(pair.button.width, pair.named.width);
        compare(pair.button.height, pair.named.height);
        const place = testCase.placeIn(pair.button, pair.icon);
        compare(place, testCase.placeIn(pair.named, pair.named.iconItem));
        compare(place.width, pair.button.iconSize);
        compare(testCase.placeIn(pair.button, pair.button.iconItem), place);
        // and in a button that is given a size
        pair.named.width = pair.button.width = 91;
        compare(testCase.placeIn(pair.button, pair.icon), testCase.placeIn(pair.named, pair.named.iconItem));
    }

    function test_color_data() {
        return [
            {
                tag: "standard",
                variant: IconButton.Standard
            },
            {
                tag: "filled",
                variant: IconButton.Filled
            },
            {
                tag: "tonal",
                variant: IconButton.FilledTonal
            },
            {
                tag: "outlined",
                variant: IconButton.Outlined
            }
        ];
    }

    function test_color(data) {
        const pair = createPair();
        pair.variant = data.variant;
        wait(250);
        compare(pair.icon.color, pair.button.color);
        compare(pair.icon.color, testCase.colorOf(pair.named));
        // on the way there it is tested in animatedicon/tst_animatediconmotion.cpp
        pair.on = false;
        tryVerify(() => Qt.colorEqual(pair.icon.color, pair.button.disabledColor));
        compare(pair.icon.color, testCase.colorOf(pair.named));
        compare(pair.icon.color.a.toFixed(2), "0.38");
        // the color an app gives the button, a transparent one too
        pair.on = true;
        pair.button.color = "#ff00ff00";
        tryCompare(pair.icon, "color", "#00ff00");
        pair.button.color = "transparent";
        tryCompare(pair.icon, "color", "#00000000");
    }

    // What an app sets on the icon stays (animated_icons.dart:111, 114), and it is in the middle
    function test_ownColorAndSize() {
        const pair = createPair();
        pair.icon.color = "#ffff0000";
        pair.icon.size = 15;
        compare(pair.icon.color, "#ff0000");
        const place = testCase.placeIn(pair.button, pair.icon);
        compare(place.width, 15);
        compare(place.x + 7.5, pair.button.width / 2);
        compare(place.y + 7.5, pair.button.height / 2);
        pair.icon.visible = false;
        pair.button.text = "Pause";
        compare(pair.icon.visible, false);
    }

    function test_nameIsTheButtons() {
        const pair = createPair();
        compare(pair.button.Accessible.name, "Play");
        compare(pair.icon.Accessible.name, "");
        pair.button.text = "Pause";
        compare(pair.button.Accessible.name, "Pause");
    }

    // icon_button.dart:820-823: selectedIcon in the place of the icon while selected
    function test_selectedIcon() {
        const pair = createPair();
        const button = pair.button;
        button.icon.name = "add";
        compare((button.iconItem as Icon).name, "");
        button.checkable = true;
        button.selectedIcon = "bookmark";
        compare(pair.icon.parent, button.iconItem);
        button.checked = true;
        compare((button.iconItem as Icon).name, "bookmark");
        compare(pair.icon.parent, null);
        button.checked = false;
        compare((button.iconItem as Icon).name, "");
        compare(pair.icon.parent, button.iconItem);
        compare(testCase.placeIn(button, pair.icon), testCase.placeIn(button, button.iconItem));
    }

    function test_replacedAndTaken() {
        const pair = createPair();
        const button = pair.button;
        const first = pair.icon;
        const second = createTemporaryObject(iconComponent, testCase) as AnimatedIcon;
        compare(second.color, "#123456");
        button.animatedIcon = second;
        compare(second.parent, button.iconItem);
        compare(first.parent, null);
        // given back, it is an item like any other
        button.animatedIcon = null;
        compare(second.parent, null);
        compare(button.iconItem, null);
        second.parent = pair;
        second.x = 3;
        button.icon.name = "add";
        compare((button.iconItem as Icon).name, "add");
        button.animatedIcon = first;
        compare(first.parent, button.iconItem);
        compare(second.parent, pair);
        compare(second.x, 3);
        compare(second.size, 24);
    }

    // Beside a button with a named icon, in what a view makes: what the app binds to its own file
    // follows in both. The file is a text here, since this one has ComponentBehavior: Bound,
    // with which the ids of a file are found at any time; an app's file may be without it.
    function test_madeByAView_data() {
        return [
            {
                tag: "Loader",
                host: "Loader { sourceComponent: both }"
            },
            {
                tag: "Repeater",
                host: "Row { Repeater { model: 1; delegate: both } }"
            },
            {
                tag: "ListView",
                host: "ListView { width: 100; height: 50; model: 1; delegate: both }"
            }
        ];
    }

    function test_madeByAView(data) {
        failOnWarning(/TypeError|ReferenceError|Binding loop/);
        const bound = `checkable: true; checked: page.on; enabled: page.on
            color: page.on ? "#112233" : "#445566"; selectedIcon: page.on ? "bookmark" : ""`;
        const page = createTemporaryQmlObject(`
            import QtQuick
            import Material3
            Item {
                id: page
                property bool on: false
                Component {
                    id: both
                    Item {
                        width: 100; height: 50
                        IconButton { objectName: "named"; icon.name: "add"; ${bound} }
                        IconButton {
                            objectName: "animated"
                            animatedIcon: AnimatedIcon {
                                icon: AnimatedIcons.PlayPause; progress: page.on ? 1 : 0
                            }
                            ${bound}
                        }
                    }
                }
                ${data.host}
            }`, testCase);
        tryVerify(() => findChild(page, "animated") !== null);
        const named = findChild(page, "named") as IconButton;
        const animated = findChild(page, "animated") as IconButton;
        const icon = animated.animatedIcon;
        for (const on of [true, false, true]) {
            page["on"] = on;
            for (const button of [named, animated]) {
                compare(button.checked, on, button.objectName);
                compare(button.enabled, on, button.objectName);
                compare(button.color, on ? "#112233" : "#445566", button.objectName);
                compare(button.selectedIcon, on ? "bookmark" : "", button.objectName);
            }
            compare((named.iconItem as Icon).name, on ? "bookmark" : "add");
            compare((animated.iconItem as Icon).name, on ? "bookmark" : "");
            compare(icon.progress, on ? 1 : 0);
            compare(icon.parent, on ? null : animated.iconItem);
        }
    }

    // An app may delete the icon, or the button before the icon
    function test_destroyed() {
        const pair = createPair();
        const button = pair.button;
        const icon = iconComponent.createObject(testCase) as AnimatedIcon;
        button.animatedIcon = icon;
        icon.destroy();
        tryCompare(button, "animatedIcon", null);
        compare(button.iconItem, null);
        button.icon.name = "add";
        compare((button.iconItem as Icon).name, "add");

        const outlives = createTemporaryObject(iconComponent, testCase) as AnimatedIcon;
        const short = plainComponent.createObject(testCase) as IconButton;
        short.animatedIcon = outlives;
        compare(outlives.parent, short.iconItem);
        short.destroy();
        tryCompare(outlives, "parent", null);
        outlives.parent = testCase;
        outlives.progress = 1;
        compare(outlives.width, 24);
    }

    // The button of docs/components.md: a click turns the icon, the shape and the name. How they
    // move is tested in stepped time, in animatedicon/tst_animatediconmotion.cpp
    function test_playAndPause() {
        // beside the test case, which is not visible: a click has to find the button
        const button = createTemporaryObject(playComponent, testCase.parent) as PlayButton;
        const container = button.background as Rectangle;
        const icon = button.animatedIcon;
        compare(button.Accessible.name, "Play");
        compare(icon.progress, 0);
        for (const playing of [true, false]) {
            mouseClick(button);
            compare(button.playing, playing);
            compare(button.Accessible.name, playing ? "Pause" : "Play");
            const end = playing ? 1 : 0;
            tryCompare(icon, "progress", end);
            tryCompare(container, "radius", playing ? 16 : Shapes.full);
        }
    }

    component PlayButton: IconButton {
        id: play

        property bool playing: false

        Theme.styleVariant: Theme.Material3Expressive
        variant: IconButton.Filled
        sizeVariant: ButtonSizeVariant.Medium
        shapeVariant: play.playing ? ButtonShapeVariant.Square : ButtonShapeVariant.Round
        text: play.playing ? "Pause" : "Play"
        onClicked: play.playing = !play.playing

        animatedIcon: AnimatedIcon {
            icon: AnimatedIcons.PlayPause
            progress: play.playing ? 1 : 0

            Behavior on progress {
                NumberAnimation {
                    duration: Durations.short4
                    easing.type: Easing.BezierSpline
                    easing.bezierCurve: Easings.legacy
                }
            }
        }
    }

    Component {
        id: playComponent

        PlayButton {}
    }

    Component {
        id: pairComponent

        Pair {}
    }

    Component {
        id: plainComponent

        IconButton {}
    }

    Component {
        id: iconComponent

        AnimatedIcon {
            icon: AnimatedIcons.PlayPause
            progress: 0
            color: "#ff123456"
        }
    }
}
