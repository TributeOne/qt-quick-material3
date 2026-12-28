// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T
import QtTest
import Material3

// Autocomplete (autocomplete.dart and flutter: widgets/autocomplete.dart, "raw"): when the options
// are asked, show and go; answers that come later; the keys; what a selection does; the look, size
// and place of the list, also near the edges, over the keyboard and in a view that scrolls; the
// highlight and how it is scrolled to; the field that stands elsewhere, one of the app's and one
// that is exchanged; a list of the app's; a mirrored layout. What needs an input method, a touch, a
// second window or accessibility is in tst_autocompletefield.cpp.
//
// A stage is 400 x 600, the field 300 wide at 40, 100 and 56 high; a row of the list is 52, a line
// of bodyMedium in a padding of 16 (autocomplete.dart:334).
TestCase {
    id: testCase

    readonly property var animals: ["aardvark", "bobcat", "chameleon", "dingo", "elephant", "flamingo", "goose", "hippopotamus", "iguana", "jaguar", "koala", "lemur", "mouse", "northern white rhinoceros"]

    component Stage: Rectangle {
        id: stage

        property var asked: []
        property var chosen: []
        // The keys that neither the list nor the field took
        property var passed: []
        readonly property alias auto: auto
        readonly property alias other: other

        function find(text: string): var {
            stage.asked.push(text);
            return testCase.animals.filter(animal => animal.includes(text));
        }

        width: 400
        height: 600
        color: Theme.colorScheme.surface
        Keys.onPressed: event => stage.passed.push(event.key)
        Theme.fontFamily: "Roboto"
        Theme.brightness: Theme.Light
        Theme.platform: Theme.Android

        Autocomplete {
            id: auto

            x: 40
            y: 100
            width: 300
            height: 56
            optionsBuilder: text => stage.find(text)
            onSelected: option => stage.chosen.push(option)
        }

        TextField {
            id: other

            x: 40
            y: 20
            width: 300
        }
    }

    // Options of an app that take the focus where nothing keeps it out
    component FocusableList: Column {
        id: focusables

        property var clicks: []
        readonly property alias button: ownButton
        readonly property alias input: ownInput

        TextField {
            id: ownInput

            width: 300
        }

        TextButton {
            id: ownButton

            width: 300
            text: "own"
            focusPolicy: Qt.StrongFocus
            onClicked: focusables.clicks.push(1)
        }

        TextField {
            width: 300
        }
    }

    component AutocompleteDialog: Dialog {
        readonly property alias auto: dialogAuto

        width: 360
        height: 500
        modal: true
        focus: true

        Autocomplete {
            id: dialogAuto

            width: 300
            optionsBuilder: text => testCase.animals.filter(animal => animal.includes(text))
        }
    }

    // What a key that is not the list's reaches
    component EscapeArea: Item {
        id: area

        property int count: 0

        width: 400
        height: 600
        Keys.onEscapePressed: area.count += 1
    }

    // One whose answers a test gives
    component Later: Item {
        id: later

        property var waiting: []
        property alias auto: laterAuto

        function wait(text: string): var {
            return new Promise((resolve, reject) => later.waiting.push({
                    text: text,
                    resolve: resolve,
                    reject: reject
                }));
        }

        width: 400
        height: 600

        Autocomplete {
            id: laterAuto

            width: 300
            optionsBuilder: text => later.wait(text)
        }
    }

    function createStage(properties: var): Stage {
        const stage = createTemporaryObject(stageComponent, testCase.parent, properties ?? {}) as Stage;
        verify(stage);
        mouseMove(stage, 399, 1);
        return stage;
    }

    function open(stage: Stage) {
        stage.auto.forceActiveFocus();
        verify(stage.auto.fieldItem.activeFocus);
        verify(stage.auto.optionsItem);
    }

    // The rectangle of an item in another's coordinates
    function rectOf(item: Item, other: Item): rect {
        const at = item.mapToItem(other, 0, 0);
        return Qt.rect(at.x, at.y, item.width, item.height);
    }

    function optionOf(auto: Autocomplete, index: int): AutocompleteOption {
        return auto.optionAt(index) as AutocompleteOption;
    }

    function listOf(auto: Autocomplete): ListView {
        for (let item = auto.optionAt(auto.highlightedIndex); item !== null; item = item.parent) {
            const list = item as ListView;
            if (list !== null)
                return list;
        }
        return null;
    }

    function type(text: string) {
        for (const letter of text)
            keyClick(letter);
    }

    function init() {
        failOnWarning(/TypeError|ReferenceError|Binding loop/);
    }

    function cleanup() {
        ViewInsets.bottom = undefined;
    }

    // raw:389-391, 425-444
    function test_opensWithTheFocus() {
        const stage = createStage();
        compare(stage.asked, []);
        compare(stage.auto.optionsItem, null);
        open(stage);
        compare(stage.asked, [""]);
        compare(stage.auto.options, testCase.animals);
        stage.other.forceActiveFocus();
        compare(stage.auto.optionsItem, null);
        // the text is the same: the options are there still
        open(stage);
        compare(stage.asked, [""]);
    }

    function test_followsTheText() {
        const stage = createStage();
        open(stage);
        type("eleph");
        compare(stage.asked, ["", "e", "el", "ele", "elep", "eleph"]);
        compare(stage.auto.options, ["elephant"]);
        compare(optionOf(stage.auto, 0).text, "elephant");
        type("x");
        compare(stage.auto.options, []);
        compare(stage.auto.optionsItem, null);
        keyClick(Qt.Key_Backspace);
        verify(stage.auto.optionsItem);
        // the cursor alone asks nothing
        const before = stage.asked.length;
        keyClick(Qt.Key_Left);
        compare(stage.asked.length, before);
    }

    function test_noOptions_data(): var {
        return [
            {
                tag: "empty",
                result: []
            },
            {
                tag: "null",
                result: null
            },
            {
                tag: "undefined",
                result: undefined
            }
        ];
    }

    function test_noOptions(data: var) {
        const stage = createStage();
        stage.auto.optionsBuilder = text => data.result;
        stage.auto.forceActiveFocus();
        compare(stage.auto.options, []);
        compare(stage.auto.optionsItem, null);
        // nothing to go through: the keys are the field's
        type("ab");
        keyClick(Qt.Key_Up);
        keyClick(Qt.Key_Return);
        compare(stage.passed, [Qt.Key_Up, Qt.Key_Return]);
        compare(stage.chosen, []);
    }

    // autocomplete.dart:246-257, 314-342; material.dart:455, 460; theme_data.dart:548, 563
    function test_look_data(): var {
        return [
            {
                tag: "light",
                brightness: Theme.Light,
                highlight: "#1f000000"
            },
            {
                tag: "dark",
                brightness: Theme.Dark,
                highlight: "#1fffffff"
            }
        ];
    }

    function test_look(data: var) {
        const stage = createStage({
            "Theme.brightness": data.brightness
        });
        open(stage);
        const surface = stage.auto.optionsItem as Rectangle;
        verify(surface);
        compare(surface.color, stage.Theme.colorScheme.surface);
        compare(surface.radius, 0);
        compare(rectOf(surface, stage), Qt.rect(40, 156, 300, 200));
        const first = optionOf(stage.auto, 0);
        compare(rectOf(first, stage), Qt.rect(40, 156, 300, 52));
        compare(rectOf(first.labelItem, first), Qt.rect(16, 16, 268, 20));
        const label = first.labelItem as Label;
        compare(label.color, stage.Theme.colorScheme.onSurface);
        compare(label.font.pixelSize, 14);
        const highlight = first.highlightItem as Rectangle;
        verify(highlight.visible);
        compare(highlight.color, data.highlight);
        compare(rectOf(highlight, first), Qt.rect(0, 0, 300, 52));
        verify(!optionOf(stage.auto, 1).highlightItem.visible);
    }

    function test_shadow() {
        const stage = createStage();
        open(stage);
        const parts = stage.auto.optionsItem.parent.children;
        let shadow = null;
        for (let i = 0; i < parts.length; ++i)
            shadow = shadow ?? parts[i] as ElevationShadow;
        verify(shadow);
        compare(shadow.elevation, 4);
        compare(shadow.radius, 0);
        compare(shadow.color, stage.Theme.colorScheme.shadow);
    }

    // As high as the options, at most optionsMaxHeight
    function test_height_data(): var {
        return [
            {
                tag: "one",
                text: "eleph",
                height: 52
            },
            {
                tag: "two",
                text: "ar",
                height: 104
            },
            {
                tag: "all",
                text: "",
                height: 200
            },
            {
                tag: "all, higher",
                text: "",
                maxHeight: 300,
                height: 300
            },
            {
                tag: "all, lower",
                text: "",
                maxHeight: 80,
                height: 80
            }
        ];
    }

    function test_height(data: var) {
        const stage = createStage();
        if (data.maxHeight !== undefined)
            stage.auto.optionsMaxHeight = data.maxHeight;
        open(stage);
        type(data.text);
        compare(stage.auto.options.length * 52 > data.height, data.text === "");
        compare(stage.auto.optionsItem?.height ?? 0, data.height);
    }

    // A long text wraps
    function test_longOption() {
        const stage = createStage();
        stage.auto.optionsBuilder = text => ["a long text that has no room in one line of the list, so it goes on in the next"];
        open(stage);
        compare(stage.auto.optionsItem.height, 72);
    }

    // The source gives a list a scroll bar on the desktop (app.dart:800-812)
    function test_scrollBar_data(): var {
        return [
            {
                tag: "Android",
                platform: Theme.Android,
                policy: T.ScrollBar.AlwaysOff
            },
            {
                tag: "iOS",
                platform: Theme.IOS,
                policy: T.ScrollBar.AlwaysOff
            },
            {
                tag: "macOS",
                platform: Theme.MacOS,
                policy: T.ScrollBar.AsNeeded
            },
            {
                tag: "Windows",
                platform: Theme.Windows,
                policy: T.ScrollBar.AsNeeded
            },
            {
                tag: "Linux",
                platform: Theme.Linux,
                policy: T.ScrollBar.AsNeeded
            }
        ];
    }

    function test_scrollBar(data: var) {
        const stage = createStage({
            "Theme.platform": data.platform
        });
        open(stage);
        const list = listOf(stage.auto);
        compare(list.T.ScrollBar.vertical.policy, data.policy);
        compare(list.T.ScrollBar.vertical.height, 200);
    }

    // raw:522-539
    function test_press() {
        const stage = createStage();
        open(stage);
        type("a");
        const focus = createTemporaryObject(spyComponent, testCase, {
            target: stage.auto.fieldItem,
            signalName: "activeFocusChanged"
        }) as SignalSpy;
        const option = optionOf(stage.auto, 1);
        mousePress(option);
        verify(stage.auto.fieldItem.activeFocus);
        compare(stage.chosen, []);
        mouseRelease(option);
        compare(stage.chosen, ["bobcat"]);
        compare(stage.auto.fieldItem.text, "bobcat");
        compare(stage.auto.fieldItem.cursorPosition, 6);
        compare(stage.auto.optionsItem, null);
        compare(focus.count, 0);
        compare(stage.asked, ["", "a"]);
        // the text that follows asks again and shows them
        keyClick(Qt.Key_Backspace);
        compare(stage.asked, ["", "a", "bobca"]);
        verify(stage.auto.optionsItem);
    }

    // raw:523-525
    function test_theSameOptionAgain() {
        const stage = createStage();
        stage.auto.optionsBuilder = text => ["one", "two"];
        open(stage);
        mouseClick(optionOf(stage.auto, 0));
        compare(stage.chosen, ["one"]);
        stage.other.forceActiveFocus();
        open(stage);
        mouseClick(optionOf(stage.auto, 0));
        compare(stage.chosen, ["one"]);
        verify(stage.auto.optionsItem);
        // another text ends the selection (raw:506-509)
        keyClick(Qt.Key_Backspace);
        mouseClick(optionOf(stage.auto, 0));
        compare(stage.chosen, ["one", "one"]);
        compare(stage.auto.fieldItem.text, "one");
    }

    // What the app does with the text while it hears of the selection asks nothing (raw:478-480)
    function test_clearedWhenSelected() {
        const stage = createStage();
        stage.auto.selected.connect(option => stage.auto.fieldItem.clear());
        open(stage);
        mouseClick(optionOf(stage.auto, 0));
        compare(stage.auto.fieldItem.text, "");
        compare(stage.auto.optionsItem, null);
        compare(stage.asked, [""]);
    }

    function test_displayString() {
        const stage = createStage();
        const people = [
            {
                name: "Alice",
                mail: "alice@example.com"
            },
            {
                name: "Bob",
                mail: "bob@example.com"
            }
        ];
        stage.auto.displayStringForOption = person => person.name;
        stage.auto.optionsBuilder = text => people.filter(person => person.mail.includes(text));
        open(stage);
        compare(optionOf(stage.auto, 1).text, "Bob");
        type("bob");
        keyClick(Qt.Key_Return);
        compare(stage.auto.fieldItem.text, "Bob");
        verify(stage.chosen[0] === people[1]);
    }

    // raw:394-409, 541-574; the last with Qt's ControlModifier, which is Command on Apple's platforms
    function test_keys() {
        const stage = createStage();
        open(stage);
        const steps = [[Qt.Key_Down, Qt.NoModifier, 1], [Qt.Key_Down, Qt.KeypadModifier, 2], [Qt.Key_Up, Qt.NoModifier, 1], [Qt.Key_Up, Qt.NoModifier, 0], [Qt.Key_Up, Qt.NoModifier, 0], [Qt.Key_PageDown, Qt.NoModifier, 4], [Qt.Key_PageDown, Qt.NoModifier, 8], [Qt.Key_PageUp, Qt.NoModifier, 4], [Qt.Key_Down, Qt.ControlModifier, 13], [Qt.Key_Down, Qt.NoModifier, 13], [Qt.Key_PageDown, Qt.NoModifier, 13], [Qt.Key_Up, Qt.ControlModifier, 0], [Qt.Key_PageUp, Qt.NoModifier, 0], [Qt.Key_Down, Qt.ShiftModifier, 0]];
        for (const [key, modifiers, index] of steps) {
            keyClick(key, modifiers);
            compare(stage.auto.highlightedIndex, index);
        }
        keyClick(Qt.Key_Down);
        verify(optionOf(stage.auto, 1).highlighted);
        verify(!optionOf(stage.auto, 0).highlighted);
        keyClick(Qt.Key_Return);
        compare(stage.chosen, ["bobcat"]);
        verify(stage.auto.fieldItem.activeFocus);
        // no list, no selection
        keyClick(Qt.Key_Return);
        compare(stage.chosen, ["bobcat"]);
    }

    // The keys do not move the cursor while there are options, and do without
    function test_keysAreKeptFromTheField() {
        const stage = createStage();
        open(stage);
        type("ant");
        compare(stage.auto.options, ["elephant"]);
        keyClick(Qt.Key_Up);
        keyClick(Qt.Key_PageDown);
        compare(stage.passed, []);
        type("x");
        keyClick(Qt.Key_Up);
        compare(stage.passed, [Qt.Key_Up]);
    }

    // The Return key selects while the text is none the validator takes, and the app hears of
    // accepted() only for a Return without a list
    function test_returnAndTheField() {
        const stage = createStage();
        stage.auto.fieldViewBuilder = validatedComponent;
        const accepted = createTemporaryObject(spyComponent, testCase, {
            target: stage.auto.fieldItem,
            signalName: "accepted"
        }) as SignalSpy;
        open(stage);
        type("goo");
        verify(!stage.auto.fieldItem.acceptableInput);
        keyClick(Qt.Key_Return);
        compare(stage.chosen, ["goose"]);
        compare(stage.auto.fieldItem.text, "goose");
        compare(accepted.count, 0);
        verify(stage.auto.fieldItem.acceptableInput);
        keyClick(Qt.Key_Return);
        compare(stage.chosen, ["goose"]);
        compare(accepted.count, 1);
    }

    // The app's own handlers come first
    function test_keysOfTheApp() {
        const stage = createStage();
        stage.auto.fieldViewBuilder = keysComponent;
        open(stage);
        keyClick(Qt.Key_Down);
        compare(stage.auto.highlightedIndex, 0);
        keyClick(Qt.Key_PageDown);
        compare(stage.auto.highlightedIndex, 4);
    }

    // raw:576-583
    function test_escape() {
        const stage = createStage();
        const spy = createTemporaryObject(escapeComponent, stage) as EscapeArea;
        verify(spy);
        stage.auto.parent = spy;
        open(stage);
        keyClick(Qt.Key_Down);
        keyClick(Qt.Key_Escape);
        compare(stage.auto.optionsItem, null);
        compare(spy.count, 0);
        // a second one is not the list's
        keyClick(Qt.Key_Escape);
        compare(spy.count, 1);
        // an arrow brings the list back and goes on
        keyClick(Qt.Key_Down);
        verify(stage.auto.optionsItem);
        compare(stage.auto.highlightedIndex, 2);
        keyClick(Qt.Key_Escape);
        type("a");
        verify(stage.auto.optionsItem);
    }

    // raw:505, 541-543
    function test_highlightWithinTheOptions() {
        const stage = createStage();
        open(stage);
        keyClick(Qt.Key_PageDown);
        compare(stage.auto.highlightedIndex, 4);
        type("a");
        compare(stage.auto.highlightedIndex, 4);
        type("r");
        compare(stage.auto.options, ["aardvark", "jaguar"]);
        compare(stage.auto.highlightedIndex, 1);
        verify(optionOf(stage.auto, 1).highlighted);
        type("x");
        compare(stage.auto.highlightedIndex, 0);
    }

    // autocomplete.dart:285-301
    function test_highlightComesToTheMiddle() {
        const stage = createStage();
        open(stage);
        const list = listOf(stage.auto);
        const offset = () => list.contentY - list.originY;
        keyClick(Qt.Key_Down);
        compare(offset(), 0);
        keyClick(Qt.Key_Down);
        // 2 * 52 + 26 - 100
        compare(offset(), 30);
        keyClick(Qt.Key_PageDown);
        compare(offset(), 6 * 52 + 26 - 100);
        keyClick(Qt.Key_Down, Qt.ControlModifier);
        compare(offset(), 14 * 52 - 200);
        verify(optionOf(stage.auto, 13));
        keyClick(Qt.Key_Up, Qt.ControlModifier);
        compare(offset(), 0);
        verify(optionOf(stage.auto, 0));
        // a list that opens again begins at its start
        keyClick(Qt.Key_PageDown);
        verify(offset() > 0);
        keyClick(Qt.Key_Escape);
        keyClick(Qt.Key_Up);
        keyClick(Qt.Key_Escape);
        stage.other.forceActiveFocus();
        open(stage);
        const again = listOf(stage.auto) ?? optionOf(stage.auto, 0).ListView.view;
        compare(again.contentY - again.originY, 0);
    }

    // The highlight that comes down with fewer options is brought to the middle of the new ones, whose
    // rows have other heights
    function test_highlightInNewOptions() {
        const stage = createStage();
        const long = "a long text that has no room in one line of the list, so it goes on in the next";
        stage.auto.optionsBuilder = text => text === "" ? testCase.animals.slice(0, 5) : [long, long, long, long];
        open(stage);
        keyClick(Qt.Key_PageDown);
        const list = listOf(stage.auto);
        compare(list.contentY - list.originY, 5 * 52 - 200);
        type("a");
        compare(stage.auto.highlightedIndex, 3);
        compare(list.contentY - list.originY, 4 * 72 - 200);
    }

    // The list stays where it is while its options change, as far as it reaches
    function test_offsetWithNewOptions() {
        const stage = createStage();
        let count = 14;
        stage.auto.optionsBuilder = text => testCase.animals.slice(0, count);
        open(stage);
        const list = optionOf(stage.auto, 0).ListView.view;
        list.contentY = 260;
        count = 12;
        type("a");
        compare(stage.auto.options.length, 12);
        compare(list.contentY - list.originY, 260);
        verify(optionOf(stage.auto, 6));
        count = 6;
        type("b");
        compare(list.contentY - list.originY, 6 * 52 - 200);
        count = 2;
        type("c");
        compare(list.contentY - list.originY, 0);
        compare(rectOf(optionOf(stage.auto, 0), stage), Qt.rect(40, 156, 300, 52));
    }

    // raw:592-647
    function test_place_data(): var {
        return [
            {
                tag: "down",
                direction: Autocomplete.Down,
                y: 100,
                top: 156,
                height: 200
            },
            {
                tag: "down, less room",
                direction: Autocomplete.Down,
                y: 424,
                top: 480,
                height: 120
            },
            {
                tag: "down, no room: over the field",
                direction: Autocomplete.Down,
                y: 530,
                top: 552,
                height: 48
            },
            {
                tag: "up",
                direction: Autocomplete.Up,
                y: 300,
                top: 100,
                height: 200
            },
            {
                tag: "up, less room",
                direction: Autocomplete.Up,
                y: 100,
                top: 0,
                height: 100
            },
            {
                tag: "up, no room: over the field",
                direction: Autocomplete.Up,
                y: 20,
                top: 0,
                height: 48
            },
            {
                tag: "most space, below",
                direction: Autocomplete.MostSpace,
                y: 100,
                top: 156,
                height: 200
            },
            {
                tag: "most space, the same",
                direction: Autocomplete.MostSpace,
                y: 272,
                top: 328,
                height: 200
            },
            {
                tag: "most space, above",
                direction: Autocomplete.MostSpace,
                y: 273,
                top: 73,
                height: 200
            },
            {
                tag: "up, few options",
                direction: Autocomplete.Up,
                y: 300,
                text: "eleph",
                top: 248,
                height: 52
            },
            {
                tag: "the keyboard",
                direction: Autocomplete.Down,
                y: 100,
                keyboard: 350,
                top: 156,
                height: 94
            },
            {
                tag: "the keyboard, most space",
                direction: Autocomplete.MostSpace,
                y: 150,
                keyboard: 300,
                top: 0,
                height: 150
            },
            {
                tag: "the safe area",
                direction: Autocomplete.Down,
                y: 420,
                safeBottom: 34,
                top: 476,
                height: 90
            },
            {
                tag: "the safe area behind the keyboard",
                direction: Autocomplete.Down,
                y: 100,
                safeBottom: 34,
                keyboard: 350,
                top: 156,
                height: 94
            },
            {
                tag: "the safe area above",
                direction: Autocomplete.Up,
                y: 150,
                safeTop: 40,
                top: 40,
                height: 110
            }
        ];
    }

    function test_place(data: var) {
        const overlay = testCase.T.Overlay.overlay;
        overlay.SafeArea.additionalMargins.bottom = data.safeBottom ?? 0;
        overlay.SafeArea.additionalMargins.top = data.safeTop ?? 0;
        const stage = createStage();
        stage.auto.optionsViewOpenDirection = data.direction;
        stage.auto.y = data.y;
        ViewInsets.bottom = data.keyboard ?? 0;
        open(stage);
        type(data.text ?? "");
        compare(rectOf(stage.auto.optionsItem, stage), Qt.rect(40, data.top, 300, data.height));
        overlay.SafeArea.additionalMargins.bottom = 0;
        overlay.SafeArea.additionalMargins.top = 0;
    }

    // The keyboard that comes after the options makes them lower
    function test_keyboardComes() {
        const stage = createStage();
        open(stage);
        ViewInsets.bottom = 350;
        compare(stage.auto.optionsItem.height, 94);
        const list = listOf(stage.auto);
        keyClick(Qt.Key_Down, Qt.ControlModifier);
        compare(list.contentY - list.originY, 14 * 52 - 94);
        ViewInsets.bottom = 0;
        compare(stage.auto.optionsItem.height, 200);
        verify(optionOf(stage.auto, 13));
    }

    // In a view that is scrolled while the options show
    function test_followsTheField() {
        const stage = createStage();
        const flick = createTemporaryObject(flickComponent, stage) as Flickable;
        verify(flick);
        stage.auto.parent = flick.contentItem;
        stage.auto.y = 400;
        open(stage);
        compare(rectOf(stage.auto.optionsItem, stage), Qt.rect(40, 456, 300, 144));
        flick.contentY = 100;
        tryVerify(() => stage.auto.optionsItem.height === 200);
        compare(rectOf(stage.auto.optionsItem, stage), Qt.rect(40, 356, 300, 200));
        flick.contentY = -50;
        tryVerify(() => stage.auto.optionsItem.height === 94);
        compare(rectOf(stage.auto.optionsItem, stage), Qt.rect(40, 506, 300, 94));
        stage.auto.width = 200;
        compare(stage.auto.optionsItem.width, 200);
    }

    // What a transform moves changes no geometry of an item
    function test_followsATransform() {
        const stage = createStage();
        const shift = createTemporaryObject(translateComponent, stage) as Translate;
        stage.transform = [shift];
        open(stage);
        compare(rectOf(stage.auto.optionsItem, testCase.parent).y, 156);
        // a list that has just opened is placed once more with its first frame, moved or not
        wait(50);
        compare(rectOf(stage.auto.optionsItem, testCase.parent).y, 156);
        shift.y = 100;
        shift.x = -20;
        tryVerify(() => rectOf(stage.auto.optionsItem, testCase.parent).y === 256);
        compare(rectOf(stage.auto.optionsItem, testCase.parent), Qt.rect(20, 256, 300, 200));
        shift.y = 300;
        tryVerify(() => rectOf(stage.auto.optionsItem, testCase.parent).height === 144);
        compare(rectOf(stage.auto.optionsItem, testCase.parent).y, 456);
    }

    // The style's Dialog goes up above the keyboard by a Translate, and the list with it
    function test_inADialog() {
        const box = createTemporaryObject(dialogComponent, testCase.parent) as Dialog;
        verify(box);
        box.open();
        tryCompare(box, "opened", true);
        const auto = box.contentItem as Autocomplete;
        verify(auto);
        auto.forceActiveFocus();
        verify(auto.optionsItem);
        const place = () => rectOf(auto, testCase.parent).y;
        const gap = () => rectOf(auto.optionsItem, testCase.parent).y - place() - auto.height;
        const before = place();
        fuzzyCompare(gap(), 0, 0.01);
        ViewInsets.bottom = 200;
        tryVerify(() => Math.abs(place() - before + 100) < 0.01);
        tryVerify(() => Math.abs(gap()) < 0.01);
        ViewInsets.bottom = 0;
        tryVerify(() => Math.abs(place() - before) < 0.01);
        tryVerify(() => Math.abs(gap()) < 0.01);
        box.close();
        tryCompare(box, "visible", false);
    }

    function test_goesUnderAFinger_data(): var {
        const rows = [];
        for (const how of ["Escape", "focus", "no options", "fewer options", "hidden", "destroyed"]) {
            for (const scrolls of [false, true])
                rows.push({
                    tag: how + (scrolls ? ", scrolling" : ""),
                    how: how,
                    scrolls: scrolls
                });
        }
        return rows;
    }

    // The list, or the option under it, goes while a finger is down on it
    function test_goesUnderAFinger(data: var) {
        const stage = createStage();
        open(stage);
        wait(50);
        const at = optionOf(stage.auto, 2).mapToItem(stage, 50, 20);
        const finger = touchEvent(stage);
        finger.press(0, stage, at.x, at.y).commit();
        let y = at.y;
        for (let i = 0; data.scrolls && i < 4; ++i) {
            wait(16);
            y -= 15;
            finger.move(0, stage, at.x, y).commit();
        }
        switch (data.how) {
        case "Escape":
            keyClick(Qt.Key_Escape);
            break;
        case "focus":
            stage.other.forceActiveFocus();
            break;
        case "no options":
            stage.auto.fieldItem.text = "xyz";
            break;
        case "fewer options":
            stage.auto.fieldItem.text = "eleph";
            break;
        case "hidden":
            stage.auto.visible = false;
            break;
        case "destroyed":
            stage.auto.destroy();
            break;
        }
        for (let i = 0; i < 4; ++i) {
            y -= 10;
            finger.move(0, stage, at.x, y).commit();
            wait(i * 8);
        }
        finger.release(0, stage, at.x, y).commit();
        wait(20);
        compare(stage.chosen, []);
        if (data.how !== "destroyed")
            compare(stage.auto.optionsItem !== null, data.how === "fewer options");
    }

    // What clips the field does not clip the list
    function test_inAClippedItem() {
        const stage = createStage();
        const box = createTemporaryObject(clippedComponent, stage) as Item;
        stage.auto.parent = box;
        open(stage);
        compare(rectOf(stage.auto.optionsItem, stage), Qt.rect(40, 156, 300, 200));
        mouseClick(optionOf(stage.auto, 2));
        compare(stage.chosen, ["chameleon"]);
    }

    function test_mirrored() {
        const stage = createStage();
        stage.auto.LayoutMirroring.enabled = true;
        stage.auto.LayoutMirroring.childrenInherit = true;
        open(stage);
        // asked for anew each time: a ListView makes its rows again when it is turned round
        const side = () => (optionOf(stage.auto, 0).labelItem as Label).effectiveHorizontalAlignment;
        compare(side(), Text.AlignRight);
        compare(rectOf(stage.auto.optionsItem, stage), Qt.rect(40, 156, 300, 200));
        stage.auto.LayoutMirroring.enabled = false;
        compare(side(), Text.AlignLeft);
        stage.auto.LayoutMirroring.enabled = true;
        compare(side(), Text.AlignRight);
    }

    function test_goes_data(): var {
        return [
            {
                tag: "disabled",
                property: "enabled"
            },
            {
                tag: "hidden",
                property: "visible"
            }
        ];
    }

    function test_goes(data: var) {
        const stage = createStage();
        open(stage);
        stage.auto[data.property] = false;
        compare(stage.auto.optionsItem, null);
        // Qt gives an item that is there again its focus back, and the options come with it
        stage.auto[data.property] = true;
        verify(stage.auto.fieldItem.activeFocus);
        verify(stage.auto.optionsItem);
    }

    function test_disabledField() {
        const stage = createStage();
        stage.auto.enabled = false;
        mouseClick(stage.auto);
        verify(!stage.auto.fieldItem.activeFocus);
        compare(stage.asked, []);
        compare(stage.auto.optionsItem, null);
    }

    // The options go with the Autocomplete
    function test_destroyedWhileOpen() {
        const stage = createStage();
        const overlay = testCase.T.Overlay.overlay;
        const before = overlay.children.length;
        open(stage);
        compare(overlay.children.length, before + 1);
        stage.auto.destroy();
        tryVerify(() => stage.auto === null);
        tryVerify(() => overlay.children.length === before);
    }

    function test_initialValue() {
        const stage = createTemporaryObject(initialComponent, testCase.parent) as Item;
        const auto = stage.children[0] as Autocomplete;
        compare(auto.fieldItem.text, "goose");
        compare(auto.fieldItem.cursorPosition, 5);
        compare(auto.optionsItem, null);
        compare(auto.options, []);
        auto.forceActiveFocus();
        compare(auto.options, ["goose"]);
        verify(auto.optionsItem);
    }

    // The size is the field's
    function test_ownField() {
        const stage = createStage();
        compare(stage.auto.implicitHeight, stage.auto.fieldItem.implicitHeight);
        compare(stage.auto.fieldItem.width, 300);
        stage.auto.optionsBuilder = text => testCase.animals;
        open(stage);
        type("ab");
        // another one takes over the text and the focus
        stage.auto.fieldViewBuilder = barComponent;
        const bar = stage.auto.fieldItem as SearchBar;
        verify(bar);
        compare(bar.text, "ab");
        verify(bar.activeFocus);
        verify(stage.auto.optionsItem);
        keyClick(Qt.Key_Down);
        compare(stage.auto.highlightedIndex, 1);
        mouseClick(optionOf(stage.auto, 1));
        compare(bar.text, "bobcat");
        verify(bar.activeFocus);
    }

    // The source's focusNode with a textEditingController
    function test_fieldElsewhere() {
        const stage = createStage();
        stage.auto.height = undefined;
        stage.auto.field = stage.other;
        tryCompare(stage.auto, "implicitHeight", 0);
        compare(stage.auto.fieldItem, stage.other);
        stage.other.forceActiveFocus();
        verify(stage.auto.optionsItem);
        // at the Autocomplete, not at the field
        compare(rectOf(stage.auto.optionsItem, stage), Qt.rect(40, 100, 300, 200));
        keyClick(Qt.Key_Down);
        mouseClick(optionOf(stage.auto, 2));
        compare(stage.other.text, "chameleon");
        verify(stage.other.activeFocus);
        // and back
        stage.auto.field = null;
        tryVerify(() => stage.auto.fieldItem !== null);
        verify(stage.auto.fieldItem !== stage.other);
        compare(stage.auto.optionsItem, null);
        stage.other.forceActiveFocus();
        type("a");
        compare(stage.auto.optionsItem, null);
    }

    // One that is hidden shows nothing and takes no key of the field
    function test_hiddenWithAFieldElsewhere() {
        const stage = createStage();
        stage.auto.field = stage.other;
        stage.auto.visible = false;
        stage.other.forceActiveFocus();
        type("a");
        compare(stage.auto.optionsItem, null);
        verify(stage.auto.options.length > 0);
        keyClick(Qt.Key_Up);
        keyClick(Qt.Key_Escape);
        keyClick(Qt.Key_Return);
        compare(stage.passed, [Qt.Key_Up, Qt.Key_Escape, Qt.Key_Return]);
        compare(stage.chosen, []);
        stage.auto.visible = true;
        verify(stage.auto.optionsItem);
    }

    // The field outlives the Autocomplete and is an ordinary one again
    function test_leavesTheFieldElsewhere() {
        const stage = createStage();
        stage.auto.field = stage.other;
        stage.other.forceActiveFocus();
        verify(stage.auto.optionsItem);
        failOnWarning(/./);
        stage.auto.destroy();
        tryVerify(() => stage.auto === null);
        type("ab");
        keyClick(Qt.Key_Up);
        keyClick(Qt.Key_Escape);
        keyClick(Qt.Key_Return);
        compare(stage.passed, [Qt.Key_Up, Qt.Key_Escape, Qt.Key_Return]);
        compare(stage.other.text, "ab");
    }

    // ... or goes before it, with the list open
    function test_fieldElsewhereGoes() {
        const stage = createStage();
        const field = createTemporaryObject(fieldComponent, stage) as TextField;
        stage.auto.field = field;
        field.forceActiveFocus();
        verify(stage.auto.optionsItem);
        field.destroy();
        tryVerify(() => stage.auto.field === null);
        tryCompare(stage.auto, "optionsItem", null);
        tryVerify(() => stage.auto.fieldItem !== null);
        open(stage);
        mouseClick(optionOf(stage.auto, 0));
        compare(stage.chosen, ["aardvark"]);
    }

    // The highlight is one of the options in every moment in which something shows them
    function test_highlightIsNeverOutside() {
        const stage = createStage();
        const auto = stage.auto;
        const people = testCase.animals.map(animal => ({
                    name: animal
                }));
        auto.displayStringForOption = animal => animal.name;
        auto.optionsBuilder = text => people.filter(animal => animal.name.includes(text));
        auto.optionsViewBuilder = createTemporaryObject(strictListComponent, testCase, {
            auto: auto
        }).view;
        open(stage);
        keyClick(Qt.Key_PageDown);
        keyClick(Qt.Key_PageDown);
        compare(auto.optionsItem.shown, "iguana");
        type("ar");
        compare(auto.optionsItem.shown, "jaguar");
        type("x");
        compare(auto.optionsItem, null);
        compare(auto.highlightedIndex, 0);
        keyClick(Qt.Key_Backspace);
        compare(auto.optionsItem.shown, "aardvark");
    }

    // The same value twice is two options
    function test_sameOptionTwice() {
        const stage = createStage();
        stage.auto.optionsBuilder = text => ["one", "one", "two"];
        open(stage);
        keyClick(Qt.Key_Down);
        verify(!optionOf(stage.auto, 0).highlighted);
        verify(optionOf(stage.auto, 1).highlighted);
        keyClick(Qt.Key_Return);
        compare(stage.chosen, ["one"]);
    }

    function test_ownList() {
        const stage = createStage();
        const auto = stage.auto;
        auto.optionsViewBuilder = createTemporaryObject(ownListComponent, testCase, {
            auto: auto
        }).view;
        open(stage);
        compare(auto.optionsItem.objectName, "own");
        compare(rectOf(auto.optionsItem, stage), Qt.rect(40, 156, 300, 60));
        keyClick(Qt.Key_Down);
        compare(auto.optionsItem.shown, "bobcat");
        mouseClick(auto.optionsItem);
        compare(stage.chosen, ["bobcat"]);
        verify(auto.fieldItem.activeFocus);
        compare(auto.optionsItem, null);
    }

    function test_ownListTakesNoFocus_data(): var {
        return [
            {
                tag: "Tab",
                way: "Tab",
                scopes: 0
            },
            {
                tag: "Backtab",
                way: "Backtab",
                scopes: 0
            }
        ].concat(...["press", "finger", "press on a field", "forceActiveFocus", "option"].map(way => [0, 1, 2].map(scopes => ({
                        tag: `${way}, ${scopes} focus scopes`,
                        way: way,
                        scopes: scopes
                    }))));
    }

    function test_answerWhilePressed_data(): var {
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

    // An answer that comes between the press and the release leaves the option under them alone
    function test_answerWhilePressed(data: var) {
        const later = createTemporaryObject(laterComponent, testCase.parent) as Later;
        const auto = later.auto;
        const chosen = createTemporaryObject(spyComponent, testCase, {
            target: auto,
            signalName: "selected"
        }) as SignalSpy;
        auto.forceActiveFocus();
        later.waiting[0].resolve(["one", "two", "three"]);
        tryCompare(auto, "options", ["one", "two", "three"]);
        wait(50);
        type("t");
        const at = auto.optionAt(1).mapToItem(later, 50, 20);
        const finger = touchEvent(later);
        if (data.touch)
            finger.press(0, later, at.x, at.y).commit();
        else
            mousePress(later, at.x, at.y);
        later.waiting[1].resolve(["three"]);
        wait(20);
        compare(auto.options, ["one", "two", "three"]);
        if (data.touch)
            finger.release(0, later, at.x, at.y).commit();
        else
            mouseRelease(later, at.x, at.y);
        compare(chosen.count, 1);
        compare(chosen.signalArguments[0][0], "two");
        wait(20);
        compare(auto.fieldItem.text, "two");
        compare(auto.optionsItem, null);
    }

    // With a press that is given up the answer comes after it
    function test_answerAfterAPress() {
        const stage = createStage();
        open(stage);
        wait(50);
        const at = optionOf(stage.auto, 1).mapToItem(stage, 50, 20);
        mousePress(stage, at.x, at.y);
        stage.auto.fieldItem.text = "eleph";
        compare(stage.auto.options, testCase.animals);
        mouseMove(stage, 390, 590);
        mouseRelease(stage, 390, 590);
        tryCompare(stage.auto, "options", ["elephant"]);
        compare(stage.chosen, []);
        stage.auto.fieldItem.text = "";
        compare(stage.auto.options, testCase.animals);
    }

    // The source's ExcludeFocus (raw:658) with an app's own items, which take the focus elsewhere
    // (the Tab key does not come into a popup of Qt from the page), and with an option of the style's.
    // The page may have focus scopes of its own, as one in a StackView has: the field hears of no
    // loss there either, and the options stay.
    function test_ownListTakesNoFocus(data: var) {
        const stage = createStage();
        const auto = stage.auto;
        if (data.way !== "option")
            auto.optionsViewBuilder = focusableListComponent;
        for (let i = 0; i < data.scopes; ++i)
            auto.parent = createTemporaryObject(scopeComponent, auto.parent) as Item;
        const losses = createTemporaryObject(spyComponent, testCase, {
            target: auto.fieldItem,
            signalName: "activeFocusChanged"
        }) as SignalSpy;
        // the last field of the page, after which the overlay follows
        if (data.way === "Tab") {
            auto.parent = null;
            auto.parent = stage;
        }
        open(stage);
        wait(50);
        losses.clear();
        const shown = createTemporaryObject(spyComponent, testCase, {
            target: auto,
            signalName: "optionsItemChanged"
        }) as SignalSpy;
        const list = auto.optionsItem as FocusableList;
        switch (data.way) {
        case "option":
            optionOf(auto, 1).forceActiveFocus();
            break;
        case "press":
            mouseClick(list.button);
            compare(list.clicks.length, 1);
            break;
        case "finger":
            const finger = touchEvent(list.button);
            finger.press(0, list.button).commit();
            finger.release(0, list.button).commit();
            compare(list.clicks.length, 1);
            break;
        case "press on a field":
            mouseClick(list.input);
            break;
        case "forceActiveFocus":
            list.button.forceActiveFocus();
            break;
        case "Tab":
            keyClick(Qt.Key_Tab);
            break;
        case "Backtab":
            keyClick(Qt.Key_Backtab, Qt.ShiftModifier);
            break;
        }
        if (data.way.endsWith("ab")) {
            verify(stage.other.activeFocus);
            compare(auto.optionsItem, null);
            return;
        }
        verify(auto.fieldItem.activeFocus);
        compare(losses.count, 0);
        compare(shown.count, 0);
        verify(auto.optionsItem);
    }

    // In a dialog, whose popup is the outermost focus scope around the field: the focus goes neither
    // to the options nor to the page under the dialog
    function test_optionsInADialogTakeNoFocus() {
        const stage = createStage();
        stage.other.forceActiveFocus();
        const dialog = createTemporaryObject(autocompleteDialogComponent, stage) as AutocompleteDialog;
        dialog.open();
        tryVerify(() => dialog.opened);
        const auto = dialog.auto;
        auto.forceActiveFocus();
        verify(auto.optionsItem);
        wait(50);
        const losses = createTemporaryObject(spyComponent, testCase, {
            target: auto.fieldItem,
            signalName: "activeFocusChanged"
        }) as SignalSpy;
        const shown = createTemporaryObject(spyComponent, testCase, {
            target: auto,
            signalName: "optionsItemChanged"
        }) as SignalSpy;
        optionOf(auto, 1).forceActiveFocus();
        verify(auto.fieldItem.activeFocus);
        verify(dialog.activeFocus);
        verify(!stage.other.activeFocus);
        compare(losses.count, 0);
        compare(shown.count, 0);
        verify(dialog.opened);
        // a press selects, and the field still has the focus
        mouseClick(optionOf(auto, 1));
        compare(auto.fieldItem.text, "bobcat");
        verify(auto.fieldItem.activeFocus);
        verify(dialog.opened);
    }

    function test_focusThatTheAppMoves_data(): var {
        return [0, 1, 2].map(scopes => ({
                    tag: `${scopes} focus scopes`,
                    scopes: scopes
                }));
    }

    // An app that puts the focus elsewhere from its options: the field does not take it back
    function test_focusThatTheAppMoves(data: var) {
        const stage = createStage();
        const auto = stage.auto;
        auto.optionsViewBuilder = focusableListComponent;
        for (let i = 0; i < data.scopes; ++i)
            auto.parent = createTemporaryObject(scopeComponent, auto.parent) as Item;
        open(stage);
        wait(50);
        const list = auto.optionsItem as FocusableList;
        list.button.clicked.connect(() => stage.other.forceActiveFocus());
        mouseClick(list.button);
        verify(stage.other.activeFocus);
        verify(!auto.fieldItem.activeFocus);
        compare(auto.optionsItem, null);
        wait(300);
        verify(stage.other.activeFocus);
        verify(!auto.fieldItem.activeFocus);
        compare(auto.optionsItem, null);
    }

    function test_hover() {
        const stage = createStage();
        open(stage);
        const option = optionOf(stage.auto, 1);
        mouseMove(option);
        tryVerify(() => (option.background as ListTileSurface).hovered);
    }

    function test_wheel() {
        const stage = createStage();
        open(stage);
        const list = listOf(stage.auto);
        mouseWheel(list, 100, 100, 0, -120);
        tryVerify(() => list.contentY - list.originY > 0);
        verify(stage.auto.fieldItem.activeFocus);
        verify(stage.auto.optionsItem);
    }

    // raw:470-512
    function test_later() {
        const later = createTemporaryObject(laterComponent, testCase.parent) as Later;
        const auto = later.auto;
        auto.forceActiveFocus();
        compare(later.waiting.length, 1);
        compare(auto.optionsItem, null);
        later.waiting[0].resolve(["one", "two"]);
        tryVerify(() => auto.optionsItem !== null);
        type("a");
        // what was there stays until the answer comes
        compare(auto.options, ["one", "two"]);
        type("b");
        later.waiting[2].resolve(["newer"]);
        tryCompare(auto, "options", ["newer"]);
        later.waiting[1].resolve(["older", "older"]);
        wait(20);
        compare(auto.options, ["newer"]);
        // one that comes when the field has lost the focus shows nothing
        type("c");
        auto.enabled = false;
        later.waiting[3].resolve(["late"]);
        tryCompare(auto, "options", ["late"]);
        compare(auto.optionsItem, null);
    }

    function test_laterAndSelected() {
        const later = createTemporaryObject(laterComponent, testCase.parent) as Later;
        const auto = later.auto;
        auto.forceActiveFocus();
        later.waiting[0].resolve(["one", "two"]);
        tryVerify(() => auto.optionsItem !== null);
        type("o");
        mouseClick(auto.optionAt(0));
        compare(auto.fieldItem.text, "one");
        compare(auto.optionsItem, null);
        verify(auto.fieldItem.activeFocus);
        // the answer for "o" does not bring the list back over the choice
        later.waiting[1].resolve(["other"]);
        wait(20);
        compare(auto.options, ["one", "two"]);
        compare(auto.optionsItem, null);
        // the next text asks anew
        type("s");
        compare(later.waiting[2].text, "ones");
        later.waiting[2].resolve(["ones"]);
        tryVerify(() => auto.optionsItem !== null);
    }

    function test_rejected() {
        const later = createTemporaryObject(laterComponent, testCase.parent) as Later;
        const auto = later.auto;
        auto.forceActiveFocus();
        later.waiting[0].resolve(["one"]);
        tryVerify(() => auto.optionsItem !== null);
        type("a");
        ignoreWarning(/the options were rejected: no net/);
        later.waiting[1].reject("no net");
        wait(20);
        compare(auto.options, ["one"]);
        verify(auto.optionsItem);
        type("b");
        later.waiting[2].resolve(["two"]);
        tryCompare(auto, "options", ["two"]);
    }

    function test_goneBeforeTheAnswer_data(): var {
        return [
            {
                tag: "a Promise",
                own: false,
                rejected: false
            },
            {
                tag: "a rejected Promise",
                own: false,
                rejected: true
            },
            {
                tag: "an object of the app's own",
                own: true,
                rejected: false
            },
            {
                tag: "a rejected object of the app's own",
                own: true,
                rejected: true
            }
        ];
    }

    // A Promise keeps an error in its callbacks to itself, an object of the app's own hands it on
    function test_goneBeforeTheAnswer(data: var) {
        const later = createTemporaryObject(laterComponent, testCase.parent) as Later;
        let answer = null;
        if (data.own) {
            later.auto.optionsBuilder = text => ({
                        then: (resolve, reject) => answer = {
                                resolve: resolve,
                                reject: reject
                            }
                    });
        }
        later.auto.forceActiveFocus();
        if (!data.own)
            answer = later.waiting[0];
        verify(answer);
        later.auto.destroy();
        tryVerify(() => later.auto === null);
        // null as soon as it is told to go: it is gone when what is to be deleted has been
        wait(20);
        if (data.rejected)
            answer.reject("no network");
        else
            answer.resolve(["one"]);
        wait(20);
    }

    // An array the app goes on using
    function test_copyOfTheOptions() {
        const stage = createStage();
        const own = ["one", "two"];
        stage.auto.optionsBuilder = text => own;
        open(stage);
        own.pop();
        compare(stage.auto.options, ["one", "two"]);
        type("a");
        compare(stage.auto.options, ["one"]);
        compare(stage.auto.optionsItem.height, 52);
    }

    // A text the app sets asks for its options and shows them only with the focus
    function test_textOfTheApp() {
        const stage = createStage();
        stage.auto.fieldItem.text = "eleph";
        compare(stage.asked, ["eleph"]);
        compare(stage.auto.options, ["elephant"]);
        compare(stage.auto.optionsItem, null);
        open(stage);
        compare(stage.asked, ["eleph"]);
    }

    name: "Autocomplete"
    when: windowShown
    width: 400
    height: 600
    visible: true

    Component {
        id: stageComponent

        Stage {}
    }

    Component {
        id: laterComponent

        Later {}
    }

    Component {
        id: spyComponent

        SignalSpy {}
    }

    Component {
        id: barComponent

        SearchBar {}
    }

    Component {
        id: fieldComponent

        TextField {}
    }

    Component {
        id: validatedComponent

        TextField {
            validator: RegularExpressionValidator {
                regularExpression: /[a-z]{4,}/
            }
        }
    }

    Component {
        id: autocompleteDialogComponent

        AutocompleteDialog {}
    }

    Component {
        id: scopeComponent

        FocusScope {
            width: 400
            height: 600
        }
    }

    Component {
        id: focusableListComponent

        FocusableList {}
    }

    Component {
        id: translateComponent

        Translate {}
    }

    Component {
        id: clippedComponent

        Item {
            width: 400
            height: 160
            clip: true
        }
    }

    Component {
        id: dialogComponent

        Dialog {
            contentItem: Autocomplete {
                optionsBuilder: text => testCase.animals.slice(0, 2)
            }
        }
    }

    Component {
        id: strictListComponent

        QtObject {
            id: strict

            property Autocomplete auto
            property Component view: Component {
                Item {
                    property string shown: strict.auto.options[strict.auto.highlightedIndex].name

                    implicitHeight: 60
                }
            }
        }
    }

    Component {
        id: keysComponent

        TextField {
            Keys.onDownPressed: event => event.accepted = true
        }
    }

    Component {
        id: escapeComponent

        EscapeArea {}
    }

    Component {
        id: flickComponent

        Flickable {
            width: 400
            height: 600
            contentHeight: 2000
        }
    }

    Component {
        id: initialComponent

        Item {
            width: 400
            height: 600

            Autocomplete {
                width: 300
                initialValue: "goose"
                optionsBuilder: text => testCase.animals.filter(animal => animal.includes(text))
            }
        }
    }

    Component {
        id: ownListComponent

        QtObject {
            id: own

            property Autocomplete auto
            property Component view: Component {
                Rectangle {
                    property string shown: own.auto.options[own.auto.highlightedIndex]

                    objectName: "own"
                    implicitHeight: 60

                    TapHandler {
                        gesturePolicy: TapHandler.ReleaseWithinBounds
                        onTapped: own.auto.select(own.auto.options[own.auto.highlightedIndex])
                    }
                }
            }
        }
    }
}
