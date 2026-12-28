// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T
import QtTest
import Material3

// TextButton, FilledButton (also tonal), OutlinedButton and ElevatedButton with
// Theme.Material3Expressive: their sizes, paddings, icon, gap, text style, shapes and outline
// per size variant and shape variant, and their colors per state, the toggle states among
// them, against the source's generated defaults (generated/text_button_defaults_m3e.g.dart,
// filled_button_defaults_m3e.g.dart, filled_tonal_button_defaults_m3e.g.dart,
// outlined_button_defaults_m3e.g.dart, elevated_button_defaults_m3e.g.dart; the references
// below are lines of these five, T, F, FT, O and E, whose sizes and shapes stand in the lines
// of F). That the theme's density, its tap target size and the text scale do not reach the
// sizes. That with Theme.Material3 the variants and the toggle change nothing. Which buttons
// inside other components follow the theme and which stay Material 3.
//
// The shape on its way between the states: tst_buttonshapemotion.cpp. What Material 3 is:
// tst_buttons.qml.
//
// The label is set in Roboto, the family of the reference, loaded from tools/golden/fonts.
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

    readonly property list<string> kinds: ["text", "filled", "tonal", "outlined", "elevated"]
    readonly property list<int> sizes: [ButtonSizeVariant.XSmall, ButtonSizeVariant.Small, ButtonSizeVariant.Medium, ButtonSizeVariant.Large, ButtonSizeVariant.XLarge]
    readonly property list<string> sizeNames: ["xSmall", "small", "medium", "large", "xLarge"]

    // Per size variant, in the order above:
    // minimumSize (T 128-134, F 184-190, O 187-193)
    readonly property list<real> minimumHeights: [32, 40, 56, 96, 136]
    // padding (T 118-125, F 174-181, O 177-184)
    readonly property list<real> paddings: [12, 16, 24, 48, 64]
    // iconSize (T 140-146, F 196-202, O 242-248)
    readonly property list<real> iconSizes: [20, 20, 24, 32, 40]
    // iconLabelSpace (T 35-41, F 37-43, O 37-43)
    readonly property list<real> gaps: [4, 8, 8, 12, 16]
    // textStyle (T 44-51, F 46-53, O 46-53): labelLarge, labelLarge, titleMedium,
    // headlineSmall, headlineLarge, with the size, weight and line of
    // generated/typography_defaults_m3.g.dart
    readonly property list<real> fontSizes: [14, 14, 16, 24, 32]
    readonly property list<int> fontWeights: [Font.Medium, Font.Medium, Font.Medium, Font.Normal, Font.Normal]
    readonly property list<real> lineHeights: [20, 20, 24, 32, 40]
    // shape (T 167-215, F 247-323, O 293-369): pressed, and the rounded rectangle that is the
    // square shape at rest and the round one while selected
    readonly property list<real> pressedRadii: [8, 8, 12, 16, 16]
    readonly property list<real> squareRadii: [12, 12, 16, 28, 28]
    // side (O 204-210)
    readonly property list<real> outlineWidths: [1, 1, 1, 2, 3]

    function createStage(platform: int, dark: bool, expressive: bool): Stage {
        const stage = createTemporaryObject(stageComponent, testCase.parent) as Stage;
        verify(stage);
        stage.Theme.platform = platform;
        stage.Theme.brightness = dark ? Theme.Dark : Theme.Light;
        stage.Theme.styleVariant = expressive ? Theme.Material3Expressive : Theme.Material3;
        return stage;
    }

    function createButton(kind: string, stage: Item, properties: var): var {
        const components = {
            "text": textComponent,
            "filled": filledComponent,
            "tonal": tonalComponent,
            "outlined": outlinedComponent,
            "elevated": elevatedComponent
        };
        // the name of the icon is part of a group and cannot be an initial property
        const initial = {};
        for (const name in properties) {
            if (name !== "iconName")
                initial[name] = properties[name];
        }
        const button = createTemporaryObject(components[kind], stage, initial);
        verify(button, kind);
        if (properties.iconName !== undefined)
            button.icon.name = properties.iconName;
        return button;
    }

    function withOpacity(color: color, opacity: real): color {
        return Qt.rgba(color.r, color.g, color.b, opacity);
    }

    // Whether two colors are the same to the 8 bits per channel a Text keeps of its color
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
    function measures(button: T.Button, label: Text, icon: Icon): var {
        const container = button.background as ButtonContainer;
        const b = testCase.box(button, container);
        return {
            "width": button.width,
            "height": button.height,
            "container": [b.x, b.y, b.width, b.height],
            "paddings": [button.leftPadding, button.rightPadding, button.topPadding, button.bottomPadding],
            "label": [testCase.box(button, label).x, testCase.box(button, label).y, label.width, label.height, label.font.pixelSize, label.font.weight],
            "labelColor": "" + label.color,
            "icon": icon !== null ? [testCase.box(button, icon).x, testCase.box(button, icon).y, icon.size] : [],
            "fill": "" + container.color,
            "outline": "" + testCase.outlineShown(container),
            "outlineWidth": container.outline !== null ? container.outline.strokeWidth : 0,
            "overlay": "" + container.overlayColor,
            "radius": container.radius,
            "elevation": container.elevation
        };
    }

    function test_enumerators() {
        // ButtonSizeVariant (button_style.dart:39-54)
        compare(ButtonSizeVariant.XSmall, 0);
        compare(ButtonSizeVariant.Small, 1);
        compare(ButtonSizeVariant.Medium, 2);
        compare(ButtonSizeVariant.Large, 3);
        compare(ButtonSizeVariant.XLarge, 4);
        // ButtonShapeVariant (button_style.dart:69-81)
        compare(ButtonShapeVariant.Round, 0);
        compare(ButtonShapeVariant.Square, 1);
    }

    // sizeVariant and shapeVariant of the defaults (T 29, 32, F 31, 34, O 31, 34)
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
        compare(button.shapeVariant, ButtonShapeVariant.Round);
    }

    function sizeRows(): list<var> {
        const rows = [];
        for (const kind of testCase.kinds) {
            for (let size = 0; size < 5; ++size) {
                for (const square of [false, true]) {
                    for (const icon of [false, true]) {
                        // the icon with one shape is enough
                        if (icon && square)
                            continue;
                        rows.push({
                            "tag": kind + ", " + testCase.sizeNames[size] + (square ? ", square" : ", round") + (icon ? ", icon" : ""),
                            "kind": kind,
                            "size": size,
                            "square": square,
                            "icon": icon
                        });
                    }
                }
            }
        }
        return rows;
    }

    function test_sizes_data(): list<var> {
        return sizeRows();
    }

    // On a desktop platform, whose theme has the compact density and does not pad tap targets:
    // the Expressive defaults have the standard density and the padded tap target themselves
    // (T 221, 224, F 328, 331, O 374, 377)
    function test_sizes(data) {
        const stage = createStage(Theme.MacOS, false, true);
        compare(stage.Theme.tapTargetSize, Theme.ShrinkWrap);
        verify(stage.Theme.visualDensity.baseSizeAdjustment.y < 0);
        const properties = {
            "sizeVariant": testCase.sizes[data.size],
            "shapeVariant": data.square ? ButtonShapeVariant.Square : ButtonShapeVariant.Round
        };
        if (data.icon)
            properties.iconName = "add";
        const button = createButton(data.kind, stage, properties);
        const container = button.background as ButtonContainer;
        const label = button.labelItem as Text;
        const size = data.size;
        const padding = testCase.paddings[size];
        const minimumHeight = testCase.minimumHeights[size];

        // the text style
        compare(label.font.pixelSize, testCase.fontSizes[size]);
        compare(label.font.weight, testCase.fontWeights[size]);
        compare(label.height, testCase.lineHeights[size]);
        compare(label.lineHeight, testCase.lineHeights[size]);

        // the paddings: the same at both sides, with and without an icon, none above and below
        compare(button.leftPadding, padding);
        compare(button.rightPadding, padding);
        compare(button.topPadding, 0);
        compare(button.bottomPadding, 0);

        // the container: at least 64 wide and the minimum height, around the content
        const contentWidth = label.width + (data.icon ? testCase.iconSizes[size] + testCase.gaps[size] : 0);
        const containerWidth = Math.max(64, contentWidth + 2 * padding);
        const b = box(button, container);
        fuzzyCompare(b.width, containerWidth, 0.001);
        compare(b.height, minimumHeight);
        // the tap target: 48 at least, the container in its middle
        compare(button.height, Math.max(48, minimumHeight));
        fuzzyCompare(button.width, Math.max(48, containerWidth), 0.001);
        compare(b.y, (button.height - minimumHeight) / 2);
        compare(button.topInset, b.y);
        compare(button.bottomInset, b.y);
        compare(button.leftInset, 0);

        // the content in the middle
        const line = box(button, label);
        fuzzyCompare(line.y + line.height / 2, button.height / 2, 0.001);
        if (data.icon) {
            const icon = button.iconItem as Icon;
            verify(icon);
            compare(icon.size, testCase.iconSizes[size]);
            compare(icon.width, testCase.iconSizes[size]);
            const square = box(button, icon);
            fuzzyCompare(square.x, (button.width - contentWidth) / 2, 0.001);
            fuzzyCompare(line.x - square.x - square.width, testCase.gaps[size], 0.001);
            fuzzyCompare(square.y + square.height / 2, button.height / 2, 0.001);
        } else {
            compare(button.iconItem, null);
            fuzzyCompare(line.x + line.width / 2, button.width / 2, 0.001);
        }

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
                for (const icon of [false, true]) {
                    rows.push({
                        "tag": kind + ", " + testCase.sizeNames[size] + (icon ? ", icon" : ""),
                        "kind": kind,
                        "size": size,
                        "icon": icon
                    });
                }
            }
        }
        return rows;
    }

    // The measures of the reference, the same for the four buttons:
    // tools/golden/reference/<component>/expressive_sizes.enabled.<platform>.light.json and
    // expressive_icon.enabled.ios.light.json, written here relative to the tap target and
    // the container. The pictures and the parts of expressive_sizes are the same on ios
    // and macos.
    function test_referenceMeasures(data) {
        // container width and height, tap target height, the label's x in the container,
        // its width and height and its baseline below its top; with an icon also the
        // icon's x in the container
        const expected = [[64, 32, 48, 14.691, 34.618, 20, 14.795], [66.618, 40, 48, 16, 34.618, 20, 14.795], [87.742, 56, 56, 24, 39.742, 24, 17.469], [153.973, 96, 96, 48, 57.973, 32, 24.163], [205.297, 136, 136, 64, 77.297, 40, 30.938]][data.size];
        const withIcon = [[82.618, 36, 12], [94.618, 44, 16], [119.742, 56, 24], [197.973, 92, 48], [261.297, 120, 64]][data.size];
        for (const platform of [Theme.IOS, Theme.MacOS]) {
            const stage = createStage(platform, false, true);
            const properties = {
                "sizeVariant": testCase.sizes[data.size]
            };
            if (data.icon)
                properties.iconName = "add";
            const button = createButton(data.kind, stage, properties);
            const container = button.background as ButtonContainer;
            const label = button.labelItem as Text;
            // what QFont makes of the letter spacing leaves a line a little below the
            // reference's width, the more the larger the letters
            const tolerance = 0.1 * testCase.fontSizes[data.size] / 14;
            fuzzyCompare(container.width, data.icon ? withIcon[0] : expected[0], tolerance, "container width");
            compare(container.height, expected[1]);
            fuzzyCompare(button.width, Math.max(48, data.icon ? withIcon[0] : expected[0]), tolerance, "tap target width");
            compare(button.height, expected[2]);
            compare(container.y, (expected[2] - expected[1]) / 2);
            const line = label.mapToItem(container, Qt.rect(0, 0, label.width, label.height));
            fuzzyCompare(line.x, data.icon ? withIcon[1] : expected[3], tolerance, "label x");
            compare(line.y, (expected[1] - expected[5]) / 2);
            fuzzyCompare(line.width, expected[4], tolerance, "label width");
            compare(line.height, expected[5]);
            fuzzyCompare(label.baselineOffset, expected[6], 0.25 * testCase.fontSizes[data.size] / 14, "baseline");
            if (data.icon) {
                const icon = button.iconItem as Icon;
                const square = icon.mapToItem(container, Qt.rect(0, 0, icon.width, icon.height));
                fuzzyCompare(square.x, withIcon[2], tolerance, "icon x");
                compare(square.y, (expected[1] - testCase.iconSizes[data.size]) / 2);
                compare(square.width, testCase.iconSizes[data.size]);
            }
            button.destroy();
        }
    }

    function selectedRows(): list<var> {
        const rows = [];
        for (const kind of ["filled", "tonal", "outlined", "elevated"]) {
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

    function test_selectedShape_data(): list<var> {
        return selectedRows();
    }

    // The shape of the selected toggle button is the other variant's shape at rest
    // (F 268-295, O 314-341); the pressed shape comes first (F 249, O 295); a toggle button
    // that is not selected has the shape of a plain one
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

        mousePress(button);
        compare(container.shape, testCase.pressedRadii[size]);
        mouseRelease(button);
        // the release was a tap, which the template makes a toggle of
        compare(button.checked, false);
        compare(container.shape, rest);
        tryCompare(container, "radius", rest);

        // checked without checkable is no selection (isSelected is null)
        button.checkable = false;
        button.checked = true;
        compare(container.shape, rest);
    }

    function test_textButtonHasNoToggle() {
        const stage = createStage(Theme.IOS, false, true);
        const scheme = stage.Theme.colorScheme;
        const button = createButton("text", stage, {
            "checkable": true,
            "checked": true
        }) as TextButton;
        const container = button.background as ButtonContainer;
        // the source's TextButton has no isSelected (text_button.dart:105-124), and its
        // defaults no toggle (T 10-14)
        compare(container.shape, Shapes.full);
        compare((button.labelItem as Text).color, scheme.primary);
        compare(container.color, Qt.rgba(0, 0, 0, 0));
    }

    function colorRows(): list<var> {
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

    function test_colors_data(): list<var> {
        return colorRows();
    }

    // backgroundColor, foregroundColor, iconColor, overlayColor, elevation, side of the five
    // files, for the plain button, the toggle button and the selected one, enabled and
    // disabled
    function test_colors(data) {
        const stage = createStage(Theme.MacOS, data.dark, true);
        const scheme = stage.Theme.colorScheme;
        const transparent = Qt.rgba(0, 0, 0, 0);
        const faint = withOpacity(scheme.onSurface, 0.1);
        // [plain, toggle not selected, toggle selected], each foreground, background,
        // disabled background, outline
        const expected = {
            // T 54-78: the disabled button has a fill
            "text": [[scheme.primary, transparent, faint, transparent]],
            // F 56-110
            "filled": [[scheme.onPrimary, scheme.primary, faint, transparent], [scheme.onSurfaceVariant, scheme.surfaceContainer, faint, transparent], [scheme.onPrimary, scheme.primary, faint, transparent]],
            // FT 56-110
            "tonal": [[scheme.onSecondaryContainer, scheme.secondaryContainer, faint, transparent], [scheme.onSecondaryContainer, scheme.secondaryContainer, faint, transparent], [scheme.onSecondary, scheme.secondary, faint, transparent]],
            // O 56-113, 199-239: the outline is outlineVariant in every state but selected,
            // which has none and a fill, also while disabled
            "outlined": [[scheme.onSurfaceVariant, transparent, transparent, scheme.outlineVariant], [scheme.onSurfaceVariant, transparent, transparent, scheme.outlineVariant], [scheme.onInverseSurface, scheme.inverseSurface, faint, transparent]],
            // E 56-110
            "elevated": [[scheme.primary, scheme.surfaceContainerLow, faint, transparent], [scheme.primary, scheme.surfaceContainerLow, faint, transparent], [scheme.onPrimary, scheme.primary, faint, transparent]]
        }[data.kind];
        const states = ["plain", "toggle", "selected"];
        for (let state = 0; state < expected.length; ++state) {
            const what = states[state];
            const properties = {
                "iconName": "add"
            };
            if (state > 0) {
                properties.checkable = true;
                properties.checked = state === 2;
            }
            const button = createButton(data.kind, stage, properties);
            const container = button.background as ButtonContainer;
            const label = button.labelItem as Text;
            const icon = button.iconItem as Icon;
            const row = expected[state];

            compare(label.color, row[0], what + " label");
            compare(icon.color, row[0], what + " icon");
            compare(container.color, row[1], what + " fill");
            compare(outlineShown(container), row[3], what + " outline");
            // the overlay: the foreground color at 0.1 pressed, 0.08 hovered, 0.1 focused
            // (T 81-93, F 113-149, O 116-152)
            compare(container.overlayColor, row[0], what + " overlay");
            compare(container.pressedOverlayColor, row[0]);
            compare(container.pressedOpacity, 0.1);
            compare(container.hoverOpacity, 0.08);
            compare(container.focusOpacity, 0.1);
            // elevation: none in any state (T 103-115, F 159-171, O 162-174), 1 of the
            // elevated button (E 159-171)
            const elevation = data.kind === "elevated" ? 1 : 0;
            compare(container.elevation, elevation);

            // hovered and focused: the same colors, and no other elevation, which the filled
            // and the elevated button of Material 3 have under a mouse
            mouseMove(button, button.width / 2, button.height / 2);
            tryCompare(container, "hovered", true);
            compare(container.elevation, elevation);
            compare(container.shadow !== null, elevation > 0);
            compare(label.color, row[0]);
            compare(outlineShown(container), row[3]);
            button.forceActiveFocus(Qt.TabFocusReason);
            verify(button.visualFocus);
            compare(label.color, row[0]);
            compare(outlineShown(container), row[3], what + " focused outline");
            compare(container.color, row[1]);
            mouseMove(stage, 590, 390);

            button.enabled = false;
            // onSurface at 0.38 in all (T 66, F 74, O 77)
            tryColor(() => label.color, withOpacity(scheme.onSurface, 0.38), what + " disabled label");
            tryColor(() => icon.color, withOpacity(scheme.onSurface, 0.38), what + " disabled icon");
            // the elevated button has it once its shadow is gone (tst_buttons.qml)
            if (data.kind === "elevated")
                tryCompare(container, "color", row[2]);
            compare(container.color, row[2], what + " disabled fill");
            // the outline of a disabled button is the enabled one's (O 212-214, 226-228)
            tryColor(() => outlineShown(container), row[3], what + " disabled outline");
            compare(container.elevation, 0);
            button.destroy();
        }
    }

    // A click selects a checkable button and tells so, as with every checkable button of Qt
    function test_toggle_data(): list<var> {
        return [
            {
                "tag": "filled",
                "kind": "filled"
            },
            {
                "tag": "tonal",
                "kind": "tonal"
            },
            {
                "tag": "outlined",
                "kind": "outlined"
            },
            {
                "tag": "elevated",
                "kind": "elevated"
            }
        ];
    }

    function test_toggle(data) {
        const stage = createStage(Theme.IOS, false, true);
        const scheme = stage.Theme.colorScheme;
        const button = createButton(data.kind, stage, {});
        const container = button.background as ButtonContainer;
        toggles.target = button;
        toggles.clear();
        compare(button.checkable, false);
        mouseClick(button);
        compare(button.checked, false);
        compare(toggles.count, 0);

        button.checkable = true;
        const unselected = "" + container.color;
        mouseClick(button);
        compare(button.checked, true);
        compare(toggles.count, 1);
        compare(container.shape, 12);
        compare(container.color, data.kind === "filled" || data.kind === "elevated" ? scheme.primary : data.kind === "tonal" ? scheme.secondary : scheme.inverseSurface);
        mouseClick(button);
        compare(button.checked, false);
        compare(toggles.count, 2);
        compare(container.shape, Shapes.full);
        compare("" + container.color, unselected);
        toggles.target = null;
    }

    // An app's colors hold in every state, as with Theme.Material3: styleFrom
    // (filled_button.dart:290-338, text_button.dart:220-274, outlined_button.dart:212-262)
    function test_overrides() {
        const stage = createStage(Theme.IOS, false, true);
        const filled = createButton("filled", stage, {
            "foregroundColor": "#102030",
            "backgroundColor": "#a0b0c0",
            "checkable": true,
            "checked": true
        }) as FilledButton;
        compare((filled.labelItem as Text).color, Qt.color("#102030"));
        compare((filled.background as ButtonContainer).color, Qt.color("#a0b0c0"));
        compare((filled.background as ButtonContainer).overlayColor, Qt.color("#102030"));

        // a background of the app's is the disabled text button's and outlined button's too
        // (text_button.dart:257, outlined_button.dart:249)
        const text = createButton("text", stage, {
            "backgroundColor": "#a0b0c0",
            "enabled": false
        }) as TextButton;
        compare((text.background as ButtonContainer).color, Qt.color("#a0b0c0"));
        const outlined = createButton("outlined", stage, {
            "backgroundColor": "#a0b0c0",
            "sideColor": "#405060",
            "enabled": false
        }) as OutlinedButton;
        compare((outlined.background as ButtonContainer).color, Qt.color("#a0b0c0"));
        compare(outlineShown(outlined.background as ButtonContainer), Qt.color("#405060"));

        // the paddings of the app
        const padded = createButton("filled", stage, {
            "leftPadding": 3,
            "rightPadding": 5,
            "topPadding": 30,
            "bottomPadding": 30
        }) as FilledButton;
        compare(padded.leftPadding, 3);
        compare(padded.background.height, 80);
        fuzzyCompare(padded.background.width, Math.max(64, padded.labelItem.width + 8), 0.001);
    }

    function test_textScale_data(): list<var> {
        const rows = [];
        for (const kind of testCase.kinds) {
            for (const scale of [1.3, 2, 3]) {
                rows.push({
                    "tag": kind + ", " + scale,
                    "kind": kind,
                    "scale": scale
                });
            }
        }
        return rows;
    }

    // The paddings and the gap are the same at every text scale (filled_button.dart:563-564,
    // 654-661, text_button.dart:500-501, 592-595, outlined_button.dart:476-477, 565-570),
    // where Material 3 scales both; the icon keeps its size, the label grows
    function test_textScale(data) {
        const stage = createStage(Theme.IOS, false, true);
        const plain = createButton(data.kind, stage, {
            "iconName": "add"
        });
        const plainLabel = plain.labelItem as Text;
        stage.Theme.textScale = data.scale;
        const button = createButton(data.kind, stage, {
            "iconName": "add"
        });
        const label = button.labelItem as Text;
        const icon = button.iconItem as Icon;
        // a size of the text theme is in whole pixels (typography/textstyle.h)
        compare(label.font.pixelSize, Math.round(14 * data.scale));
        compare(button.leftPadding, 16);
        compare(button.rightPadding, 16);
        compare(button.topPadding, 0);
        compare(button.bottomPadding, 0);
        compare(icon.size, 20);
        fuzzyCompare(box(button, label).x - box(button, icon).x - 20, 8, 0.001);
        fuzzyCompare(button.background.width, 16 + 20 + 8 + label.width + 16, 0.001);
        // the container grows with the line once that is higher than 40
        compare(button.background.height, Math.max(40, label.height));
    }

    function themeRows(): list<var> {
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

    function test_densityAndTapTargetOfTheTheme_data(): list<var> {
        return themeRows();
    }

    // visualDensity and tapTargetSize are the defaults' own (T 221, 224), whatever the theme
    // has: a button is the same on every platform and under every density
    function test_densityAndTapTargetOfTheTheme(data) {
        const properties = {
            "sizeVariant": testCase.sizes[data.size],
            "iconName": "add"
        };
        const ios = createStage(Theme.IOS, false, true);
        const reference = measuresOf(createButton(data.kind, ios, properties));
        const mac = createStage(Theme.MacOS, false, true);
        compare(measuresOf(createButton(data.kind, mac, properties)), reference);
        const dense = createStage(Theme.IOS, false, true);
        dense.Theme.visualDensity = mac.Theme.visualDensity;
        dense.Theme.tapTargetSize = Theme.ShrinkWrap;
        compare(measuresOf(createButton(data.kind, dense, properties)), reference);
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

    // With Theme.Material3 the variants and the toggle have no effect: such a button measures
    // what a plain one measures, enabled, selected, disabled and at a text scale. The plain
    // one's own numbers against the reference: tst_buttons.qml.
    function test_materialThreeIsUnchanged(data) {
        const stage = createStage(data.platform, data.dark, false);
        compare(stage.Theme.styleVariant, Theme.Material3);
        const properties = {
            "sizeVariant": ButtonSizeVariant.XLarge,
            "shapeVariant": ButtonShapeVariant.Square,
            "checkable": true,
            "checked": true
        };
        for (const icon of [false, true]) {
            const plain = createButton(data.kind, stage, icon ? {
                "iconName": "add"
            } : {});
            const set = createButton(data.kind, stage, icon ? Object.assign({
                "iconName": "add"
            }, properties) : properties);
            const container = set.background as ButtonContainer;
            compare(measuresOf(set), measuresOf(plain));
            compare(container.shape, Shapes.full);
            compare(container.radius, Shapes.full);
            compare(container.outlineWidth, 1);
            set.checked = false;
            compare(measuresOf(set), measuresOf(plain));
            plain.enabled = false;
            set.enabled = false;
            tryCompare(set.labelItem, "color", (plain.labelItem as Text).color);
            tryVerify(() => testCase.sameMeasures(set, plain));
            compare(measuresOf(set), measuresOf(plain));
            plain.enabled = true;
            set.enabled = true;
            stage.Theme.textScale = 2;
            compare(measuresOf(set), measuresOf(plain));
            stage.Theme.textScale = 1;
            compare(container.shapeMotion, null);
            plain.destroy();
            set.destroy();
        }
        // the numbers of Material 3 (generated/filled_button_defaults_m3.g.dart:88-89, 94)
        const button = createButton(data.kind, stage, {
            "iconName": "add"
        });
        compare(button.background.height, data.platform === Theme.IOS ? 40 : 32);
        compare(button.height, data.platform === Theme.IOS ? 48 : 32);
        compare((button.iconItem as Icon).size, 18);
        compare((button.labelItem as Text).font.pixelSize, 14);
        if (data.kind === "filled")
            compare((button.background as ButtonContainer).color, stage.Theme.colorScheme.primary);
        if (data.kind === "outlined") {
            compare((button.labelItem as Text).color, stage.Theme.colorScheme.primary);
            compare(outlineShown(button.background as ButtonContainer), stage.Theme.colorScheme.outline);
        }
    }

    // The same of one of the buttons, whatever its type
    function measuresOf(button: var): var {
        return testCase.measures(button, button.labelItem, button.iconItem);
    }

    function sameMeasures(a: var, b: var): bool {
        return JSON.stringify(testCase.measuresOf(a)) === JSON.stringify(testCase.measuresOf(b));
    }

    // The level is the theme's and changes with it
    function test_themeChanges() {
        const stage = createStage(Theme.IOS, false, false);
        const button = createButton("filled", stage, {
            "sizeVariant": ButtonSizeVariant.Medium,
            "iconName": "add"
        }) as FilledButton;
        compare(button.background.height, 40);
        compare(button.leftPadding, 16);
        compare(button.rightPadding, 24);
        stage.Theme.styleVariant = Theme.Material3Expressive;
        compare(button.background.height, 56);
        compare(button.leftPadding, 24);
        compare(button.rightPadding, 24);
        compare((button.iconItem as Icon).size, 24);
        compare((button.labelItem as Text).font.pixelSize, 16);
        stage.Theme.styleVariant = Theme.Material3;
        compare(button.background.height, 40);
        compare((button.iconItem as Icon).size, 18);
        compare((button.labelItem as Text).font.pixelSize, 14);
    }

    // The buttons the source builds inside other components with the variant set to
    // material3 stay what they are under an Expressive theme: the segments of a
    // SegmentedButton (segmented_button.dart:716) and the buttons of the toolbars of a
    // selection (text_selection_toolbar_text_button.dart:172,
    // desktop_text_selection_toolbar_button.dart:69)
    function test_segmentsStayMaterialThree_data(): list<var> {
        return [
            {
                "tag": "ios",
                "platform": Theme.IOS
            },
            {
                "tag": "macos",
                "platform": Theme.MacOS
            }
        ];
    }

    function segmentMeasures(button: SegmentedButton): var {
        const values = [button.width, button.height];
        for (let i = 0; i < 3; ++i) {
            const segment = button.itemAt(i) as SegmentedButtonSegment;
            const container = segment.background as ButtonContainer;
            const label = segment.labelItem as Text;
            values.push(segment.width, segment.height, segment.leftPadding, segment.rightPadding, segment.topPadding, segment.bottomPadding, container.width, container.height, container.radius, container.topLeftRadius, container.shape, "" + container.color, label.font.pixelSize, label.font.weight, "" + label.color, segment.iconItem !== null ? (segment.iconItem as Icon).size : 0);
        }
        return values;
    }

    function test_segmentsStayMaterialThree(data) {
        const plainStage = createStage(data.platform, false, false);
        const stage = createStage(data.platform, false, true);
        const plain = createTemporaryObject(segmentsComponent, plainStage) as SegmentedButton;
        const button = createTemporaryObject(segmentsComponent, stage) as SegmentedButton;
        verify(plain);
        verify(button);
        compare(segmentMeasures(button), segmentMeasures(plain));
        compare(button.height, data.platform === Theme.IOS ? 48 : 32);
        // pressed: no other shape
        const segment = button.itemAt(0) as SegmentedButtonSegment;
        const container = segment.background as ButtonContainer;
        const radius = container.topLeftRadius;
        mousePress(segment);
        compare(container.topLeftRadius, radius);
        compare(container.shapeMotion, null);
        mouseRelease(segment);
    }

    function test_toolbarButtonsStayMaterialThree_data(): list<var> {
        return [
            {
                "tag": "toolbar of a finger",
                "desktop": false
            },
            {
                "tag": "menu of a pointer",
                "desktop": true
            }
        ];
    }

    function toolbarButtonMeasures(button: TextSelectionToolbarButton): var {
        const container = button.background as ButtonContainer;
        const label = button.labelItem as Text;
        return [button.width, button.height, button.leftPadding, button.rightPadding, button.topPadding, button.bottomPadding, container.width, container.height, container.radius, container.shape, "" + container.color, label.font.pixelSize, label.font.weight, "" + label.color];
    }

    function test_toolbarButtonsStayMaterialThree(data) {
        const plainStage = createStage(Theme.Android, false, false);
        const stage = createStage(Theme.Android, false, true);
        const plain = createTemporaryObject(toolbarButtonComponent, plainStage, {
            "desktop": data.desktop
        }) as TextSelectionToolbarButton;
        const button = createTemporaryObject(toolbarButtonComponent, stage, {
            "desktop": data.desktop
        }) as TextSelectionToolbarButton;
        verify(plain);
        verify(button);
        compare(toolbarButtonMeasures(button), toolbarButtonMeasures(plain));
        const container = button.background as ButtonContainer;
        const radius = container.radius;
        mousePress(button);
        compare(container.radius, radius);
        compare(container.shapeMotion, null);
        mouseRelease(button);
    }

    // The buttons that are TextButtons of the app's theme in the source follow it: the
    // buttons of a dialog's box, which an app declares or the box makes of its
    // standardButtons, are what the source's AlertDialog is given as actions
    // (dialog.dart:404)
    function test_dialogButtonsFollowTheTheme() {
        const stage = createStage(Theme.IOS, false, true);
        const dialogBox = createTemporaryObject(boxComponent, stage) as DialogButtonBox;
        verify(dialogBox);
        const button = dialogBox.itemAt(0) as TextButton;
        verify(button);
        compare(button.leftPadding, 16);
        compare(button.topPadding, 0);
        stage.Theme.styleVariant = Theme.Material3;
        compare(button.leftPadding, 12);
        compare(button.topPadding, 8);
    }

    // The action of a snack bar is a TextButton under the theme (snack_bar.dart:208-215), with
    // the paddings and the colors the snack bar gives it (snack_bar.dart:767-771): on a
    // desktop platform it is 40 high in a tap target of 48 where Material 3 has 32 in 32
    function test_snackBarActionFollowsTheTheme() {
        const stage = createStage(Theme.MacOS, false, true);
        const bar = createTemporaryObject(barComponent, stage) as SnackBar;
        verify(bar);
        bar.open();
        tryCompare(bar, "opened", true);
        const action = bar.actionItem.parent as TextButton;
        verify(action);
        const container = action.background as ButtonContainer;
        compare(container.height, 40);
        compare(action.height, 48);
        compare(action.topPadding, 0);
        compare((action.labelItem as Text).color, stage.Theme.colorScheme.inversePrimary);
        compare(container.shape, Shapes.full);
        stage.Theme.styleVariant = Theme.Material3;
        compare(container.height, 32);
        compare(action.height, 32);
        stage.Theme.styleVariant = Theme.Material3Expressive;
        compare(container.height, 40);
        mousePress(action);
        compare(container.shape, 8);
        mouseRelease(action);
        // the action is disabled once it was triggered, while the bar closes
        // (snack_bar.dart:213), and has no fill then either: the snack bar gives it a
        // transparent one for the disabled state too (snack_bar.dart:198-202, 211), where a
        // disabled TextButton of this level has a faint one of its own
        compare(action.enabled, false);
        compare(container.color, Qt.rgba(0, 0, 0, 0));
        tryCompare(bar, "visible", false);
        compare(container.color, Qt.rgba(0, 0, 0, 0));
    }

    function levelRows(): list<var> {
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
        return levelRows();
    }

    // A button with a background the app gives works without the style's container, pressed
    // and checkable too. That the style's is not made beside it:
    // tst_backgroundoftheapp.cpp.
    function test_backgroundOfTheApp(data) {
        const stage = createStage(Theme.IOS, false, data.expressive);
        const plain = createButton(data.kind, stage, {});
        compare(containersOf(plain), 1);
        const components = {
            "text": ownTextComponent,
            "filled": ownFilledComponent,
            "tonal": ownFilledComponent,
            "outlined": ownOutlinedComponent,
            "elevated": ownElevatedComponent
        };
        const button = createTemporaryObject(components[data.kind], stage) as T.Button;
        verify(button);
        compare(button.background.objectName, "own");
        compare(containersOf(button), 0);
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

    function inkLayer(container: ButtonContainer, index: int): StateLayer {
        return container.ink !== null ? container.ink.children[index] as StateLayer : null;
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
        compare(inkLayer(corners, 0).topRightRadius, Shapes.full);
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
    // is given one: the shape of the level it comes to is there at once, as everything else
    // of that level is, and the first press after that moves
    function test_parentedLater_data(): list<var> {
        return [
            {
                "tag": "square",
                "properties": {
                    "shapeVariant": ButtonShapeVariant.Square
                },
                "radius": 12
            },
            {
                "tag": "selected",
                "properties": {
                    "checkable": true,
                    "checked": true
                },
                "radius": 12
            },
            {
                "tag": "round",
                "properties": {},
                "radius": Shapes.full
            }
        ];
    }

    function test_parentedLater(data) {
        const stage = createStage(Theme.IOS, false, true);
        const button = filledComponent.createObject(null, data.properties) as FilledButton;
        verify(button);
        const container = button.background as ButtonContainer;
        compare(container.radius, Shapes.full);
        button.parent = stage;
        compare(container.height, 40);
        compare(container.shape, data.radius);
        compare(container.radius, data.radius);
        compare(container.shapeMotion, null);
        // the press moves, the first one too
        mousePress(button);
        compare(container.shape, 8);
        verify(container.shapeMotion);
        verify(container.radius > 8);
        tryCompare(container, "radius", 8);
        mouseRelease(button);
        button.destroy();
    }

    // A change of the level while the button is there is shown at once too, also by a
    // container whose shape has moved before; what follows moves again
    function test_levelChangesAtOnce() {
        const stage = createStage(Theme.IOS, false, true);
        const button = createButton("filled", stage, {
            "shapeVariant": ButtonShapeVariant.Square
        }) as FilledButton;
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
        return [
            {
                "tag": "filled",
                "kind": "filled"
            },
            {
                "tag": "outlined",
                "kind": "outlined"
            },
            {
                "tag": "elevated",
                "kind": "elevated"
            }
        ];
    }

    function test_rippleKeepsItsColor(data) {
        const stage = createStage(Theme.IOS, false, true);
        const scheme = stage.Theme.colorScheme;
        const selected = data.kind === "outlined" ? scheme.onInverseSurface : scheme.onPrimary;
        const unselected = data.kind === "elevated" ? scheme.primary : scheme.onSurfaceVariant;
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

    name: "LabelButtonsExpressive"
    when: windowShown
    width: 620
    height: 420

    FontLoader {
        source: Qt.resolvedUrl("../../../tools/golden/fonts/Roboto-Regular.ttf")
    }

    FontLoader {
        source: Qt.resolvedUrl("../../../tools/golden/fonts/Roboto-Medium.ttf")
    }

    SignalSpy {
        id: toggles

        signalName: "toggled"
    }

    Component {
        id: stageComponent

        Stage {}
    }

    Component {
        id: textComponent

        TextButton {
            text: "Label"
        }
    }

    Component {
        id: filledComponent

        FilledButton {
            text: "Label"
        }
    }

    Component {
        id: tonalComponent

        FilledButton {
            text: "Label"
            tonal: true
        }
    }

    Component {
        id: outlinedComponent

        OutlinedButton {
            text: "Label"
        }
    }

    Component {
        id: elevatedComponent

        ElevatedButton {
            text: "Label"
        }
    }

    Component {
        id: ownTextComponent

        TextButton {
            text: "Label"

            background: Rectangle {
                objectName: "own"
                color: "#a0b0c0"
            }
        }
    }

    Component {
        id: ownFilledComponent

        FilledButton {
            text: "Label"

            background: Rectangle {
                objectName: "own"
                color: "#a0b0c0"
            }
        }
    }

    Component {
        id: ownOutlinedComponent

        OutlinedButton {
            text: "Label"

            background: Rectangle {
                objectName: "own"
                color: "#a0b0c0"
            }
        }
    }

    Component {
        id: ownElevatedComponent

        ElevatedButton {
            text: "Label"

            background: Rectangle {
                objectName: "own"
                color: "#a0b0c0"
            }
        }
    }

    Component {
        id: segmentsComponent

        SegmentedButton {
            selected: [1]

            ButtonSegment {
                label: "Day"
                iconName: "today"
            }

            ButtonSegment {
                label: "Week"
            }

            ButtonSegment {
                label: "Month"
            }
        }
    }

    Component {
        id: toolbarButtonComponent

        TextSelectionToolbarButton {
            text: "Copy"
        }
    }

    Component {
        id: barComponent

        SnackBar {
            content: "Supporting text"
            actionLabel: "Undo"
        }
    }

    Component {
        id: boxComponent

        DialogButtonBox {
            standardButtons: DialogButtonBox.Ok | DialogButtonBox.Cancel
        }
    }
}
