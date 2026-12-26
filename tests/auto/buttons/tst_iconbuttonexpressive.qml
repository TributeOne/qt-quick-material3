// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T
import QtTest
import Material3

// IconButton, its four kinds, with Theme.Material3Expressive: the sizes, paddings, icon,
// shapes and outline per size variant, width variant and shape variant, and the colors per
// state, the toggle states among them, against the source's generated defaults
// (generated/icon_button_defaults_m3e.g.dart, filled_icon_button_defaults_m3e.g.dart,
// filled_tonal_icon_button_defaults_m3e.g.dart, outlined_icon_button_defaults_m3e.g.dart; the
// references below are lines of these four, S, F, FT and O). That the theme's density and its
// tap target size do not reach the sizes. That with Theme.Material3 the variants change
// nothing. Which icon buttons inside other components follow the theme: all of them, since the
// source sets the variant of an IconButtonTheme nowhere.
//
// The shape on its way between the states: tst_buttonshapemotion.cpp. What Material 3 is:
// tst_buttons.qml.
TestCase {
    id: testCase

    // A place below which Theme is set, as an app sets it on a window or an item
    component Stage: Item {
        width: 600
        height: 400
        Theme.fontFamily: "Roboto"
        Theme.brightness: Theme.Light
        Theme.styleVariant: Theme.Material3Expressive
    }

    readonly property list<string> kinds: ["standard", "filled", "tonal", "outlined"]
    readonly property list<int> variants: [IconButton.Standard, IconButton.Filled, IconButton.FilledTonal, IconButton.Outlined]
    readonly property list<int> sizes: [ButtonSizeVariant.XSmall, ButtonSizeVariant.Small, ButtonSizeVariant.Medium, ButtonSizeVariant.Large, ButtonSizeVariant.XLarge]
    readonly property list<string> sizeNames: ["xSmall", "small", "medium", "large", "xLarge"]
    readonly property list<int> widths: [IconButtonWidthVariant.Narrow, IconButtonWidthVariant.Standard, IconButtonWidthVariant.Wide]
    readonly property list<string> widthNames: ["narrow", "standard", "wide"]

    // Per size variant, in the order above, and inside per width variant where the width
    // counts:
    // minimumSize (S 142-168, F 167-193, FT 167-193, O 153-179)
    readonly property list<var> minimumWidths: [[28, 32, 40], [32, 40, 52], [48, 56, 72], [64, 96, 128], [104, 136, 184]]
    readonly property list<real> minimumHeights: [32, 40, 56, 96, 136]
    // padding (S 98-140, F 123-165, FT 123-165, O 109-151): left and right, and above and below
    readonly property list<var> horizontalPaddings: [[4, 6, 10], [4, 8, 14], [12, 16, 24], [16, 32, 48], [32, 48, 72]]
    readonly property list<real> verticalPaddings: [6, 8, 16, 32, 48]
    // iconSize (S 174-180, F 199-205, FT 199-205, O 185-191)
    readonly property list<real> iconSizes: [20, 24, 24, 32, 40]
    // shape (S 183-259, F 208-284, FT 208-284, O 194-270): pressed, and the rounded rectangle
    // that is the square shape at rest and the round one while selected
    readonly property list<real> pressedRadii: [8, 8, 12, 16, 16]
    readonly property list<real> squareRadii: [12, 12, 16, 28, 28]
    // side (O 280-286, 291-297)
    readonly property list<real> outlineWidths: [1, 1, 1, 2, 3]

    function createStage(platform: int, dark: bool, expressive: bool): Stage {
        const stage = createTemporaryObject(stageComponent, testCase.parent) as Stage;
        verify(stage);
        stage.Theme.platform = platform;
        stage.Theme.brightness = dark ? Theme.Dark : Theme.Light;
        stage.Theme.styleVariant = expressive ? Theme.Material3Expressive : Theme.Material3;
        return stage;
    }

    function createButton(kind: string, stage: Item, properties: var): IconButton {
        const initial = Object.assign({
            "variant": testCase.variants[testCase.kinds.indexOf(kind)]
        }, properties);
        const button = createTemporaryObject(buttonComponent, stage, initial) as IconButton;
        verify(button, kind);
        return button;
    }

    function withOpacity(color: color, opacity: real): color {
        return Qt.rgba(color.r, color.g, color.b, opacity);
    }

    // Whether two colors are the same to the 8 bits per channel an Icon keeps of its color
    function sameColor(a: color, b: color): bool {
        const step = 1 / 255 + 0.0001;
        return Math.abs(a.r - b.r) <= step && Math.abs(a.g - b.g) <= step && Math.abs(a.b - b.b) <= step && Math.abs(a.a - b.a) <= step;
    }

    // A container without an outline to see has none (ButtonContainer.qml)
    function outlineShown(container: ButtonContainer): color {
        return container.outline !== null ? container.outline.color : "#00000000";
    }

    // A color that is on its way for 200 ms
    function tryColor(read: var, expected: color, what: string) {
        tryVerify(() => sameColor(read(), expected), 2000);
        verify(sameColor(read(), expected), what + ": " + read() + ", expected " + expected);
    }

    // The box of a part in the button's coordinates
    function box(button: Item, part: Item): rect {
        return part.mapToItem(button, Qt.rect(0, 0, part.width, part.height));
    }

    // What is measured of a button, as one value to compare
    function measures(button: IconButton): var {
        const container = button.background as ButtonContainer;
        const icon = button.iconItem as Icon;
        const b = testCase.box(button, container);
        return {
            "width": button.width,
            "height": button.height,
            "container": [b.x, b.y, b.width, b.height],
            "paddings": [button.leftPadding, button.rightPadding, button.topPadding, button.bottomPadding],
            "icon": [testCase.box(button, icon).x, testCase.box(button, icon).y, icon.size, "" + icon.color, icon.name],
            "fill": "" + container.color,
            "outline": "" + testCase.outlineShown(container),
            "outlineWidth": container.outline !== null ? container.outline.strokeWidth : 0,
            "overlay": "" + container.overlayColor,
            "pressedOverlay": "" + container.pressedOverlayColor,
            "focusOpacity": container.focusOpacity,
            "radius": container.radius,
            "elevation": container.elevation
        };
    }

    function sameMeasures(a: IconButton, b: IconButton): bool {
        return JSON.stringify(testCase.measures(a)) === JSON.stringify(testCase.measures(b));
    }

    function inkLayer(container: ButtonContainer, index: int): StateLayer {
        return container.ink !== null ? container.ink.children[index] as StateLayer : null;
    }

    // The icon button an item belongs to: the item itself or one of the items it is in
    function iconButtonOf(item: Item): IconButton {
        let at = item;
        while (at !== null) {
            const button = at as IconButton;
            if (button !== null)
                return button;
            at = at.parent;
        }
        return null;
    }

    function test_enumerators() {
        // IconButtonWidthVariant (button_style.dart:57-66)
        compare(IconButtonWidthVariant.Narrow, 0);
        compare(IconButtonWidthVariant.Standard, 1);
        compare(IconButtonWidthVariant.Wide, 2);
    }

    // sizeVariant, iconButtonWidth and shapeVariant of the defaults (S 35, 38, 41, the same
    // lines in F, FT and O)
    function test_defaultVariants_data(): list<var> {
        return testCase.kinds.map(kind => ({
                    "tag": kind,
                    "kind": kind
                }));
    }

    function test_defaultVariants(data) {
        const stage = createStage(Theme.IOS, false, true);
        const button = createButton(data.kind, stage, {});
        compare(button.sizeVariant, ButtonSizeVariant.Small);
        compare(button.iconButtonWidth, IconButtonWidthVariant.Standard);
        compare(button.shapeVariant, ButtonShapeVariant.Round);
    }

    function test_sizes_data(): list<var> {
        const rows = [];
        for (const kind of testCase.kinds) {
            for (let size = 0; size < 5; ++size) {
                for (let width = 0; width < 3; ++width) {
                    for (const square of [false, true]) {
                        rows.push({
                            "tag": kind + ", " + testCase.sizeNames[size] + ", " + testCase.widthNames[width] + (square ? ", square" : ", round"),
                            "kind": kind,
                            "size": size,
                            "width": width,
                            "square": square
                        });
                    }
                }
            }
        }
        return rows;
    }

    // On a desktop platform, whose theme has the compact density and does not pad tap targets:
    // the Expressive defaults have the standard density and the padded tap target themselves
    // (S 267, 270, F 292, 295, FT 292, 295, O 305, 308)
    function test_sizes(data) {
        const stage = createStage(Theme.MacOS, false, true);
        compare(stage.Theme.tapTargetSize, Theme.ShrinkWrap);
        verify(stage.Theme.visualDensity.baseSizeAdjustment.y < 0);
        const button = createButton(data.kind, stage, {
            "sizeVariant": testCase.sizes[data.size],
            "iconButtonWidth": testCase.widths[data.width],
            "shapeVariant": data.square ? ButtonShapeVariant.Square : ButtonShapeVariant.Round
        });
        const container = button.background as ButtonContainer;
        const icon = button.iconItem as Icon;
        const size = data.size;
        const horizontal = testCase.horizontalPaddings[size][data.width];
        const vertical = testCase.verticalPaddings[size];
        const minimumWidth = testCase.minimumWidths[size][data.width];
        const minimumHeight = testCase.minimumHeights[size];

        // the paddings
        compare(button.leftPadding, horizontal);
        compare(button.rightPadding, horizontal);
        compare(button.topPadding, vertical);
        compare(button.bottomPadding, vertical);

        // the icon
        compare(button.iconSize, testCase.iconSizes[size]);
        compare(icon.size, testCase.iconSizes[size]);
        compare(icon.width, testCase.iconSizes[size]);
        compare(icon.height, testCase.iconSizes[size]);

        // the container: the minimum size, which is the icon with the paddings around it
        compare(2 * horizontal + testCase.iconSizes[size], minimumWidth);
        compare(2 * vertical + testCase.iconSizes[size], minimumHeight);
        const b = box(button, container);
        compare(b.width, minimumWidth);
        compare(b.height, minimumHeight);
        // the tap target: 48 at least, the container in its middle
        compare(button.width, Math.max(48, minimumWidth));
        compare(button.height, Math.max(48, minimumHeight));
        compare(b.x, (button.width - minimumWidth) / 2);
        compare(b.y, (button.height - minimumHeight) / 2);
        compare(button.leftInset, b.x);
        compare(button.rightInset, b.x);
        compare(button.topInset, b.y);
        compare(button.bottomInset, b.y);

        // the icon in the middle
        const square = box(button, icon);
        compare(square.x + square.width / 2, button.width / 2);
        compare(square.y + square.height / 2, button.height / 2);

        // the shape at rest: a stadium, or the rounded rectangle of the square shape
        compare(container.shape, data.square ? testCase.squareRadii[size] : Shapes.full);
        compare(container.radius, container.shape);
        compare(container.shapeMotion, null);

        // the outline
        if (data.kind === "outlined") {
            verify(container.outline);
            compare(container.outline.strokeWidth, testCase.outlineWidths[size]);
            compare(container.outline.color, stage.Theme.colorScheme.outlineVariant);
        } else {
            compare(container.outline, null);
        }

        // pressed: the shape the button goes to, and is at after 200 ms
        mousePress(button);
        compare(container.shape, testCase.pressedRadii[size]);
        verify(container.shapeMotion);
        tryCompare(container, "radius", testCase.pressedRadii[size]);
        // the size does not change with the press
        compare(box(button, container), b);
        mouseRelease(button);
        compare(container.shape, data.square ? testCase.squareRadii[size] : Shapes.full);
        tryCompare(container, "radius", container.shape);
    }

    function test_referenceMeasures_data(): list<var> {
        const rows = [];
        for (const kind of testCase.kinds) {
            for (let size = 0; size < 5; ++size) {
                for (let width = 0; width < 3; ++width) {
                    rows.push({
                        "tag": kind + ", " + testCase.sizeNames[size] + ", " + testCase.widthNames[width],
                        "kind": kind,
                        "size": size,
                        "width": width
                    });
                }
            }
        }
        return rows;
    }

    // The measures of the reference, the same for the four kinds and on both platforms:
    // tools/golden/reference/icon_button/expressive_<kind>_sizes.enabled.<platform>.light.json,
    // written here per size and width as the tap target's width and height, the container's
    // place in it and its size, and the icon's place in the container and its side
    function test_referenceMeasures(data) {
        const reference = [[[48, 48, 10, 8, 28, 32, 4, 6, 20], [48, 48, 8, 8, 32, 32, 6, 6, 20], [48, 48, 4, 8, 40, 32, 10, 6, 20]], [[48, 48, 8, 4, 32, 40, 4, 8, 24], [48, 48, 4, 4, 40, 40, 8, 8, 24], [52, 48, 0, 4, 52, 40, 14, 8, 24]], [[48, 56, 0, 0, 48, 56, 12, 16, 24], [56, 56, 0, 0, 56, 56, 16, 16, 24], [72, 56, 0, 0, 72, 56, 24, 16, 24]], [[64, 96, 0, 0, 64, 96, 16, 32, 32], [96, 96, 0, 0, 96, 96, 32, 32, 32], [128, 96, 0, 0, 128, 96, 48, 32, 32]], [[104, 136, 0, 0, 104, 136, 32, 48, 40], [136, 136, 0, 0, 136, 136, 48, 48, 40], [184, 136, 0, 0, 184, 136, 72, 48, 40]]];
        const expected = reference[data.size][data.width];
        for (const platform of [Theme.IOS, Theme.MacOS]) {
            const stage = createStage(platform, false, true);
            const button = createButton(data.kind, stage, {
                "sizeVariant": testCase.sizes[data.size],
                "iconButtonWidth": testCase.widths[data.width]
            });
            const container = button.background as ButtonContainer;
            const icon = button.iconItem as Icon;
            const b = box(button, container);
            const square = icon.mapToItem(container, Qt.rect(0, 0, icon.width, icon.height));
            compare([button.width, button.height, b.x, b.y, b.width, b.height, square.x, square.y, square.width], expected);
            compare(square.height, expected[8]);
            button.destroy();
        }
    }

    function test_selectedShape_data(): list<var> {
        const rows = [];
        for (const kind of testCase.kinds) {
            for (let size = 0; size < 5; ++size) {
                for (const square of [false, true]) {
                    rows.push({
                        "tag": kind + ", " + testCase.sizeNames[size] + (square ? ", square" : ", round"),
                        "kind": kind,
                        "size": size,
                        "square": square
                    });
                }
            }
        }
        return rows;
    }

    // The shape of the selected toggle button is the other variant's shape at rest
    // (S 204-231, F 229-256, O 215-242); the pressed shape comes first (S 185, F 210, O 196);
    // a toggle button that is not selected has the shape of a plain one
    function test_selectedShape(data) {
        const stage = createStage(Theme.IOS, false, true);
        const size = data.size;
        const rest = data.square ? testCase.squareRadii[size] : Shapes.full;
        const selected = data.square ? Shapes.full : testCase.squareRadii[size];
        const button = createButton(data.kind, stage, {
            "sizeVariant": testCase.sizes[size],
            "shapeVariant": data.square ? ButtonShapeVariant.Square : ButtonShapeVariant.Round,
            "checkable": true,
            "checked": true
        });
        const container = button.background as ButtonContainer;
        compare(container.shape, selected);
        compare(container.radius, selected);
        compare(container.shapeMotion, null);
        // the size does not change with the selection
        compare(container.height, testCase.minimumHeights[size]);
        compare(container.width, testCase.minimumWidths[size][1]);

        mousePress(button);
        compare(container.shape, testCase.pressedRadii[size]);
        mouseRelease(button);
        // the release was a tap, which the template makes a toggle of
        compare(button.checked, false);
        compare(container.shape, rest);
        tryCompare(container, "radius", rest);

        // checked without checkable is no selection (isSelected is null,
        // icon_button.dart:971, 1011)
        button.checkable = false;
        button.checked = true;
        compare(container.shape, rest);
    }

    function test_colors_data(): list<var> {
        const rows = [];
        for (const kind of testCase.kinds) {
            for (const dark of [false, true]) {
                rows.push({
                    "tag": kind + (dark ? ", dark" : ", light"),
                    "kind": kind,
                    "dark": dark
                });
            }
        }
        return rows;
    }

    // backgroundColor, foregroundColor, overlayColor, elevation and side of the four files,
    // for the plain button (isSelected null), the toggle button and the selected one, each
    // enabled, hovered, focused, pressed and disabled
    function test_colors(data) {
        const stage = createStage(Theme.MacOS, data.dark, true);
        const scheme = stage.Theme.colorScheme;
        const transparent = Qt.rgba(0, 0, 0, 0);
        const faint = withOpacity(scheme.onSurface, 0.1);
        // [plain, toggle not selected, toggle selected], each foreground, background,
        // disabled background, outline
        const expected = {
            // S 44-58: no fill in any state
            "standard": [[scheme.onSurfaceVariant, transparent, transparent, transparent], [scheme.onSurfaceVariant, transparent, transparent, transparent], [scheme.primary, transparent, transparent, transparent]],
            // F 44-71
            "filled": [[scheme.onPrimary, scheme.primary, faint, transparent], [scheme.onSurfaceVariant, scheme.surfaceContainer, faint, transparent], [scheme.onPrimary, scheme.primary, faint, transparent]],
            // FT 44-71
            "tonal": [[scheme.onSecondaryContainer, scheme.secondaryContainer, faint, transparent], [scheme.onSecondaryContainer, scheme.secondaryContainer, faint, transparent], [scheme.onSecondary, scheme.secondary, faint, transparent]],
            // O 44-68, 272-299: the outline is outlineVariant in every state but selected,
            // which has none and a fill, also while disabled
            "outlined": [[scheme.onSurfaceVariant, transparent, transparent, scheme.outlineVariant], [scheme.onSurfaceVariant, transparent, transparent, scheme.outlineVariant], [scheme.onInverseSurface, scheme.inverseSurface, faint, transparent]]
        }[data.kind];
        const states = ["plain", "toggle", "selected"];
        for (let state = 0; state < expected.length; ++state) {
            const what = states[state];
            const properties = {};
            if (state > 0) {
                properties.checkable = true;
                properties.checked = state === 2;
            }
            const button = createButton(data.kind, stage, properties);
            const container = button.background as ButtonContainer;
            const icon = button.iconItem as Icon;
            const row = expected[state];

            compare(button.color, row[0], what + " color");
            compare(icon.color, row[0], what + " icon");
            compare(container.color, row[1], what + " fill");
            compare(outlineShown(container), row[3], what + " outline");
            // the overlay: the foreground color at 0.1 pressed, 0.08 hovered, 0.1 focused,
            // for the outlined kind too (S 60-84, F 74-108, FT 74-108, O 71-94), which in
            // Material 3 is pressed in onSurface and focused at 0.08
            compare(container.overlayColor, row[0], what + " overlay");
            compare(container.pressedOverlayColor, row[0], what + " pressed overlay");
            compare(container.pressedOpacity, 0.1);
            compare(container.hoverOpacity, 0.08);
            compare(container.focusOpacity, 0.1);
            // elevation: none in any state (S 86, F 111, FT 111, O 97)
            compare(container.elevation, 0);

            // hovered, focused and pressed: the same colors, and no elevation
            mouseMove(button, button.width / 2, button.height / 2);
            tryCompare(container, "hovered", true);
            compare(container.elevation, 0);
            compare(container.shadow, null);
            compare(icon.color, row[0], what + " hovered icon");
            compare(container.color, row[1], what + " hovered fill");
            compare(outlineShown(container), row[3], what + " hovered outline");
            compare(inkLayer(container, 0).color, row[0], what + " hovered layer");
            button.forceActiveFocus(Qt.TabFocusReason);
            verify(button.visualFocus);
            compare(icon.color, row[0], what + " focused icon");
            compare(outlineShown(container), row[3], what + " focused outline");
            compare(container.color, row[1], what + " focused fill");
            // the layer of the focus: the foreground color at 0.1
            verify(inkLayer(container, 0).focused, what + " focused layer");
            compare(inkLayer(container, 0).color, row[0], what + " focused layer color");
            compare(inkLayer(container, 0).focusOpacity, 0.1, what + " focused layer opacity");
            mouseMove(stage, 590, 390);
            mousePress(button);
            compare(icon.color, row[0], what + " pressed icon");
            compare(container.color, row[1], what + " pressed fill");
            compare(outlineShown(container), row[3], what + " pressed outline");
            // one state layer, with its ripple in the color of the state
            compare(inkLayer(container, 0).rippleColor, row[0], what + " ripple");
            verify(inkLayer(container, 0).pressed);
            verify(!inkLayer(container, 1).pressed);
            mouseRelease(button);
            // the release was a tap, which toggles a checkable button: back to the state
            if (state > 0)
                button.checked = state === 2;

            button.enabled = false;
            // onSurface at 0.38 in all (S 50-52, F 61-63, FT 61-63, O 61-63)
            tryColor(() => icon.color, withOpacity(scheme.onSurface, 0.38), what + " disabled icon");
            compare(container.color, row[2], what + " disabled fill");
            // the outline of a disabled button is the enabled one's (O 277-299)
            tryColor(() => outlineShown(container), row[3], what + " disabled outline");
            compare(container.elevation, 0);
            button.destroy();
        }
    }

    // A click selects a checkable button, as with every checkable button of Qt, and
    // selectedIcon shows while it is selected (icon_button.dart:820-823)
    function test_toggle_data(): list<var> {
        return testCase.kinds.map(kind => ({
                    "tag": kind,
                    "kind": kind
                }));
    }

    function test_toggle(data) {
        const stage = createStage(Theme.IOS, false, true);
        const scheme = stage.Theme.colorScheme;
        const button = createButton(data.kind, stage, {
            "selectedIcon": "bookmark"
        });
        const container = button.background as ButtonContainer;
        const icon = button.iconItem as Icon;
        toggles.target = button;
        toggles.clear();
        compare(button.checkable, false);
        mouseClick(button);
        compare(button.checked, false);
        compare(toggles.count, 0);
        compare(icon.name, "bookmark_border");

        button.checkable = true;
        const unselected = "" + container.color;
        mouseClick(button);
        compare(button.checked, true);
        compare(toggles.count, 1);
        compare(icon.name, "bookmark");
        compare(container.shape, 12);
        compare(container.color, {
            "standard": Qt.rgba(0, 0, 0, 0),
            "filled": scheme.primary,
            "tonal": scheme.secondary,
            "outlined": scheme.inverseSurface
        }[data.kind]);
        mouseClick(button);
        compare(button.checked, false);
        compare(toggles.count, 2);
        compare(icon.name, "bookmark_border");
        compare(container.shape, Shapes.full);
        compare("" + container.color, unselected);
        toggles.target = null;
    }

    // What an app gives holds as with Theme.Material3: a color in every enabled state with
    // the state layer in it (icon_button.dart:739-748, 800), an icon size, paddings, a size
    function test_overrides() {
        const stage = createStage(Theme.IOS, false, true);
        const scheme = stage.Theme.colorScheme;
        const colored = createButton("outlined", stage, {
            "color": "#006400",
            "checkable": true,
            "checked": true
        });
        const container = colored.background as ButtonContainer;
        compare((colored.iconItem as Icon).color, Qt.color("#006400"));
        compare(container.overlayColor, Qt.color("#006400"));
        compare(container.pressedOverlayColor, Qt.color("#006400"));
        compare(container.focusOpacity, 0.1);
        compare(container.color, scheme.inverseSurface);
        colored.enabled = false;
        tryColor(() => (colored.iconItem as Icon).color, withOpacity(scheme.onSurface, 0.38), "disabled icon");
        colored.disabledColor = "#808080";
        tryColor(() => (colored.iconItem as Icon).color, "#808080", "own disabled icon");

        // iconSize (ButtonStyle.iconSize, icon_button.dart:808) holds for every size
        // variant; the container grows around it where it has to
        const sized = createButton("filled", stage, {
            "iconSize": 30,
            "sizeVariant": ButtonSizeVariant.XSmall
        });
        compare((sized.iconItem as Icon).size, 30);
        compare(sized.background.width, 6 + 30 + 6);
        compare(sized.background.height, 6 + 30 + 6);
        sized.sizeVariant = ButtonSizeVariant.XLarge;
        compare((sized.iconItem as Icon).size, 30);
        compare(sized.background.width, 136);

        // the paddings of the app (ButtonStyle.padding, icon_button.dart:805)
        const padded = createButton("filled", stage, {
            "leftPadding": 3,
            "rightPadding": 5,
            "topPadding": 30,
            "bottomPadding": 30
        });
        compare(padded.leftPadding, 3);
        compare(padded.background.height, 84);
        compare(padded.background.width, 40);

        // a button that is given a size has a container of that size
        const given = createButton("tonal", stage, {
            "width": 100,
            "height": 30
        });
        compare(box(given, given.background), Qt.rect(0, 0, 100, 30));
    }

    function test_densityAndTapTargetOfTheTheme_data(): list<var> {
        const rows = [];
        for (const kind of testCase.kinds) {
            for (let size = 0; size < 5; ++size) {
                rows.push({
                    "tag": kind + ", " + testCase.sizeNames[size],
                    "kind": kind,
                    "size": size
                });
            }
        }
        return rows;
    }

    // visualDensity and tapTargetSize are the defaults' own (S 267, 270), whatever the theme
    // has: a button is the same on every platform and under every density
    function test_densityAndTapTargetOfTheTheme(data) {
        const properties = {
            "sizeVariant": testCase.sizes[data.size],
            "iconButtonWidth": IconButtonWidthVariant.Wide
        };
        const ios = createStage(Theme.IOS, false, true);
        const reference = measures(createButton(data.kind, ios, properties));
        const mac = createStage(Theme.MacOS, false, true);
        compare(measures(createButton(data.kind, mac, properties)), reference);
        const dense = createStage(Theme.IOS, false, true);
        dense.Theme.visualDensity = mac.Theme.visualDensity;
        dense.Theme.tapTargetSize = Theme.ShrinkWrap;
        compare(measures(createButton(data.kind, dense, properties)), reference);
        compare(reference.height, Math.max(48, testCase.minimumHeights[data.size]));
    }

    function test_materialThreeIsUnchanged_data(): list<var> {
        const rows = [];
        for (const kind of testCase.kinds) {
            for (const platform of [Theme.IOS, Theme.MacOS]) {
                for (const dark of [false, true]) {
                    rows.push({
                        "tag": kind + (platform === Theme.IOS ? ", ios" : ", macos") + (dark ? ", dark" : ", light"),
                        "kind": kind,
                        "platform": platform,
                        "dark": dark
                    });
                }
            }
        }
        return rows;
    }

    // With Theme.Material3 the variants have no effect: such a button measures what a plain
    // one measures, as a plain button, a toggle button and a selected one, enabled and
    // disabled, and no press changes its shape. The plain one's own numbers against the
    // reference: tst_buttons.qml.
    function test_materialThreeIsUnchanged(data) {
        const stage = createStage(data.platform, data.dark, false);
        compare(stage.Theme.styleVariant, Theme.Material3);
        const scheme = stage.Theme.colorScheme;
        const variants = {
            "sizeVariant": ButtonSizeVariant.XLarge,
            "iconButtonWidth": IconButtonWidthVariant.Wide,
            "shapeVariant": ButtonShapeVariant.Square
        };
        for (const mode of [[false, false], [true, false], [true, true]]) {
            const toggle = {
                "checkable": mode[0],
                "checked": mode[1]
            };
            const plain = createButton(data.kind, stage, toggle);
            const set = createButton(data.kind, stage, Object.assign({}, variants, toggle));
            const container = set.background as ButtonContainer;
            compare(measures(set), measures(plain));
            compare(set.iconSize, 24);
            compare(container.expressive, false);
            compare(container.shape, Shapes.full);
            compare(container.radius, Shapes.full);
            compare(container.outlineWidth, 1);
            plain.enabled = false;
            set.enabled = false;
            tryVerify(() => testCase.sameMeasures(set, plain));
            compare(measures(set), measures(plain));
            plain.enabled = true;
            set.enabled = true;
            mousePress(set);
            compare(container.radius, Shapes.full);
            compare(container.shapeMotion, null);
            mouseRelease(set);
            plain.destroy();
            set.destroy();
        }
        // the numbers of Material 3 (generated/icon_button_defaults_m3.g.dart:78-91, and the
        // three other files)
        const button = createButton(data.kind, stage, {
            "checkable": true
        });
        const container = button.background as ButtonContainer;
        compare(container.width, 40);
        compare(container.height, 40);
        compare(button.height, data.platform === Theme.IOS ? 48 : 40);
        compare(button.leftPadding, 8);
        compare((button.iconItem as Icon).size, 24);
        if (data.kind === "filled") {
            compare(container.color, scheme.surfaceContainerHighest);
            compare(button.color, scheme.primary);
        }
        if (data.kind === "tonal")
            compare(button.color, scheme.onSurfaceVariant);
        if (data.kind === "outlined") {
            compare(outlineShown(container), scheme.outline);
            compare(container.pressedOverlayColor, scheme.onSurface);
            compare(container.focusOpacity, 0.08);
        }
        button.enabled = false;
        if (data.kind === "filled" || data.kind === "tonal")
            compare(container.color, withOpacity(scheme.onSurface, 0.12));
    }

    // With Theme.Material3 the ripple of a toggle button follows the button's color while it
    // runs, as it did before this level came
    function test_materialThreeRippleFollows() {
        const stage = createStage(Theme.IOS, false, false);
        const scheme = stage.Theme.colorScheme;
        const button = createButton("standard", stage, {
            "checkable": true
        });
        const container = button.background as ButtonContainer;
        mousePress(button);
        const layer = inkLayer(container, 0);
        verify(layer);
        compare(layer.rippleColor, scheme.onSurfaceVariant);
        mouseRelease(button);
        compare(button.checked, true);
        compare(layer.rippleColor, scheme.primary);
    }

    // The level is the theme's and changes with it, while the button is there
    function test_themeChanges_data(): list<var> {
        return testCase.kinds.map(kind => ({
                    "tag": kind,
                    "kind": kind
                }));
    }

    function test_themeChanges(data) {
        const stage = createStage(Theme.MacOS, false, false);
        const scheme = stage.Theme.colorScheme;
        const button = createButton(data.kind, stage, {
            "sizeVariant": ButtonSizeVariant.Large,
            "iconButtonWidth": IconButtonWidthVariant.Wide,
            "shapeVariant": ButtonShapeVariant.Square,
            "checkable": true
        });
        const container = button.background as ButtonContainer;
        const before = measures(button);
        compare(container.width, 40);
        compare(button.height, 40);
        stage.Theme.styleVariant = Theme.Material3Expressive;
        compare(container.width, 128);
        compare(container.height, 96);
        compare(button.leftPadding, 48);
        compare(button.topPadding, 32);
        compare((button.iconItem as Icon).size, 32);
        compare(container.radius, 28);
        compare(container.shapeMotion, null);
        if (data.kind === "filled")
            compare(container.color, scheme.surfaceContainer);
        if (data.kind === "outlined") {
            tryColor(() => outlineShown(container), scheme.outlineVariant, "outline");
            compare(container.outline.strokeWidth, 2);
        }
        stage.Theme.styleVariant = Theme.Material3;
        compare(container.radius, Shapes.full);
        tryVerify(() => JSON.stringify(testCase.measures(button)) === JSON.stringify(before));
        compare(measures(button), before);
    }

    // The icon buttons the style builds inside other components, and those an app gives one,
    // follow the theme: the source wraps them in an IconButtonTheme without a variant, if in
    // one at all, and such a theme takes the variant of the one around it
    // (style_variant_lookup.dart:27-49). BackButton and CloseButton (action_buttons.dart:49),
    // the button of a popup menu (popup_menu.dart:1825), the close icon of a snack bar
    // (snack_bar.dart:721), the leading button and the actions of an app bar
    // (app_bar.dart:1045-1071, 1145-1166), the icon buttons in a list tile
    // (list_tile.dart:898-904), those of a search bar (the app's own widgets,
    // search_anchor.dart), the "more" button of a selection's toolbar
    // (text_selection_toolbar.dart:805). The buttons of a side sheet and of a swipeable list
    // item, which are not the source's, are icon buttons of the theme as well.
    function test_usersFollowTheTheme_data(): list<var> {
        const users = [["BackButton", "back"], ["CloseButton", "close"], ["PopupMenuButton", "popupMenu"], ["SnackBar, close icon", "snackBar"], ["AppBar, implied leading", "appBarLeading"], ["AppBar, action", "appBarAction"], ["ListTile, trailing", "listTile"], ["SearchBar, leading", "searchBarLeading"], ["SearchBar, trailing", "searchBarTrailing"], ["TextSelectionToolbar, more", "toolbar"], ["SideSheet, close", "sideSheetClose"], ["SideSheet, back", "sideSheetBack"], ["ListItemRevealLayout", "reveal"]];
        const rows = [];
        for (const platform of [["android", Theme.Android], ["macos", Theme.MacOS]]) {
            for (const user of users) {
                rows.push({
                    "tag": user[0] + ", " + platform[0],
                    "user": user[1],
                    "platform": platform[1]
                });
            }
        }
        return rows;
    }

    // Where a user's icon button is and what it measures, in the window
    function placeOf(button: IconButton): var {
        const container = button.background as ButtonContainer;
        const corner = button.mapToItem(null, 0, 0);
        const b = testCase.box(button, container);
        return [corner.x, corner.y, button.width, button.height, b.x, b.y, b.width, b.height, (button.iconItem as Icon).size];
    }

    function userButton(user: string, stage: Item): IconButton {
        switch (user) {
        case "back":
            return createTemporaryObject(backComponent, stage) as IconButton;
        case "close":
            return createTemporaryObject(closeComponent, stage) as IconButton;
        case "popupMenu":
            return createTemporaryObject(popupMenuComponent, stage) as IconButton;
        case "snackBar":
            {
                const bar = createTemporaryObject(snackBarComponent, stage) as SnackBar;
                bar.open();
                tryCompare(bar, "opened", true);
                return testCase.iconButtonOf(bar.closeIconItem);
            }
        case "appBarLeading":
            return (createTemporaryObject(appBarComponent, stage) as AppBar).leadingItem as IconButton;
        case "appBarAction":
            return (createTemporaryObject(appBarComponent, stage) as AppBar).actions[0] as IconButton;
        case "listTile":
            return (createTemporaryObject(listTileComponent, stage) as ListTile).trailing as IconButton;
        case "searchBarLeading":
            return (createTemporaryObject(searchBarComponent, stage) as SearchBar).leading as IconButton;
        case "searchBarTrailing":
            return (createTemporaryObject(searchBarComponent, stage) as SearchBar).trailing[0] as IconButton;
        case "toolbar":
            {
                const toolbar = createTemporaryObject(toolbarComponent, stage) as TextSelectionToolbar;
                verify(toolbar.overflowItem);
                return toolbar.overflowItem.children[0] as IconButton;
            }
        case "sideSheetClose":
            return (createTemporaryObject(sideSheetComponent, stage) as SideSheet).closeButtonItem as IconButton;
        case "sideSheetBack":
            return (createTemporaryObject(sideSheetComponent, stage) as SideSheet).backButtonItem as IconButton;
        case "reveal":
            return (createTemporaryObject(revealComponent, stage) as ListItemRevealLayout).children[0] as IconButton;
        }
        return null;
    }

    function test_usersFollowTheTheme(data) {
        const stage = createStage(data.platform, false, true);
        const button = userButton(data.user, stage);
        verify(button, "the icon button of " + data.tag);
        const container = button.background as ButtonContainer;
        verify(container);
        // the Expressive form: small, standard and round, which measures what Material 3
        // measures; the pressed shape tells the levels apart
        compare(container.expressive, true);
        compare(container.shape, Shapes.full);
        compare(button.sizeVariant, ButtonSizeVariant.Small);
        if (data.user !== "reveal") {
            // (a reveal layout sizes its buttons itself)
            compare(container.width, 40);
            compare(container.height, 40);
        }
        button.down = true;
        compare(container.shape, 8);
        verify(container.shapeMotion);
        button.down = undefined;
        compare(container.shape, Shapes.full);
        tryCompare(container, "radius", Shapes.full);

        stage.Theme.styleVariant = Theme.Material3;
        compare(container.expressive, false);
        button.down = true;
        compare(container.shape, Shapes.full);
        compare(container.radius, Shapes.full);
        button.down = undefined;
        stage.Theme.styleVariant = Theme.Material3Expressive;
        compare(container.expressive, true);

        // The measures: those of Material 3 under a theme that pads tap targets, which is
        // all the Expressive defaults of the default size change of them (S 270). On a
        // desktop platform, whose theme does not pad them, the button so stands where it
        // stands on a phone: in an AppBar's leading slot at 4, 4 and 48 by 48. In a reveal
        // layout a button of the default size keeps the measures of Material 3 as they are
        // (ListItemRevealLayout.qml).
        const plainStage = createStage(data.platform, false, false);
        if (data.user !== "reveal")
            plainStage.Theme.tapTargetSize = Theme.Padded;
        const plain = userButton(data.user, plainStage);
        verify(plain);
        compare(placeOf(button), placeOf(plain));
        if (data.user === "appBarLeading")
            compare(placeOf(button), [4, 4, 48, 48, 4, 4, 40, 40, 24]);
    }

    // A PopupMenuButton gives its IconButton a padding of 8 and the icon theme's size, 24,
    // whatever the size variant is (popup_menu.dart:1379, 1828, 1830): they go before the
    // Expressive defaults, so only the minimum size is the variant's
    function test_popupMenuButtonKeepsItsPaddingAndIconSize_data(): list<var> {
        return [
            {
                "tag": "xSmall",
                "size": ButtonSizeVariant.XSmall,
                "side": 40
            },
            {
                "tag": "small",
                "size": ButtonSizeVariant.Small,
                "side": 40
            },
            {
                "tag": "large",
                "size": ButtonSizeVariant.Large,
                "side": 96
            }
        ];
    }

    function test_popupMenuButtonKeepsItsPaddingAndIconSize(data) {
        const stage = createStage(Theme.MacOS, false, true);
        const button = createTemporaryObject(popupMenuComponent, stage, {
            "sizeVariant": data.size
        }) as PopupMenuButton;
        verify(button);
        const container = button.background as ButtonContainer;
        const icon = button.iconItem as Icon;
        compare(icon.size, 24);
        compare([button.leftPadding, button.rightPadding, button.topPadding, button.bottomPadding], [8, 8, 8, 8]);
        compare(container.width, data.side);
        compare(container.height, data.side);
        const square = box(button, icon);
        compare(square.x + 12, button.width / 2);
        compare(square.y + 12, button.height / 2);
        // an app's own still hold
        button.iconSize = 30;
        button.leftPadding = 2;
        compare(icon.size, 30);
        compare(button.leftPadding, 2);
        stage.Theme.styleVariant = Theme.Material3;
        compare(container.height, 46);
    }

    // In a reveal layout, which is not the source's (mdc-android), an icon button of the
    // default size keeps the measures it has there with Material 3, in both levels: the icon
    // of 20, and the width of its container where the theme does not pad tap targets. A
    // button with a size variant of its own, or an icon size of the app's, keeps what that
    // gives. All of it follows the level, in whichever the layout was made.
    function test_revealLayoutKeepsItsMeasures_data(): list<var> {
        return [
            {
                "tag": "made with Material 3",
                "expressive": false
            },
            {
                "tag": "made with Expressive",
                "expressive": true
            }
        ];
    }

    function test_revealLayoutKeepsItsMeasures(data) {
        const stage = createStage(Theme.MacOS, false, data.expressive);
        const layout = createTemporaryObject(revealSizesComponent, stage) as ListItemRevealLayout;
        verify(layout);
        const plain = layout.children[0] as IconButton;
        const xSmall = layout.children[1] as IconButton;
        const large = layout.children[2] as IconButton;
        const own = layout.children[3] as IconButton;
        let expressive = data.expressive;
        for (let round = 0; round < 4; ++round) {
            const what = "round " + round + (expressive ? ", Expressive" : ", Material 3");
            compare(plain.iconSize, 20, what);
            compare(own.iconSize, 30, what);
            compare(xSmall.iconSize, 20, what);
            compare(large.iconSize, expressive ? 32 : 20, what);
            // 40 + 40 + 40 + (8 + 30 + 8); Expressive: 40, the padded 48 around the 32 of
            // xSmall, 96, and 46
            compare(layout.intrinsicWidth, expressive ? 40 + 48 + 96 + 46 : 40 + 40 + 40 + 46, what);
            compare((plain.background as ButtonContainer).expressive, expressive, what);
            // the layout draws a button as wide as it makes it
            compare(plain.leftInset, 0);
            compare(plain.background.width, plain.width);
            expressive = !expressive;
            stage.Theme.styleVariant = expressive ? Theme.Material3Expressive : Theme.Material3;
        }
        // on a platform with padded tap targets the default button is 48 wide in both levels
        stage.Theme.platform = Theme.Android;
        compare(stage.Theme.tapTargetSize, Theme.Padded);
        stage.Theme.styleVariant = Theme.Material3;
        const padded = layout.intrinsicWidth;
        stage.Theme.styleVariant = Theme.Material3Expressive;
        const paddedExpressive = layout.intrinsicWidth;
        stage.Theme.styleVariant = Theme.Material3;
        compare(layout.intrinsicWidth, padded);
        compare(padded, 48 + 48 + 48 + 48);
        compare(paddedExpressive, 48 + 48 + 96 + 48);
    }

    // How many of the style's containers a button holds, as its background or left over
    function containersOf(button: Item): int {
        let count = 0;
        for (const object of button.data) {
            if (object instanceof ButtonContainer)
                ++count;
        }
        return count;
    }

    function test_backgroundOfTheApp_data(): list<var> {
        const rows = [];
        for (const kind of testCase.kinds) {
            for (const expressive of [false, true]) {
                rows.push({
                    "tag": kind + (expressive ? ", Expressive" : ", Material 3"),
                    "kind": kind,
                    "expressive": expressive
                });
            }
        }
        return rows;
    }

    // A button with a background the app gives works without the style's container, pressed
    // and checkable too. That the style's is not made beside it:
    // tst_backgroundoftheapp.cpp.
    function test_backgroundOfTheApp(data) {
        const stage = createStage(Theme.IOS, false, data.expressive);
        const plain = createButton(data.kind, stage, {});
        compare(containersOf(plain), 1);
        const button = createTemporaryObject(ownComponent, stage, {
            "variant": testCase.variants[testCase.kinds.indexOf(data.kind)],
            "sizeVariant": ButtonSizeVariant.Medium
        }) as IconButton;
        verify(button);
        compare(button.background.objectName, "own");
        compare(containersOf(button), 0);
        // the sizes of the level hold without the container
        compare(button.background.width, data.expressive ? 56 : 40);
        button.checkable = true;
        mousePress(button);
        mouseRelease(button);
        compare(button.checked, true);
        compare(containersOf(button), 0);
        compare(button.background.objectName, "own");
    }

    // A radius the app gives the style's container stays, pressed and after, and nothing
    // moves the shape of such a button; the state layers have it too
    function test_radiusOfTheApp_data(): list<var> {
        return testCase.kinds.map(kind => ({
                    "tag": kind,
                    "kind": kind
                }));
    }

    function test_radiusOfTheApp(data) {
        const stage = createStage(Theme.IOS, false, true);
        const button = createButton(data.kind, stage, {});
        const container = button.background as ButtonContainer;
        container.radius = 4;
        mousePress(button);
        compare(container.shape, 8);
        compare(container.radius, 4);
        compare(container.shapeMotion, null);
        verify(inkLayer(container, 0));
        compare(inkLayer(container, 0).topLeftRadius, 4);
        compare(inkLayer(container, 0).bottomRightRadius, 4);
        compare(inkLayer(container, 1).topLeftRadius, 4);
        mouseRelease(button);
        wait(250);
        compare(container.radius, 4);
        compare(container.shapeMotion, null);

        // single corners: they stay, the others too, and the state layers have them
        const cornered = createButton(data.kind, stage, {});
        const corners = cornered.background as ButtonContainer;
        corners.topLeftRadius = 0;
        corners.bottomRightRadius = 6;
        mousePress(cornered);
        compare(corners.shape, 8);
        compare(corners.shapeMotion, null);
        compare(corners.radius, Shapes.full);
        compare(corners.topLeftRadius, 0);
        compare(corners.topRightRadius, Shapes.full);
        compare(inkLayer(corners, 0).topLeftRadius, 0);
        compare(inkLayer(corners, 0).bottomRightRadius, 6);
        mouseRelease(cornered);
        wait(250);
        compare(corners.radius, Shapes.full);
        compare(corners.topLeftRadius, 0);

        // a radius given after the shape has moved stays as well
        const later = createButton(data.kind, stage, {});
        const moved = later.background as ButtonContainer;
        mousePress(later);
        tryCompare(moved, "radius", 8);
        moved.radius = 5;
        mouseRelease(later);
        wait(250);
        compare(moved.radius, 5);
        compare(inkLayer(moved, 0).topLeftRadius, 5);
    }

    // A button that is made without a parent has the theme of nothing, Material 3, until it
    // is given one: the sizes and the shape of the level it comes to are there at once, and
    // the first press after that moves
    function test_parentedLater_data(): list<var> {
        return [
            {
                "tag": "square",
                "properties": {
                    "shapeVariant": ButtonShapeVariant.Square,
                    "sizeVariant": ButtonSizeVariant.Medium
                },
                "radius": 16
            },
            {
                "tag": "selected",
                "properties": {
                    "checkable": true,
                    "checked": true,
                    "sizeVariant": ButtonSizeVariant.Medium
                },
                "radius": 16
            },
            {
                "tag": "round",
                "properties": {
                    "sizeVariant": ButtonSizeVariant.Medium
                },
                "radius": Shapes.full
            }
        ];
    }

    function test_parentedLater(data) {
        const stage = createStage(Theme.IOS, false, true);
        const button = buttonComponent.createObject(null, Object.assign({
            "variant": IconButton.Filled
        }, data.properties)) as IconButton;
        verify(button);
        const container = button.background as ButtonContainer;
        compare(container.radius, Shapes.full);
        compare(container.width, 40);
        button.parent = stage;
        compare(container.width, 56);
        compare(container.height, 56);
        compare((button.iconItem as Icon).size, 24);
        compare(container.shape, data.radius);
        compare(container.radius, data.radius);
        compare(container.shapeMotion, null);
        // the press moves, the first one too
        mousePress(button);
        compare(container.shape, 12);
        verify(container.shapeMotion);
        verify(container.radius > 12);
        tryCompare(container, "radius", 12);
        mouseRelease(button);
        button.destroy();
    }

    // A change of the level while the button is there is shown at once too, also by a
    // container whose shape has moved before; what follows moves again
    function test_levelChangesAtOnce() {
        const stage = createStage(Theme.IOS, false, true);
        const button = createButton("tonal", stage, {
            "shapeVariant": ButtonShapeVariant.Square
        });
        const container = button.background as ButtonContainer;
        mousePress(button);
        tryCompare(container, "radius", 8);
        mouseRelease(button);
        // on its way back to 12
        verify(container.radius < 12);
        stage.Theme.styleVariant = Theme.Material3;
        compare(container.shape, Shapes.full);
        compare(container.radius, Shapes.full);
        wait(50);
        compare(container.radius, Shapes.full);
        stage.Theme.styleVariant = Theme.Material3Expressive;
        compare(container.radius, 12);
        mousePress(button);
        verify(container.radius > 8);
        tryCompare(container, "radius", 8);
        mouseRelease(button);
        tryCompare(container, "radius", 12);
    }

    // The ripple keeps the color it began with: the source's splash has the overlay color of
    // the moment of the press (ink_well.dart:1132-1135, 1158), and a click that selects a
    // toggle button gives the button another one while the ripple still runs
    function test_rippleKeepsItsColor_data(): list<var> {
        return testCase.kinds.map(kind => ({
                    "tag": kind,
                    "kind": kind
                }));
    }

    function test_rippleKeepsItsColor(data) {
        const stage = createStage(Theme.IOS, false, true);
        const scheme = stage.Theme.colorScheme;
        const unselected = data.kind === "tonal" ? scheme.onSecondaryContainer : scheme.onSurfaceVariant;
        const selected = {
            "standard": scheme.primary,
            "filled": scheme.onPrimary,
            "tonal": scheme.onSecondary,
            "outlined": scheme.onInverseSurface
        }[data.kind];
        const button = createButton(data.kind, stage, {
            "checkable": true
        });
        const container = button.background as ButtonContainer;
        mousePress(button);
        const layer = inkLayer(container, 0);
        verify(layer);
        compare(layer.rippleColor, unselected);
        mouseRelease(button);
        compare(button.checked, true);
        compare(container.overlayColor, selected);
        // hover and focus have the new color, the ripple that runs the old one
        compare(layer.color, selected);
        compare(layer.rippleColor, unselected);
        wait(50);
        compare(layer.rippleColor, unselected);
        // the next press begins with the color of its moment
        mousePress(button);
        compare(layer.rippleColor, selected);
        mouseRelease(button);
        compare(button.checked, false);
        compare(layer.rippleColor, selected);
    }

    // Nothing of the Expressive form is made for a button at rest: no outline but the
    // outlined kind's, no shadow, no state layers, nothing that moves the shape, nothing
    // that tells of a toggle (an IconButton tells of its selection by itself, in both levels)
    function test_nothingAtRest_data(): list<var> {
        return test_backgroundOfTheApp_data();
    }

    function test_nothingAtRest(data) {
        const stage = createStage(Theme.IOS, false, data.expressive);
        const button = createButton(data.kind, stage, {
            "checkable": true,
            "checked": true
        });
        const container = button.background as ButtonContainer;
        compare(container.shadow, null);
        compare(container.ink, null);
        compare(container.shapeMotion, null);
        compare(container.toggle, null);
        compare(container.outline, null);
        button.checked = false;
        compare(container.toggle, null);
        compare(container.outline !== null, data.kind === "outlined");
    }

    name: "IconButtonExpressive"
    when: windowShown
    width: 620
    height: 420

    SignalSpy {
        id: toggles

        signalName: "toggled"
    }

    Component {
        id: stageComponent

        Stage {}
    }

    Component {
        id: buttonComponent

        IconButton {
            icon.name: "bookmark_border"
        }
    }

    Component {
        id: ownComponent

        IconButton {
            icon.name: "bookmark_border"

            background: Rectangle {
                objectName: "own"
                color: "#a0b0c0"
            }
        }
    }

    Component {
        id: backComponent

        BackButton {}
    }

    Component {
        id: closeComponent

        CloseButton {}
    }

    Component {
        id: popupMenuComponent

        PopupMenuButton {
            MenuItem {
                text: "Item"
            }
        }
    }

    Component {
        id: snackBarComponent

        SnackBar {
            content: "Supporting text"
            showCloseIcon: true
        }
    }

    Component {
        id: appBarComponent

        AppBar {
            width: 400
            title: "Title"
            canPop: true

            IconButton {
                icon.name: "search"
            }
        }
    }

    Component {
        id: listTileComponent

        ListTile {
            width: 400
            title: "Title"

            trailing: IconButton {
                icon.name: "more_vert"
            }
        }
    }

    Component {
        id: searchBarComponent

        SearchBar {
            width: 360

            leading: IconButton {
                icon.name: "menu"
            }
            trailing: [
                IconButton {
                    icon.name: "mic"
                }
            ]
        }
    }

    Component {
        id: toolbarComponent

        TextSelectionToolbar {
            bounds: Qt.rect(0, 0, 200, 400)
            anchorAbove: Qt.point(100, 200)
            anchorBelow: Qt.point(100, 220)
            labels: ["Cut", "Copy", "Paste", "Select All", "Share..."]
        }
    }

    Component {
        id: sideSheetComponent

        SideSheet {
            headline: "Title"
            showBackButton: true
        }
    }

    Component {
        id: revealSizesComponent

        ListItemRevealLayout {
            height: 72

            IconButton {
                icon.name: "delete"
            }

            IconButton {
                icon.name: "delete"
                sizeVariant: ButtonSizeVariant.XSmall
            }

            IconButton {
                icon.name: "delete"
                sizeVariant: ButtonSizeVariant.Large
            }

            IconButton {
                icon.name: "delete"
                iconSize: 30
            }
        }
    }

    Component {
        id: revealComponent

        ListItemRevealLayout {
            width: 120
            height: 72

            IconButton {
                icon.name: "delete"
            }
        }
    }
}
