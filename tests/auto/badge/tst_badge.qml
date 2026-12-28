// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtTest
import Material3
import "../pixels.js" as Pixels

// Badge: its defaults, the size and the place of the small and the large badge over its child
// (badge.dart), both layout directions, what else may be declared in it, its place on the icon of
// a button, the presses that go through it, and what is drawn.
TestCase {
    id: testCase

    component IconBadge: Item {
        property alias badge: badgeItem
        property alias icon: iconItem

        width: 100
        height: 80

        Badge {
            id: badgeItem

            x: 30
            y: 30

            Icon {
                id: iconItem

                name: "mail"
            }
        }
    }

    component ButtonBadge: Item {
        id: buttonBadge

        property alias badge: badgeItem
        property alias button: buttonItem
        property int clicks: 0

        width: 100
        height: 100

        Badge {
            id: badgeItem

            x: 20
            y: 20
            label: "1000"

            IconButton {
                id: buttonItem

                icon.name: "mail"
                onClicked: ++buttonBadge.clicks
            }
        }
    }

    // The badge around the icon in a button, the source's IconButton(icon: Badge(child: Icon))
    component InButton: Item {
        id: inButton

        property alias badge: badgeItem
        property alias button: buttonItem
        property int clicks: 0

        width: 100
        height: 100

        IconButton {
            id: buttonItem

            icon.name: "mail"
            onClicked: ++inButton.clicks

            Badge {
                id: badgeItem

                parent: buttonItem.iconItem
                anchors.fill: parent
                z: 1
                label: "3"

                Item {}
            }
        }
    }

    // A black badge on the white window, without a child
    component Alone: Item {
        property alias badge: badgeItem

        width: 64
        height: 64

        Badge {
            id: badgeItem

            backgroundColor: "#000000"
            textColor: "#000000"
        }
    }

    // A child that is laid out by the item it is in
    component Filled: Item {
        property alias badge: badgeItem
        property alias box: boxItem

        width: 64
        height: 64

        Badge {
            id: badgeItem

            width: 40
            height: 32

            Rectangle {
                id: boxItem

                anchors.fill: parent
            }
        }
    }

    // What is declared in a badge beside its child, and a child after another one
    component Mixed: Item {
        id: mixed

        property alias two: twoBadge
        property alias withHandlers: handlerBadge
        property alias onlyTimer: timerBadge
        property alias repeated: repeatedBadge
        property alias repeater: repeaterItem
        property int taps: 0
        property int ticks: 0

        width: 180
        height: 180

        Badge {
            id: twoBadge

            Item {
                width: 30
                height: 20
            }

            Item {
                width: 50
                height: 40
            }
        }

        Badge {
            id: handlerBadge

            y: 60

            Timer {
                interval: 1
                running: true
                onTriggered: ++mixed.ticks
            }

            TapHandler {
                onTapped: ++mixed.taps
            }

            Item {
                width: 30
                height: 20
            }
        }

        Badge {
            id: timerBadge

            x: 60
            y: 60
            label: "3"

            Timer {
                interval: 1
            }
        }

        Badge {
            id: repeatedBadge

            y: 120

            Repeater {
                id: repeaterItem

                model: 2

                Item {
                    required property int index

                    width: 30 + 10 * index
                    height: 20
                }
            }
        }
    }

    // A label and a count declared together, a badge without a child that is given a size, one
    // around a child of no size, and one whose child has a z of its own
    component Special: Item {
        property alias both: bothBadge
        property alias sized: sizedBadge
        property alias empty: emptyBadge
        property alias covered: coveredBadge

        width: 180
        height: 180

        Badge {
            id: bothBadge

            label: "new"
            count: 5
        }

        Badge {
            id: sizedBadge

            y: 30
            width: 60
            height: 24
            label: "3"
        }

        Badge {
            id: emptyBadge

            x: 90
            y: 30
            label: "3"

            Item {}
        }

        Badge {
            id: coveredBadge

            x: 20
            y: 80
            backgroundColor: "#ff0000"
            smallSize: 20

            Rectangle {
                z: 5
                width: 40
                height: 40
                color: "#0000ff"
            }
        }
    }

    // A badge larger than its child
    component Larger: Item {
        property alias badge: badgeItem
        property alias box: boxItem
        property alias centered: centeredBox

        width: 100
        height: 100

        Badge {
            id: badgeItem

            width: 40
            height: 32

            Item {
                id: boxItem

                width: 24
                height: 24
            }
        }

        Badge {
            y: 50
            width: 40
            height: 32

            Item {
                id: centeredBox

                anchors.centerIn: parent
                width: 24
                height: 24
            }
        }
    }

    component InBar: NavigationBar {
        property alias badge: badgeItem
        property alias destination: homeItem

        width: 200
        primary: false

        NavigationDestination {
            id: homeItem

            text: "Home"
            icon.name: "mail"
            selectedIcon: "album"

            Badge {
                id: badgeItem

                parent: homeItem.iconItem
                anchors.fill: parent
                z: 1
                label: "3"

                Item {}
            }
        }

        NavigationDestination {
            text: "Search"
            icon.name: "search"
        }
    }

    function createIconBadge(properties: var): IconBadge {
        const scene = createTemporaryObject(iconComponent, testCase.parent) as IconBadge;
        for (const name in properties)
            scene.badge[name] = properties[name];
        return scene;
    }

    // The box of the pill or the dot in the badge's own coordinates
    function boxOf(badge: Badge): rect {
        const box = badge.background;
        return box.mapToItem(badge, Qt.rect(0, 0, box.width, box.height));
    }

    function test_defaults() {
        const badge = createIconBadge({}).badge;
        compare(badge.label, "");
        compare(badge.count, -1);
        compare(badge.maxCount, 999); // badge.dart:88
        compare(badge.isLabelVisible, true); // badge.dart:66
        // generated/badge_defaults_m3.g.dart:13-16
        compare(badge.smallSize, 6);
        compare(badge.largeSize, 16);
        compare(badge.horizontalPadding, 4);
        compare(badge.verticalPadding, 0);
        compare(badge.alignment, Qt.AlignTop | Qt.AlignRight);
        compare(badge.offset, Qt.point(4, -4)); // badge.dart:238
        // generated/badge_defaults_m3.g.dart:24-30
        compare(badge.backgroundColor, badge.Theme.colorScheme.error);
        compare(badge.textColor, badge.Theme.colorScheme.onError);
        compare(badge.textStyle.fontSize, 11);
        compare(badge.textStyle.pixelLineHeight, 16);
        compare(badge.labelItem, null);
    }

    // The badge is as large as its child; what reaches out of it takes no room (badge.dart:246)
    function test_sizeIsTheChilds() {
        const scene = createIconBadge({});
        compare(Qt.size(scene.badge.width, scene.badge.height), Qt.size(24, 24));
        scene.badge.label = "999+";
        compare(Qt.size(scene.badge.width, scene.badge.height), Qt.size(24, 24));
        scene.icon.size = 40;
        compare(Qt.size(scene.badge.width, scene.badge.height), Qt.size(40, 40));
        compare(boxOf(scene.badge).x, 40 - 16 + 4);
    }

    // badge.dart:350-367: the resolved alignment in the box less widthOffset in x, whole in y;
    // the small badge without the offset (badge.dart:253)
    function test_smallPlace_data() {
        return [
            {
                tag: "top end",
                alignment: Qt.AlignTop | Qt.AlignRight,
                x: 18,
                y: 0,
                mirroredX: 0
            },
            {
                tag: "top start",
                alignment: Qt.AlignTop | Qt.AlignLeft,
                x: 0,
                y: 0,
                mirroredX: 18
            },
            {
                tag: "center",
                alignment: Qt.AlignCenter,
                x: 9,
                y: 12,
                mirroredX: 9
            },
            {
                tag: "bottom end",
                alignment: Qt.AlignBottom | Qt.AlignRight,
                x: 18,
                y: 24,
                mirroredX: 0
            }
        ];
    }

    function test_smallPlace(data) {
        const scene = createIconBadge({
            alignment: data.alignment,
            offset: Qt.point(50, 50)
        });
        compare(boxOf(scene.badge), Qt.rect(data.x, data.y, 6, 6));
        scene.LayoutMirroring.enabled = true;
        scene.LayoutMirroring.childrenInherit = true;
        compare(boxOf(scene.badge), Qt.rect(data.mirroredX, data.y, 6, 6));
        scene.badge.smallSize = 10;
        compare(boxOf(scene.badge).width, 10);
        compare(boxOf(scene.badge).height, 10);
    }

    // The large badge: the offset, 8 more in y (badge.dart:240-244) and half of the badge's
    // height less (badge.dart:362-365). From right to left the default offset is -4 in x.
    function test_largePlace_data() {
        return [
            {
                tag: "top end",
                alignment: Qt.AlignTop | Qt.AlignRight,
                x: 12,
                y: -4,
                mirroredX: -4
            },
            {
                tag: "top start",
                alignment: Qt.AlignTop | Qt.AlignLeft,
                x: 4,
                y: -4,
                mirroredX: 4
            },
            {
                tag: "center",
                alignment: Qt.AlignCenter,
                x: 8,
                y: 8,
                mirroredX: 0
            },
            {
                tag: "bottom end",
                alignment: Qt.AlignBottom | Qt.AlignRight,
                x: 12,
                y: 20,
                mirroredX: -4
            }
        ];
    }

    function test_largePlace(data) {
        const scene = createIconBadge({
            label: "3",
            alignment: data.alignment
        });
        compare(boxOf(scene.badge), Qt.rect(data.x, data.y, 16, 16));
        scene.LayoutMirroring.enabled = true;
        scene.LayoutMirroring.childrenInherit = true;
        compare(boxOf(scene.badge), Qt.rect(data.mirroredX, data.y, 16, 16));
    }

    // An offset an app gives is not turned round (badge.dart:243-244)
    function test_ownOffset() {
        const scene = createIconBadge({
            label: "3",
            offset: Qt.point(10, 2)
        });
        compare(boxOf(scene.badge), Qt.rect(18, 2, 16, 16));
        scene.LayoutMirroring.enabled = true;
        scene.LayoutMirroring.childrenInherit = true;
        compare(boxOf(scene.badge), Qt.rect(10, 2, 16, 16));
    }

    // _RenderIntrinsicHorizontalStadium (badge.dart:457-470): as high as the label with its
    // padding, at least largeSize; as wide as the label with its padding, at least its height
    function test_largeSize() {
        const scene = createIconBadge({
            label: "1"
        });
        const badge = scene.badge;
        compare(boxOf(badge).width, 16);
        compare((badge.background as Rectangle).radius, 8);
        // the label in the middle
        const label = badge.labelItem;
        compare(label.height, 16);
        fuzzyCompare(label.x + label.width / 2, 8, 0.01);
        compare(label.y, 0);

        // a wide label grows to the right only, from the same left edge, in both directions
        badge.label = "999+";
        const wide = boxOf(badge);
        fuzzyCompare(wide.width, badge.labelItem.width + 8, 0.01);
        verify(wide.width > 24);
        compare(wide.x, 12);
        compare(badge.labelItem.x, 4);
        scene.LayoutMirroring.enabled = true;
        scene.LayoutMirroring.childrenInherit = true;
        compare(boxOf(badge).x, -4);
        scene.LayoutMirroring.enabled = false;

        badge.label = "1";
        badge.largeSize = 24;
        // 24 - 24 + 4, -4 + 8 - 12
        compare(boxOf(badge), Qt.rect(4, -8, 24, 24));
        compare(badge.labelItem.y, 4);
        // never lower than the label
        badge.largeSize = 10;
        compare(boxOf(badge), Qt.rect(18, -4, 16, 16));
        badge.verticalPadding = 3;
        compare(boxOf(badge), Qt.rect(18, -7, 22, 22));
        badge.horizontalPadding = 20;
        fuzzyCompare(boxOf(badge).width, badge.labelItem.width + 40, 0.01);
    }

    function test_textStyle() {
        const badge = createIconBadge({
            label: "3"
        }).badge;
        badge.textStyle = badge.Theme.textTheme.titleLarge;
        compare(badge.labelItem.height, 28);
        compare(boxOf(badge).height, 28);
        compare((badge.labelItem as Text).font.pixelSize, 22);
        // the text's color is textColor whatever the style (badge.dart:205-207)
        compare((badge.labelItem as Text).color, badge.Theme.colorScheme.onError);
        badge.textColor = "#00ff00";
        compare((badge.labelItem as Text).color, "#00ff00");
    }

    function test_textScale() {
        const badge = createIconBadge({
            label: "3"
        }).badge;
        badge.Theme.textScale = 2;
        compare(badge.labelItem.height, 32);
        // half of its height less, the place in x by largeSize
        compare(boxOf(badge), Qt.rect(12, -12, 32, 32));
    }

    // Badge.count (badge.dart:77-93)
    function test_count() {
        const badge = createIconBadge({
            count: 0
        }).badge;
        compare(badge.label, "0");
        compare((badge.labelItem as Text).text, "0");
        badge.count = 999;
        compare(badge.label, "999");
        badge.count = 1000;
        compare(badge.label, "999+");
        badge.maxCount = 99;
        compare(badge.label, "99+");
        badge.count = 99;
        compare(badge.label, "99");
        badge.count = -1;
        compare(badge.label, "");
        compare(boxOf(badge).width, 6);
        badge.count = 5;
        badge.label = "new";
        compare((badge.labelItem as Text).text, "new");
    }

    // Without isLabelVisible there is the child only, also of a small badge (badge.dart:188-190)
    function test_notVisible() {
        const scene = createIconBadge({
            isLabelVisible: false
        });
        compare(scene.badge.background, null);
        compare(scene.badge.width, 24);
        verify(scene.icon.visible);
        scene.badge.label = "3";
        compare(scene.badge.background, null);
        compare(scene.badge.labelItem, null);
        scene.badge.isLabelVisible = true;
        compare(boxOf(scene.badge).width, 16);
        // what was drawn is hidden, the large badge and the dot
        const large = scene.badge.background;
        const label = scene.badge.labelItem;
        verify(large.visible);
        verify(label.visible);
        scene.badge.isLabelVisible = false;
        compare(large.visible, false);
        compare(label.visible, false);
        scene.badge.label = "";
        scene.badge.isLabelVisible = true;
        const dot = scene.badge.background;
        verify(dot.visible);
        scene.badge.isLabelVisible = false;
        compare(dot.visible, false);
        verify(scene.icon.visible);
    }

    // Without a child it is the badge alone (badge.dart:230-232)
    function test_alone() {
        const badge = (createTemporaryObject(aloneComponent, testCase.parent) as Alone).badge;
        compare(Qt.size(badge.width, badge.height), Qt.size(6, 6));
        compare(boxOf(badge), Qt.rect(0, 0, 6, 6));
        badge.label = "3";
        compare(Qt.size(badge.width, badge.height), Qt.size(16, 16));
        compare(boxOf(badge), Qt.rect(0, 0, 16, 16));
        badge.isLabelVisible = false;
        compare(Qt.size(badge.width, badge.height), Qt.size(0, 0));
    }

    // The child may have another size, be another item, and go
    function test_childMayChange() {
        failOnWarning(/.?/);
        const scene = createIconBadge({});
        const room = scene.icon.parent;
        const other = otherComponent.createObject(room) as Item;
        // the first one still
        compare(Qt.size(scene.badge.width, scene.badge.height), Qt.size(24, 24));
        scene.icon.parent = scene;
        compare(Qt.size(scene.badge.width, scene.badge.height), Qt.size(50, 20));
        compare(boxOf(scene.badge), Qt.rect(44, 0, 6, 6));
        other.width = 30;
        compare(boxOf(scene.badge), Qt.rect(24, 0, 6, 6));
        // without one it is the badge alone
        other.destroy();
        tryCompare(scene.badge, "width", 6);
        compare(boxOf(scene.badge), Qt.rect(0, 0, 6, 6));
        scene.icon.parent = room;
        compare(Qt.size(scene.badge.width, scene.badge.height), Qt.size(24, 24));
        compare(boxOf(scene.badge), Qt.rect(18, 0, 6, 6));
    }

    // The first item is the child; a second one, a Timer and a handler change nothing
    function test_moreThanAChild() {
        failOnWarning(/.?/);
        const scene = createTemporaryObject(mixedComponent, testCase.parent) as Mixed;
        compare(Qt.size(scene.two.width, scene.two.height), Qt.size(30, 20));
        compare(boxOf(scene.two), Qt.rect(24, 0, 6, 6));

        compare(Qt.size(scene.withHandlers.width, scene.withHandlers.height), Qt.size(30, 20));
        tryCompare(scene, "ticks", 1);
        mouseClick(scene.withHandlers, 10, 10);
        compare(scene.taps, 1);

        compare(Qt.size(scene.onlyTimer.width, scene.onlyTimer.height), Qt.size(16, 16));
        compare(boxOf(scene.onlyTimer), Qt.rect(0, 0, 16, 16));
    }

    function test_repeatedChild() {
        failOnWarning(/.?/);
        const scene = createTemporaryObject(mixedComponent, testCase.parent) as Mixed;
        compare(Qt.size(scene.repeated.width, scene.repeated.height), Qt.size(30, 20));
        compare(boxOf(scene.repeated), Qt.rect(24, 0, 6, 6));
        scene.repeater.model = 0;
        tryCompare(scene.repeated, "width", 6);
        compare(boxOf(scene.repeated), Qt.rect(0, 0, 6, 6));
        scene.repeater.model = 1;
        tryCompare(scene.repeated, "width", 30);
    }

    // A label takes the place of the count wherever it is given
    function test_labelAndCountTogether() {
        const badge = (createTemporaryObject(specialComponent, testCase.parent) as Special).both;
        compare(badge.label, "new");
        compare((badge.labelItem as Text).text, "new");
        badge.count = 7;
        compare(badge.label, "new");
    }

    // Without a child it fills the size it is given (badge.dart:230-232)
    function test_aloneWithASize() {
        const badge = (createTemporaryObject(specialComponent, testCase.parent) as Special).sized;
        compare(boxOf(badge), Qt.rect(0, 0, 60, 24));
        compare((badge.background as Rectangle).radius, 12);
        fuzzyCompare(badge.labelItem.x + badge.labelItem.width / 2, 30, 0.01);
        compare(badge.labelItem.y, 4);
    }

    // It is a child still: (0 - 16) * 1 + 4 and 0 - 4 + 8 - 8
    function test_childOfNoSize() {
        const badge = (createTemporaryObject(specialComponent, testCase.parent) as Special).empty;
        compare(Qt.size(badge.width, badge.height), Qt.size(0, 0));
        compare(boxOf(badge), Qt.rect(-12, -4, 16, 16));
    }

    function test_childStaysBelow() {
        const scene = createTemporaryObject(specialComponent, testCase.parent) as Special;
        waitForRendering(scene);
        const image = grabImage(scene);
        // the dot of 20 at the top end of the child of 40
        verify(Qt.colorEqual(Pixels.at(image, scene, 20 + 30, 80 + 10), "#ff0000"));
        verify(Qt.colorEqual(Pixels.at(image, scene, 20 + 5, 80 + 5), "#0000ff"));
    }

    // The source's Stack puts its child at topStart (flutter: widgets/basic.dart:4750); a child
    // that has a place of its own keeps it
    function test_childOfALargerBadge() {
        const scene = createTemporaryObject(largerComponent, testCase.parent) as Larger;
        compare(scene.box.mapToItem(scene.badge, Qt.point(0, 0)), Qt.point(0, 0));
        compare(scene.centered.mapToItem(scene, Qt.point(0, 0)), Qt.point(8, 54));
        scene.LayoutMirroring.enabled = true;
        scene.LayoutMirroring.childrenInherit = true;
        compare(scene.box.mapToItem(scene.badge, Qt.point(0, 0)), Qt.point(16, 0));
        compare(scene.centered.mapToItem(scene, Qt.point(0, 0)), Qt.point(8, 54));
        // the badge at the end of its own box, as before
        compare(boxOf(scene.badge), Qt.rect(0, 0, 6, 6));
    }

    function test_childFillsABadgeWithASize() {
        failOnWarning(/.?/);
        const scene = createTemporaryObject(filledComponent, testCase.parent) as Filled;
        compare(Qt.size(scene.box.width, scene.box.height), Qt.size(40, 32));
        compare(boxOf(scene.badge), Qt.rect(34, 0, 6, 6));
    }

    // A press on the badge is its child's. (The source's badge takes it: a known deviation.)
    function test_takesNoPress() {
        const scene = createTemporaryObject(buttonComponent, testCase.parent) as ButtonBadge;
        const size = scene.button.width;
        compare(scene.badge.width, size);
        // in the badge and in the button: the badge begins at size - 12 and at -4
        const x = size - 6;
        verify(scene.badge.background.contains(scene.badge.background.mapFromItem(scene.badge, Qt.point(x, 4))));
        mouseClick(scene.badge, x, 4);
        compare(scene.clicks, 1);
        const touch = touchEvent(scene.badge);
        touch.press(0, scene.badge, x, 4).commit();
        verify(scene.button.pressed);
        touch.release(0, scene.badge, x, 4).commit();
        compare(scene.clicks, 2);
        mouseMove(scene.badge, x, 4);
        tryCompare(scene.button.background as ButtonContainer, "hovered", true);
    }

    function test_onTheIconOfAButton() {
        failOnWarning(/.?/);
        const scene = createTemporaryObject(inButtonComponent, testCase.parent) as InButton;
        const icon = scene.button.iconItem;
        compare(Qt.size(scene.badge.width, scene.badge.height), Qt.size(24, 24));
        const box = scene.badge.background.mapToItem(icon, Qt.rect(0, 0, 16, 16));
        compare(box, Qt.rect(12, -4, 16, 16));
        mouseClick(scene.badge, 16, 4);
        compare(scene.clicks, 1);
    }

    // The color drawn at a point of the badge, in its own coordinates
    function drawnAt(scene: InButton, x: real, y: real): color {
        const at = scene.badge.mapToItem(scene, Qt.point(x, y));
        waitForRendering(scene);
        return Pixels.at(grabImage(scene), scene, at.x, at.y);
    }

    // An animated icon enters the button's iconItem after the badge, which stays above it. The
    // point is in the right bar of the pause sign and in the badge, left of its label.
    function test_overAnAnimatedIcon() {
        failOnWarning(/.?/);
        const scene = createTemporaryObject(inButtonComponent, testCase.parent) as InButton;
        scene.badge.backgroundColor = "#ff0000";
        const animated = createTemporaryObject(animatedComponent, scene) as AnimatedIcon;
        scene.button.animatedIcon = animated;
        animated.color = "#0000ff";
        compare(animated.parent, scene.button.iconItem);
        compare(scene.badge.parent, scene.button.iconItem);
        verify(Qt.colorEqual(drawnAt(scene, 15.5, 15.5), "#0000ff"));
        verify(Qt.colorEqual(drawnAt(scene, 15.5, 8.5), "#ff0000"));
    }

    // Without an icon there is no iconItem and no badge; with one again both are back
    function test_iconOfAButtonGoesAndComes() {
        failOnWarning(/.?/);
        const scene = createTemporaryObject(inButtonComponent, testCase.parent) as InButton;
        scene.button.icon.name = "";
        compare(scene.button.iconItem, null);
        compare(scene.badge.parent, null);
        scene.button.icon.name = "album";
        compare(scene.badge.parent, scene.button.iconItem);
        compare(scene.badge.background.mapToItem(scene.button.iconItem, Qt.rect(0, 0, 16, 16)), Qt.rect(12, -4, 16, 16));
        verify(scene.badge.background.visible);
    }

    // The source's badge knows no disabled state: its colors stay, and there is no press
    function test_onADisabledButton() {
        const scene = createTemporaryObject(inButtonComponent, testCase.parent) as InButton;
        scene.badge.backgroundColor = "#ff0000";
        scene.button.enabled = false;
        verify(Qt.colorEqual(drawnAt(scene, 15.5, 8.5), "#ff0000"));
        mouseClick(scene.badge, 16, 4);
        compare(scene.clicks, 0);
    }

    function test_onTheIconOfADestination() {
        failOnWarning(/.?/);
        const bar = createTemporaryObject(inBarComponent, testCase.parent) as InBar;
        const icon = bar.destination.iconItem;
        compare(bar.badge.parent, icon);
        compare(Qt.size(bar.badge.width, bar.badge.height), Qt.size(24, 24));
        compare(bar.badge.background.mapToItem(icon, Qt.rect(0, 0, 16, 16)), Qt.rect(12, -4, 16, 16));
        // another destination is chosen, the icon is another one: the badge stays on it
        bar.currentIndex = 1;
        compare(bar.badge.parent, bar.destination.iconItem);
        verify(bar.badge.background.visible);
        const at = bar.badge.mapToItem(bar.destination, Qt.point(16, 4));
        mouseClick(bar.destination, at.x, at.y);
        compare(bar.currentIndex, 0);
    }

    // The baseline scheme's error and onError, light and dark
    function test_colors_data() {
        return [
            {
                tag: "light",
                brightness: Theme.Light,
                fill: "#b3261e",
                text: "#ffffff"
            },
            {
                tag: "dark",
                brightness: Theme.Dark,
                fill: "#f2b8b5",
                text: "#601410"
            }
        ];
    }

    function test_colors(data) {
        const scene = createIconBadge({
            label: "3"
        });
        scene.Theme.brightness = data.brightness;
        compare((scene.badge.background as Rectangle).color, data.fill);
        compare((scene.badge.labelItem as Text).color, data.text);
        scene.badge.label = "";
        compare((scene.badge.background as Rectangle).color, data.fill);
    }

    // Material 3 Expressive has no other badge (docs/expressive.md)
    function test_expressiveIsTheSame() {
        const scene = createIconBadge({
            label: "12"
        });
        const before = boxOf(scene.badge);
        const color = scene.badge.backgroundColor;
        scene.Theme.styleVariant = Theme.Material3Expressive;
        compare(boxOf(scene.badge), before);
        compare(scene.badge.backgroundColor, color);
        compare((scene.badge.labelItem as Text).font.pixelSize, 11);
        scene.badge.label = "";
        compare(boxOf(scene.badge), Qt.rect(18, 0, 6, 6));
    }

    // A stadium: the corners are free, the middle and the middles of the edges are filled
    function test_drawsAStadium() {
        const scene = createTemporaryObject(aloneComponent, testCase.parent) as Alone;
        scene.badge.label = "3";
        scene.badge.horizontalPadding = 20;
        waitForRendering(scene);
        const image = grabImage(scene);
        const width = scene.badge.width;
        verify(width > 40);
        verify(Qt.colorEqual(Pixels.at(image, scene, 0.5, 0.5), "#ffffff"));
        verify(Qt.colorEqual(Pixels.at(image, scene, width - 1, 15.5), "#ffffff"));
        verify(Qt.colorEqual(Pixels.at(image, scene, 1.5, 8), "#000000"));
        verify(Qt.colorEqual(Pixels.at(image, scene, width / 2, 8), "#000000"));
        verify(Qt.colorEqual(Pixels.at(image, scene, 12, 1), "#000000"));
        verify(Qt.colorEqual(Pixels.at(image, scene, 12, 17), "#ffffff"));
    }

    name: "Badge"
    when: windowShown
    width: 200
    height: 200

    Component {
        id: iconComponent

        IconBadge {}
    }

    Component {
        id: buttonComponent

        ButtonBadge {}
    }

    Component {
        id: inButtonComponent

        InButton {}
    }

    Component {
        id: aloneComponent

        Alone {}
    }

    Component {
        id: filledComponent

        Filled {}
    }

    Component {
        id: mixedComponent

        Mixed {}
    }

    Component {
        id: specialComponent

        Special {}
    }

    Component {
        id: largerComponent

        Larger {}
    }

    Component {
        id: inBarComponent

        InBar {}
    }

    Component {
        id: animatedComponent

        AnimatedIcon {
            icon: AnimatedIcons.PlayPause
            progress: 1
        }
    }

    Component {
        id: otherComponent

        Item {
            width: 50
            height: 20
        }
    }
}
