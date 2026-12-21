// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtTest
import Material3
import "../pixels.js" as Pixels

// AppBar (app_bar.dart, generated/app_bar_defaults_m3.g.dart) with BackButton and
// CloseButton (action_buttons.dart): the height, the colors and the scrolled-under fill,
// the title's style and its place by the layout of NavigationToolbar (flutter 3.47.9:
// widgets/navigation_toolbar.dart), the leading slot and the automatic back button, the
// colors the bar gives the icon buttons it holds, the mirrored layout and the top safe
// area. The roles for assistive technology: tst_appbaraccessible.cpp.
//
// The keyboard: macOS lets the Tab key reach only text fields and lists unless full
// keyboard access is on (a setting of the system); tabTo() gives the focus as the Tab key
// would where the key does not reach a button.
TestCase {
    id: testCase

    function createStage(platform: int): Stage {
        const stage = createTemporaryObject(stageComponent, testCase.parent) as Stage;
        verify(stage);
        stage.Theme.platform = platform;
        stage.Theme.brightness = Theme.Light;
        return stage;
    }

    function createIconButton(name: string): IconButton {
        const button = createTemporaryObject(iconButtonComponent, testCase, {
            "icon.name": name
        }) as IconButton;
        verify(button);
        return button;
    }

    function createPopupMenuButton(): PopupMenuButton {
        const button = createTemporaryObject(popupMenuButtonComponent, testCase) as PopupMenuButton;
        verify(button);
        // light as the stage: outside it the button follows the window, whose color mode is
        // the system's in a real window
        button.Theme.brightness = Theme.Light;
        return button;
    }

    // An item in place of the title, as wide as asked: the layout's numbers without the
    // width of a text
    function createTitleBox(width: real): Item {
        const box = createTemporaryObject(titleBoxComponent, testCase, {
            implicitWidth: width
        }) as Item;
        verify(box);
        return box;
    }

    // The rectangle of an item in the bar's coordinates
    function rectOf(item: Item, bar: Item): rect {
        const at = item.mapToItem(bar, 0, 0);
        return Qt.rect(at.x, at.y, item.width, item.height);
    }

    function near(actual: color, r: int, g: int, b: int): bool {
        return Math.abs(actual.r * 255 - r) <= 0.5 && Math.abs(actual.g * 255 - g) <= 0.5 && Math.abs(actual.b * 255 - b) <= 0.5;
    }

    // The Tab key goes to the item: pressed where the system lets it reach every control,
    // and given as the key would give it where the system keeps it to text fields and
    // lists (a setting of macOS)
    function tabTo(item: Item) {
        if (Application.styleHints.tabFocusBehavior === Qt.TabFocusAllControls)
            keyClick(Qt.Key_Tab);
        else
            item.forceActiveFocus(Qt.TabFocusReason);
    }

    // The height is kToolbarHeight, 56 (app_bar.dart:951-952, constants.dart:30), on
    // every platform; the defaults' toolbarHeight 64 is never read
    // (generated/app_bar_defaults_m3.g.dart:16)
    function test_height_data(): var {
        return [
            {
                tag: "ios",
                platform: Theme.IOS
            },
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

    function test_height(data: var) {
        const stage = createStage(data.platform);
        const bar = stage.bar;
        compare(bar.implicitHeight, 56);
        compare(bar.height, 56);
        compare(bar.width, 360);
        compare(bar.background.width, 360);
        compare(bar.background.height, 56);
        compare(bar.topPadding, 0);
        compare(bar.bottomPadding, 0);
        compare(bar.leftPadding, 0);
        compare(bar.rightPadding, 0);
    }

    // toolbarHeight: the widget's value, kToolbarHeight 56 by default (app_bar.dart:951-952,
    // constants.dart:30). The leading slot stays 56 wide (_kLeadingWidth, app_bar.dart:45)
    // and as high as the toolbar; the title and the actions stay in its vertical middle
    // (navigation_toolbar.dart:105-128, 156-157).
    function test_toolbarHeight() {
        const stage = createStage(Theme.Android);
        const bar = stage.bar;
        compare(bar.toolbarHeight, 56);
        bar.title = "Settings";
        bar.leading = stage.ownLeading;
        bar.actions = [testCase.createIconButton("search")];
        waitForItemPolished(bar.actionsItem);

        bar.toolbarHeight = 48;
        compare(bar.implicitHeight, 48);
        compare(bar.height, 48);
        compare(bar.background.height, 48);
        compare(stage.ownLeading.width, 56);
        compare(stage.ownLeading.height, 48);
        // the line of titleLarge, 28 high
        compare(rectOf(bar.titleItem, bar).y, 10);
        compare(rectOf(bar.titleItem, bar).x, 72);
        compare(rectOf(bar.actionsItem, bar).y, 0);

        // with the paddings of the window's insets
        const root = testCase.Window.contentItem;
        try {
            setInsets(root, 0, 24, 0, 0);
            compare(bar.implicitHeight, 48 + 24);
            compare(rectOf(bar.titleItem, bar).y, 24 + 10);
        } finally {
            setInsets(root, 0, 0, 0, 0);
        }

        bar.toolbarHeight = 72;
        compare(bar.height, 72);
        compare(stage.ownLeading.height, 72);
        compare(rectOf(bar.titleItem, bar).y, 22);
        compare(rectOf(bar.actionsItem, bar).y, 12);
    }

    // A toolbar lower than its items: the source lays the toolbar out at toolbarHeight inside
    // a ClipRect (app_bar.dart:51-69, 1179-1182), so nothing of it is drawn or takes a tap
    // outside the bar. At 40 the back button, 48 high with Theme.Padded, and an action 60
    // high reach beyond the bar and are cut; at 48 the button fits.
    function test_toolbarLowerThanItsItems() {
        const stage = createStage(Theme.Android);
        const bar = stage.bar;
        // inside the test's window, which is 200 wide: an image of the stage is cut there
        stage.width = 180;
        bar.title = "Settings";
        bar.canPop = true;
        const tall = createTemporaryObject(tallActionComponent, testCase) as TallAction;
        verify(tall);
        bar.actions = [tall];
        waitForItemPolished(bar.actionsItem);
        backSpy.target = bar;
        backSpy.clear();

        bar.toolbarHeight = 40;
        compare(bar.height, 40);
        const back = bar.leadingItem;
        verify(back !== null);
        compare(back.height, 48);
        compare(rectOf(back, bar).y, -4);
        compare(rectOf(tall, bar).y, -10);
        const tallX = Math.round(rectOf(tall, bar).x + 15);
        waitForRendering(stage);
        let image = grabImage(stage);

        verify(Qt.colorEqual(Pixels.at(image, stage, tallX, 20), "#ff0000"), "the action within the bar");
        verify(!Qt.colorEqual(Pixels.at(image, stage, tallX, 44), "#ff0000"), "nothing of the action below the bar");
        // a press below the bar where the button would reach
        mouseClick(bar, 28, 42);
        mouseClick(bar, tallX, 46);
        compare(backSpy.count, 0);
        compare(tall.presses, 0);
        mouseClick(bar, 28, 20);
        compare(backSpy.count, 1);
        mouseClick(bar, tallX, 20);
        compare(tall.presses, 1);

        // 48: the button of 48 fits, all of it takes taps
        bar.toolbarHeight = 48;
        compare(bar.height, 48);
        compare(rectOf(back, bar).y, 0);
        mouseClick(bar, 28, 46);
        compare(backSpy.count, 2);
        mouseClick(bar, 28, 1);
        compare(backSpy.count, 3);

        // 0: nothing is drawn or takes a tap
        bar.toolbarHeight = 0;
        compare(bar.implicitHeight, 0);
        compare(bar.height, 0);
        waitForRendering(stage);
        image = grabImage(stage);
        verify(!Qt.colorEqual(Pixels.at(image, stage, tallX, 5), "#ff0000"), "nothing of the action at 0");
        mouseClick(bar, 28, 2);
        mouseClick(bar, tallX, 2);
        compare(backSpy.count, 3);
        compare(tall.presses, 1);

        // a negative height is 0
        bar.toolbarHeight = -20;
        compare(bar.implicitHeight, 0);
        compare(bar.height, 0);
        const root = testCase.Window.contentItem;
        try {
            setInsets(root, 0, 24, 0, 0);
            compare(bar.implicitHeight, 24);
        } finally {
            setInsets(root, 0, 0, 0, 0);
        }
        backSpy.target = null;
    }

    // backgroundColor surface, foregroundColor onSurface
    // (generated/app_bar_defaults_m3.g.dart:25, 28); the title is titleLarge in the
    // foreground color (:46, app_bar.dart:1006-1009); the font the bar's children inherit
    // is bodyMedium (:43, app_bar.dart:1001-1004, 1186)
    function test_defaults() {
        const stage = createStage(Theme.Android);
        const bar = stage.bar;
        const scheme = stage.Theme.colorScheme;
        const textTheme = stage.Theme.textTheme;
        verify(Qt.colorEqual(bar.backgroundColor, scheme.surface));
        verify(Qt.colorEqual(bar.foregroundColor, scheme.onSurface));
        verify(Qt.colorEqual((bar.background as Rectangle).color, scheme.surface));
        verify(!bar.scrolledUnder);
        compare(bar.font.pixelSize, textTheme.bodyMedium.font.pixelSize);
        compare(bar.font.weight, textTheme.bodyMedium.font.weight);

        compare(bar.titleItem, null);
        bar.title = "Settings";
        const title = bar.titleItem as Label;
        verify(title);
        compare(title.text, "Settings");
        compare(title.font.pixelSize, textTheme.titleLarge.font.pixelSize);
        compare(title.font.weight, textTheme.titleLarge.font.weight);
        compare(title.font.letterSpacing, textTheme.titleLarge.font.letterSpacing);
        verify(Qt.colorEqual(title.color, scheme.onSurface));
        // the line of titleLarge, 28 high, in the middle of the 56
        compare(title.height, textTheme.titleLarge.pixelLineHeight);
        compare(title.height, 28);
        compare(rectOf(title, bar).y, 14);
        compare(title.width, title.implicitWidth);
    }

    // The title's text scale is clamped to 1.34 (_kMaxTitleTextScaleFactor, app_bar.dart:46,
    // :1117-1124); below that it follows Theme.textScale
    function test_titleTextScale() {
        const stage = createStage(Theme.Android);
        const bar = stage.bar;
        bar.title = "Settings";
        const title = bar.titleItem as Label;
        stage.Theme.textScale = 2;
        // 22 * 1.34 = 29.48, its line 29.48 * 1.27 = 37.44 (generated/typography_defaults_m3.g.dart:78)
        compare(title.font.pixelSize, 29);
        compare(title.height, 37);
        compare(title.font.pixelSize, stage.Theme.textTheme.titleLarge.clampTextScale(1.34).font.pixelSize);
        // the bar's own font, which the title does not use, is not clamped
        compare(bar.font.pixelSize, 28);
        // a titleContent's Theme is clamped too
        const box = createTitleBox(100);
        bar.titleContent = box;
        compare(box.Theme.textScale, 1.34);
        compare(box.Theme.textTheme.titleLarge.font.pixelSize, 29);
        stage.Theme.textScale = 1.2;
        compare(box.Theme.textScale, 1.2);
        bar.titleContent = null;
        compare(title.font.pixelSize, 26);
        stage.Theme.textScale = 1;
        compare(title.font.pixelSize, 22);
        compare(title.height, 28);
    }

    // One line, ending in an ellipsis (app_bar.dart:1110-1115), at most as wide as the room
    // between leading and actions less 16 on each side (navigation_toolbar.dart:131-135)
    function test_titleElided() {
        const stage = createStage(Theme.Android);
        const bar = stage.bar;
        bar.title = "A title that is much longer than the room an app bar has for it on a phone";
        const title = bar.titleItem as Label;
        compare(title.width, 360 - 32);
        compare(title.lineCount, 1);
        verify(title.truncated);
        compare(title.height, 28);
        compare(rectOf(title, bar).x, 16);
    }

    // The colors while content is scrolled under the bar (app_bar.dart:961-982):
    // surfaceContainer at the scrolled-under elevation 3 (generated/app_bar_defaults_m3.g.dart:
    // 14) with the color scheme's surfaceTint (app_bar.dart:1262-1269), which
    // applySurfaceTint lays over it at 8 % (elevation_overlay.dart:166), at once, without an
    // animation (animateColor false, app_bar.dart:255; flutter 3.47.9:
    // widgets/implicit_animations.dart:2298)
    function test_scrolledUnder() {
        const stage = createStage(Theme.Android);
        const bar = stage.bar;
        const scheme = stage.Theme.colorScheme;
        const fill = bar.background as Rectangle;
        bar.scrolledUnder = true;
        const expected = ElevationOverlay.applySurfaceTint(scheme.surfaceContainer, scheme.surfaceTint, 3);
        verify(Qt.colorEqual(fill.color, expected), fill.color + " " + expected);
        // #6750a4 at the alpha 20 of 255 (0.08) over #f3edf7 in the baseline light scheme
        verify(testCase.near(fill.color, 232, 225, 240), fill.color);
        bar.scrolledUnder = false;
        verify(Qt.colorEqual(fill.color, scheme.surface));

        // an app's background holds in both states, with the tint over it when scrolled
        // under (app_bar.dart:954-966)
        bar.backgroundColor = "#ffffff";
        verify(Qt.colorEqual(fill.color, "#ffffff"));
        bar.scrolledUnder = true;
        verify(Qt.colorEqual(fill.color, ElevationOverlay.applySurfaceTint("#ffffff", scheme.surfaceTint, 3)));
    }

    // scrollTarget: scrolled under while the list's content is moved up, extentBefore > 0
    // (app_bar.dart:861-862)
    function test_scrollTarget() {
        const stage = createStage(Theme.Android);
        const bar = stage.bar;
        const list = stage.list;
        verify(!bar.scrolledUnder);
        bar.scrollTarget = list;
        verify(!bar.scrolledUnder);
        list.contentY = list.originY + 10;
        verify(bar.scrolledUnder);
        list.contentY = list.originY;
        verify(!bar.scrolledUnder);
        list.contentY = list.originY + 1;
        verify(bar.scrolledUnder);
        bar.scrollTarget = null;
        verify(!bar.scrolledUnder);
    }

    // centerTitle by platform (app_bar.dart:807-819): on iOS and macOS with fewer than two
    // actions, never on the others; the centered title stands in the middle of the bar
    // (navigation_toolbar.dart:143-150), the other one 16 from the start (:138-139)
    function test_center_data(): var {
        return [
            {
                tag: "ios, none",
                platform: Theme.IOS,
                actions: 0,
                centered: true
            },
            {
                tag: "ios, one",
                platform: Theme.IOS,
                actions: 1,
                centered: true
            },
            {
                tag: "ios, two",
                platform: Theme.IOS,
                actions: 2,
                centered: false
            },
            {
                tag: "macos, one",
                platform: Theme.MacOS,
                actions: 1,
                centered: true
            },
            {
                tag: "macos, two",
                platform: Theme.MacOS,
                actions: 2,
                centered: false
            },
            {
                tag: "android, none",
                platform: Theme.Android,
                actions: 0,
                centered: false
            },
            {
                tag: "android, one",
                platform: Theme.Android,
                actions: 1,
                centered: false
            },
            {
                tag: "linux, none",
                platform: Theme.Linux,
                actions: 0,
                centered: false
            },
            {
                tag: "windows, none",
                platform: Theme.Windows,
                actions: 0,
                centered: false
            },
            {
                tag: "fuchsia, none",
                platform: Theme.Fuchsia,
                actions: 0,
                centered: false
            }
        ];
    }

    function test_center(data: var) {
        const stage = createStage(data.platform);
        const bar = stage.bar;
        const actions = [];
        for (let i = 0; i < data.actions; ++i)
            actions.push(testCase.createIconButton("search"));
        bar.actions = actions;
        if (bar.actionsItem)
            waitForItemPolished(bar.actionsItem);
        bar.titleContent = testCase.createTitleBox(100);
        compare(bar.centerTitle, data.centered);
        compare(rectOf(bar.titleItem, bar).x, data.centered ? 130 : 16);
        compare(rectOf(bar.titleItem, bar).width, 100);
    }

    // An app's centerTitle wins over the platform's (app_bar.dart:818)
    function test_centerTitleSet() {
        const stage = createStage(Theme.IOS);
        const bar = stage.bar;
        bar.titleContent = testCase.createTitleBox(100);
        bar.centerTitle = false;
        compare(rectOf(bar.titleItem, bar).x, 16);
        stage.Theme.platform = Theme.Android;
        bar.centerTitle = true;
        compare(rectOf(bar.titleItem, bar).x, 130);
    }

    // The centered title where it does not fit in the middle (navigation_toolbar.dart:
    // 141-150): moved to 16 before the actions where it would reach them, otherwise moved
    // to 16 after the leading slot where it would reach that; never wider than the room
    // (:131-135)
    function test_centerRule_data(): var {
        return [
            {
                tag: "middle",
                leading: true,
                width: 200,
                x: 80
            },
            {
                tag: "after the leading slot",
                leading: true,
                width: 220,
                // (360 - 220) / 2 = 70 < 56 + 16
                x: 72
            },
            {
                tag: "before the actions",
                leading: false,
                width: 270,
                // 45 + 270 > 360 - 48: 360 - 48 - 270 - 16
                x: 26
            },
            {
                tag: "room",
                leading: true,
                width: 400,
                // 360 - 56 - 48 - 32 = 224 wide, (360 - 224) / 2 = 68 < 72
                x: 72
            }
        ];
    }

    function test_centerRule(data: var) {
        const stage = createStage(Theme.IOS);
        const bar = stage.bar;
        bar.actions = [testCase.createIconButton("search")];
        bar.canPop = data.leading;
        bar.titleContent = testCase.createTitleBox(data.width);
        verify(bar.centerTitle);
        waitForItemPolished(bar.actionsItem);
        compare(rectOf(bar.actionsItem, bar).width, 48);
        const room = 360 - (data.leading ? 56 : 0) - 48 - 32;
        compare(bar.titleItem.width, Math.min(data.width, room));
        compare(rectOf(bar.titleItem, bar).x, data.x);
        compare(rectOf(bar.titleItem, bar).y, 18);
    }

    // The leading slot is 56 wide (app_bar.dart:45, 1077-1082) and as high as the bar
    // (navigation_toolbar.dart:105-115); an icon button stands in its middle
    // (app_bar.dart:1071). The title begins 16 after it, and 16 from the start without it
    // (navigation_toolbar.dart:138, 39).
    function test_leading() {
        const stage = createStage(Theme.Android);
        const bar = stage.bar;
        bar.titleContent = testCase.createTitleBox(100);
        compare(bar.leadingItem, null);
        compare(rectOf(bar.titleItem, bar).x, 16);

        // the automatic back button: only with canPop and automaticallyImplyLeading and
        // without an app's leading (app_bar.dart:1035-1042)
        bar.canPop = true;
        const back = bar.leadingItem as BackButton;
        verify(back);
        verify(back.visible);
        compare(rectOf(back, bar).x, 4);
        compare(rectOf(back, bar).y, 4);
        compare(back.width, 48);
        compare(back.height, 48);
        compare(rectOf(bar.titleItem, bar).x, 72);

        bar.automaticallyImplyLeading = false;
        compare(bar.leadingItem, null);
        compare(rectOf(bar.titleItem, bar).x, 16);
        bar.automaticallyImplyLeading = true;
        verify(bar.leadingItem as BackButton);

        // an app's leading wins; one that is no icon button fills the slot
        const own = stage.ownLeading;
        bar.leading = own;
        compare(bar.leadingItem, own);
        verify(!back.visible);
        compare(own.parent !== null, true);
        compare(rectOf(own, bar).x, 0);
        compare(rectOf(own, bar).y, 0);
        compare(own.width, 56);
        compare(own.height, 56);
        compare(rectOf(bar.titleItem, bar).x, 72);

        // an app's icon button stands in the middle of the slot
        const button = testCase.createIconButton("menu");
        bar.leading = button;
        compare(bar.leadingItem, button);
        compare(rectOf(button, bar).x, 4);
        compare(rectOf(button, bar).y, 4);
        compare(button.width, 48);
        verify(own.parent !== button.parent);

        bar.leading = null;
        bar.canPop = false;
        compare(bar.leadingItem, null);
    }

    function buttonsIn(item: Item): int {
        let count = (item as IconButton) !== null ? 1 : 0;
        for (const child of item.children)
            count += testCase.buttonsIn(child as Item);
        return count;
    }

    // An automatic button is made when it is first shown, and then stays the same one
    function test_automaticButtonOnDemand() {
        const bar = createStage(Theme.IOS).bar;
        compare(testCase.buttonsIn(bar), 0);
        bar.fullscreenDialog = true;
        compare(testCase.buttonsIn(bar), 0);
        bar.fullscreenDialog = false;
        bar.canPop = true;
        compare(testCase.buttonsIn(bar), 1);
        const back = bar.leadingItem;
        bar.canPop = false;
        verify(!back.visible);
        bar.canPop = true;
        compare(bar.leadingItem, back);
        bar.fullscreenDialog = true;
        compare(testCase.buttonsIn(bar), 2);
        verify(!back.visible);
    }

    // Tab goes from the automatic button to the actions, also when it came after them
    function test_automaticButtonIsFirst() {
        const stage = createStage(Theme.IOS);
        const bar = stage.bar;
        const action = testCase.createIconButton("search");
        bar.actions = [action];
        bar.canPop = true;
        stage.before.forceActiveFocus();
        testCase.tabTo(bar.leadingItem);
        verify(bar.leadingItem.activeFocus);
        verify(!action.activeFocus);
        testCase.tabTo(action);
        verify(action.activeFocus);
    }

    function test_actionWithALateSize_data(): var {
        return [
            {
                tag: "before the row is laid out",
                wait: false
            },
            {
                tag: "after it",
                wait: true
            }
        ];
    }

    // An action that gets its size only when the bar has been made, a row of an app's own for
    // example, is shown and takes a press
    function test_actionWithALateSize(data: var) {
        const stage = createTemporaryObject(lateComponent, testCase.parent) as LateStage;
        verify(stage);
        const late = stage.late;
        compare(late.width, 0);
        if (data.wait)
            wait(50);
        late.implicitWidth = 48;
        late.implicitHeight = 48;
        tryVerify(() => rectOf(late, stage.bar).x === 360 - 48);
        mouseClick(late);
        compare(stage.taps, 1);
    }

    // A title that takes all the room it gets leaves the button before it its presses, the
    // automatic one and an app's own
    function test_pressBesideAWideTitle() {
        const stage = createStage(Theme.Android);
        const bar = stage.bar;
        const title = createTemporaryObject(wideTitleComponent, testCase) as WideTitle;
        bar.titleContent = title;
        bar.canPop = true;
        tryVerify(() => bar.leadingItem !== null && bar.leadingItem.width > 0);
        let asked = 0;
        bar.backRequested.connect(() => ++asked);
        mouseClick(bar, 28, 28);
        compare(asked, 1);
        mouseClick(bar, 200, 28);
        compare(asked, 1);
        compare(title.taps, 1);

        const own = createIconButton("menu");
        let clicks = 0;
        own.clicked.connect(() => ++clicks);
        bar.leading = own;
        mouseClick(bar, 28, 28);
        compare(clicks, 1);
        compare(title.taps, 1);
    }

    // The order of the row is that of actions, whatever was there before
    function test_orderOfActions() {
        const bar = createStage(Theme.Android).bar;
        const a = createIconButton("search");
        const b = createIconButton("check");
        const c = createIconButton("close");
        const orders = [[b, c], [a, b, c], [c, a, b], [a, c], [b], [a, b, c], [c, b, a], []];
        for (const order of orders) {
            bar.actions = order;
            const shown = [a, b, c].filter(item => item.parent === bar.actionsItem && item.parent !== null);
            compare(shown.length, order.length);
            for (let i = 0; i < order.length; ++i)
                tryVerify(() => rectOf(order[i], bar).x === 360 - 48 * (order.length - i), 1000, "at " + i + " of " + order.length);
        }
    }

    // BackButtonIcon (action_buttons.dart:138-147): arrow_back on Android, Fuchsia, Linux
    // and Windows, arrow_back_ios_new_rounded on iOS and macOS
    function test_backIcon_data(): var {
        return [
            {
                tag: "android",
                platform: Theme.Android,
                icon: "arrow_back"
            },
            {
                tag: "fuchsia",
                platform: Theme.Fuchsia,
                icon: "arrow_back"
            },
            {
                tag: "linux",
                platform: Theme.Linux,
                icon: "arrow_back"
            },
            {
                tag: "windows",
                platform: Theme.Windows,
                icon: "arrow_back"
            },
            {
                tag: "ios",
                platform: Theme.IOS,
                icon: "arrow_back_ios_new_rounded"
            },
            {
                tag: "macos",
                platform: Theme.MacOS,
                icon: "arrow_back_ios_new_rounded"
            }
        ];
    }

    function test_backIcon(data: var) {
        const stage = createStage(data.platform);
        const bar = stage.bar;
        bar.canPop = true;
        const back = bar.leadingItem as BackButton;
        verify(back);
        compare(back.icon.name, data.icon);
        compare(back.iconSize, 24);
        compare(stage.ownBack.icon.name, data.icon);
    }

    // A fullscreen dialog has a close button (app_bar.dart:949, 1040) with the icon close
    // (action_buttons.dart:228)
    function test_closeButton() {
        const stage = createStage(Theme.IOS);
        const bar = stage.bar;
        bar.canPop = true;
        bar.fullscreenDialog = true;
        const close = bar.leadingItem as CloseButton;
        verify(close);
        verify(close.visible);
        compare(close.icon.name, "close");
        compare(rectOf(close, bar).x, 4);
        bar.fullscreenDialog = false;
        verify(bar.leadingItem as BackButton);
        verify(!close.visible);
    }

    // The automatic button asks for the way back (the source's Navigator.maybePop,
    // action_buttons.dart:197, 266): a click, Space, Return and Enter
    // The automatic back button goes away without an error: the leading slot's place reads
    // the leading item, which is null once canPop turns false
    function test_backButtonGoes() {
        failOnWarning(/TypeError/);
        const stage = createStage(Theme.IOS);
        const bar = stage.bar;
        bar.canPop = true;
        verify(bar.leadingItem !== null);
        bar.canPop = false;
        compare(bar.leadingItem, null);
        bar.canPop = true;
        bar.fullscreenDialog = true;
        bar.canPop = false;
        compare(bar.leadingItem, null);
    }

    function test_backRequested() {
        const stage = createStage(Theme.IOS);
        const bar = stage.bar;
        backSpy.target = bar;
        backSpy.clear();
        bar.canPop = true;
        const back = bar.leadingItem as BackButton;
        mouseClick(back);
        compare(backSpy.count, 1);

        stage.before.forceActiveFocus();
        testCase.tabTo(back);
        verify(back.activeFocus);
        keyClick(Qt.Key_Space);
        compare(backSpy.count, 2);
        keyClick(Qt.Key_Return);
        compare(backSpy.count, 3);
        keyClick(Qt.Key_Enter);
        compare(backSpy.count, 4);

        bar.fullscreenDialog = true;
        mouseClick(bar.leadingItem);
        compare(backSpy.count, 5);
    }

    // The icon colors (app_bar.dart:984-996, 1163-1166, 1184-1186): leading onSurface
    // (generated/app_bar_defaults_m3.g.dart:37), actions onSurfaceVariant (:40), both 24;
    // a PopupMenuButton takes the actions' color (popup_menu.dart:1831); an icon button's
    // own color wins (icon_button.dart:1190-1205: the theme's style is below the widget's)
    function test_iconColors() {
        const stage = createStage(Theme.IOS);
        const bar = stage.bar;
        const scheme = stage.Theme.colorScheme;
        const search = testCase.createIconButton("search");
        const red = testCase.createIconButton("delete");
        red.color = "#ff0000";
        const menu = testCase.createPopupMenuButton();
        verify(Qt.colorEqual(menu.color, "#dd000000"));
        bar.actions = [search, red, menu];
        bar.canPop = true;
        verify(Qt.colorEqual(search.color, scheme.onSurfaceVariant));
        verify(Qt.colorEqual(menu.color, scheme.onSurfaceVariant), menu.color);
        verify(Qt.colorEqual(red.color, "#ff0000"));
        compare(search.iconSize, 24);
        verify(Qt.colorEqual((bar.leadingItem as IconButton).color, scheme.onSurface));

        // an app's leading back button
        const own = stage.ownBack;
        verify(Qt.colorEqual(own.color, scheme.onSurfaceVariant));
        bar.leading = own;
        verify(Qt.colorEqual(own.color, scheme.onSurface));

        // an app's foregroundColor reaches the title, the leading and the actions
        // (app_bar.dart:972-973, 987, 989-995)
        bar.title = "Settings";
        bar.foregroundColor = "#0000ff";
        verify(Qt.colorEqual((bar.titleItem as Label).color, "#0000ff"));
        verify(Qt.colorEqual(own.color, "#0000ff"));
        verify(Qt.colorEqual(search.color, "#0000ff"));
        verify(Qt.colorEqual(menu.color, "#0000ff"));
        verify(Qt.colorEqual(red.color, "#ff0000"));
    }

    // The colors follow the theme
    function test_dark() {
        const stage = createStage(Theme.IOS);
        const bar = stage.bar;
        const search = testCase.createIconButton("search");
        bar.actions = [search];
        bar.canPop = true;
        bar.title = "Settings";
        stage.Theme.brightness = Theme.Dark;
        const scheme = stage.Theme.colorScheme;
        verify(Qt.colorEqual((bar.background as Rectangle).color, scheme.surface));
        verify(Qt.colorEqual((bar.titleItem as Label).color, scheme.onSurface));
        verify(Qt.colorEqual((bar.leadingItem as IconButton).color, scheme.onSurface));
        verify(Qt.colorEqual(search.color, scheme.onSurfaceVariant));
    }

    // The actions: a row at the end, in the vertical middle (app_bar.dart:1129-1138,
    // navigation_toolbar.dart:118-128), with no padding (generated/app_bar_defaults_m3.g.dart:
    // 52); their order is the list's
    function test_actions() {
        const stage = createStage(Theme.MacOS);
        const bar = stage.bar;
        compare(bar.actionsItem, null);
        const first = testCase.createIconButton("search");
        const second = testCase.createIconButton("delete");
        bar.actions = [first, second];
        verify(bar.actionsItem);
        waitForItemPolished(bar.actionsItem);
        // 40 wide on the desktop, which pads no tap target
        compare(first.width, 40);
        compare(rectOf(bar.actionsItem, bar).x, 360 - 80);
        compare(rectOf(first, bar).x, 280);
        compare(rectOf(second, bar).x, 320);
        compare(rectOf(first, bar).y, 8);
        compare(rectOf(second, bar).y, 8);
        // a taller action keeps the others in the middle
        second.implicitHeight = 48;
        waitForItemPolished(bar.actionsItem);
        compare(rectOf(first, bar).y, 8);
        compare(rectOf(second, bar).y, 4);

        bar.actions = [second];
        waitForItemPolished(bar.actionsItem);
        compare(rectOf(second, bar).x, 320);
        verify(first.parent !== second.parent);
        bar.actions = [];
        compare(bar.actionsItem, null);
    }

    // Right to left: leading at the right, the actions at the left, the title 16 left of
    // the leading slot (navigation_toolbar.dart:111-114, 121-124, 152-155)
    function test_mirrored() {
        const stage = createStage(Theme.Android);
        const bar = stage.bar;
        bar.LayoutMirroring.enabled = true;
        const first = testCase.createIconButton("search");
        const second = testCase.createIconButton("delete");
        bar.actions = [first, second];
        bar.canPop = true;
        bar.titleContent = testCase.createTitleBox(100);
        waitForItemPolished(bar.actionsItem);
        verify(bar.mirrored);
        compare(rectOf(bar.leadingItem, bar).x, 360 - 56 + 4);
        compare(rectOf(bar.actionsItem, bar).x, 0);
        // the first action is the one nearest to the title
        compare(rectOf(first, bar).x, 48);
        compare(rectOf(second, bar).x, 0);
        compare(rectOf(bar.titleItem, bar).x, 360 - 72 - 100);
        // the back arrow points the other way
        verify((bar.leadingItem as IconButton).mirrored);

        // centered, moved away from the actions at the left
        bar.centerTitle = true;
        bar.titleContent.implicitWidth = 170;
        // (360 - 170) / 2 = 95 from the right edge; 95 + 170 > 360 - 96:
        // 360 - 96 - 170 - 16 = 78 from the right edge
        compare(rectOf(bar.titleItem, bar).x, 360 - 78 - 170);
    }

    // Insets of the safe area, on the window's content item
    function setInsets(item: Item, left: real, top: real, right: real, bottom: real) {
        item.SafeArea.additionalMargins.left = left;
        item.SafeArea.additionalMargins.top = top;
        item.SafeArea.additionalMargins.right = right;
        item.SafeArea.additionalMargins.bottom = bottom;
    }

    // SafeArea(bottom: false) while primary (app_bar.dart:1216-1218): the bar reaches
    // under the top inset and its toolbar starts below it; the start and end insets move
    // the toolbar's content as well
    function test_safeArea() {
        const stage = createStage(Theme.IOS);
        const bar = stage.bar;
        bar.titleContent = testCase.createTitleBox(100);
        bar.canPop = true;
        const root = testCase.Window.contentItem;
        try {
            setInsets(root, 0, 24, 0, 0);
            checkTopInset(bar);
        } finally {
            setInsets(root, 0, 0, 0, 0);
        }
        compare(bar.topPadding, 0);
    }

    function checkTopInset(bar: AppBar) {
        compare(bar.topPadding, 24);
        compare(bar.height, 80);
        compare(bar.background.height, 80);
        compare(rectOf(bar.leadingItem, bar).y, 24 + 4);
        compare(rectOf(bar.titleItem, bar).y, 24 + 18);
        compare(bar.bottomPadding, 0);

        bar.primary = false;
        compare(bar.topPadding, 0);
        compare(bar.height, 56);
        compare(rectOf(bar.titleItem, bar).y, 18);
        bar.primary = true;
    }

    // The insets are the window's wherever the bar is at the moment, as those of the
    // source's MediaQuery: the bar of a page that slides in has its height and its title at
    // their places from the start
    function test_safeAreaOfAPageThatSlidesIn() {
        const root = testCase.Window.contentItem;
        const page = createTemporaryObject(pageComponent, root) as SlidingPage;
        verify(page);
        const bar = page.bar;
        try {
            setInsets(root, 20, 24, 10, 0);
            for (const place of [Qt.point(0, 300), Qt.point(0, 100), Qt.point(0, 10), Qt.point(360, 0), Qt.point(90, 0), Qt.point(5, 0), Qt.point(0, 0)]) {
                page.x = place.x;
                page.y = place.y;
                compare(bar.topPadding, 24, "top at " + place);
                compare(bar.leftPadding, 20, "left at " + place);
                compare(bar.rightPadding, 10, "right at " + place);
                compare(bar.height, 80, "height at " + place);
                compare(rectOf(bar.titleItem, bar).x, 20 + 16, "title at " + place);
            }
        } finally {
            setInsets(root, 0, 0, 0, 0);
        }
    }

    component SlidingPage: Item {
        id: slidingPage

        property alias bar: pageBar

        width: 360
        height: 400

        AppBar {
            id: pageBar

            width: slidingPage.width
            title: "Title"
            centerTitle: false
        }
    }

    component WideTitle: Item {
        id: wideTitle

        property int taps: 0

        implicitWidth: 2000
        implicitHeight: 56

        MouseArea {
            anchors.fill: parent
            onClicked: ++wideTitle.taps
        }
    }

    Component {
        id: wideTitleComponent

        WideTitle {}
    }

    component LateStage: Item {
        id: lateStage

        property alias bar: lateBar
        property alias late: lateItem
        property int taps: 0

        width: 360
        height: 400

        AppBar {
            id: lateBar

            width: parent.width

            Item {
                id: lateItem

                width: lateItem.implicitWidth
                height: lateItem.implicitHeight

                MouseArea {
                    anchors.fill: parent
                    onClicked: ++lateStage.taps
                }
            }
        }
    }

    Component {
        id: tallActionComponent

        TallAction {}
    }

    Component {
        id: lateComponent

        LateStage {}
    }

    // An action higher than a low toolbar, which counts its presses
    component TallAction: Rectangle {
        id: tallAction

        property int presses: 0

        width: 30
        height: 60
        color: "#ff0000"

        MouseArea {
            anchors.fill: parent
            onClicked: tallAction.presses += 1
        }
    }

    component Stage: FocusScope {
        id: stage

        property alias bar: bar
        property alias before: before
        property alias list: list
        property alias ownLeading: ownLeading
        property alias ownBack: ownBack

        width: 360
        height: 400

        Rectangle {
            anchors.fill: parent
            color: stage.Theme.colorScheme.surface
        }

        // takes the focus before the Tab key moves it on
        Rectangle {
            id: before

            y: 300
            width: 20
            height: 20
            activeFocusOnTab: true
        }

        Item {
            anchors.fill: parent

            AppBar {
                id: bar

                width: parent.width
            }
        }

        ListView {
            id: list

            y: 100
            width: 360
            height: 150
            model: 40
            delegate: Rectangle {
                required property int index

                width: 360
                height: 40
            }
        }

        Rectangle {
            id: ownLeading

            visible: false
            implicitWidth: 20
            implicitHeight: 20
        }

        BackButton {
            id: ownBack

            visible: false
        }
    }

    Component {
        id: pageComponent

        SlidingPage {}
    }

    Component {
        id: stageComponent

        Stage {}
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
        id: titleBoxComponent

        Item {
            implicitHeight: 20
        }
    }

    SignalSpy {
        id: backSpy

        signalName: "backRequested"
    }
}
