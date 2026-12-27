// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T
import QtTest
import Material3

// FlexibleBottomAppBar, the docked toolbar: its size, its colors and where its children
// stand under its two arrangements, against the numbers of the origin (compose material3:
// AppBar.kt:1286-1388, 2311-2361, tokens/DockedToolbarTokens.kt, tokens/BottomAppBarTokens.kt,
// tokens/AppBarTokens.kt).
TestCase {
    id: testCase

    width: 500
    height: 300
    visible: true
    when: windowShown
    name: "FlexibleBottomAppBar"

    component Box: Rectangle {
        width: 48
        height: 48
        color: "#808080"
    }

    component Bar: FlexibleBottomAppBar {
        id: bar

        property alias repeater: repeater
        property int number: 3

        width: 400
        primary: false

        Repeater {
            id: repeater

            model: bar.number

            Box {}
        }
    }

    Component {
        id: barComponent

        Bar {}
    }

    Component {
        id: boxComponent

        Box {}
    }

    Component {
        id: pageComponent

        Page {
            width: 360
            height: 300

            footer: FlexibleBottomAppBar {
                Box {}
                Box {}
            }
        }
    }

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

    function createBar(properties: var): Bar {
        const item = createTemporaryObject(barComponent, testCase, properties ?? {}) as Bar;
        verify(item);
        return item;
    }

    function places(bar: Bar): list<real> {
        const result = [];
        for (let i = 0; i < bar.repeater.count; ++i)
            result.push(bar.repeater.itemAt(i).mapToItem(bar, 0, 0).x);
        return result;
    }

    function sameColor(a: color, b: color): bool {
        return Qt.colorEqual(a, b);
    }

    // FlexibleBottomAppBarHeight, the ContainerHeight of the docked toolbar, 64 (AppBar.kt:2352;
    // tokens/DockedToolbarTokens.kt:28-29); FlexibleContentPadding, 16 at the start and the
    // end and none above and below (:2342-2346; tokens:31-32, 43-44); Arrangement.SpaceBetween
    // (:2355)
    function test_defaults() {
        const bar = createBar();
        compare(bar.implicitHeight, 64);
        compare(bar.height, 64);
        compare(bar.expandedHeight, 64);
        compare(bar.leftPadding, 16);
        compare(bar.rightPadding, 16);
        compare(bar.topPadding, 0);
        compare(bar.bottomPadding, 0);
        compare(bar.horizontalArrangement, FlexibleBottomAppBar.Flexible);
        compare(bar.implicitWidth, 16 + 3 * 48 + 16);
        compare(bar.background.width, 400);
        compare(bar.background.height, 64);
        // CornerNone (tokens/BottomAppBarTokens.kt:33-34)
        compare((bar.background as Rectangle).radius, 0);
    }

    // BottomAppBarDefaults.containerColor, surfaceContainer (:2311-2312;
    // tokens/BottomAppBarTokens.kt:24-25), without a tonal elevation (:1309;
    // tokens/AppBarTokens.kt:31-32), and the content color of it, onSurface (:1289)
    function test_colors_data(): list<var> {
        return [
            {
                tag: "light",
                brightness: Theme.Light
            },
            {
                tag: "dark",
                brightness: Theme.Dark
            }
        ];
    }

    function test_colors(data: var) {
        const bar = createBar();
        bar.Theme.brightness = data.brightness;
        const scheme = bar.Theme.colorScheme;
        verify(sameColor(bar.containerColor, scheme.surfaceContainer));
        verify(sameColor(bar.contentColor, scheme.onSurface));
        verify(sameColor((bar.background as Rectangle).color, scheme.surfaceContainer));
        const image = grabImage(bar);
        verify(sameColor(image.pixel(4, 4), scheme.surfaceContainer));
        verify(sameColor(image.pixel(396, 60), scheme.surfaceContainer));
        bar.containerColor = "#ff0000";
        verify(sameColor((bar.background as Rectangle).color, "#ff0000"));
    }

    // Arrangement.SpaceBetween: the first child at the start, the last at the end, the same
    // room between each two; one child alone stands at the start
    function test_spaceBetween_data(): list<var> {
        return [
            {
                tag: "one",
                width: 400,
                number: 1,
                places: [16]
            },
            {
                tag: "two",
                width: 400,
                number: 2,
                places: [16, 336]
            },
            {
                tag: "three",
                width: 400,
                number: 3,
                places: [16, 176, 336]
            },
            {
                tag: "five",
                width: 400,
                number: 5,
                places: [16, 96, 176, 256, 336]
            },
            {
                tag: "four, thirds of a pixel",
                width: 402,
                number: 4,
                places: [16, 16 + 48 + 178 / 3, 16 + 96 + 2 * 178 / 3, 338]
            }
        ];
    }

    function test_spaceBetween(data: var) {
        const bar = createBar({
            width: data.width,
            number: data.number
        });
        const actual = places(bar);
        compare(actual.length, data.places.length);
        for (let i = 0; i < actual.length; ++i)
            fuzzyCompare(actual[i], data.places[i], 1e-9);
        // the shares sum exactly: the last child ends on the padding
        compare(actual[actual.length - 1] + 48, data.number === 1 ? 64 : data.width - 16);
        // in the middle of the height (:1385)
        compare(bar.repeater.itemAt(0).mapToItem(bar, 0, 0).y, 8);
    }

    // FlexibleFixedHorizontalArrangement: spacedBy(ContainerMaxSpacing, 32, in the middle)
    // (:2360-2361; tokens/DockedToolbarTokens.kt:34-35)
    function test_fixed_data(): list<var> {
        return [
            {
                tag: "one",
                number: 1,
                places: [176]
            },
            {
                tag: "three",
                number: 3,
                places: [96, 176, 256]
            },
            {
                tag: "four",
                number: 4,
                places: [56, 136, 216, 296]
            }
        ];
    }

    function test_fixed(data: var) {
        const bar = createBar({
            number: data.number,
            horizontalArrangement: FlexibleBottomAppBar.FlexibleFixed
        });
        const actual = places(bar);
        compare(actual.length, data.places.length);
        for (let i = 0; i < actual.length; ++i)
            compare(actual[i], data.places[i]);
    }

    function test_mirrored_data(): list<var> {
        return [
            {
                tag: "space between",
                arrangement: FlexibleBottomAppBar.Flexible,
                number: 2,
                places: [336, 16]
            },
            {
                tag: "fixed",
                arrangement: FlexibleBottomAppBar.FlexibleFixed,
                number: 3,
                places: [256, 176, 96]
            },
            {
                tag: "one alone at the start",
                arrangement: FlexibleBottomAppBar.Flexible,
                number: 1,
                places: [336]
            }
        ];
    }

    function test_mirrored(data: var) {
        const bar = createBar({
            number: data.number,
            horizontalArrangement: data.arrangement
        });
        bar.LayoutMirroring.enabled = true;
        waitForPolish(bar.contentItem);
        const actual = places(bar);
        for (let i = 0; i < actual.length; ++i)
            compare(actual[i], data.places[i]);
    }

    // expandedHeight: the height of the bar; what is no height is the default (:1299-1304)
    function test_expandedHeight_data(): list<var> {
        return [
            {
                tag: "80",
                height: 80,
                expected: 80,
                at: 16
            },
            {
                tag: "none",
                height: 0,
                expected: 64,
                at: 8
            },
            {
                tag: "negative",
                height: -5,
                expected: 64,
                at: 8
            },
            {
                tag: "infinite",
                height: Infinity,
                expected: 64,
                at: 8
            },
            {
                tag: "not a number",
                height: NaN,
                expected: 64,
                at: 8
            }
        ];
    }

    function test_expandedHeight(data: var) {
        const bar = createBar({
            expandedHeight: data.height
        });
        compare(bar.implicitHeight, data.expected);
        compare(bar.height, data.expected);
        compare(bar.repeater.itemAt(0).mapToItem(bar, 0, 0).y, data.at);
    }

    // Children of other heights are each in the middle (:1385)
    function test_heights() {
        const bar = createBar();
        (bar.repeater.itemAt(1) as Rectangle).height = 24;
        waitForPolish(bar.contentItem);
        compare(bar.repeater.itemAt(1).mapToItem(bar, 0, 0).y, 20);
        compare(bar.repeater.itemAt(0).mapToItem(bar, 0, 0).y, 8);
    }

    // A child that an app hides has no place, the Repeater is none, and a child that comes
    // or goes moves the others
    function test_children() {
        const bar = createBar();
        (bar.repeater.itemAt(1) as Rectangle).visible = false;
        waitForPolish(bar.contentItem);
        compare(bar.repeater.itemAt(0).mapToItem(bar, 0, 0).x, 16);
        compare(bar.repeater.itemAt(2).mapToItem(bar, 0, 0).x, 336);
        compare(bar.implicitWidth, 16 + 96 + 16);
        (bar.repeater.itemAt(1) as Rectangle).visible = true;
        const more = createTemporaryObject(boxComponent, bar.contentItem) as Rectangle;
        verify(more);
        waitForPolish(bar.contentItem);
        // four: gaps of (368 - 192) / 3
        fuzzyCompare(bar.repeater.itemAt(1).mapToItem(bar, 0, 0).x, 16 + 48 + 176 / 3, 1e-9);
        compare(more.mapToItem(bar, 0, 0).x, 336);
        more.parent = null;
        waitForPolish(bar.contentItem);
        compare(bar.repeater.itemAt(1).mapToItem(bar, 0, 0).x, 176);
        bar.number = 2;
        waitForPolish(bar.contentItem);
        compare(places(bar), [16, 336]);
    }

    // Children that do not fit: one after the other from the start, without a gap between
    // the spaced ones and 32 apart the fixed ones; the port's own, see the type
    function test_tooMany_data(): list<var> {
        return [
            {
                tag: "space between",
                arrangement: FlexibleBottomAppBar.Flexible,
                places: [16, 64, 112, 160]
            },
            {
                tag: "fixed",
                arrangement: FlexibleBottomAppBar.FlexibleFixed,
                places: [16, 96, 176, 256]
            }
        ];
    }

    function test_tooMany(data: var) {
        const bar = createBar({
            width: 200,
            number: 4,
            horizontalArrangement: data.arrangement
        });
        compare(places(bar), data.places);
    }

    // The bar at the bottom of a window keeps its content out of what the system covers
    // there: BottomAppBarDefaults.windowInsets, the sides and the bottom (:2329-2335), by
    // which it is higher (:1381-1383); one that is not primary does not
    function test_primary() {
        const bar = createBar({
            primary: true
        });
        const other = createBar();
        setInsets(testCase.Window.contentItem, 20, 24, 10, 34);
        compare(bar.implicitHeight, 64 + 34);
        compare(bar.height, 98);
        compare(bar.leftPadding, 16 + 20);
        compare(bar.rightPadding, 16 + 10);
        compare(bar.topPadding, 0);
        compare(bar.bottomPadding, 34);
        compare(places(bar), [36, 181, 326]);
        compare(bar.repeater.itemAt(0).mapToItem(bar, 0, 0).y, 8);
        compare(other.implicitHeight, 64);
        compare(other.leftPadding, 16);
        setInsets(testCase.Window.contentItem, 0, 0, 0, 0);
        compare(bar.height, 64);
        compare(places(bar), [16, 176, 336]);
    }

    // As the footer of a page: at its bottom, as wide as it, and the page's content above it
    function test_footerOfAPage() {
        const root = testCase.Window.contentItem;
        const page = createTemporaryObject(pageComponent, root) as Page;
        verify(page);
        const bar = page.footer as FlexibleBottomAppBar;
        compare(bar.position, T.ToolBar.Footer);
        compare(bar.width, 360);
        compare(bar.mapToItem(page, 0, 0).y, 300 - 64);
        compare(page.contentItem.height, 300 - 64);
        // the inset below is counted once, by the bar
        setInsets(root, 0, 0, 0, 34);
        compare(bar.height, 98);
        compare(bar.mapToItem(page, 0, 0).y, 300 - 98);
        compare(page.contentItem.height, 300 - 98);
        compare(bar.contentItem.children[0].mapToItem(bar, 0, 0).y, 8);
    }

    // A width that changes places the children anew
    function test_width() {
        const bar = createBar({
            number: 2
        });
        bar.width = 300;
        waitForPolish(bar.contentItem);
        compare(places(bar), [16, 236]);
    }
}
