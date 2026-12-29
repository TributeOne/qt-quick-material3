// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T
import QtTest
import Material3

// SearchAnchor (search_anchor.dart: SearchAnchor, SearchAnchor.bar and the view they open, with
// generated/search_view_defaults_m3.g.dart; compose material3: SearchBar.kt): what opens the view
// and what closes it; its size, place, colors and parts in both forms and both levels; the text
// and the focus of bar and view; the suggestions, later ones too; the leading and trailing items;
// a window that changes, the keyboard and the safe area; the page around it: a dialog, a second
// anchor, a field that had the focus. Its way at moments is in tst_searchanchormotion.cpp, its numbers in
// tst_searchviewmotion.cpp, what assistive technology is told in
// tst_searchanchoraccessible.cpp.
//
// The window is 640 x 600, so that a docked view is 400 high.
TestCase {
    id: testCase

    component Stage: Rectangle {
        id: stage

        property var asked: []
        property int accepted: 0
        property int edited: 0
        property int opened: 0
        property int closed: 0
        readonly property alias anchor: anchor
        readonly property alias other: other

        function find(text: string): var {
            stage.asked.push(text);
            return ["apple", "apricot", "banana"].filter(fruit => fruit.includes(text));
        }

        anchors.fill: parent
        color: Theme.colorScheme.surface
        Theme.fontFamily: "Roboto"
        Theme.brightness: Theme.Light
        Theme.platform: Theme.MacOS

        SearchAnchor {
            id: anchor

            x: 40
            y: 30
            width: 400
            viewHintText: "Fruit"
            suggestionsBuilder: text => stage.find(text)
            delegate: ListTile {
                required property string modelData

                width: ListView.view.width
                title: modelData
                onClicked: anchor.closeView(modelData)
            }
            onAccepted: stage.accepted += 1
            onTextEdited: stage.edited += 1
            onIsOpenChanged: {
                if (anchor.isOpen)
                    stage.opened += 1;
                else
                    stage.closed += 1;
            }
        }

        TextField {
            id: other

            x: 40
            y: 500
            width: 200
        }
    }

    component Scope: FocusScope {
        anchors.fill: parent
    }

    component IconStage: Item {
        id: iconStage

        readonly property alias anchor: iconAnchor
        readonly property alias button: button
        property int clicks: 0

        anchors.fill: parent
        Theme.platform: Theme.MacOS

        SearchAnchor {
            id: iconAnchor

            x: 580
            y: 500

            IconButton {
                id: button

                icon.name: "search"
                onClicked: {
                    iconStage.clicks += 1;
                    iconAnchor.openView();
                }
            }
        }
    }

    component PlainStage: Item {
        readonly property alias anchor: plainAnchor

        anchors.fill: parent
        Theme.platform: Theme.MacOS

        SearchAnchor {
            id: plainAnchor

            x: 40
            y: 30
            width: 60
            height: 40

            Rectangle {
                implicitWidth: 60
                implicitHeight: 40
            }
        }
    }

    component DialogStage: Item {
        readonly property alias dialog: dialog
        readonly property alias anchor: innerAnchor

        anchors.fill: parent
        Theme.platform: Theme.MacOS

        Dialog {
            id: dialog

            width: 500
            height: 400

            contentItem: Item {
                SearchAnchor {
                    id: innerAnchor

                    width: 300
                    suggestions: ["one"]
                    delegate: ListTile {
                        required property string modelData

                        width: ListView.view.width
                        title: modelData
                    }
                }
            }
        }
    }

    component OwnBarStage: Item {
        readonly property alias anchor: ownBarAnchor
        readonly property alias bar: ownBar

        anchors.fill: parent
        Theme.platform: Theme.MacOS

        SearchAnchor {
            id: ownBarAnchor

            width: 400

            SearchBar {
                id: ownBar

                placeholderText: "Songs"
            }
        }
    }

    component EarlyStage: Item {
        id: early

        property real barHeight: 0
        property real viewHeight: 0
        readonly property alias anchor: earlyAnchor

        width: 640
        height: 600
        Theme.platform: Theme.MacOS

        SearchAnchor {
            id: earlyAnchor

            x: 40
            y: 30
            width: 400
        }

        Component.onCompleted: {
            earlyAnchor.openView();
            early.barHeight = earlyAnchor.height;
            early.viewHeight = earlyAnchor.viewItem.height;
        }
    }

    component PairStage: Item {
        readonly property alias first: first
        readonly property alias second: second

        anchors.fill: parent
        Theme.platform: Theme.MacOS

        SearchAnchor {
            id: first

            x: 20
            y: 20
            width: 360
        }

        SearchAnchor {
            id: second

            x: 20
            y: 120
            width: 360
        }
    }

    component LaterStage: Item {
        id: laterStage

        property var waiting: []
        readonly property alias anchor: laterAnchor

        anchors.fill: parent
        Theme.platform: Theme.MacOS

        SearchAnchor {
            id: laterAnchor

            width: 400
            suggestionsBuilder: text => new Promise((resolve, reject) => laterStage.waiting.push({
                        text: text,
                        resolve: resolve,
                        reject: reject
                    }))
            delegate: ListTile {
                required property string modelData

                width: ListView.view.width
                title: modelData
            }
        }
    }

    function initTestCase() {
        testCase.Window.window.width = 640;
        testCase.Window.window.height = 600;
        tryCompare(testCase.Window.window.contentItem, "width", 640);
        tryCompare(testCase.Window.window.contentItem, "height", 600);
    }

    function init() {
        failOnWarning(/TypeError|ReferenceError|Binding loop/);
    }

    function cleanup() {
        ViewInsets.bottom = undefined;
        setSafeArea(0, 0, 0, 0);
        if (testCase.Window.window.width !== 640 || testCase.Window.window.height !== 600)
            initTestCase();
    }

    function place(component: Component, properties: var): Item {
        const stage = createTemporaryObject(component, testCase.Window.window.contentItem, properties ?? {}) as Item;
        verify(stage);
        mouseMove(stage, 639, 1);
        return stage;
    }

    function createStage(properties: var): Stage {
        return place(stageComponent, properties) as Stage;
    }

    // Opened and at its end
    function open(anchor: SearchAnchor) {
        anchor.openView();
        verify(anchor.isOpen);
        const popup = anchor.popup;
        verify(popup);
        tryVerify(() => popup.opened);
    }

    function close(anchor: SearchAnchor) {
        anchor.closeView();
        tryCompare(anchor, "viewItem", null);
    }

    function rectOf(item: Item): rect {
        const at = item.mapToItem(null, 0, 0);
        return Qt.rect(at.x, at.y, item.width, item.height);
    }

    function listOf(anchor: SearchAnchor): ListView {
        return anchor.suggestionsItem as ListView;
    }

    // On what the views lie in
    function setSafeArea(left: real, top: real, right: real, bottom: real) {
        const overlay = testCase.T.Overlay.overlay;
        overlay.SafeArea.additionalMargins.left = left;
        overlay.SafeArea.additionalMargins.top = top;
        overlay.SafeArea.additionalMargins.right = right;
        overlay.SafeArea.additionalMargins.bottom = bottom;
    }

    function rows(count: int, name: string): var {
        return Array.from({
            length: count
        }, (value, index) => name + " " + index);
    }

    // What the overlay has below a view
    function barrierOf(anchor: SearchAnchor): DialogBarrier {
        const overlay = testCase.T.Overlay.overlay;
        for (let i = 0; i < overlay.children.length; ++i) {
            const child = overlay.children[i] as DialogBarrier;
            if (child && child.dialog === anchor.popup)
                return child;
        }
        return null;
    }

    function type(text: string) {
        for (const letter of text)
            keyClick(letter);
    }

    function test_anchor() {
        const stage = createStage();
        const bar = stage.anchor.barItem;
        verify(bar);
        // 1423-1441: a search icon, a padding of 16, the hint of the view
        compare((bar.leading as Icon).name, "search");
        compare(bar.barPadding, 16);
        compare(bar.placeholderText, "Fruit");
        compare(stage.anchor.implicitHeight, 56);
        compare(rectOf(bar), Qt.rect(40, 30, 400, 56));
        verify(!stage.anchor.isOpen);
        // nothing of the view before it opens
        compare(stage.anchor.viewItem, null);
        compare(stage.anchor.headerItem, null);
        compare(stage.anchor.popup, null);
        compare(stage.asked, []);
    }

    // 841-893, D 21-46
    function test_docked() {
        const stage = createStage();
        open(stage.anchor);
        compare(stage.opened, 1);
        fuzzyCompareRect(rectOf(stage.anchor.viewItem), Qt.rect(40, 30, 400, 400));
        const header = stage.anchor.headerItem as SearchBar;
        fuzzyCompareRect(rectOf(header), Qt.rect(40, 30, 400, 56));
        fuzzyCompareRect(rectOf(stage.anchor.dividerItem), Qt.rect(40, 86, 400, 1));
        fuzzyCompareRect(rectOf(stage.anchor.suggestionsItem), Qt.rect(40, 87, 400, 343));
        compare(header.placeholderText, "Fruit");
        compare(header.color, stage.Theme.colorScheme.onSurface);
        compare(header.placeholderTextColor, stage.Theme.colorScheme.onSurfaceVariant);
        compare(stage.anchor.viewBackgroundColor, stage.Theme.colorScheme.surfaceContainerHigh);
        compare(stage.anchor.viewElevation, 6);
        compare(stage.anchor.viewRadius, 28);
        compare(stage.anchor.dividerColor, stage.Theme.colorScheme.outline);
        compare(stage.anchor.barItem.parent.opacity, 0);
        close(stage.anchor);
        compare(stage.closed, 1);
        tryCompare(stage.anchor.barItem.parent, "opacity", 1);
    }

    function fuzzyCompareRect(actual: rect, expected: rect) {
        for (const key of ["x", "y", "width", "height"])
            fuzzyCompare(actual[key], expected[key], 1e-6, key + " of " + actual);
    }

    // D 18, 32
    function test_fullScreen_data(): var {
        return [
            {
                tag: "iOS",
                platform: Theme.IOS,
                full: true
            },
            {
                tag: "Android",
                platform: Theme.Android,
                full: true
            },
            {
                tag: "Fuchsia",
                platform: Theme.Fuchsia,
                full: true
            },
            {
                tag: "macOS",
                platform: Theme.MacOS,
                full: false
            },
            {
                tag: "Linux",
                platform: Theme.Linux,
                full: false
            },
            {
                tag: "Windows",
                platform: Theme.Windows,
                full: false
            }
        ];
    }

    function test_fullScreen(data: var) {
        const stage = createStage();
        stage.Theme.platform = data.platform;
        compare(stage.anchor.isFullScreen, data.full);
        open(stage.anchor);
        if (data.full) {
            fuzzyCompareRect(rectOf(stage.anchor.viewItem), Qt.rect(0, 0, 640, 600));
            fuzzyCompareRect(rectOf(stage.anchor.headerItem), Qt.rect(0, 0, 640, 72));
            fuzzyCompareRect(rectOf(stage.anchor.dividerItem), Qt.rect(0, 72, 640, 1));
            compare(stage.anchor.viewRadius, 0);
        } else {
            compare(stage.anchor.viewItem.width, 400);
        }
    }

    // The hint of a bar of the app's is the view's too (1394)
    function test_ownBar() {
        const stage = place(ownBarStageComponent) as OwnBarStage;
        compare(stage.anchor.barItem, stage.bar);
        compare(stage.anchor.viewHintText, "Songs");
        open(stage.anchor);
        compare((stage.anchor.headerItem as SearchBar).placeholderText, "Songs");
    }

    // A bar whose background is the app's, and one that goes while it is pressed, by its own tap or
    // not: no press of theirs writes an error, which fails the run
    function test_pressesOfABar() {
        const bar = place(backgroundBarComponent) as SearchBar;
        mouseClick(bar, 100, 5);
        verify(bar.activeFocus);
        mousePress(bar, 100, 5);
        mouseMove(bar, 100, 300);
        mouseRelease(bar, 100, 300);
        const pressed = place(plainBarComponent) as SearchBar;
        mousePress(pressed, 100, 5);
        pressed.destroy();
        wait(50);
        mouseRelease(testCase, 100, 5);
        const tapped = place(plainBarComponent) as SearchBar;
        tapped.tapped.connect(() => tapped.destroy());
        mouseClick(tapped, 100, 5);
        wait(50);
    }

    // 795-796: opened while the page is created, before the anchor's own completion, the way begins
    // with the rectangle of the bar all the same
    function test_openedAtCreation() {
        const stage = place(earlyStageComponent) as EarlyStage;
        verify(stage.anchor.isOpen);
        compare(stage.barHeight, 56);
        fuzzyCompare(stage.viewHeight, 56, 1e-6);
        const popup = stage.anchor.popup;
        tryVerify(() => popup.opened);
        fuzzyCompareRect(rectOf(stage.anchor.viewItem), Qt.rect(40, 30, 400, 400));
    }

    // An anchor near the corner of the window: the view is at least 360 wide and moved into it
    function test_icon() {
        const stage = place(iconStageComponent) as IconStage;
        const anchor = stage.anchor;
        compare(anchor.barItem, null);
        compare(anchor.implicitWidth, stage.button.implicitWidth);
        mouseClick(stage.button);
        compare(stage.clicks, 1);
        verify(anchor.isOpen);
        const popup = anchor.popup;
        tryVerify(() => popup.opened);
        fuzzyCompareRect(rectOf(anchor.viewItem), Qt.rect(280, 200, 360, 400));
        compare(stage.clicks, 1);
    }

    // 678-680: a tap that the child does not take
    function test_tapOpens_data(): var {
        return [
            {
                tag: "enabled",
                handling: true
            },
            {
                tag: "enableTapHandling false",
                handling: false
            }
        ];
    }

    function test_tapOpens(data: var) {
        const plain = place(plainStageComponent) as PlainStage;
        plain.anchor.enableTapHandling = data.handling;
        mouseClick(plain.anchor);
        compare(plain.anchor.isOpen, data.handling);
        if (data.handling)
            close(plain.anchor);
        const stage = createStage();
        stage.anchor.enableTapHandling = data.handling;
        mouseClick(stage.anchor.barItem);
        if (data.handling) {
            tryVerify(() => stage.anchor.isOpen);
            tryVerify(() => stage.anchor.headerItem.activeFocus);
        } else {
            wait(50);
            verify(!stage.anchor.isOpen);
            verify(stage.anchor.barItem.activeFocus);
        }
    }

    // 1411-1413: typing into the bar opens the view, with the cursor behind the letter
    function test_typingOpens() {
        const stage = createStage();
        stage.anchor.barItem.forceActiveFocus(Qt.TabFocusReason);
        verify(!stage.anchor.isOpen);
        type("a");
        verify(stage.anchor.isOpen);
        const header = stage.anchor.headerItem as SearchBar;
        verify(header.activeFocus);
        compare(header.text, "a");
        type("p");
        compare(stage.anchor.text, "ap");
        compare(stage.anchor.barItem.text, "ap");
        compare(stage.edited, 1);
        compare(stage.asked, ["a", "ap"]);
        tryCompare(listOf(stage.anchor), "count", 2);
    }

    // The key that opens the view and those right after it go where the cursor of the bar was
    function test_typesOn_data() {
        return [
            {
                tag: "at the end",
                text: "ba",
                from: 2,
                to: 2,
                result: "baxyz"
            },
            {
                tag: "in the middle",
                text: "bn",
                from: 1,
                to: 1,
                result: "bxyzn"
            },
            {
                tag: "at the start",
                text: "an",
                from: 0,
                to: 0,
                result: "xyzan"
            },
            {
                tag: "over a selection",
                text: "banana",
                from: 1,
                to: 4,
                result: "bxyzna"
            },
            {
                tag: "over a selection made backwards",
                text: "banana",
                from: 4,
                to: 1,
                result: "bxyzna"
            },
            {
                tag: "over all",
                text: "banana",
                from: 0,
                to: 6,
                result: "xyz"
            }
        ];
    }

    function test_typesOn(data: var) {
        const stage = createStage();
        const anchor = stage.anchor;
        const bar = anchor.barItem;
        anchor.text = data.text;
        bar.forceActiveFocus(Qt.MouseFocusReason);
        bar.cursorPosition = data.from;
        bar.moveCursorSelection(data.to, TextInput.SelectCharacters);
        for (const letter of "xyz")
            type(letter);
        verify(anchor.isOpen);
        const header = anchor.headerItem as SearchBar;
        compare(header.text, data.result);
        compare(header.selectedText, "");
        compare(header.cursorPosition, data.result.indexOf("z") + 1);
        compare(anchor.text, data.result);
        compare(bar.text, data.result);
    }

    function test_text() {
        const stage = createStage();
        const anchor = stage.anchor;
        anchor.text = "ban";
        compare(anchor.barItem.text, "ban");
        open(anchor);
        const header = anchor.headerItem as SearchBar;
        compare(header.text, "ban");
        // 1267, flutter 3.47.9: widgets/editable_text.dart:3364-3371, 4963-4979: a field that takes
        // the focus by itself selects nothing, on the desktops neither
        compare(header.selectedText, "");
        compare(header.cursorPosition, 3);
        compare(stage.asked, ["ban"]);
        compare(listOf(anchor).count, 1);
        anchor.text = "apr";
        compare(header.text, "apr");
        // set by the app while it has the focus: selected in the source, on purpose not here, see
        // test_textIsSet
        compare(header.selectedText, "");
        compare(header.cursorPosition, 3);
        compare(stage.edited, 0);
        compare(anchor.currentSuggestions, ["apricot"]);
        anchor.closeView("apple");
        compare(anchor.text, "apple");
        compare(anchor.barItem.text, "apple");
        verify(!anchor.isOpen);
        tryCompare(anchor, "viewItem", null);
        // 646-651: also while it is closed
        anchor.closeView("banana");
        compare(anchor.text, "banana");
        compare(stage.closed, 1);
    }

    function test_selection_data() {
        return [
            {
                tag: "forwards",
                from: 1,
                to: 3
            },
            {
                tag: "backwards",
                from: 3,
                to: 1
            },
            {
                tag: "a cursor",
                from: 2,
                to: 2
            }
        ];
    }

    // The bar and the header of the source have one controller, and with it one selection: on the
    // way open and, whatever closes the view, on the way back
    function test_selection(data: var) {
        const stage = createStage();
        const anchor = stage.anchor;
        const bar = anchor.barItem;
        const select = field => {
            field.cursorPosition = data.from;
            field.moveCursorSelection(data.to, TextInput.SelectCharacters);
        };
        const check = field => {
            compare(field.selectionStart, Math.min(data.from, data.to));
            compare(field.selectionEnd, Math.max(data.from, data.to));
            compare(field.cursorPosition, data.to);
        };
        anchor.text = "banana";
        bar.forceActiveFocus();
        select(bar);
        open(anchor);
        const header = anchor.headerItem as SearchBar;
        verify(header.activeFocus);
        check(header);
        // it goes on from the end the cursor is at
        keyClick(Qt.Key_Left, Qt.ShiftModifier);
        compare(header.cursorPosition, data.to - 1);
        compare(header.selectionStart, Math.min(data.from, data.to - 1));
        compare(header.selectionEnd, Math.max(data.from, data.to - 1));
        header.cursorPosition = 6;
        close(anchor);
        tryCompare(anchor, "viewItem", null);
        compare(bar.cursorPosition, 6);
        compare(bar.selectedText, "");
        open(anchor);
        compare((anchor.headerItem as SearchBar).cursorPosition, 6);
        select(anchor.headerItem);
        close(anchor);
        tryCompare(anchor, "viewItem", null);
        check(bar);
    }

    function test_tapInAFocusScope_data(): var {
        return [0, 1, 2].map(scopes => ({
                    tag: `${scopes} focus scopes`,
                    scopes: scopes
                }));
    }

    // In a page with a focus scope of its own, such as one in a StackView: Item.forceActiveFocus()
    // goes through the scopes one after the other and tells after each (6.11.3:
    // qquickitem.cpp:5057-5070). Bar and header get the focus and lose it once
    function test_tapInAFocusScope(data: var) {
        const stage = createStage();
        const anchor = stage.anchor;
        for (let i = 0; i < data.scopes; ++i)
            anchor.parent = createTemporaryObject(scopeComponent, anchor.parent) as Item;
        const bar = anchor.barItem;
        anchor.text = "banana";
        const heard = {
            bar: [],
            header: []
        };
        bar.activeFocusChanged.connect(() => heard.bar.push(bar.activeFocus));
        anchor.headerItemChanged.connect(() => {
            const header = anchor.headerItem;
            header?.activeFocusChanged.connect(() => heard.header.push(header.activeFocus));
        });
        mouseClick(bar);
        tryVerify(() => anchor.popup?.opened ?? false);
        const header = anchor.headerItem as SearchBar;
        verify(header.activeFocus);
        verify(header.cursorVisible);
        compare(header.text, "banana");
        compare(header.cursorPosition, bar.cursorPosition);
        compare(heard.bar, [true, false]);
        compare(heard.header, [true]);
        header.cursorPosition = 3;
        header.moveCursorSelection(1, TextInput.SelectCharacters);
        // a second call finds it open and changes nothing
        anchor.openView();
        verify(anchor.isOpen);
        compare(header.selectedText, "an");
        compare(header.cursorPosition, 1);
        compare(heard.header, [true]);
        close(anchor);
        compare(stage.opened, 1);
        compare(stage.closed, 1);
        compare(bar.selectionStart, 1);
        compare(bar.selectionEnd, 3);
        compare(bar.cursorPosition, 1);
        verify(!bar.activeFocus);
        compare(heard.bar, [true, false]);
        compare(heard.header, [true, false]);
    }

    function test_tabInAFocusScope_data(): var {
        return testCase.test_tapInAFocusScope_data();
    }

    // The bar has the focus from its stop of the Tab key, which hands it on
    function test_tabInAFocusScope(data: var) {
        const stage = createStage();
        const anchor = stage.anchor;
        let around = stage as Item;
        for (let i = 0; i < data.scopes; ++i)
            around = createTemporaryObject(scopeComponent, around) as Item;
        // behind the other field in the chain, with a scope and without
        anchor.parent = null;
        anchor.parent = around;
        const bar = anchor.barItem;
        anchor.text = "banana";
        stage.other.forceActiveFocus();
        const heard = [];
        bar.activeFocusChanged.connect(() => heard.push(bar.activeFocus));
        keyClick(Qt.Key_Tab);
        verify(bar.activeFocus);
        verify(bar.cursorVisible);
        verify(!anchor.isOpen);
        compare(bar.selectedText, "banana");
        compare(heard, [true]);
    }

    function test_textIsSet_data() {
        const rows = [];
        for (const desktop of [true, false]) {
            for (const way of ["a choice", "the same choice", "while it is open", "while it closes", "a choice while it is closed", "while it is closed"])
                rows.push({
                    tag: way + (desktop ? ", macOS" : ", Android"),
                    way: way,
                    platform: desktop ? Theme.MacOS : Theme.Android,
                    // only a field that has the focus takes the whole text
                    selected: desktop && ["a choice", "the same choice"].includes(way)
                });
        }
        return rows;
    }

    // search_anchor.dart:646-651, flutter 3.47.9: widgets/editable_text.dart:4918-4927, 4961-4980,
    // 2116-2128: a text that is set while the field has the focus is selected on the desktops. On
    // purpose only the one of closeView() here: a text set by a binding in the middle of typing
    // would be replaced by the next key (docs/known-differences.md)
    function test_textIsSet(data: var) {
        const stage = createStage();
        const anchor = stage.anchor;
        const bar = anchor.barItem;
        stage.Theme.platform = data.platform;
        const text = data.way === "the same choice" ? "ban" : "apple";
        const check = (field, selected) => {
            compare(field.text, text);
            compare(field.selectedText, selected ? text : "");
            compare(field.cursorPosition, text.length);
        };
        anchor.text = "ban";
        if (data.way === "a choice while it is closed") {
            anchor.closeView(text);
        } else if (data.way === "while it is closed") {
            anchor.text = text;
        } else {
            open(anchor);
            if (data.way === "while it is open") {
                anchor.text = text;
                check(anchor.headerItem, data.selected);
                close(anchor);
            } else if (data.way === "while it closes") {
                anchor.closeView();
                anchor.text = text;
            } else {
                anchor.closeView(text);
            }
            tryCompare(anchor, "viewItem", null);
        }
        check(bar, data.selected);
        open(anchor);
        check(anchor.headerItem, data.selected);
    }

    // On a phone the cursor is behind the text
    function test_textOnAPhone() {
        const stage = createStage();
        stage.Theme.platform = Theme.Android;
        stage.anchor.text = "ban";
        open(stage.anchor);
        const header = stage.anchor.headerItem as SearchBar;
        compare(header.selectedText, "");
        compare(header.cursorPosition, 3);
    }

    // 1150-1167
    function test_headerButtons() {
        const stage = createStage();
        const anchor = stage.anchor;
        open(anchor);
        const header = anchor.headerItem as SearchBar;
        const back = header.leading as BackButton;
        verify(back);
        compare(header.trailing.length, 0);
        type("a");
        compare(header.trailing.length, 1);
        const clear = header.trailing[0] as IconButton;
        compare(clear.icon.name, "close");
        compare(clear.tooltip, "Clear text");
        mouseClick(clear);
        compare(anchor.text, "");
        compare(header.trailing.length, 0);
        verify(anchor.isOpen);
        verify(header.activeFocus);
        compare(stage.asked, ["", "a", ""]);
        mouseClick(back);
        verify(!anchor.isOpen);
        tryCompare(anchor, "viewItem", null);
    }

    function test_ownHeaderItems() {
        const stage = createStage();
        const leading = createTemporaryObject(iconComponent, testCase) as Icon;
        const trailing = createTemporaryObject(iconComponent, testCase) as Icon;
        stage.anchor.viewLeading = leading;
        stage.anchor.viewTrailing = [trailing];
        open(stage.anchor);
        const header = stage.anchor.headerItem as SearchBar;
        compare(header.leading, leading);
        compare(header.trailing.length, 1);
        compare(header.trailing[0], trailing);
        close(stage.anchor);
        // the app's items outlive the view
        verify(leading.name !== undefined);
        open(stage.anchor);
        compare((stage.anchor.headerItem as SearchBar).leading, leading);
    }

    // Whether a cursor is painted, whatever the time of its blink: not cursorVisible, which only
    // says that the input wants one
    function cursorPainted(bar: SearchBar): bool {
        for (const child of bar.children) {
            if (child instanceof TextFieldCursor)
                return (child as TextFieldCursor).caretItem.visible;
        }
        fail("The bar has no cursor delegate");
        return false;
    }

    function test_closes_data(): var {
        return [
            {
                tag: "Escape",
                closing: stage => keyClick(Qt.Key_Escape)
            },
            {
                tag: "back key",
                closing: stage => keyClick(Qt.Key_Back)
            },
            {
                tag: "press beside it",
                closing: stage => mouseClick(stage, 600, 550)
            },
            {
                tag: "a suggestion",
                closing: stage => mouseClick((stage as Stage).anchor.suggestionsItem, 50, 20),
                text: "apple"
            }
        ];
    }

    function test_closes(data: var) {
        const stage = createStage();
        stage.anchor.barItem.forceActiveFocus();
        verify(stage.anchor.barItem.activeFocus);
        open(stage.anchor);
        const header = stage.anchor.headerItem as SearchBar;
        verify(cursorPainted(header));
        data.closing(stage);
        verify(!stage.anchor.isOpen);
        // flutter 3.47.9: widgets/routes.dart:1221: no cursor on the way back
        verify(!header.activeFocus);
        verify(!cursorPainted(header));
        tryCompare(stage.anchor, "viewItem", null);
        compare(stage.anchor.text, data.text ?? "");
        // 807-815: the anchor does not get the focus back
        verify(!stage.anchor.barItem.activeFocus);
        // and the bar can be used again
        mouseClick(stage.anchor.barItem);
        tryVerify(() => stage.anchor.isOpen);
    }

    function test_accepted() {
        const stage = createStage();
        stage.anchor.enableTapHandling = false;
        stage.anchor.barItem.forceActiveFocus();
        keyClick(Qt.Key_Return);
        compare(stage.accepted, 1);
        open(stage.anchor);
        keyClick(Qt.Key_Return);
        compare(stage.accepted, 2);
        verify(stage.anchor.isOpen);
    }

    // 1137-1146: an answer to an older text is dropped, and until the new one the last stays
    function test_later() {
        const stage = place(laterStageComponent) as LaterStage;
        const anchor = stage.anchor;
        open(anchor);
        compare(stage.waiting.length, 1);
        compare(listOf(anchor).count, 0);
        stage.waiting[0].resolve(["one", "two"]);
        tryCompare(listOf(anchor), "count", 2);
        type("a");
        type("b");
        compare(stage.waiting.length, 3);
        compare(listOf(anchor).count, 2);
        stage.waiting[2].resolve(["three"]);
        tryCompare(listOf(anchor), "count", 1);
        stage.waiting[1].resolve(["one", "two"]);
        wait(20);
        compare(anchor.currentSuggestions, ["three"]);
        ignoreWarning(/SearchAnchor: the suggestions were rejected: no/);
        type("c");
        stage.waiting[3].reject("no");
        wait(20);
        compare(anchor.currentSuggestions, ["three"]);
        // an answer that comes when the view has gone
        type("d");
        close(anchor);
        stage.waiting[4].resolve(["four"]);
        wait(20);
        compare(anchor.currentSuggestions, []);
        open(anchor);
        compare(stage.waiting.length, 6);
        stage.destroy();
        wait(20);
    }

    // A model of the app's in the place of the function
    function test_model() {
        const stage = createStage();
        stage.anchor.suggestionsBuilder = null;
        stage.anchor.suggestions = ["one", "two"];
        open(stage.anchor);
        compare(listOf(stage.anchor).count, 2);
        stage.anchor.suggestions = ["one"];
        compare(listOf(stage.anchor).count, 1);
    }

    function test_viewBuilder() {
        const stage = createStage();
        stage.anchor.viewBuilder = ownViewComponent;
        open(stage.anchor);
        compare(stage.anchor.suggestionsItem.objectName, "own");
        fuzzyCompareRect(rectOf(stage.anchor.suggestionsItem), Qt.rect(40, 87, 400, 343));
    }

    // 1210-1214, 1304-1307
    function test_shrinkWrap() {
        const stage = createStage();
        stage.anchor.shrinkWrap = true;
        stage.anchor.viewConstraints.minHeight = 0;
        open(stage.anchor);
        const list = listOf(stage.anchor);
        verify(list.contentHeight > 0);
        fuzzyCompare(stage.anchor.viewItem.height, 57 + list.contentHeight, 1e-6);
        type("x");
        compare(list.count, 0);
        tryCompare(stage.anchor.viewItem, "height", 56);
        verify(!stage.anchor.dividerItem.visible);
        stage.anchor.viewConstraints.minHeight = 100;
        fuzzyCompare(stage.anchor.viewItem.height, 100, 1e-6);
        verify(stage.anchor.dividerItem.visible);
    }

    function test_constraints() {
        const stage = createStage();
        stage.anchor.viewConstraints.maxWidth = 300;
        stage.anchor.viewConstraints.minWidth = 0;
        stage.anchor.viewConstraints.maxHeight = 260;
        stage.anchor.headerHeight = 48;
        stage.anchor.viewPadding = 10;
        open(stage.anchor);
        fuzzyCompareRect(rectOf(stage.anchor.viewItem), Qt.rect(50, 40, 280, 240));
        fuzzyCompareRect(rectOf(stage.anchor.headerItem), Qt.rect(50, 40, 280, 48));
    }

    // 879-892
    function test_mirrored() {
        const stage = place(iconStageComponent) as IconStage;
        stage.LayoutMirroring.enabled = true;
        stage.LayoutMirroring.childrenInherit = true;
        stage.anchor.x = 500;
        stage.anchor.y = 30;
        open(stage.anchor);
        const right = 500 + stage.anchor.width;
        fuzzyCompareRect(rectOf(stage.anchor.viewItem), Qt.rect(right - 360, 30, 360, 400));
        const back = (stage.anchor.headerItem as SearchBar).leading;
        verify(rectOf(back).x > right - 100);
    }

    // 570-577: a docked view goes, one in full screen follows
    function test_windowResized() {
        const stage = createStage();
        open(stage.anchor);
        testCase.Window.window.width = 700;
        tryVerify(() => !stage.anchor.isOpen);
        tryCompare(stage.anchor, "viewItem", null);
        stage.anchor.isFullScreen = true;
        open(stage.anchor);
        testCase.Window.window.width = 660;
        tryCompare(stage.anchor.viewItem, "width", 660);
        verify(stage.anchor.isOpen);
    }

    // The view keeps its place where the anchor moves, and closes into the new one
    function test_anchorMoves() {
        const stage = createStage();
        open(stage.anchor);
        stage.anchor.y = 60;
        waitForRendering(stage);
        tryVerify(() => Math.abs(rectOf(stage.anchor.viewItem).y - 30) < 1e-6);
        close(stage.anchor);
    }

    // 1319-1323: the keyboard lies over the end of the list
    function test_keyboard() {
        const stage = createStage();
        stage.anchor.isFullScreen = true;
        open(stage.anchor);
        ViewInsets.bottom = 250;
        compare(listOf(stage.anchor).bottomMargin, 250);
        compare(stage.anchor.viewItem.height, 600);
    }

    function test_openedWhileClosing() {
        const stage = createStage();
        open(stage.anchor);
        stage.anchor.closeView();
        const view = stage.anchor.viewItem;
        verify(view);
        stage.anchor.openView();
        verify(stage.anchor.isOpen);
        compare(stage.anchor.viewItem, view);
        const popup = stage.anchor.popup;
        tryVerify(() => popup.opened);
        fuzzyCompare(rectOf(stage.anchor.viewItem).height, 400, 1e-6);
        verify(stage.anchor.headerItem.activeFocus);
    }

    function test_disabled() {
        const stage = createStage();
        stage.anchor.enabled = false;
        mouseClick(stage.anchor.barItem);
        wait(20);
        verify(!stage.anchor.isOpen);
        // the bar shows it by itself
        compare(stage.anchor.barItem.parent.opacity, 1);
        const plain = place(plainStageComponent) as PlainStage;
        plain.anchor.enabled = false;
        tryCompare(plain.anchor.child.parent, "opacity", 0.38); // 672
        mouseClick(plain.anchor);
        verify(!plain.anchor.isOpen);
    }

    function test_destroyedWhileOpen() {
        const stage = createStage();
        open(stage.anchor);
        stage.destroy();
        wait(20);
        const second = createStage();
        second.anchor.openView();
        second.destroy();
        wait(20);
    }

    function test_theme() {
        const stage = createStage();
        stage.Theme.brightness = Theme.Dark;
        open(stage.anchor);
        compare(stage.anchor.viewItem.Theme.brightness, Theme.Dark);
        compare(stage.anchor.suggestionsItem.Theme.platform, Theme.MacOS);
        compare((stage.anchor.headerItem as SearchBar).color, stage.Theme.colorScheme.onSurface);
    }

    // compose material3: SearchBar.kt:619-658, 3519-3766
    function test_expressiveFullScreen() {
        const stage = createStage();
        stage.Theme.styleVariant = Theme.Material3Expressive;
        stage.anchor.isFullScreen = true;
        open(stage.anchor);
        fuzzyCompareRect(rectOf(stage.anchor.viewItem), Qt.rect(0, 0, 640, 600));
        compare(stage.anchor.viewBackgroundColor, stage.Theme.colorScheme.surfaceContainerLow);
        compare(stage.anchor.viewElevation, 0);
        compare(stage.anchor.dividerItem, null);
        const header = stage.anchor.headerItem as SearchBar;
        fuzzyCompareRect(rectOf(header), Qt.rect(8, 4, 624, 56));
        compare((header.background as Rectangle).color, stage.Theme.colorScheme.surfaceContainerHigh);
        fuzzyCompare(rectOf(stage.anchor.suggestionsItem).y, 68, 1e-6);
        // SearchBar.kt:283-304: the bar stays
        compare(stage.anchor.barItem.parent.opacity, 1);
        verify(header.activeFocus);
        close(stage.anchor);
    }

    // SearchBar.kt:799-838, 3366-3515
    function test_expressiveDocked() {
        const stage = createStage();
        stage.Theme.styleVariant = Theme.Material3Expressive;
        open(stage.anchor);
        const list = listOf(stage.anchor);
        const header = stage.anchor.headerItem as SearchBar;
        fuzzyCompareRect(rectOf(header), Qt.rect(40, 30, 400, 56));
        compare(stage.anchor.viewBackgroundColor, stage.Theme.colorScheme.surfaceContainerHigh);
        compare(stage.anchor.viewRadius, 12);
        compare(list.count, 3);
        fuzzyCompareRect(rectOf(stage.anchor.viewItem), Qt.rect(40, 88, 400, list.contentHeight));
        // more than there is room for: half of the window with the field
        stage.anchor.suggestionsBuilder = null;
        stage.anchor.suggestions = rows(30, "row");
        fuzzyCompareRect(rectOf(stage.anchor.viewItem), Qt.rect(40, 88, 400, 242));
        verify(list.interactive);
        // above the keyboard, with the smallest view moved up where it does not fit
        ViewInsets.bottom = 300;
        fuzzyCompareRect(rectOf(stage.anchor.viewItem), Qt.rect(40, 88, 400, 212));
        ViewInsets.bottom = 340;
        fuzzyCompareRect(rectOf(header), Qt.rect(40, 20, 400, 56));
        fuzzyCompareRect(rectOf(stage.anchor.viewItem), Qt.rect(40, 78, 400, 182));
        // as much as there is
        ViewInsets.bottom = 400;
        fuzzyCompareRect(rectOf(header), Qt.rect(40, 0, 400, 56));
        fuzzyCompareRect(rectOf(stage.anchor.viewItem), Qt.rect(40, 58, 400, 142));
        ViewInsets.bottom = undefined;
        stage.anchor.suggestions = [];
        compare(stage.anchor.viewItem.height, 0);
        mouseClick(stage, 600, 550);
        verify(!stage.anchor.isOpen);
        tryCompare(stage.anchor, "viewItem", null);
    }

    // 807-815: nor does the field that had the focus before
    function test_anotherFieldHadTheFocus() {
        const stage = createStage();
        stage.other.forceActiveFocus();
        verify(stage.other.activeFocus);
        open(stage.anchor);
        verify(stage.anchor.headerItem.activeFocus);
        type("a");
        compare(stage.other.text, "");
        compare(stage.anchor.text, "a");
        close(stage.anchor);
        verify(!stage.other.activeFocus);
        verify(!stage.anchor.barItem.activeFocus);
        keyClick("b");
        compare(stage.other.text, "");
        compare(stage.anchor.text, "a");
    }

    // The form a view opened with stays until it has closed (1168-1171), and its defaults with it
    function test_formWhileOpen_data(): var {
        const material = Theme.Material3;
        const expressive = Theme.Material3Expressive;
        return [
            {
                tag: "Material 3, docked",
                level: material,
                full: false,
                radius: 28,
                elevation: 6,
                color: "surfaceContainerHigh"
            },
            {
                tag: "Material 3, full screen",
                level: material,
                full: true,
                radius: 0,
                elevation: 6,
                color: "surfaceContainerHigh"
            },
            {
                tag: "Material 3 Expressive, docked",
                level: expressive,
                full: false,
                radius: 12,
                elevation: 0,
                color: "surfaceContainerHigh"
            },
            {
                tag: "Material 3 Expressive, full screen",
                level: expressive,
                full: true,
                radius: 0,
                elevation: 0,
                color: "surfaceContainerLow"
            }
        ];
    }

    function test_formWhileOpen(data: var) {
        const stage = createStage();
        const anchor = stage.anchor;
        const other = data.level === Theme.Material3 ? Theme.Material3Expressive : Theme.Material3;
        const look = () => {
            compare(anchor.viewRadius, data.radius);
            compare(anchor.viewElevation, data.elevation);
            compare(anchor.viewBackgroundColor, stage.Theme.colorScheme[data.color]);
        };
        stage.Theme.styleVariant = data.level;
        anchor.isFullScreen = data.full;
        open(anchor);
        const place = rectOf(anchor.viewItem);
        const divided = anchor.dividerItem !== null;
        look();
        anchor.isFullScreen = !data.full;
        look();
        fuzzyCompareRect(rectOf(anchor.viewItem), place);
        stage.Theme.styleVariant = other;
        look();
        compare(anchor.dividerItem !== null, divided);
        anchor.isFullScreen = data.full;
        look();
        // also on the way out
        anchor.closeView();
        verify(anchor.viewItem);
        look();
        tryCompare(anchor, "viewItem", null);
        compare(anchor.viewElevation, other === Theme.Material3 ? 6 : 0);
        compare(anchor.viewRadius, data.full ? 0 : other === Theme.Material3 ? 28 : 12);
    }

    // A docked view of Material 3 Expressive that does not fit below its anchor is moved up until
    // the smallest one does, as that of Material 3
    function test_expressiveNearTheEdge() {
        const stage = createStage();
        const anchor = stage.anchor;
        stage.Theme.styleVariant = Theme.Material3Expressive;
        anchor.suggestionsBuilder = null;
        anchor.suggestions = rows(30, "row");
        anchor.y = 544;
        open(anchor);
        fuzzyCompareRect(rectOf(anchor.headerItem), Qt.rect(40, 360, 400, 56));
        fuzzyCompareRect(rectOf(anchor.viewItem), Qt.rect(40, 418, 400, 182));
        anchor.suggestions = rows(1, "row");
        fuzzyCompareRect(rectOf(anchor.headerItem), Qt.rect(40, 360, 400, 56));
        close(anchor);
        // above the safe area
        setSafeArea(0, 0, 0, 34);
        anchor.suggestions = rows(30, "row");
        open(anchor);
        fuzzyCompareRect(rectOf(anchor.viewItem), Qt.rect(40, 384, 400, 182));
        close(anchor);
        anchor.y = 30;
        open(anchor);
        fuzzyCompareRect(rectOf(anchor.headerItem), Qt.rect(40, 30, 400, 56));
    }

    function test_expressiveInTheCorner() {
        const stage = place(iconStageComponent) as IconStage;
        stage.Theme.styleVariant = Theme.Material3Expressive;
        stage.anchor.suggestions = rows(30, "row");
        stage.anchor.delegate = rowComponent;
        open(stage.anchor);
        fuzzyCompareRect(rectOf(stage.anchor.headerItem), Qt.rect(280, 360, 360, 56));
        fuzzyCompareRect(rectOf(stage.anchor.viewItem), Qt.rect(280, 418, 360, 182));
    }

    // SearchViewTokens.kt:34: 28 whatever the height; SearchBar.kt:1763-1764, 3599: a pill
    function test_expressiveFieldRadius() {
        const stage = createStage();
        stage.Theme.styleVariant = Theme.Material3Expressive;
        stage.anchor.headerHeight = 72;
        open(stage.anchor);
        compare(((stage.anchor.headerItem as SearchBar).background as Rectangle).radius, 28);
        close(stage.anchor);
        stage.anchor.isFullScreen = true;
        open(stage.anchor);
        compare(((stage.anchor.headerItem as SearchBar).background as Rectangle).radius, 36);
    }

    // Where a platform has an on-screen keyboard the height alone may change before the keyboard
    // says so; the source's size of the window does not change with it. On a desktop it closes
    function test_heightChanges_data(): var {
        return [
            {
                tag: "Android",
                platform: Theme.Android,
                open: true
            },
            {
                tag: "iOS",
                platform: Theme.IOS,
                open: true
            },
            {
                tag: "macOS",
                platform: Theme.MacOS,
                open: false
            }
        ];
    }

    function test_heightChanges(data: var) {
        const stage = createStage();
        stage.Theme.platform = data.platform;
        stage.anchor.isFullScreen = false;
        open(stage.anchor);
        testCase.Window.window.height = 560;
        tryCompare(stage, "height", 560);
        compare(stage.anchor.isOpen, data.open);
        testCase.Window.window.height = 600;
        tryCompare(stage, "height", 600);
        compare(stage.anchor.isOpen, data.open);
        testCase.Window.window.width = 700;
        tryCompare(stage, "width", 700);
        verify(!stage.anchor.isOpen);
    }

    // 914-916, 1263-1265: the header beside and below the safe area; the list under it (1316-1326)
    function test_safeArea() {
        const stage = createStage();
        stage.anchor.isFullScreen = true;
        setSafeArea(10, 50, 20, 34);
        open(stage.anchor);
        fuzzyCompareRect(rectOf(stage.anchor.viewItem), Qt.rect(0, 0, 640, 600));
        fuzzyCompareRect(rectOf(stage.anchor.headerItem), Qt.rect(10, 50, 610, 72));
        fuzzyCompareRect(rectOf(stage.anchor.suggestionsItem), Qt.rect(0, 123, 640, 477));
        compare(listOf(stage.anchor).bottomMargin, 0);
    }

    // SearchBar.kt:1812, 3585-3586, 3615-3618: the suggestions end above it, or the keyboard
    function test_expressiveSafeArea() {
        const stage = createStage();
        stage.Theme.styleVariant = Theme.Material3Expressive;
        stage.anchor.isFullScreen = true;
        setSafeArea(10, 50, 20, 34);
        open(stage.anchor);
        fuzzyCompareRect(rectOf(stage.anchor.viewItem), Qt.rect(0, 0, 640, 600));
        fuzzyCompareRect(rectOf(stage.anchor.headerItem), Qt.rect(18, 54, 594, 56));
        fuzzyCompareRect(rectOf(stage.anchor.suggestionsItem), Qt.rect(10, 118, 610, 448));
        ViewInsets.bottom = 250;
        fuzzyCompareRect(rectOf(stage.anchor.suggestionsItem), Qt.rect(10, 118, 610, 232));
        compare(listOf(stage.anchor).bottomMargin, 0);
        ViewInsets.bottom = undefined;
        close(stage.anchor);
        stage.anchor.viewBuilder = ownViewComponent;
        open(stage.anchor);
        fuzzyCompareRect(rectOf(stage.anchor.suggestionsItem), Qt.rect(10, 118, 610, 448));
    }

    // 765; SearchBar.kt:806, 937, 1795-1797: the scrim of the docked view with a gap alone
    function test_scrim_data(): var {
        return [
            {
                tag: "Material 3",
                level: Theme.Material3,
                full: false,
                opacity: 0
            },
            {
                tag: "Material 3 Expressive, docked",
                level: Theme.Material3Expressive,
                full: false,
                opacity: 0.32
            },
            {
                tag: "Material 3 Expressive, full screen",
                level: Theme.Material3Expressive,
                full: true,
                opacity: 0
            }
        ];
    }

    function test_scrim(data: var) {
        const stage = createStage();
        stage.Theme.styleVariant = data.level;
        stage.anchor.isFullScreen = data.full;
        open(stage.anchor);
        const barrier = barrierOf(stage.anchor);
        verify(barrier);
        fuzzyCompare(barrier.color.a, data.opacity, 1e-3);
        fuzzyCompareRect(rectOf(barrier), Qt.rect(0, 0, 640, 600));
        if (data.opacity > 0) {
            const scrim = stage.Theme.colorScheme.scrim;
            compare(barrier.color, Qt.rgba(scrim.r, scrim.g, scrim.b, 0.32));
        }
    }

    // Escape closes the view and not the dialog the anchor is in
    function test_inADialog() {
        const stage = place(dialogStageComponent) as DialogStage;
        stage.dialog.open();
        tryVerify(() => stage.dialog.opened);
        open(stage.anchor);
        verify(stage.anchor.headerItem.activeFocus);
        keyClick(Qt.Key_Escape);
        verify(!stage.anchor.isOpen);
        verify(stage.dialog.opened);
        tryCompare(stage.anchor, "viewItem", null);
        verify(stage.dialog.opened);
        keyClick(Qt.Key_Escape);
        tryCompare(stage.dialog, "visible", false);
    }

    function test_twoAnchors() {
        const stage = place(pairStageComponent) as PairStage;
        open(stage.first);
        verify(!stage.second.isOpen);
        type("a");
        compare(stage.first.text, "a");
        compare(stage.second.text, "");
        compare(stage.second.viewItem, null);
        close(stage.first);
        open(stage.second);
        compare((stage.second.headerItem as SearchBar).text, "");
        fuzzyCompareRect(rectOf(stage.second.viewItem), Qt.rect(20, 120, 360, 400));
        type("b");
        compare(stage.first.text, "a");
        keyClick(Qt.Key_Escape);
        verify(!stage.second.isOpen);
        tryCompare(stage.second, "viewItem", null);
        compare(stage.first.viewItem, null);
        compare(stage.second.text, "b");
    }

    function test_textScale() {
        const stage = createStage();
        stage.Theme.textScale = 2;
        open(stage.anchor);
        const header = stage.anchor.headerItem as SearchBar;
        compare(header.font.pixelSize, 32);
        compare(header.font.pixelSize, stage.anchor.barItem.font.pixelSize);
        fuzzyCompare(rectOf(stage.anchor.dividerItem).y, 30 + header.height, 1e-6);
        fuzzyCompare(rectOf(stage.anchor.suggestionsItem).y, 31 + header.height, 1e-6);
        compare(stage.anchor.viewItem.height, 400);
    }

    // The heights are the source's at every density (1268-1274); its buttons follow it
    function test_density() {
        const compact = createStage();
        const stage = createStage();
        stage.Theme.platform = Theme.Android;
        stage.anchor.isFullScreen = false;
        verify(stage.Theme.visualDensity.baseSizeAdjustment.y !== compact.Theme.visualDensity.baseSizeAdjustment.y);
        for (const each of [compact, stage]) {
            open(each.anchor);
            fuzzyCompareRect(rectOf(each.anchor.viewItem), Qt.rect(40, 30, 400, 400));
            compare(each.anchor.headerItem.height, 56);
            close(each.anchor);
        }
    }

    // Flutter keeps the offset of the list when its children are new (1137-1146, 1319)
    function test_scrolledListStays() {
        const stage = createStage();
        stage.anchor.suggestionsBuilder = null;
        stage.anchor.suggestions = rows(40, "a");
        open(stage.anchor);
        const list = listOf(stage.anchor);
        verify(list.clip);
        list.contentY = 500;
        stage.anchor.suggestions = rows(40, "b");
        compare(list.contentY - list.originY, 500);
        waitForRendering(stage);
        compare(list.contentY - list.originY, 500);
        // as far as it goes
        stage.anchor.suggestions = rows(8, "c");
        verify(list.contentHeight > list.height);
        fuzzyCompare(list.contentY - list.originY, list.contentHeight - list.height, 1e-6);
        stage.anchor.suggestions = rows(2, "d");
        compare(list.contentY - list.originY, 0);
    }

    // flutter 3.47.9: widgets/scroll_view.dart:140-147: a list that fits can be pulled where the
    // platform's lists go beyond their ends
    function test_pulled_data(): var {
        return [
            {
                tag: "iOS",
                platform: Theme.IOS,
                pulled: true
            },
            {
                tag: "Android",
                platform: Theme.Android,
                pulled: false
            }
        ];
    }

    function test_pulled(data: var) {
        const stage = createStage();
        stage.Theme.platform = data.platform;
        stage.anchor.isFullScreen = false;
        open(stage.anchor);
        const list = listOf(stage.anchor);
        verify(list.contentHeight < list.height);
        const touch = touchEvent(list);
        touch.press(0, list, 100, 40).commit();
        for (let y = 60; y <= 180; y += 20) {
            wait(20);
            touch.move(0, list, 100, y).commit();
        }
        compare(list.contentY < list.originY, data.pulled);
        touch.release(0, list, 100, 180).commit();
        tryVerify(() => Math.abs(list.contentY - list.originY) < 0.5);
        verify(stage.anchor.isOpen);
        compare(stage.anchor.text, "");
    }

    // The level a view opened with stays until it has closed
    function test_levelWhileOpen() {
        const stage = createStage();
        open(stage.anchor);
        stage.Theme.styleVariant = Theme.Material3Expressive;
        verify(stage.anchor.dividerItem);
        close(stage.anchor);
        open(stage.anchor);
        compare(stage.anchor.dividerItem, null);
    }

    Component {
        id: stageComponent

        Stage {}
    }

    Component {
        id: scopeComponent

        Scope {}
    }

    Component {
        id: iconStageComponent

        IconStage {}
    }

    Component {
        id: plainStageComponent

        PlainStage {}
    }

    Component {
        id: laterStageComponent

        LaterStage {}
    }

    Component {
        id: dialogStageComponent

        DialogStage {}
    }

    Component {
        id: ownBarStageComponent

        OwnBarStage {}
    }

    Component {
        id: earlyStageComponent

        EarlyStage {}
    }

    Component {
        id: plainBarComponent

        SearchBar {
            width: 400
        }
    }

    Component {
        id: backgroundBarComponent

        SearchBar {
            width: 400
            background: Rectangle {}
        }
    }

    Component {
        id: pairStageComponent

        PairStage {}
    }

    Component {
        id: rowComponent

        ListTile {
            required property string modelData

            width: ListView.view.width
            title: modelData
        }
    }

    Component {
        id: iconComponent

        Icon {
            name: "menu"
        }
    }

    Component {
        id: ownViewComponent

        Item {
            objectName: "own"
        }
    }

    name: "SearchAnchor"
    when: windowShown
}
