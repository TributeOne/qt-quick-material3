// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T
import QtTest
import Material3

// SplitButton at rest: the sizes, the paddings, the corners and the colors of its two buttons
// in every size, variant and state, against the numbers of the origin (compose material3:
// SplitButton.kt, tokens/SplitButtonXSmallTokens.kt to tokens/SplitButtonXLargeTokens.kt,
// Button.kt). What moves is in tst_splitbuttonspring.cpp.
TestCase {
    id: testCase

    readonly property list<var> sizes: [
        {
            name: "xsmall",
            size: ButtonSizeVariant.XSmall,
            height: 32,
            leadingStart: 12,
            leadingEnd: 10,
            trailing: 13,
            icon: 20,
            trailingIcon: 22,
            gap: 4,
            inner: 4,
            pressed: 8,
            textStyle: "labelLarge"
        },
        {
            name: "small",
            size: ButtonSizeVariant.Small,
            height: 40,
            leadingStart: 16,
            leadingEnd: 12,
            trailing: 13,
            icon: 20,
            trailingIcon: 22,
            gap: 8,
            inner: 4,
            pressed: 12,
            textStyle: "labelLarge"
        },
        {
            name: "medium",
            size: ButtonSizeVariant.Medium,
            height: 56,
            leadingStart: 24,
            leadingEnd: 24,
            trailing: 15,
            icon: 24,
            trailingIcon: 26,
            gap: 8,
            inner: 4,
            pressed: 12,
            textStyle: "titleMedium"
        },
        {
            name: "large",
            size: ButtonSizeVariant.Large,
            height: 96,
            leadingStart: 48,
            leadingEnd: 48,
            trailing: 29,
            icon: 32,
            trailingIcon: 38,
            gap: 12,
            inner: 8,
            pressed: 20,
            textStyle: "headlineSmall"
        },
        {
            name: "xlarge",
            size: ButtonSizeVariant.XLarge,
            height: 136,
            leadingStart: 64,
            leadingEnd: 64,
            trailing: 43,
            icon: 40,
            trailingIcon: 50,
            gap: 16,
            inner: 12,
            pressed: 20,
            textStyle: "headlineLarge"
        }
    ]

    function create(properties: var): SplitButton {
        const item = createTemporaryObject(component, testCase, properties ?? {}) as SplitButton;
        verify(item);
        return item;
    }

    function radii(container: Rectangle): list<real> {
        return [container.topLeftRadius, container.topRightRadius, container.bottomRightRadius, container.bottomLeftRadius];
    }

    function alpha(color: color, a: real): color {
        return Qt.rgba(color.r, color.g, color.b, a);
    }

    // Compared as written in eight bits a channel: a color that came by a fade need not be
    // the same in the sixteen bits Qt keeps
    function contentIs(button: SplitButton, content: color): bool {
        const wanted = "" + content;
        return "" + (button.labelItem as Text).color === wanted && "" + (button.leadingIconItem as Icon).color === wanted && "" + (button.trailingIconItem as Icon).color === wanted;
    }

    function test_defaults() {
        const button = create();
        compare(button.variant, SplitButton.Filled);
        compare(button.sizeVariant, ButtonSizeVariant.Small);
        // SplitButtonDefaults.Spacing (SplitButton.kt:212; tokens/SplitButtonSmallTokens.kt)
        compare(button.spacing, 2);
        compare(button.checkable, false);
        compare(button.checked, false);
        verify(button.leadingItem);
        verify(button.trailingItem);
    }

    function test_size_data(): list<var> {
        const rows = [];
        for (const size of testCase.sizes) {
            for (const mirrored of [false, true])
                rows.push(Object.assign({
                    tag: size.name + (mirrored ? ", mirrored" : ""),
                    mirrored: mirrored
                }, size));
        }
        return rows;
    }

    // leadingButtonContentPaddingFor, trailingButtonContentPaddingFor, the icon sizes, the
    // heights and the shapes of a size (SplitButton.kt:294-415, 509-650; Button.kt:1601-1650)
    function test_size(data: var) {
        const button = create({
            sizeVariant: data.size,
            iconName: "edit"
        });
        button.LayoutMirroring.enabled = data.mirrored;
        const leading = button.leadingItem as T.Button;
        const trailing = button.trailingItem as T.Button;
        const leadingContainer = leading.background as Rectangle;
        const trailingContainer = trailing.background as Rectangle;
        // both are as high as the size says, and the containers fill the buttons
        compare(leading.height, data.height);
        compare(trailing.height, data.height);
        compare(leadingContainer.height, data.height);
        compare(leadingContainer.width, leading.width);
        compare(trailingContainer.width, trailing.width);
        // the whole is at least 48 high, with the buttons in its middle (SplitButton.kt:145,
        // 190-197)
        compare(button.implicitHeight, Math.max(48, data.height));
        compare(leading.y, (button.height - data.height) / 2);
        compare(trailing.y, (button.height - data.height) / 2);
        // the leading button: its paddings, its icon, the gap and its label
        const start = data.mirrored ? leading.rightPadding : leading.leftPadding;
        const end = data.mirrored ? leading.leftPadding : leading.rightPadding;
        compare(start, data.leadingStart);
        compare(end, data.leadingEnd);
        compare(leading.topPadding, 0);
        compare(leading.bottomPadding, 0);
        const icon = button.leadingIconItem;
        const label = button.labelItem as Text;
        compare(icon.width, data.icon);
        compare(icon.height, data.icon);
        compare(label.font.pixelSize, button.Theme.textTheme[data.textStyle].font.pixelSize);
        compare(label.font.weight, button.Theme.textTheme[data.textStyle].font.weight);
        fuzzyCompare(leading.width, data.leadingStart + data.icon + data.gap + label.width + data.leadingEnd, 0.01);
        // the trailing button: its paddings and its icon, at least 48 wide
        // (SplitButton.kt:397, 418)
        compare(trailing.leftPadding, data.trailing);
        compare(trailing.rightPadding, data.trailing);
        compare(button.trailingIconItem.width, data.trailingIcon);
        compare(trailing.width, Math.max(48, 2 * data.trailing + data.trailingIcon));
        // side by side, 2 apart, the leading one at the start
        const first = data.mirrored ? trailing : leading;
        const second = data.mirrored ? leading : trailing;
        compare(first.x, 0);
        compare(second.x, first.width + 2);
        compare(button.implicitWidth, leading.width + 2 + trailing.width);
        // the shapes: full outer corners, the inner ones by the size
        const full = data.height / 2;
        const leadingShape = [full, data.inner, data.inner, full];
        const trailingShape = [data.inner, full, full, data.inner];
        compare(radii(leadingContainer), data.mirrored ? trailingShape : leadingShape);
        compare(radii(trailingContainer), data.mirrored ? leadingShape : trailingShape);
    }

    function test_shapeOfState_data(): list<var> {
        const rows = [];
        for (const size of testCase.sizes) {
            const full = size.height / 2;
            rows.push({
                tag: size.name + ", leading pressed",
                size: size.size,
                press: "leading",
                leading: [full, size.pressed, size.pressed, full],
                trailing: [size.inner, full, full, size.inner]
            });
            rows.push({
                tag: size.name + ", trailing pressed",
                size: size.size,
                press: "trailing",
                leading: [full, size.inner, size.inner, full],
                trailing: [size.pressed, full, full, size.pressed]
            });
            rows.push({
                tag: size.name + ", trailing checked",
                size: size.size,
                checked: true,
                leading: [full, size.inner, size.inner, full],
                // TrailingCheckedShape, a circle (SplitButton.kt:427)
                trailing: [full, full, full, full]
            });
            rows.push({
                tag: size.name + ", trailing checked and pressed",
                size: size.size,
                checked: true,
                press: "trailing",
                // pressed before checked (SplitButton.kt:1323-1328)
                leading: [full, size.inner, size.inner, full],
                trailing: [size.pressed, full, full, size.pressed]
            });
        }
        return rows;
    }

    // leadingButtonShapesFor and trailingButtonShapesFor (SplitButton.kt:455-463, 494-502,
    // 509-584), at the end of the way
    function test_shapeOfState(data: var) {
        const button = create({
            sizeVariant: data.size,
            checkable: true,
            checked: data.checked === true
        });
        const leading = button.leadingItem as T.Button;
        const trailing = button.trailingItem as T.Button;
        if (data.press === "leading")
            leading.down = true;
        if (data.press === "trailing")
            trailing.down = true;
        tryVerify(() => !button.moving, 3000);
        compare(radii(leading.background as Rectangle), data.leading);
        compare(radii(trailing.background as Rectangle), data.trailing);
        leading.down = undefined;
        trailing.down = undefined;
    }

    function test_colors_data(): list<var> {
        const rows = [];
        for (const dark of [false, true]) {
            for (const enabled of [true, false]) {
                const tail = (dark ? ", dark" : ", light") + (enabled ? "" : ", disabled");
                rows.push({
                    tag: "filled" + tail,
                    variant: SplitButton.Filled,
                    dark: dark,
                    enabled: enabled,
                    // ButtonDefaults.buttonColors (Button.kt:1222-1233)
                    container: enabled ? "primary" : "onSurface",
                    containerAlpha: enabled ? 1 : 0.1,
                    content: enabled ? "onPrimary" : "onSurfaceVariant",
                    outline: "",
                    elevation: 0
                });
                rows.push({
                    tag: "tonal" + tail,
                    variant: SplitButton.Tonal,
                    dark: dark,
                    enabled: enabled,
                    // filledTonalButtonColors (Button.kt:1317-1328)
                    container: enabled ? "secondaryContainer" : "onSurface",
                    containerAlpha: enabled ? 1 : 0.12,
                    content: enabled ? "onSecondaryContainer" : "onSurface",
                    outline: "",
                    elevation: 0
                });
                rows.push({
                    tag: "elevated" + tail,
                    variant: SplitButton.Elevated,
                    dark: dark,
                    enabled: enabled,
                    // elevatedButtonColors (Button.kt:1269-1280) and elevatedButtonElevation
                    // (Button.kt:1462-1467)
                    container: enabled ? "surfaceContainerLow" : "onSurface",
                    containerAlpha: enabled ? 1 : 0.1,
                    content: enabled ? "primary" : "onSurfaceVariant",
                    outline: "",
                    elevation: enabled ? 1 : 0
                });
                rows.push({
                    tag: "outlined" + tail,
                    variant: SplitButton.Outlined,
                    dark: dark,
                    enabled: enabled,
                    // outlinedButtonColors (Button.kt:1364-1373) and outlinedButtonBorder
                    // (Button.kt:1528-1539)
                    container: "",
                    containerAlpha: 0,
                    content: "onSurfaceVariant",
                    outline: "outlineVariant",
                    outlineAlpha: enabled ? 1 : 0.1,
                    elevation: 0
                });
            }
        }
        return rows;
    }

    function test_colors(data: var) {
        const button = create({
            variant: data.variant,
            enabled: data.enabled,
            iconName: "edit"
        });
        button.Theme.brightness = data.dark ? Theme.Dark : Theme.Light;
        const scheme = button.Theme.colorScheme;
        const content = alpha(scheme[data.content], data.enabled ? 1 : 0.38);
        for (const part of [button.leadingItem, button.trailingItem]) {
            const container = (part as T.Button).background as ButtonContainer;
            if (data.container === "")
                compare(container.color.a, 0);
            else
                verify(Qt.colorEqual(container.color, alpha(scheme[data.container], data.containerAlpha)), data.tag + " " + container.color);
            if (data.outline === "") {
                compare(container.outlineColor.a, 0);
            } else {
                verify(Qt.colorEqual(container.outlineColor, alpha(scheme[data.outline], data.outlineAlpha)));
                // ButtonSmallTokens.OutlinedOutlineWidth (Button.kt:1530)
                compare(container.outlineWidth, 1);
            }
            compare(container.elevation, data.elevation);
        }
        // the content takes the color of another state over 200 ms (buttons/ButtonContent.qml)
        tryVerify(() => testCase.contentIs(button, content));
    }

    // The shadow under a mouse: level 1 of a filled and a tonal button, level 2 of an
    // elevated one (Button.kt:1435-1440, 1462-1467, 1492-1497; tokens/ElevationTokens.kt)
    function test_elevationUnderAMouse_data(): list<var> {
        return [
            {
                tag: "filled",
                variant: SplitButton.Filled,
                rest: 0,
                hovered: 1
            },
            {
                tag: "tonal",
                variant: SplitButton.Tonal,
                rest: 0,
                hovered: 1
            },
            {
                tag: "elevated",
                variant: SplitButton.Elevated,
                rest: 1,
                hovered: 3
            },
            {
                tag: "outlined",
                variant: SplitButton.Outlined,
                rest: 0,
                hovered: 0
            }
        ];
    }

    function test_elevationUnderAMouse(data: var) {
        const button = create({
            variant: data.variant
        });
        const leading = button.leadingItem as T.Button;
        const container = leading.background as ButtonContainer;
        compare(container.elevation, data.rest);
        mouseMove(leading, leading.width / 2, leading.height / 2);
        tryCompare(container, "elevation", data.hovered);
        // pressed it is that of rest (the pressed elevations of the tokens)
        mousePress(leading);
        compare(container.elevation, data.rest);
        mouseRelease(leading);
        mouseMove(testCase, 390, 290);
        tryCompare(container, "elevation", data.rest);
    }

    // The last of hover, focus and press decides (Button.kt:1709-1746): a button that got the
    // focus under a mouse has the elevation of the focus, one that a mouse came over after it
    // got the focus that of the hover
    function test_elevationOfTheLastInteraction() {
        const button = create({
            variant: SplitButton.Elevated
        });
        const leading = button.leadingItem as T.Button;
        const container = leading.background as ButtonContainer;
        compare(container.elevation, 1);
        mouseMove(leading, leading.width / 2, leading.height / 2);
        tryCompare(container, "elevation", 3);
        leading.forceActiveFocus(Qt.TabFocusReason);
        verify(leading.visualFocus);
        compare(container.elevation, 1);
        mouseMove(testCase, 390, 290);
        tryVerify(() => !testCase.hoveredIs(container, true));
        compare(container.elevation, 1);
        mouseMove(leading, leading.width / 2, leading.height / 2);
        tryCompare(container, "elevation", 3);
        // pressed, then let go: the hover is the last one again
        mousePress(leading);
        compare(container.elevation, 1);
        mouseRelease(leading);
        compare(container.elevation, 3);
        mouseMove(testCase, 390, 290);
        tryCompare(container, "elevation", 1);
    }

    function hoveredIs(container: ButtonContainer, hovered: bool): bool {
        return container.hovered === hovered;
    }

    // The checked trailing button has a layer of its content color at 0.1 over it
    // (SplitButton.kt:421, 902-911)
    function test_checkedLayer() {
        const button = create({
            checkable: true
        });
        const trailing = button.trailingItem as T.Button;
        compare(button.checkedLayerItem, null);
        button.checked = true;
        const layer = button.checkedLayerItem as Rectangle;
        verify(layer);
        verify(layer.visible);
        verify(Qt.colorEqual(layer.color, alpha(button.Theme.colorScheme.onPrimary, 0.1)));
        compare(layer.width, trailing.width);
        compare(layer.height, trailing.height);
        button.checked = false;
        verify(!layer.visible);
    }

    // The icon of the trailing button is moved towards its sharper corners by 0.11 of the
    // difference of the corners of its two sides, no further than its padding
    // (HorizontalCenterOptically.kt:62, 93; internal/AnimatedShape.kt:140-151)
    function test_opticalCenter_data(): list<var> {
        return [
            {
                tag: "at rest",
                offset: 0.11 * (4 - 20)
            },
            {
                tag: "checked",
                checked: true,
                offset: 0
            },
            {
                tag: "mirrored",
                mirrored: true,
                offset: -0.11 * (4 - 20)
            }
        ];
    }

    function test_opticalCenter(data: var) {
        const button = create({
            checkable: true,
            checked: data.checked === true
        });
        button.LayoutMirroring.enabled = data.mirrored === true;
        const trailing = button.trailingItem as T.Button;
        const icon = button.trailingIconItem;
        const x = icon.mapToItem(trailing, 0, 0).x;
        // an item's transform counts in single precision
        fuzzyCompare(x, (trailing.width - icon.width) / 2 + data.offset, 1e-5);
        // the label of the leading button is not moved
        const leading = button.leadingItem as T.Button;
        const label = button.labelItem;
        const labelX = label.mapToItem(leading, 0, 0).x;
        fuzzyCompare(labelX, data.mirrored ? 12 : 16, 0.01);
    }

    function test_clicks() {
        const button = create({
            checkable: true
        });
        const clicked = spy.createObject(button, {
            target: button,
            signalName: "clicked"
        }) as SignalSpy;
        const trailingClicked = spy.createObject(button, {
            target: button,
            signalName: "trailingClicked"
        }) as SignalSpy;
        mouseClick(button.leadingItem);
        compare(clicked.count, 1);
        compare(trailingClicked.count, 0);
        verify(!button.checked);
        mouseClick(button.trailingItem);
        compare(clicked.count, 1);
        compare(trailingClicked.count, 1);
        verify(button.checked);
        mouseClick(button.trailingItem);
        verify(!button.checked);
        // not checkable, a click on the trailing button checks nothing
        button.checkable = false;
        mouseClick(button.trailingItem);
        compare(trailingClicked.count, 3);
        verify(!button.checked);
        // the room between the two is nobody's
        mouseClick(button, (button.leadingItem as Item).width + 1, button.height / 2);
        compare(clicked.count, 1);
        compare(trailingClicked.count, 3);
    }

    // A leading button narrower than its content: the trailing one keeps its width
    // (SplitButton.kt:161-179)
    function test_narrow() {
        const button = create({
            width: 100
        });
        const leading = button.leadingItem as Item;
        const trailing = button.trailingItem as Item;
        compare(trailing.width, 48);
        compare(leading.width, 50);
        compare(trailing.x, 52);
        // narrower than the trailing button, that has what there is (SplitButton.kt:161-171:
        // it is measured with the width of the whole as its most)
        button.width = 30;
        compare(trailing.width, 30);
        compare(leading.width, 0);
        // wider than it needs, the two stay at the start (SplitButton.kt:181-197)
        button.width = 400;
        compare(leading.width, leading.implicitWidth);
        compare(leading.x, 0);
        compare(trailing.x, leading.width + 2);
    }

    width: 400
    height: 300
    visible: true
    when: windowShown
    name: "SplitButton"

    Component {
        id: component

        SplitButton {
            text: "Send"
            trailingIconName: "keyboard_arrow_down"
            trailingText: "More"
        }
    }

    Component {
        id: spy

        SignalSpy {}
    }
}
