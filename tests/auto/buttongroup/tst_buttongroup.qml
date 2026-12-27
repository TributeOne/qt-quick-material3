// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtTest
import Material3

// MaterialButtonGroup at rest: where its children stand and how wide they are, by the
// arithmetic of the origin's measure policy (compose material3: ButtonGroup.kt:554-811), the
// numbers of its tokens (tokens/ButtonGroupSmallTokens.kt,
// tokens/ConnectedButtonGroupSmallTokens.kt) and the shapes of a connected group
// (ButtonGroup.kt:196-275). What moves is in tst_buttongroupspring.cpp.
TestCase {
    id: testCase

    function create(component: Component, properties: var): Item {
        const item = createTemporaryObject(component, testCase.parent, properties ?? {}) as Item;
        verify(item);
        return item;
    }

    function xs(group: Item): list<real> {
        const result = [];
        for (const child of group.children)
            result.push(child.x);
        return result;
    }

    function widths(group: Item): list<real> {
        const result = [];
        for (const child of group.children)
            result.push(child.width);
        return result;
    }

    function radii(container: Rectangle): list<real> {
        return [container.topLeftRadius, container.topRightRadius, container.bottomRightRadius, container.bottomLeftRadius];
    }

    function test_defaults() {
        const group = create(boxesComponent) as MaterialButtonGroup;
        // ButtonGroupDefaults.ExpandedRatio (ButtonGroup.kt:186)
        compare(group.expandedRatio, 0.15);
        // ButtonGroupSmallTokens.BetweenSpace (tokens/ButtonGroupSmallTokens.kt:24-25)
        compare(group.spacing, 12);
        compare(group.connected, false);
        // Alignment.Top (ButtonGroup.kt:134)
        compare(group.verticalAlignment, Qt.AlignTop);
        compare(group.visibleCount, 3);
        compare(group.overflowItem, null);
        group.connected = true;
        // ConnectedButtonGroupSmallTokens.BetweenSpace
        // (tokens/ConnectedButtonGroupSmallTokens.kt:25-26)
        compare(group.spacing, 2);
        group.spacing = 5;
        group.connected = false;
        compare(group.spacing, 5);
    }

    function test_row_data(): list<var> {
        return [
            {
                tag: "standard",
                properties: {},
                x: [0, 72, 164],
                width: 204
            },
            {
                tag: "connected",
                properties: {
                    connected: true
                },
                x: [0, 62, 144],
                width: 184
            },
            {
                tag: "spacing",
                properties: {
                    spacing: 7
                },
                x: [0, 67, 154],
                width: 194
            },
            {
                tag: "wider than its children",
                properties: {
                    width: 300
                },
                x: [0, 72, 164],
                width: 204
            },
            {
                tag: "mirrored",
                properties: {
                    "LayoutMirroring.enabled": true
                },
                x: [144, 52, 0],
                width: 204
            },
            {
                tag: "mirrored and wider",
                properties: {
                    width: 300,
                    "LayoutMirroring.enabled": true
                },
                x: [240, 148, 96],
                width: 204
            }
        ];
    }

    // Arrangement.spacedBy (ButtonGroup.kt:189-190, 786-793): one after the other from the
    // start, each as wide as it asks to be (ButtonGroup.kt:597-601)
    function test_row(data: var) {
        const group = create(boxesComponent) as MaterialButtonGroup;
        for (const name in data.properties) {
            if (name === "LayoutMirroring.enabled")
                group.LayoutMirroring.enabled = data.properties[name];
            else
                group[name] = data.properties[name];
        }
        group.forceLayout();
        compare(xs(group), data.x);
        compare(widths(group), [60, 80, 40]);
        compare(group.implicitWidth, data.width);
        // the highest child (ButtonGroup.kt:795)
        compare(group.implicitHeight, 50);
        compare(group.visibleCount, 3);
    }

    function test_alignment_data(): list<var> {
        return [
            {
                tag: "top",
                group: Qt.AlignTop,
                own: 0,
                y: [0, 0, 0]
            },
            {
                tag: "center",
                group: Qt.AlignVCenter,
                own: 0,
                y: [5, 0, 10]
            },
            {
                tag: "bottom",
                group: Qt.AlignBottom,
                own: 0,
                y: [10, 0, 20]
            },
            {
                tag: "one of its own",
                group: Qt.AlignTop,
                own: Qt.AlignBottom,
                y: [0, 0, 20]
            },
            {
                tag: "one at the top",
                group: Qt.AlignBottom,
                own: Qt.AlignTop,
                y: [10, 0, 0]
            }
        ];
    }

    // verticalAlignment, and the alignment of a child before it (ButtonGroup.kt:799-803)
    function test_alignment(data: var) {
        const group = create(boxesComponent, {
            verticalAlignment: data.group
        }) as MaterialButtonGroup;
        (group.children[2] as Box).ButtonGroupItem.alignment = data.own;
        group.forceLayout();
        const ys = [];
        for (const child of group.children)
            ys.push(child.y);
        compare(ys, data.y);
    }

    function test_weight_data(): list<var> {
        return [
            {
                tag: "one",
                weights: [0, 1, 0],
                width: 400,
                // 400 - (60 + 12) - (40 + 12): what the others leave
                widths: [60, 276, 40],
                x: [0, 72, 360]
            },
            {
                tag: "two",
                weights: [1, 0, 3],
                width: 400,
                // 400 - (80 + 12) - 12 between the two = 296, by 1 to 3
                widths: [74, 80, 222],
                x: [0, 86, 178]
            },
            {
                tag: "all",
                weights: [1, 1, 2],
                width: 424,
                widths: [100, 100, 200],
                x: [0, 112, 224]
            },
            {
                tag: "no width to share",
                weights: [0, 1, 0],
                width: -1,
                // without a width of its own a group has nothing left to share
                // (ButtonGroup.kt:617-622)
                widths: [60, 0, 40],
                x: [0, 72, 84]
            }
        ];
    }

    // Modifier.weight (ButtonGroup.kt:826-828): what the children without one leave is shared by
    // the weights (ButtonGroup.kt:610-671)
    function test_weight(data: var) {
        const group = create(boxesComponent) as MaterialButtonGroup;
        for (let i = 0; i < 3; ++i)
            (group.children[i] as Box).ButtonGroupItem.weight = data.weights[i];
        if (data.width >= 0)
            group.width = data.width;
        group.forceLayout();
        compare(widths(group), data.widths);
        compare(xs(group), data.x);
    }

    function test_pressed_data(): list<var> {
        return [
            {
                tag: "first",
                pressed: [0],
                // min(0.15 * 60, 24) = 9, taken from the next (ButtonGroup.kt:740-751)
                widths: [69, 71, 40]
            },
            {
                tag: "middle",
                pressed: [1],
                // min(0.15 * 80 / 2, 24, 24) = 6 from each side (ButtonGroup.kt:724-738)
                widths: [54, 92, 34]
            },
            {
                tag: "last",
                pressed: [2],
                // min(0.15 * 40, 24) = 6 (ButtonGroup.kt:752-764)
                widths: [60, 74, 46]
            },
            {
                tag: "ratio 1",
                pressed: [0],
                ratio: 1,
                // min(60, 24): no more than the neighbor's limit
                widths: [84, 56, 40]
            },
            {
                tag: "limit of its neighbor",
                pressed: [0],
                ratio: 1,
                limit: 10,
                widths: [70, 70, 40]
            },
            {
                tag: "ratio 0",
                pressed: [1],
                ratio: 0,
                widths: [60, 80, 40]
            },
            {
                tag: "two at once",
                pressed: [0, 1],
                // the first takes 9 from the second, which then takes
                // min(0.15 * 71 / 2, 24, 24) = 5.325 from each side
                widths: [63.675, 81.65, 34.675]
            },
            {
                tag: "beside one that does not grow",
                pressed: [0],
                stillNeighbor: true,
                // a child that does not grow gives nothing either: its limit is 0
                // (ButtonGroup.kt:920, 1046-1056)
                widths: [60, 80, 40]
            },
            {
                tag: "beside one that does not grow but has a limit",
                pressed: [0],
                stillNeighbor: true,
                ratio: 1,
                limit: 10,
                widths: [70, 70, 40]
            },
            {
                tag: "the only one of a connected group that grows",
                pressed: [0],
                connected: true,
                grows: true,
                widths: [60, 80, 40],
                spacing: 2
            },
            {
                tag: "two of a connected group that grow",
                pressed: [0],
                connected: true,
                grows: true,
                growsNeighbor: true,
                widths: [69, 71, 40],
                spacing: 2
            },
            {
                tag: "not asked to",
                pressed: [1],
                still: true,
                widths: [60, 80, 40]
            }
        ];
    }

    // Modifier.animateWidth (ButtonGroup.kt:837-851): the pressed child grows and its neighbors
    // give way, at the end of the way
    function test_pressed(data: var) {
        const group = create(boxesComponent) as MaterialButtonGroup;
        if (data.ratio !== undefined)
            group.expandedRatio = data.ratio;
        if (data.limit !== undefined)
            (group.children[1] as Box).ButtonGroupItem.compressionLimit = data.limit;
        if (data.still || data.stillNeighbor)
            (group.children[1] as Box).ButtonGroupItem.animateWidth = false;
        if (data.connected)
            group.connected = true;
        if (data.grows)
            (group.children[0] as Box).ButtonGroupItem.animateWidth = true;
        if (data.growsNeighbor)
            (group.children[1] as Box).ButtonGroupItem.animateWidth = true;
        const spacing = data.spacing ?? 12;
        for (const index of data.pressed)
            (group.children[index] as Box).down = true;
        tryVerify(() => !group.moving, 3000);
        const shown = widths(group);
        for (let i = 0; i < 3; ++i)
            fuzzyCompare(shown[i], data.widths[i], 1e-9);
        // the group itself is as wide as before, and the children stand side by side
        compare(group.implicitWidth, 180 + 2 * spacing);
        fuzzyCompare(group.children[1].x, shown[0] + spacing, 1e-9);
        fuzzyCompare(group.children[2].x, shown[0] + shown[1] + 2 * spacing, 1e-9);
        for (const index of data.pressed)
            (group.children[index] as Box).down = false;
        tryVerify(() => !group.moving, 3000);
        compare(widths(group), [60, 80, 40]);
    }

    // ButtonDefaults.ContentPadding, its end (ButtonGroup.kt:1046-1056; Button.kt:923-929;
    // tokens/BaselineButtonTokens.kt)
    function test_compressionLimit() {
        const group = create(boxesComponent) as MaterialButtonGroup;
        compare((group.children[0] as Box).ButtonGroupItem.compressionLimit, 24);
        compare((group.children[0] as Box).ButtonGroupItem.weight, 0);
        compare((group.children[0] as Box).ButtonGroupItem.animateWidth, true);
        group.connected = true;
        compare((group.children[0] as Box).ButtonGroupItem.animateWidth, false);
        // a child that does not grow gives nothing: ButtonGroupParentData.compressionLimit is 0
        // until animateWidth raises it (ButtonGroup.kt:920, 1046-1056)
        compare((group.children[0] as Box).ButtonGroupItem.compressionLimit, 0);
        (group.children[0] as Box).ButtonGroupItem.animateWidth = true;
        compare((group.children[0] as Box).ButtonGroupItem.animateWidth, true);
        compare((group.children[0] as Box).ButtonGroupItem.compressionLimit, 24);
        (group.children[0] as Box).ButtonGroupItem.animateWidth = undefined;
        compare((group.children[0] as Box).ButtonGroupItem.animateWidth, false);
        // one that is set holds, and undefined is the default again
        (group.children[0] as Box).ButtonGroupItem.compressionLimit = 7;
        compare((group.children[0] as Box).ButtonGroupItem.compressionLimit, 7);
        (group.children[0] as Box).ButtonGroupItem.compressionLimit = undefined;
        compare((group.children[0] as Box).ButtonGroupItem.compressionLimit, 0);
    }

    // One child alone neither grows nor is compressed (ButtonGroup.kt:718)
    function test_oneChild() {
        const group = create(oneComponent) as MaterialButtonGroup;
        (group.children[0] as Box).down = true;
        wait(50);
        compare(group.children[0].width, 60);
    }

    function test_hiddenChild() {
        const group = create(boxesComponent) as MaterialButtonGroup;
        group.children[1].visible = false;
        group.forceLayout();
        compare(group.implicitWidth, 112);
        compare(group.children[2].x, 72);
        compare(group.visibleCount, 2);
        group.children[1].visible = true;
        group.forceLayout();
        compare(group.children[2].x, 164);
    }

    function test_overflow_data(): list<var> {
        return [
            {
                tag: "all fit",
                width: 204,
                shown: 3
            },
            {
                tag: "one too many",
                width: 203,
                // 203 - 48 for the indicator: 60, 12, 80
                shown: 2
            },
            {
                tag: "room for one",
                width: 199,
                // 199 - 48 = 151 < 60 + 12 + 80
                shown: 1
            },
            {
                tag: "room for none",
                width: 100,
                // 100 - 48 < 60
                shown: 0
            }
        ];
    }

    // What does not fit goes into the menu of an indicator at the end
    // (ButtonGroup.kt:673-716, 805-808)
    function test_overflow(data: var) {
        const group = create(paddedBoxesComponent, {
            width: data.width
        }) as MaterialButtonGroup;
        group.forceLayout();
        compare(group.visibleCount, data.shown);
        for (let i = 0; i < 3; ++i)
            compare(group.children[i].visible, i < data.shown);
        if (data.shown === 3) {
            compare(group.overflowItem, null);
            return;
        }
        const indicator = group.overflowItem as IconButton;
        verify(indicator);
        verify(indicator.visible);
        // FilledIconButton with Icons.Filled.MoreVert (ButtonGroup.kt:312-331)
        compare(indicator.variant, IconButton.Filled);
        compare(indicator.icon.name, "more_vert");
        // m3c_button_group_more_options (ButtonGroup.kt:304)
        compare(indicator.tooltip, "More options");
        // as wide as it asks to be, and no wider than what the children that are shown and
        // their spacing leave (ButtonGroup.kt:711-713)
        const left = data.width - data.shown * 12 - [0, 60, 140][data.shown];
        compare(indicator.width, Math.min(48, left));
        // after the shown children and their spacing (ButtonGroup.kt:707-709, 807)
        const widths = [60, 80, 40];
        let x = 0;
        for (let i = 0; i < data.shown; ++i)
            x += widths[i] + 12;
        compare(indicator.x, x);
        compare(indicator.y, 0);
        compare(group.implicitWidth, 204);
        // it comes back when there is room
        group.width = 300;
        group.forceLayout();
        compare(group.visibleCount, 3);
        verify(!indicator.visible);
        for (let i = 0; i < 3; ++i)
            verify(group.children[i].visible);
        compare(xs(group).slice(0, 3), [0, 72, 164]);
    }

    function test_overflowIndicatorWidth_data(): list<var> {
        return [
            {
                tag: "standard",
                connected: false,
                // 132 - 48 = 84 hold the first child of 80; 132 - 80 - 12 are left
                width: 40,
                x: 92
            },
            {
                tag: "connected",
                connected: true,
                // 132 - 80 - 2 = 50 are left: all it asks for
                width: 48,
                x: 82
            }
        ];
    }

    // The indicator is measured with the width that is left (ButtonGroup.kt:711-713): three
    // children of 80 in a group of 132. Narrower than it asks to be, an IconButton has its
    // container at its place, without the room of the tap target beside it.
    function test_overflowIndicatorWidth(data: var) {
        const group = create(eightiesComponent, {
            width: 132,
            connected: data.connected
        }) as MaterialButtonGroup;
        group.forceLayout();
        compare(group.visibleCount, 1);
        const indicator = group.overflowItem as IconButton;
        verify(indicator);
        compare(indicator.implicitWidth, 48);
        compare(indicator.width, data.width);
        compare(indicator.x, data.x);
        const container = indicator.background as Item;
        compare(container.mapToItem(group, 0, 0).x, data.x + (data.width - 40) / 2);
        compare(container.width, 40);
        // with more room it is as wide as it asks to be again
        group.width = 140;
        group.forceLayout();
        compare(group.visibleCount, 1);
        compare(indicator.width, 48);
    }

    function test_overflowMirrored() {
        const group = create(paddedBoxesComponent, {
            width: 203
        }) as MaterialButtonGroup;
        group.LayoutMirroring.enabled = true;
        group.forceLayout();
        compare(group.visibleCount, 2);
        compare(group.children[0].x, 143);
        compare(group.children[1].x, 51);
        // the two children, their spacing twice, and the indicator from the right edge
        // which is 39 wide: 203 - 164 are left for it
        compare(group.overflowItem.width, 39);
        compare(group.overflowItem.x, 203 - 164 - 39);
    }

    // The menu has an entry for each button that does not fit, which does what a click on it
    // does (ButtonGroup.kt:161-169, 1131-1142, 1205-1216)
    function test_overflowMenu() {
        const group = create(buttonsComponent, {
            width: 150
        }) as MaterialButtonGroup;
        group.forceLayout();
        verify(group.visibleCount < 3);
        const hidden = 3 - group.visibleCount;
        const indicator = group.overflowItem as IconButton;
        verify(indicator);
        compare(group.menu, null);
        const last = group.children[2] as FilledButton;
        const clicks = clickSpy.createObject(group, {
            target: last
        }) as SignalSpy;
        mouseClick(indicator);
        const menu = group.menu as Menu;
        verify(menu);
        tryVerify(() => menu.opened);
        compare(menu.count, hidden);
        const entry = menu.itemAt(hidden - 1) as MenuItem;
        compare(entry.text, "Italic");
        compare(entry.enabled, true);
        verify(!last.checked);
        entry.triggered();
        compare(clicks.count, 1);
        verify(last.checked);
        tryVerify(() => !menu.visible);
        // a button that is disabled has a disabled entry
        last.enabled = false;
        mouseClick(indicator);
        tryVerify(() => group.menu !== null && (group.menu as Menu).opened);
        compare(((group.menu as Menu).itemAt(hidden - 1) as MenuItem).enabled, false);
        (group.menu as Menu).close();
        tryVerify(() => !(group.menu as Menu).visible);
    }

    function test_weightsFillTheWidth_data(): list<var> {
        const rows = [];
        for (const width of [202, 205, 100, 333.3, 1000 / 7, 517]) {
            for (const count of [3, 7]) {
                for (const connected of [false, true]) {
                    for (const mixed of [false, true])
                        rows.push({
                            tag: width + " by " + count + (connected ? ", connected" : "") + (mixed ? ", weights 1 to 3" : ""),
                            width: width,
                            count: count,
                            connected: connected,
                            mixed: mixed
                        });
                }
            }
        }
        return rows;
    }

    // Children with weights fill the width of the group, whatever it divides into, and none
    // of them is left out: the origin counts in whole pixels and hands out what the rounding
    // leaves (ButtonGroup.kt:629-652); here the last child with a weight takes the rest
    function test_weightsFillTheWidth(data: var) {
        const group = create(weightedComponent, {
            width: data.width,
            count: data.count,
            mixed: data.mixed,
            connected: data.connected
        }) as MaterialButtonGroup;
        group.forceLayout();
        compare(group.visibleCount, data.count);
        compare(group.overflowItem, null);
        const spacing = data.connected ? 2 : 12;
        const room = data.width - spacing * (data.count - 1);
        let total = 0;
        let weights = 0;
        for (let i = 0; i < data.count; ++i)
            weights += data.mixed ? 1 + i % 3 : 1;
        let last = null;
        for (const child of group.children) {
            const box = child as Box;
            if (box === null)
                continue;
            verify(box.visible);
            fuzzyCompare(box.width, room * box.ButtonGroupItem.weight / weights, 1e-9);
            total += box.width;
            last = box;
        }
        fuzzyCompare(total, room, 1e-9);
        // the last one ends where the group ends
        fuzzyCompare(last.x + last.width, data.width, 1e-9);
    }

    // A child with a weight beside one without: the same
    function test_weightBesideFixed_data(): list<var> {
        return [
            {
                tag: "202",
                width: 202
            },
            {
                tag: "205",
                width: 205
            },
            {
                tag: "a seventh",
                width: 1000 / 7 + 100
            }
        ];
    }

    function test_weightBesideFixed(data: var) {
        const group = create(boxesComponent, {
            width: data.width
        }) as MaterialButtonGroup;
        (group.children[0] as Box).ButtonGroupItem.weight = 1;
        (group.children[2] as Box).ButtonGroupItem.weight = 2;
        group.forceLayout();
        compare(group.visibleCount, 3);
        // before the weights were set the children did not fit, so there is an indicator
        verify(!group.overflowing);
        verify(group.overflowItem === null || !group.overflowItem.visible);
        const room = data.width - 80 - 24;
        fuzzyCompare(group.children[0].width, room / 3, 1e-9);
        fuzzyCompare(group.children[2].width, room * 2 / 3, 1e-9);
        fuzzyCompare(group.children[2].x + group.children[2].width, data.width, 1e-9);
    }

    // An icon button in the menu is named as assistive technology hears it: by its text,
    // else by its Accessible.name, else by its tooltip; one without any of them gets a warning
    function test_overflowMenuNames() {
        const group = create(iconsComponent, {
            width: 110
        }) as MaterialButtonGroup;
        group.forceLayout();
        compare(group.visibleCount, 1);
        ignoreWarning(/MaterialButtonGroup: a button in the menu of what does not fit has no text, no Accessible.name and no tooltip/);
        mouseClick(group.overflowItem);
        const menu = group.menu as Menu;
        tryVerify(() => menu.opened);
        compare(menu.count, 4);
        compare((menu.itemAt(0) as MenuItem).text, "Archive");
        compare((menu.itemAt(1) as MenuItem).text, "Share");
        compare((menu.itemAt(2) as MenuItem).text, "Pin");
        compare((menu.itemAt(3) as MenuItem).text, "");
        menu.close();
        tryVerify(() => !menu.visible);
        // the warning comes once
        failOnWarning(/MaterialButtonGroup: a button in the menu/);
        mouseClick(group.overflowItem);
        tryVerify(() => menu.opened);
        menu.close();
        tryVerify(() => !menu.visible);
    }

    // A button that goes while the menu is open: the menu closes, and has no entry for it
    // when it opens again
    function test_overflowedButtonGoes() {
        const group = create(buttonsComponent, {
            width: 150
        }) as MaterialButtonGroup;
        group.forceLayout();
        const hidden = 3 - group.visibleCount;
        verify(hidden >= 2);
        mouseClick(group.overflowItem);
        const menu = group.menu as Menu;
        tryVerify(() => menu.opened);
        compare(menu.count, hidden);
        const last = group.children[2];
        last.destroy();
        tryVerify(() => !menu.visible);
        group.forceLayout();
        mouseClick(group.overflowItem);
        tryVerify(() => menu.opened);
        compare(menu.count, hidden - 1);
        compare((menu.itemAt(hidden - 2) as MenuItem).text, "Underlined");
        // with room for all while the menu is open, it closes with its indicator
        group.width = 600;
        group.forceLayout();
        compare(group.visibleCount, 2);
        verify(!group.overflowItem.visible);
        tryVerify(() => !menu.visible);
    }

    function test_connectedShape_data(): list<var> {
        // CornerFull is half of the shorter side (ButtonGroup.kt:200-201, 222-223, 240); the
        // inner corners InnerCornerCornerSize, 8
        // (tokens/ConnectedButtonGroupSmallTokens.kt:34; tokens/ShapeTokens.kt:81)
        const rows = [];
        const heights = [
            {
                size: ButtonSizeVariant.XSmall,
                name: "xsmall",
                full: 16
            },
            {
                size: ButtonSizeVariant.Small,
                name: "small",
                full: 20
            },
            {
                size: ButtonSizeVariant.Medium,
                name: "medium",
                full: 28
            },
            {
                size: ButtonSizeVariant.Large,
                name: "large",
                full: 48
            },
            {
                size: ButtonSizeVariant.XLarge,
                name: "xlarge",
                full: 68
            }
        ];
        for (const h of heights) {
            for (const mirrored of [false, true]) {
                const f = h.full;
                const leading = [f, 8, 8, f];
                const trailing = [8, f, f, 8];
                rows.push({
                    tag: h.name + (mirrored ? ", mirrored" : ""),
                    size: h.size,
                    mirrored: mirrored,
                    // top left, top right, bottom right, bottom left
                    first: mirrored ? trailing : leading,
                    middle: [8, 8, 8, 8],
                    last: mirrored ? leading : trailing,
                    checked: [f, f, f, f]
                });
            }
        }
        return rows;
    }

    // The shapes of a connected group at rest: connectedLeadingButtonShapes,
    // connectedMiddleButtonShapes, connectedTrailingButtonShapes (ButtonGroup.kt:248-275)
    function test_connectedShape(data: var) {
        const group = create(buttonsComponent, {
            connected: true,
            sizeVariant: data.size
        }) as MaterialButtonGroup;
        group.LayoutMirroring.enabled = data.mirrored;
        group.forceLayout();
        const first = group.children[0] as FilledButton;
        const middle = group.children[1] as FilledButton;
        const last = group.children[2] as FilledButton;
        compare(radii(first.background as Rectangle), data.first);
        compare(radii(middle.background as Rectangle), data.middle);
        compare(radii(last.background as Rectangle), data.last);
        // made checked, a button has its shape at once: there was no way to show
        const checked = create(buttonsComponent, {
            connected: true,
            sizeVariant: data.size,
            allChecked: true
        }) as MaterialButtonGroup;
        checked.LayoutMirroring.enabled = data.mirrored;
        checked.forceLayout();
        for (let i = 0; i < 3; ++i)
            compare(radii((checked.children[i] as FilledButton).background as Rectangle), data.checked);
    }

    // The place in the group decides, among the children that are shown; one alone is the
    // leading one
    function test_connectedPlaces() {
        const group = create(buttonsComponent, {
            connected: true
        }) as MaterialButtonGroup;
        const first = group.children[0] as FilledButton;
        const middle = group.children[1] as FilledButton;
        const last = group.children[2] as FilledButton;
        last.visible = false;
        group.forceLayout();
        compare(radii(middle.background as Rectangle), [8, 20, 20, 8]);
        middle.visible = false;
        group.forceLayout();
        compare(radii(first.background as Rectangle), [20, 8, 8, 20]);
        middle.visible = true;
        last.visible = true;
        group.forceLayout();
        compare(radii(middle.background as Rectangle), [8, 8, 8, 8]);
        compare(radii(last.background as Rectangle), [8, 20, 20, 8]);
    }

    // A group that is no longer connected gives the buttons their own shape back
    function test_connectedNoLonger() {
        const group = create(buttonsComponent, {
            connected: true
        }) as MaterialButtonGroup;
        const first = group.children[0] as FilledButton;
        const container = first.background as Rectangle;
        compare(radii(container), [20, 8, 8, 20]);
        first.checked = true;
        group.connected = false;
        group.forceLayout();
        // the selected toggle button of the round variant (expressivelabelbutton.h)
        compare(container.radius, 12);
        compare(radii(container), [12, 12, 12, 12]);
        first.checked = false;
        tryCompare(container, "radius", Shapes.full);
    }

    // It holds any button of the style, and a connected one shapes those with a container
    function test_anyButton() {
        const group = create(mixedComponent) as MaterialButtonGroup;
        group.forceLayout();
        compare(group.visibleCount, 4);
        let x = 0;
        for (const child of group.children) {
            compare(child.x, x);
            compare(child.width, child.implicitWidth);
            x += child.width + 12;
        }
        group.connected = true;
        group.forceLayout();
        compare(radii((group.children[0] as TextButton).background as Rectangle), [20, 8, 8, 20]);
        compare(radii((group.children[1] as OutlinedButton).background as Rectangle), [8, 8, 8, 8]);
        compare(radii((group.children[2] as IconButton).background as Rectangle), [8, 8, 8, 8]);
        compare(radii((group.children[3] as FilledButton).background as Rectangle), [8, 20, 20, 8]);
    }

    width: 500
    height: 400
    visible: true
    when: windowShown
    name: "MaterialButtonGroup"

    component Box: Item {
        property bool down: false

        implicitWidth: 60
        implicitHeight: 40
    }

    Component {
        id: boxesComponent

        MaterialButtonGroup {
            Box {}
            Box {
                implicitWidth: 80
                implicitHeight: 50
            }
            Box {
                implicitWidth: 40
                implicitHeight: 30
            }
        }
    }

    // The indicator is 48 wide: the tap target of an IconButton is padded on every platform
    // with Theme.Material3Expressive
    Component {
        id: paddedBoxesComponent

        MaterialButtonGroup {
            Theme.styleVariant: Theme.Material3Expressive

            Box {}
            Box {
                implicitWidth: 80
                implicitHeight: 50
            }
            Box {
                implicitWidth: 40
                implicitHeight: 30
            }
        }
    }

    Component {
        id: weightedComponent

        MaterialButtonGroup {
            id: weighted

            property int count: 3
            property bool mixed: false

            Repeater {
                model: weighted.count

                Box {
                    required property int index

                    ButtonGroupItem.weight: weighted.mixed ? 1 + index % 3 : 1
                }
            }
        }
    }

    Component {
        id: iconsComponent

        MaterialButtonGroup {
            Theme.styleVariant: Theme.Material3Expressive

            IconButton {
                icon.name: "add"
                tooltip: "Add"
            }
            IconButton {
                icon.name: "archive"
                tooltip: "Archive"
            }
            IconButton {
                icon.name: "share"
                text: "Share"
                tooltip: "Share it"
            }
            IconButton {
                icon.name: "push_pin"
                Accessible.name: "Pin"
            }
            IconButton {
                icon.name: "more_horiz"
            }
        }
    }

    Component {
        id: eightiesComponent

        MaterialButtonGroup {
            Theme.styleVariant: Theme.Material3Expressive

            Box {
                implicitWidth: 80
            }
            Box {
                implicitWidth: 80
            }
            Box {
                implicitWidth: 80
            }
        }
    }

    Component {
        id: oneComponent

        MaterialButtonGroup {
            Box {}
        }
    }

    Component {
        id: clickSpy

        SignalSpy {
            signalName: "clicked"
        }
    }

    Component {
        id: buttonsComponent

        MaterialButtonGroup {
            id: buttons

            property int sizeVariant: ButtonSizeVariant.Small
            property bool allChecked: false

            Theme.styleVariant: Theme.Material3Expressive

            FilledButton {
                text: "Bold"
                checkable: true
                checked: buttons.allChecked
                sizeVariant: buttons.sizeVariant
            }
            FilledButton {
                text: "Underlined"
                checkable: true
                checked: buttons.allChecked
                sizeVariant: buttons.sizeVariant
            }
            FilledButton {
                text: "Italic"
                checkable: true
                checked: buttons.allChecked
                sizeVariant: buttons.sizeVariant
            }
        }
    }

    Component {
        id: mixedComponent

        MaterialButtonGroup {
            Theme.styleVariant: Theme.Material3Expressive

            TextButton {
                text: "Text"
            }
            OutlinedButton {
                text: "Outlined"
            }
            IconButton {
                text: "Add"
                icon.name: "add"
                variant: IconButton.Filled
            }
            FilledButton {
                text: "Filled"
                tonal: true
            }
        }
    }
}
