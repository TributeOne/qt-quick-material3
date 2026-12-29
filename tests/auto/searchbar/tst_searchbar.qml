// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Window
import QtTest
import Material3
import "../pixels.js" as Pixels

// SearchBar (search_anchor.dart:1538, :1860-1979, generated/search_bar_defaults_m3.g.dart):
// its size and paddings, the place of the text, the hint and the slots, mirrored too; the
// colors of the surface, the text and the hint in both themes, the shadow and the state layer
// by state; the icon colors of the slots; a tap anywhere on the bar giving the focus; what it
// has of a text field (EnterKey.type, accepted, textEdited, the keyboard's hints); the disabled
// bar; and what assistive technology is told, as far as it shows without accessibility in use
// (the roles: tst_searchbaraccessible.cpp). The shadow and the state layer are shaders, which
// draw nothing offscreen, so their properties are tested here.
//
// The stage is 400 x 96, filled with the scheme's surface; the bar 360 wide at x 20, centered in
// the height.
TestCase {
    id: testCase

    // A place below which Theme is set, as an app sets it on a window or an item
    component Stage: Rectangle {
        width: 400
        height: 96
        color: Theme.colorScheme.surface
        Theme.fontFamily: "Roboto"
        Theme.brightness: Theme.Light
    }

    function createStage(platform: int, dark: bool): Stage {
        const stage = createTemporaryObject(stageComponent, testCase.parent) as Stage;
        verify(stage);
        stage.Theme.platform = platform;
        stage.Theme.brightness = dark ? Theme.Dark : Theme.Light;
        parkPointer(stage);
        return stage;
    }

    function createBar(stage: Item, properties: var): SearchBar {
        const bar = createTemporaryObject(barComponent, stage, properties) as SearchBar;
        verify(bar);
        return bar;
    }

    function createIcon(name: string): Icon {
        const icon = createTemporaryObject(iconComponent, testCase, {
            name: name
        }) as Icon;
        verify(icon);
        return icon;
    }

    function createIconButton(name: string): IconButton {
        const button = createTemporaryObject(iconButtonComponent, testCase, {
            "icon.name": name
        }) as IconButton;
        verify(button);
        return button;
    }

    // Puts the mouse pointer of the test into the stage beside the bar. Qt Quick hovers what
    // lies where it last saw a pointer, and before the first event of a test that is where the
    // pointer of the desktop happens to be.
    function parkPointer(stage: Item) {
        mouseMove(stage, stage.width - 2, 1);
    }

    // The Tab key goes to the item: pressed where the system lets it reach every control, and
    // given as the key would give it where the system keeps it to text fields and lists (a
    // setting of macOS)
    function tabTo(item: Item) {
        if (Application.styleHints.tabFocusBehavior === Qt.TabFocusAllControls)
            keyClick(Qt.Key_Tab);
        else
            item.forceActiveFocus(Qt.TabFocusReason);
    }

    // The rectangle of an item in the bar's coordinates
    function rectOf(item: Item, bar: Item): rect {
        const at = item.mapToItem(bar, 0, 0);
        return Qt.rect(at.x, at.y, item.width, item.height);
    }

    function compareRect(actual: rect, x: real, y: real, width: real, height: real, what: string) {
        compare(actual.x, x, what + " x");
        compare(actual.y, y, what + " y");
        compare(actual.width, width, what + " width");
        compare(actual.height, height, what + " height");
    }

    function findShadow(item: Item): ElevationShadow {
        for (let i = 0; i < item.children.length; ++i) {
            const child = item.children[i];
            const shadow = child as ElevationShadow;
            if (shadow !== null)
                return shadow;
            const found = findShadow(child);
            if (found !== null)
                return found;
        }
        return null;
    }

    function findStateLayer(item: Item): StateLayer {
        for (let i = 0; i < item.children.length; ++i) {
            const child = item.children[i];
            const layer = child as StateLayer;
            if (layer !== null)
                return layer;
            const found = findStateLayer(child);
            if (found !== null)
                return found;
        }
        return null;
    }

    function themes_data(): var {
        return [
            {
                tag: "light",
                dark: false
            },
            {
                tag: "dark",
                dark: true
            }
        ];
    }

    // constraints: min width 360, max width 800, min height 56
    // (generated/search_bar_defaults_m3.g.dart:67-68). The Row in it fills the width up to 800
    // (search_anchor.dart:1927), which is the width the bar asks for.
    function test_size() {
        const stage = createStage(Theme.Android, false);
        const bar = createBar(stage, {});
        compare(bar.implicitWidth, 800);
        compare(bar.implicitHeight, 56);
        compare(bar.height, 56);
        compareRect(rectOf(bar.background, bar), 0, 0, 360, 56, "container");

        // the same on a desktop platform: the constraints do not follow the density
        stage.Theme.platform = Theme.MacOS;
        compare(bar.implicitHeight, 56);

        // a slot item higher than 56 makes the bar higher; the rest stays in the middle
        const high = createTemporaryObject(boxComponent, testCase, {
            implicitWidth: 30,
            implicitHeight: 64
        }) as Item;
        verify(high);
        bar.trailing = [high];
        compare(bar.implicitHeight, 64);
        compare(bar.height, 64);
        compareRect(rectOf(bar.inputItem, bar), 16, 20, 360 - 16 - 8 - 30 - 8, 24, "input of the high bar");
    }

    // constraints, the source's BoxConstraints (search_anchor.dart:1616-1623), around the bar in
    // a ConstrainedBox (:1894-1895): the defaults (generated/search_bar_defaults_m3.g.dart:67-68,
    // an unbounded maxHeight), a smaller minHeight that the row fills with its items in the
    // vertical middle (flutter: widgets/basic.dart:5312), a maxHeight below a high item, and the
    // width the bar asks for: maxWidth, or minWidth where maxWidth has no end
    function test_constraints() {
        const stage = createStage(Theme.Android, false);
        const bar = createBar(stage, {
            placeholderText: "Search",
            leading: createIcon("search")
        });
        compare(bar.constraints.minWidth, 360);
        compare(bar.constraints.maxWidth, 800);
        compare(bar.constraints.minHeight, 56);
        compare(bar.constraints.maxHeight, Infinity);
        compare(bar.implicitHeight, 56);

        bar.constraints.minHeight = 48;
        compare(bar.implicitHeight, 48);
        compare(bar.height, 48);
        compareRect(rectOf(bar.background, bar), 0, 0, 360, 48, "container at 48");
        compareRect(rectOf(bar.leadingItem, bar), 8, 12, 24, 24, "leading at 48");
        compareRect(rectOf(bar.inputItem, bar), 40, 12, 304, 24, "input at 48");
        compareRect(rectOf(bar.hintItem, bar), 40, 12, 304, 24, "hint at 48");

        // an item higher than the minimum still makes the bar higher, up to maxHeight
        const high = createTemporaryObject(boxComponent, testCase, {
            implicitWidth: 30,
            implicitHeight: 64
        }) as Item;
        verify(high);
        bar.trailing = [high];
        compare(bar.implicitHeight, 64);
        bar.constraints.maxHeight = 60;
        compare(bar.implicitHeight, 60);
        compareRect(rectOf(bar.inputItem, bar), 40, 18, 360 - 40 - 8 - 30 - 8, 24, "input at 60");

        bar.constraints.maxWidth = 500;
        compare(bar.implicitWidth, 500);
        bar.constraints.maxWidth = Infinity;
        compare(bar.implicitWidth, 360);
        bar.constraints.minWidth = 200;
        compare(bar.implicitWidth, 200);
        // the bar takes the width it is given
        compare(bar.width, 360);
    }

    // Limits that contradict each other, a minimum above the maximum: the source asserts in a
    // debug build (the ConstrainedBox's constraints must be normalized, flutter:
    // rendering/proxy_box.dart:219-220, rendering/box.dart:538-541, :617) and otherwise lays the
    // row out within them as they are: its size is clampDouble(size, min, max)
    // (rendering/flex.dart:45, rendering/box.dart:263-273, dart:ui math.dart:13-24), which is
    // the minimum for a size below it and the maximum for every other. The row asks for
    // maxWidth, which is below minWidth, so the bar is minWidth wide; its line of 24 is below
    // minHeight, so the bar is minHeight high, and a slot item of 64 is not, so it is maxHeight.
    function test_constraintsMinAboveMax() {
        const stage = createStage(Theme.Android, false);
        const bar = createBar(stage, {
            placeholderText: "Search"
        });
        bar.constraints.minWidth = 500;
        bar.constraints.maxWidth = 400;
        compare(bar.implicitWidth, 500);
        bar.constraints.maxHeight = 50;
        bar.constraints.minHeight = 60;
        compare(bar.implicitHeight, 60);
        const high = createTemporaryObject(boxComponent, testCase, {
            implicitWidth: 30,
            implicitHeight: 64
        }) as Item;
        verify(high);
        bar.trailing = [high];
        compare(bar.implicitHeight, 50);
    }

    // The constraints set as an app writes them, in the declaration and in a binding: a bar of
    // 48 with an IconButton of 48 x 48 in leading, which fills the height (slot y 0), and with
    // a minHeight below 48, where the button keeps the bar at 48 (the row's height is its
    // highest child's, flutter: rendering/flex.dart:45)
    function test_constraintsDeclared() {
        const stage = createStage(Theme.Android, false);
        const bar = createTemporaryObject(declaredConstraintsComponent, stage) as SearchBar;
        verify(bar);
        compare(bar.constraints.minHeight, 48);
        compare(bar.implicitHeight, 48);
        compare(bar.height, 48);
        compareRect(rectOf(bar.leadingItem, bar), 8, 0, 48, 48, "leading button at 48");
        compareRect(rectOf(bar.inputItem, bar), 64, 12, 360 - 64 - 16, 24, "input at 48");
        bar.compact = true;
        compare(bar.constraints.minHeight, 40);
        compare(bar.implicitHeight, 48);
        compareRect(rectOf(bar.leadingItem, bar), 8, 0, 48, 48, "leading button at a minimum of 40");
    }

    // padding: 8 horizontally (generated/search_bar_defaults_m3.g.dart:53-54), around the row
    // (search_anchor.dart:1922) and again around the text (:1928-1929). The text is bodyLarge's
    // line of 24 in the vertical middle (the Row, :1923, centers it, flutter:
    // widgets/basic.dart:5312; isDense and a zero content padding, :1952-1955).
    function test_layout_data(): var {
        return [
            {
                tag: "android",
                platform: Theme.Android
            },
            {
                tag: "macos",
                platform: Theme.MacOS
            }
        ];
    }

    function test_layout(data: var) {
        const stage = createStage(data.platform, false);
        const bar = createBar(stage, {
            placeholderText: "Search"
        });
        // without leading and trailing: 16 from either end
        compare(bar.leftPadding, 16);
        compare(bar.rightPadding, 16);
        compareRect(rectOf(bar.inputItem, bar), 16, 16, 328, 24, "input");
        verify(bar.hintItem !== null);
        compareRect(rectOf(bar.hintItem, bar), 16, 16, 328, 24, "hint");
        compare(bar.leadingItem, null);
        compare(bar.trailingItem, null);

        // a leading icon: 8, the icon, 8, then the text
        const search = createIcon("search");
        bar.leading = search;
        compare(bar.leadingItem, search);
        compareRect(rectOf(search, bar), 8, 16, 24, 24, "leading");
        compareRect(rectOf(bar.inputItem, bar), 40, 16, 304, 24, "input after leading");
        compareRect(rectOf(bar.hintItem, bar), 40, 16, 304, 24, "hint after leading");

        // two trailing icons in a row, at 8 from the end, each in the vertical middle
        const first = createIcon("mic");
        const second = createIcon("more_vert");
        bar.trailing = [first, second];
        verify(bar.trailingItem !== null);
        compareRect(rectOf(bar.trailingItem, bar), 304, 16, 48, 24, "trailing");
        compareRect(rectOf(first, bar), 304, 16, 24, 24, "trailing 0");
        compareRect(rectOf(second, bar), 328, 16, 24, 24, "trailing 1");
        compareRect(rectOf(bar.inputItem, bar), 40, 16, 256, 24, "input between");

        // taken away again
        bar.trailing = [];
        compare(bar.trailingItem, null);
        compare(first.parent, null);
        compare(second.parent, null);
        bar.leading = null;
        compare(bar.leadingItem, null);
        compare(search.parent, null);
        compareRect(rectOf(bar.inputItem, bar), 16, 16, 328, 24, "input alone again");
    }

    // A mirrored layout mirrors the row (search_anchor.dart:1924): leading at the right, the
    // first trailing item next to the text
    function test_mirrored() {
        const stage = createStage(Theme.Android, false);
        const bar = createBar(stage, {
            placeholderText: "Search"
        });
        bar.LayoutMirroring.enabled = true;
        const search = createIcon("search");
        const first = createIcon("mic");
        const second = createIcon("more_vert");
        bar.leading = search;
        bar.trailing = [first, second];
        compareRect(rectOf(search, bar), 328, 16, 24, 24, "leading");
        compareRect(rectOf(first, bar), 32, 16, 24, 24, "trailing 0");
        compareRect(rectOf(second, bar), 8, 16, 24, 24, "trailing 1");
        compareRect(rectOf(bar.inputItem, bar), 64, 16, 256, 24, "input");
        compareRect(rectOf(bar.hintItem, bar), 64, 16, 256, 24, "hint");
    }

    // backgroundColor surfaceContainerHigh, elevation 6, shadowColor shadow, no tint
    // (generated/search_bar_defaults_m3.g.dart:18-29), StadiumBorder (:49-50); the text
    // bodyLarge in onSurface (:57-58), the hint bodyLarge in onSurfaceVariant (:62-63)
    function test_colors_data(): var {
        return themes_data();
    }

    function test_colors(data: var) {
        const stage = createStage(Theme.Android, data.dark);
        const bar = createBar(stage, {
            placeholderText: "Search"
        });
        const scheme = stage.Theme.colorScheme;
        const textTheme = stage.Theme.textTheme;
        verify(Qt.colorEqual(bar.backgroundColor, scheme.surfaceContainerHigh));
        verify(Qt.colorEqual(bar.shadowColor, scheme.shadow));
        compare(bar.elevation, 6);

        const shadow = findShadow(bar.background);
        verify(shadow !== null);
        compare(shadow.elevation, 6);
        verify(Qt.colorEqual(shadow.color, scheme.shadow));
        compare(shadow.radius, Shapes.full);
        compare(shadow.width, 360);
        compare(shadow.height, 56);

        // the surface as drawn, at the top edge in the middle, where nothing else is
        const image = grabImage(stage);
        verify(Qt.colorEqual(Pixels.at(image, stage, 200, bar.y + 4), scheme.surfaceContainerHigh));

        verify(Qt.colorEqual(bar.color, scheme.onSurface));
        verify(Qt.colorEqual(bar.placeholderTextColor, scheme.onSurfaceVariant));
        compare(bar.font.pixelSize, textTheme.bodyLarge.font.pixelSize);
        compare(bar.font.weight, textTheme.bodyLarge.font.weight);
        compare(bar.font.letterSpacing, textTheme.bodyLarge.font.letterSpacing);
        const hint = bar.hintItem as Text;
        verify(hint !== null);
        compare(hint.text, "Search");
        verify(Qt.colorEqual(hint.color, scheme.onSurfaceVariant));
        compare(hint.font.pixelSize, textTheme.bodyLarge.font.pixelSize);
        compare(hint.font.letterSpacing, textTheme.bodyLarge.font.letterSpacing);
        compare(hint.lineHeightMode, Text.FixedHeight);
        compare(hint.lineHeight, 24);
        compare(hint.elide, Text.ElideRight);
        // the cursor and the selection as in a text field (text_field.dart:1638, app.dart:964-967)
        verify(Qt.colorEqual(bar.cursorColor, scheme.primary));
        compare(bar.cursorWidth, 2);
    }

    // overlayColor: pressed onSurface at 10 %, hovered at 8 %, focused none
    // (generated/search_bar_defaults_m3.g.dart:31-44), in the stadium
    // (search_anchor.dart:1919); the InkWell takes no focus (:1910)
    function test_states() {
        const stage = createStage(Theme.Android, false);
        const bar = createBar(stage, {});
        const scheme = stage.Theme.colorScheme;
        const layer = findStateLayer(bar.background);
        verify(layer !== null);
        verify(Qt.colorEqual(layer.color, scheme.onSurface));
        compare(layer.hoverOpacity, 0.08);
        compare(layer.pressedOpacity, 0.1);
        compare(layer.focusOpacity, 0);
        compare(layer.radius, Shapes.full);
        compare(layer.width, 360);
        compare(layer.height, 56);
        verify(!layer.hovered);
        verify(!layer.pressed);
        verify(!layer.focused);

        // the hover shows over the text too: the InkWell's mouse region holds the field
        mouseMove(bar, 180, 28);
        tryVerify(() => layer.hovered);
        // a press beside the text's line is the InkWell's
        mousePress(bar, 180, 6);
        verify(layer.pressed);
        mouseRelease(bar, 180, 6);
        verify(!layer.pressed);
        parkPointer(stage);
        tryVerify(() => !layer.hovered);

        // the focus of the Tab key shows nothing
        tabTo(bar);
        verify(bar.activeFocus);
        verify(!layer.focused);
    }

    // A press on the text's line is the TextField's, which wins over the InkWell around it: no
    // ink (the reference search_bar/hint.pressed-0150 is the same picture as enabled on ios, and
    // shows only the cursor on macos). Beside the line, on the leading icon or in the padding,
    // the press is the InkWell's (search_anchor.dart:1906-1920). The tap is told either way
    // (:1935-1936).
    function test_pressInk_data(): var {
        return [
            {
                tag: "on the text",
                x: 180,
                y: 28,
                ink: false
            },
            {
                tag: "on the hint's line at its start",
                x: 41,
                y: 17,
                ink: false
            },
            {
                tag: "above the line",
                x: 180,
                y: 6,
                ink: true
            },
            {
                tag: "below the line",
                x: 180,
                y: 50,
                ink: true
            },
            {
                tag: "on the leading icon",
                x: 20,
                y: 28,
                ink: true
            },
            {
                tag: "in the padding at the end",
                x: 350,
                y: 28,
                ink: true
            }
        ];
    }

    function test_pressInk(data: var) {
        const stage = createStage(Theme.Android, false);
        const bar = createBar(stage, {
            placeholderText: "Search",
            leading: createIcon("search")
        });
        const layer = findStateLayer(bar.background);
        verify(layer !== null);
        const tapped = createTemporaryObject(spyComponent, testCase, {
            target: bar,
            signalName: "tapped"
        }) as SignalSpy;
        verify(tapped);
        mousePress(bar, data.x, data.y);
        compare(layer.pressed, data.ink);
        mouseRelease(bar, data.x, data.y);
        verify(!layer.pressed);
        compare(tapped.count, 1);
        verify(bar.activeFocus);
    }

    // The same with a finger, which is how the comparison's capture presses
    // (tools/compare/capture/src/capturer.cpp, QTest::touchEvent): whether the bar's ink shows,
    // and where its ripple begins, the point of the press (ink_ripple.dart:158), read from the
    // state layer's first ripple, its center, radius and alpha. Held as the capture holds it, so
    // that the ripple has not moved yet.
    function test_touchPressInk_data(): var {
        return test_pressInk_data();
    }

    function test_touchPressInk(data: var) {
        const stage = createStage(Theme.IOS, false);
        const bar = createBar(stage, {
            placeholderText: "Search",
            leading: createIcon("search")
        });
        const layer = findStateLayer(bar.background);
        verify(layer !== null);
        const effect = findShaderEffect(layer);
        verify(effect !== null);
        const touch = touchEvent(bar);
        touch.press(0, bar, data.x, data.y).commit();
        compare(layer.pressed, data.ink, "ink");
        // the ripple's values come with the next frame of the ink's clock; without ink none comes
        if (data.ink)
            tryVerify(() => testCase.rippleShown(effect), 1000, "a ripple is drawn");
        else
            wait(50);
        const ripple = testCase.firstRipple(effect);
        if (data.ink) {
            // it moves from the press to the middle of the bar (ink_ripple.dart:240-244) and
            // has gone a little of that way by the frame read here
            verify(testCase.nearStart(ripple.x, data.x, bar.width / 2), "the ripple begins at the press, x: " + ripple.x);
            verify(testCase.nearStart(ripple.y, data.y, bar.height / 2), "the ripple begins at the press, y: " + ripple.y);
        } else {
            compare(ripple.w, 0, "no ripple");
        }
        touch.release(0, bar, data.x, data.y).commit();
        verify(!layer.pressed);
        verify(bar.activeFocus);
    }

    function findShaderEffect(item: Item): ShaderEffect {
        for (let i = 0; i < item.children.length; ++i) {
            const effect = item.children[i] as ShaderEffect;
            if (effect !== null)
                return effect;
        }
        return null;
    }

    // Whether value lies on the way from start to end, within its first 15 %, or half a pixel
    // from start
    function nearStart(value: real, start: real, end: real): bool {
        if (Math.abs(value - start) <= 0.5)
            return true;
        const way = end - start;
        if (way === 0)
            return false;
        const share = (value - start) / way;
        return share >= 0 && share <= 0.15;
    }

    function rippleShown(effect: ShaderEffect): bool {
        return testCase.firstRipple(effect).w > 0;
    }

    // The state layer's first ripple: its center, its radius and its alpha (inkfeatures.h), a
    // property of the state layer's own ShaderEffect, which the ShaderEffect type does not name
    function firstRipple(effect: var): vector4d {
        return effect.ripple0;
    }

    // A PopupMenuButton's icon is the icon theme's color (popup_menu.dart:1831): in the bar
    // that of its slot; a color of the app's own stays
    function test_popupMenuButton() {
        const stage = createStage(Theme.Android, false);
        const bar = createBar(stage, {});
        const scheme = stage.Theme.colorScheme;
        const menu = createTemporaryObject(popupMenuButtonComponent, testCase) as PopupMenuButton;
        verify(menu);
        menu.Theme.brightness = Theme.Light;
        verify(Qt.colorEqual(menu.color, "#dd000000"));
        bar.trailing = [menu];
        verify(Qt.colorEqual(menu.color, scheme.onSurfaceVariant));
        bar.trailing = [];
        bar.leading = menu;
        verify(Qt.colorEqual(menu.color, scheme.onSurface));
        // out of the bar its own color again
        bar.leading = null;
        verify(Qt.colorEqual(menu.color, "#dd000000"));

        const own = createTemporaryObject(popupMenuButtonComponent, testCase, {
            color: "red"
        }) as PopupMenuButton;
        verify(own);
        bar.trailing = [own];
        verify(Qt.colorEqual(own.color, "red"));
    }

    // The icon theme of leading is onSurface, of trailing onSurfaceVariant
    // (search_anchor.dart:1878-1891); an IconButton takes it as its foreground
    // (icon_button.dart:1190-1205). An icon's own color wins (flutter: widgets/icon.dart:294).
    function test_iconColors_data(): var {
        return themes_data();
    }

    function test_iconColors(data: var) {
        const stage = createStage(Theme.Android, data.dark);
        const bar = createBar(stage, {});
        const scheme = stage.Theme.colorScheme;
        const search = createIcon("search");
        const mic = createIcon("mic");
        const own = createIcon("star");
        own.color = "red";
        const more = createIconButton("more_vert");
        bar.leading = search;
        bar.trailing = [mic, own, more];
        verify(Qt.colorEqual(search.color, scheme.onSurface));
        verify(Qt.colorEqual(mic.color, scheme.onSurfaceVariant));
        verify(Qt.colorEqual(own.color, "red"));
        verify(Qt.colorEqual(more.themeColor, scheme.onSurfaceVariant));

        const menu = createIconButton("menu");
        bar.leading = menu;
        verify(Qt.colorEqual(menu.themeColor, scheme.onSurface));
        // an icon that left the bar has no icon theme any more
        compare(search.themeColor.a, 0);
        bar.trailing = [];
        compare(mic.themeColor.a, 0);
        compare(more.themeColor.a, 0);
    }

    // A tap anywhere on the bar gives the field the focus and is tapped()
    // (search_anchor.dart:1912-1917); a tap that a button in a slot takes is that button's
    function test_tapFocuses_data(): var {
        return [
            {
                tag: "on the text",
                x: 180
            },
            {
                tag: "on the leading icon",
                x: 20
            },
            {
                tag: "in the padding at the end",
                x: 356
            }
        ];
    }

    function test_tapFocuses(data: var) {
        const stage = createStage(Theme.Android, false);
        const bar = createBar(stage, {
            leading: createIcon("search")
        });
        const tapped = createTemporaryObject(spyComponent, testCase, {
            target: bar,
            signalName: "tapped"
        }) as SignalSpy;
        verify(tapped);
        verify(!bar.activeFocus);
        mouseClick(bar, data.x, 28);
        verify(bar.activeFocus);
        compare(tapped.count, 1);
        // a second tap keeps the focus and is told again
        mouseClick(bar, data.x, 28);
        verify(bar.activeFocus);
        compare(tapped.count, 2);
    }

    // Whether a cursor is painted, whatever the time of its blink: not cursorVisible, which only
    // says that the input wants one. The input makes its delegate when it first wants a cursor, with
    // the focus (Qt 6.11.3: qquicktextinput.cpp:805-812): one without a delegate has not had it yet
    function cursorPainted(bar: SearchBar): bool {
        for (const child of bar.children) {
            if (child instanceof TextFieldCursor)
                return (child as TextFieldCursor).caretItem.visible;
        }
        verify(!bar.activeFocus && !bar.cursorVisible, "a bar with the focus has a cursor delegate");
        return false;
    }

    // The key as tabTo() gives it, in either direction
    function stepTo(item: Item, backwards: bool) {
        if (Application.styleHints.tabFocusBehavior === Qt.TabFocusAllControls)
            keyClick(backwards ? Qt.Key_Backtab : Qt.Key_Tab, backwards ? Qt.ShiftModifier : Qt.NoModifier);
        else
            item.forceActiveFocus(backwards ? Qt.BacktabFocusReason : Qt.TabFocusReason);
    }

    // Shift+Tab selects all as Tab does, on macOS, Linux and Windows, also over an old selection;
    // elsewhere the old selection stays (flutter 3.47.9: widgets/editable_text.dart:4961-4980,
    // :2116-2128)
    function test_keysSelect_data(): list<var> {
        const rows = [];
        const platforms = {
            "ios": Theme.IOS,
            "android": Theme.Android,
            "macos": Theme.MacOS,
            "linux": Theme.Linux,
            "windows": Theme.Windows
        };
        for (const name of Object.keys(platforms)) {
            for (const backwards of [false, true]) {
                for (const variant of ["", "old selection"]) {
                    rows.push({
                        "tag": name + (backwards ? " Shift+Tab" : " Tab") + (variant === "" ? "" : ", " + variant),
                        "platform": platforms[name],
                        "backwards": backwards,
                        "variant": variant,
                        "selects": name !== "ios" && name !== "android"
                    });
                }
            }
        }
        return rows;
    }

    function test_keysSelect(row: var) {
        const stage = createStage(row.platform, false);
        const texts = {
            "text": "Input text"
        };
        const first = createBar(stage, texts);
        const second = createBar(stage, texts);
        const from = row.backwards ? second : first;
        const to = row.backwards ? first : second;
        from.forceActiveFocus();
        verify(!to.activeFocus);
        if (row.variant === "old selection")
            to.select(1, 3);
        stepTo(to, row.backwards);
        verify(to.activeFocus);
        compare(to.focusReason, row.backwards ? Qt.BacktabFocusReason : Qt.TabFocusReason);
        if (row.selects)
            compare(to.selectedText, "Input text");
        else
            compare(to.selectedText, row.variant === "old selection" ? "np" : "");
    }

    // The focus that comes back with the window leaves the cursor where it was, also where the
    // tab key brought it first (flutter 3.47.9: widgets/editable_text.dart:4961-4980, not where the
    // app is just resumed)
    function test_windowComesBack() {
        const window = testCase.Window.window;
        if (Qt.platform.pluginName !== "offscreen")
            skip("Takes the focus from the desktop's active window; runs only offscreen.");
        const stage = createStage(Theme.MacOS, false);
        const bar = createBar(stage, {
            "text": "Input text"
        });
        window.requestActivate();
        tryCompare(window, "active", true);
        bar.forceActiveFocus(Qt.TabFocusReason);
        compare(bar.selectedText, "Input text");
        bar.cursorPosition = 1;
        compare(bar.selectedText, "");
        const other = createTemporaryObject(otherWindowComponent, testCase) as Window;
        verify(other);
        other.requestActivate();
        tryCompare(other, "active", true);
        tryCompare(bar, "activeFocus", false);
        verify(!cursorPainted(bar));
        window.requestActivate();
        tryCompare(window, "active", true);
        tryCompare(bar, "activeFocus", true);
        compare(bar.focusReason, Qt.ActiveWindowFocusReason);
        compare(bar.selectedText, "");
        compare(bar.cursorPosition, 1);
        verify(cursorPainted(bar));
    }

    // A cursor is painted only with the focus: in tools/compare a cursor that the original does
    // not have is no difference
    function test_noCursorWithoutFocus_data(): list<var> {
        return [
            {
                "tag": "ios",
                "platform": Theme.IOS
            },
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

    function test_noCursorWithoutFocus(row: var) {
        const stage = createStage(row.platform, false);
        for (const text of ["", "Input text"]) {
            const bar = createBar(stage, {
                "text": text
            });
            verify(!cursorPainted(bar), "before");
            bar.forceActiveFocus();
            verify(cursorPainted(bar), "with the focus");
            bar.focus = false;
            verify(!bar.activeFocus);
            verify(!cursorPainted(bar), "after");
            bar.destroy();
        }
    }

    // A finger on the text gives the focus when it goes up: no cursor is painted before. The
    // original does it at the press on macOS (docs/known-differences.md, SearchBar), which is why
    // hint.pressed-0150.macos of tools/golden has no part for it
    function test_noCursorWhilePressed_data(): list<var> {
        return test_noCursorWithoutFocus_data();
    }

    function test_noCursorWhilePressed(row: var) {
        const stage = createStage(row.platform, false);
        // One that never had the focus, and one that has its cursor delegate from an earlier one but
        // no focus: the original paints a cursor only with it (flutter 3.47.9:
        // widgets/editable_text.dart:4817-4822). Each press is away from the one before: a second one
        // within 10 pixels and the time of a double click is a double tap, which gives a text field of
        // Qt's the focus at the press (6.11.3: qquickdeliveryagent.cpp:111-123, qquicktextfield.cpp:905-911)
        for (const focusedBefore of [false, true]) {
            const x = focusedBefore ? 240 : 180;
            const bar = createBar(stage, {
                "placeholderText": "Search",
                "leading": createIcon("search")
            });
            if (focusedBefore) {
                bar.forceActiveFocus();
                bar.focus = false;
            }
            const touch = touchEvent(bar);
            touch.press(0, bar, x, 28).commit();
            verify(!cursorPainted(bar), "at the press");
            // the time of the reference's picture
            wait(150);
            verify(!bar.activeFocus);
            verify(!cursorPainted(bar), "while the finger is down");
            touch.release(0, bar, x, 28).commit();
            tryVerify(() => bar.activeFocus);
            verify(cursorPainted(bar), "after the release");
            bar.destroy();
        }
    }

    // A tap that a button in a slot takes is the button's: the bar is not tapped, shows no ink
    // and takes no focus, under the mouse and under a finger (the comparison's capture presses
    // with a finger, tools/compare/capture/src/capturer.cpp)
    function test_tapOnSlotButton_data(): var {
        return [
            {
                tag: "mouse",
                touch: false
            },
            {
                tag: "finger",
                touch: true
            }
        ];
    }

    function test_tapOnSlotButton(data: var) {
        const stage = createStage(Theme.Android, false);
        const button = createIconButton("more_vert");
        const bar = createBar(stage, {
            trailing: [button]
        });
        const layer = findStateLayer(bar.background);
        verify(layer !== null);
        const clicked = createTemporaryObject(spyComponent, testCase, {
            target: button,
            signalName: "clicked"
        }) as SignalSpy;
        const tapped = createTemporaryObject(spyComponent, testCase, {
            target: bar,
            signalName: "tapped"
        }) as SignalSpy;
        verify(clicked);
        verify(tapped);
        const center = button.mapToItem(bar, button.width / 2, button.height / 2);
        if (data.touch) {
            const touch = touchEvent(bar);
            touch.press(0, bar, center.x, center.y).commit();
            verify(button.pressed, "the button has the press");
            verify(!layer.pressed, "no ink of the bar");
            touch.release(0, bar, center.x, center.y).commit();
        } else {
            mousePress(bar, center.x, center.y);
            verify(button.pressed, "the button has the press");
            verify(!layer.pressed, "no ink of the bar");
            mouseRelease(bar, center.x, center.y);
        }
        compare(clicked.count, 1);
        verify(!layer.pressed);
        compare(tapped.count, 0);
        verify(!bar.activeFocus);
        verify(!bar.selectionHandles.toolbarShowing, "no toolbar of the field");
    }

    // A tap is a tap however long it is held: the source's InkWell has onTap and no
    // onLongPress (search_anchor.dart:1912-1917), so its tap has no time limit. Held for a second
    // beside the text's line, under the mouse and under a finger.
    function test_longHoldTaps_data(): var {
        return [
            {
                tag: "mouse in the padding",
                x: 350,
                y: 28,
                touch: false
            },
            {
                tag: "mouse on the leading icon",
                x: 20,
                y: 28,
                touch: false
            },
            {
                tag: "finger in the padding",
                x: 350,
                y: 28,
                touch: true
            },
            {
                tag: "finger on the leading icon",
                x: 20,
                y: 28,
                touch: true
            }
        ];
    }

    function test_longHoldTaps(data: var) {
        const stage = createStage(Theme.Android, false);
        const bar = createBar(stage, {
            placeholderText: "Search",
            leading: createIcon("search")
        });
        const layer = findStateLayer(bar.background);
        verify(layer !== null);
        const tapped = createTemporaryObject(spyComponent, testCase, {
            target: bar,
            signalName: "tapped"
        }) as SignalSpy;
        verify(tapped);
        const touch = touchEvent(bar);
        if (data.touch)
            touch.press(0, bar, data.x, data.y).commit();
        else
            mousePress(bar, data.x, data.y);
        verify(layer.pressed);
        wait(1000);
        verify(layer.pressed, "still pressed after a second");
        if (data.touch)
            touch.release(0, bar, data.x, data.y).commit();
        else
            mouseRelease(bar, data.x, data.y);
        verify(!layer.pressed);
        compare(tapped.count, 1);
        verify(bar.activeFocus);
    }

    // The bar is the text field: the attached EnterKey.type (textInputAction,
    // search_anchor.dart:1959), accepted() (onSubmitted, :1940), textEdited() (onChanged,
    // :1939), inputMethodHints (keyboardType, :1960), and the text capitalization none
    // (generated/search_bar_defaults_m3.g.dart:71, text_field.dart:279)
    function test_textField() {
        const stage = createStage(Theme.Android, false);
        const bar = createBar(stage, {
            placeholderText: "Search"
        });
        verify((bar.inputMethodHints & Qt.ImhNoAutoUppercase) !== 0);
        bar.EnterKey.type = Qt.EnterKeySearch;
        compare(bar.EnterKey.type, Qt.EnterKeySearch);

        const accepted = createTemporaryObject(spyComponent, testCase, {
            target: bar,
            signalName: "accepted"
        }) as SignalSpy;
        const edited = createTemporaryObject(spyComponent, testCase, {
            target: bar,
            signalName: "textEdited"
        }) as SignalSpy;
        verify(accepted);
        verify(edited);
        bar.forceActiveFocus();
        keyClick(Qt.Key_A);
        keyClick(Qt.Key_B);
        compare(bar.text, "ab");
        compare(edited.count, 2);
        // the hint goes while there is a text (input_decorator.dart:2388)
        tryVerify(() => !testCase.hintShown(bar));
        keyClick(Qt.Key_Return);
        compare(accepted.count, 1);
        bar.clear();
        tryVerify(() => testCase.hintShown(bar));
    }

    function hintShown(bar: SearchBar): bool {
        return bar.hintItem !== null && bar.hintItem.visible && bar.hintItem.opacity === 1;
    }

    // Disabled: the whole bar at 38 % (search_anchor.dart:51, :1896-1897) and no input
    // (:1904-1905); the text and the hint keep their colors (:1942, :1944-1947)
    function test_disabled() {
        const stage = createStage(Theme.Android, false);
        const bar = createBar(stage, {
            placeholderText: "Search",
            enabled: false
        });
        const scheme = stage.Theme.colorScheme;
        compare(bar.opacity, 0.38);
        verify(Qt.colorEqual(bar.color, scheme.onSurface));
        verify(Qt.colorEqual((bar.hintItem as Text).color, scheme.onSurfaceVariant));
        const layer = findStateLayer(bar.background);
        verify(layer !== null);
        mouseMove(bar, 180, 28);
        mouseClick(bar, 180, 28);
        verify(!bar.activeFocus);
        verify(!layer.pressed);
        // as long as an enabled bar needs for the hover to arrive, see below
        wait(1000);
        verify(!layer.hovered);
        bar.enabled = true;
        compare(bar.opacity, 1);
        // enabled under the same pointer, the hover comes: the wait above was long enough
        mouseMove(bar, 182, 28);
        tryVerify(() => layer.hovered, 1000);
    }

    // One element, editable text for a search (Semantics(inputType: search),
    // search_anchor.dart:1930-1931), named by the hint while it shows (input_decorator.dart:
    // 2386-2398); an app's name replaces it
    function test_accessible() {
        const stage = createStage(Theme.Android, false);
        const bar = createBar(stage, {
            placeholderText: "Search"
        });
        verify(bar.Accessible.searchEdit);
        compare(bar.Accessible.name, "Search");
        bar.text = "a";
        compare(bar.Accessible.name, "");
        const own = createTemporaryObject(ownAccessibleComponent, stage) as SearchBar;
        verify(own);
        compare(own.Accessible.name, "Own name");
    }

    name: "SearchBar"
    width: 400
    height: 300
    when: windowShown

    Component {
        id: stageComponent

        Stage {}
    }

    Component {
        id: barComponent

        SearchBar {
            x: 20
            y: (96 - height) / 2
            width: 360
        }
    }

    Component {
        id: otherWindowComponent

        Window {
            width: 100
            height: 100
            visible: true
        }
    }

    Component {
        id: iconComponent

        Icon {}
    }

    Component {
        id: iconButtonComponent

        IconButton {}
    }

    Component {
        id: popupMenuButtonComponent

        PopupMenuButton {}
    }

    Component {
        id: boxComponent

        Item {}
    }

    Component {
        id: spyComponent

        SignalSpy {}
    }

    // A bar with its constraints in the declaration, as docs/components.md shows them, and in a
    // binding
    Component {
        id: declaredConstraintsComponent

        SearchBar {
            property bool compact: false

            x: 20
            width: 360
            constraints.minHeight: compact ? 40 : 48
            leading: IconButton {
                icon.name: "menu"
            }
        }
    }

    Component {
        id: ownAccessibleComponent

        SearchBar {
            placeholderText: "Search"
            Accessible.name: "Own name"
        }
    }
}
