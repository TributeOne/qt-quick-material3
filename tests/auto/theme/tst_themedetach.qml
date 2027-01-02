// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T
import QtTest
import Material3

// An item that leaves its parent or its window keeps the values it has: no change signal
// and no binding that reads them runs again, as a view's row that is about to be deleted
// would run them for nothing. Once it is placed again, it takes the values of its new place.
TestCase {
    id: testCase

    // Every change signal of Theme, each of them watched on the row
    readonly property list<string> changeSignals: ["brightnessChanged", "platformChanged", "fontFamilyChanged", "colorSchemeSeedChanged", "colorSchemeOverridesChanged", "textScaleChanged", "nativeTrackingChanged", "nativeLineHeightChanged", "selectionControlsChanged", "selectionLookChanged", "selectionShareChanged", "selectionMenuChanged", "selectionLoupeChanged", "styleVariantChanged", "motionSchemeChanged", "iconSetChanged", "tooltipsChanged", "darkChanged", "colorSchemeChanged", "textThemeChanged", "visualDensityChanged", "tapTargetSizeChanged"]

    // A row that reads every value of its Theme in one binding and counts how often it runs
    component ThemedRow: Item {
        property int evaluations: 0
        readonly property string read: note([Theme.brightness, Theme.platform, Theme.fontFamily, Theme.colorSchemeSeed, Theme.colorSchemeOverrides.secondary, Theme.textScale, Theme.nativeTracking, Theme.nativeLineHeight, Theme.selectionControls, Theme.selectionLook, Theme.selectionShare, Theme.styleVariant, Theme.motionScheme, Theme.iconSet, Theme.tooltips, Theme.dark, Theme.colorScheme.primary, Theme.textTheme.bodyLarge.lineHeight, Theme.textTheme.bodyLarge.letterSpacing, Theme.visualDensity.vertical, Theme.tapTargetSize].join("|"))

        function note(text: string): string {
            evaluations += 1;
            return text;
        }
    }

    // A place whose values all differ from the defaults
    component Place: Item {
        property alias pane: paneItem
        property alias row: rowItem

        Theme.brightness: Theme.Dark
        Theme.platform: Theme.Fuchsia
        Theme.fontFamily: "Family A"
        Theme.colorSchemeSeed: "#336699"
        Theme.colorSchemeOverrides: ({
                secondary: "#ff0000"
            })
        Theme.textScale: 1.3
        Theme.nativeTracking: true
        Theme.nativeLineHeight: true
        Theme.selectionControls: Theme.StyleControls
        Theme.selectionLook: Theme.MaterialLook
        Theme.selectionShare: true
        Theme.styleVariant: Theme.Material3Expressive
        Theme.motionScheme: Theme.StandardMotion
        Theme.iconSet: Theme.MaterialSymbolsRounded
        Theme.tooltips: false
        Theme.visualDensity: "comfortable"
        Theme.tapTargetSize: Theme.ShrinkWrap

        Item {
            id: paneItem

            ThemedRow {
                id: rowItem
            }
        }
    }

    // A window with a theme of its own, as an app sets it, and a row two items down
    component PlaceWindow: Window {
        property alias pane: windowPane
        property alias row: windowRow

        width: 200
        height: 200
        visible: true
        Theme.brightness: Theme.Dark
        Theme.textScale: 1.3
        Theme.nativeTracking: true
        Theme.nativeLineHeight: true
        Theme.visualDensity: "comfortable"

        Item {
            id: windowPane

            ThemedRow {
                id: windowRow
            }
        }
    }

    // The spies of every change signal of theme, which the test case deletes after the test
    function spiesOn(theme: Theme): list<SignalSpy> {
        const spies = [];
        for (const signalName of changeSignals) {
            spies.push(createTemporaryObject(spyComponent, testCase, {
                target: theme,
                signalName: signalName
            }) as SignalSpy);
        }
        return spies;
    }

    // The names of the signals the spies heard, empty when none
    function heard(spies: list<SignalSpy>): list<string> {
        const names = [];
        for (const spy of spies) {
            if (spy.count > 0)
                names.push(spy.signalName + " x" + spy.count);
        }
        return names;
    }

    function createPlace(): Place {
        return createTemporaryObject(placeComponent, testCase) as Place;
    }

    function test_rowWithoutParentKeepsItsValues() {
        const place = createPlace();
        verify(place);
        const row = place.row;
        const before = row.read;
        compare(row.Theme.textScale, 1.3);
        const spies = spiesOn(row.Theme);
        const evaluations = row.evaluations;

        row.parent = null;
        compare(heard(spies), []);
        compare(row.evaluations, evaluations);
        compare(row.read, before);
        compare(row.Theme.textScale, 1.3);
        compare(row.Theme.nativeLineHeight, true);
        compare(row.Theme.styleVariant, Theme.Material3Expressive);
        compare(row.Theme.motionScheme, Theme.StandardMotion);
        compare(row.Theme.tooltips, false);
        compare(row.Theme.dark, true);
    }

    // The row keeps its parent; the pane above it leaves the tree, and the row its window
    function test_rowOutOfItsWindowKeepsItsValues() {
        const window = createTemporaryObject(windowComponent, testCase) as PlaceWindow;
        verify(window);
        const row = window.row;
        verify(row.Window.window);
        const before = row.read;
        compare(row.Theme.textScale, 1.3);
        const spies = spiesOn(row.Theme);
        const evaluations = row.evaluations;

        window.pane.parent = null;
        verify(!row.Window.window);
        compare(heard(spies), []);
        compare(row.evaluations, evaluations);
        compare(row.read, before);
        compare(row.Theme.textScale, 1.3);
        compare(row.Theme.visualDensity.vertical, -1);
    }

    // Out of the tree and back into another place: the values of that place, with signals
    function test_rowPlacedAgainTakesTheNewPlace() {
        const place = createPlace();
        const row = place.row;
        row.parent = null;
        const other = createTree();
        other.Theme.textScale = 2;
        const spies = spiesOn(row.Theme);
        const evaluations = row.evaluations;

        row.parent = other;
        compare(row.Theme.textScale, 2);
        compare(row.Theme.nativeLineHeight, false);
        compare(row.Theme.brightness, Theme.System);
        verify(heard(spies).indexOf("textScaleChanged x1") >= 0);
        verify(heard(spies).indexOf("nativeLineHeightChanged x1") >= 0);
        verify(heard(spies).indexOf("textThemeChanged x1") >= 0);
        compare(row.Theme.styleVariant, Theme.Material3);
        compare(row.Theme.motionScheme, Theme.ExpressiveMotion);
        verify(heard(spies).indexOf("styleVariantChanged x1") >= 0);
        verify(heard(spies).indexOf("motionSchemeChanged x1") >= 0);
        verify(row.evaluations > evaluations);
    }

    // Straight from one place into another of other values
    function test_rowMovedTakesTheNewPlace() {
        const place = createPlace();
        const row = place.row;
        const other = createTree();
        other.Theme.textScale = 2;
        const spies = spiesOn(row.Theme);

        row.parent = other;
        compare(row.Theme.textScale, 2);
        verify(row.Theme.platform !== Theme.Fuchsia);
        verify(heard(spies).indexOf("textScaleChanged x1") >= 0);
        verify(heard(spies).indexOf("platformChanged x1") >= 0);
    }

    // Out of the tree and back into a place of the same values: nothing changes
    function test_rowPlacedAgainInTheSameValuesHearsNothing() {
        const place = createPlace();
        const row = place.row;
        row.parent = null;
        const twin = createPlace();
        const spies = spiesOn(row.Theme);
        const evaluations = row.evaluations;

        row.parent = twin.pane;
        compare(heard(spies), []);
        compare(row.evaluations, evaluations);
        compare(row.Theme.textScale, 1.3);

        // and it follows that place from then on
        twin.Theme.textScale = 0.9;
        compare(row.Theme.textScale, 0.9);
        compare(heard(spies), ["textScaleChanged x1", "textThemeChanged x1"]);
    }

    // Out of the tree while its old place changes, then back under the same parent: the
    // place's new values, straight from the kept ones, without a detour over the defaults
    function test_rowBackUnderAChangedParentTakesItsNewValues() {
        const place = createPlace();
        const row = place.row;
        row.parent = null;
        place.Theme.textScale = 1.7;
        place.Theme.brightness = Theme.Light;
        compare(row.Theme.textScale, 1.3);
        const spies = spiesOn(row.Theme);

        row.parent = place.pane;
        compare(row.Theme.textScale, 1.7);
        compare(row.Theme.brightness, Theme.Light);
        compare(row.Theme.nativeLineHeight, true);
        compare(row.Theme.platform, Theme.Fuchsia);
        const names = heard(spies);
        verify(names.indexOf("textScaleChanged x1") >= 0, names.join(","));
        verify(names.indexOf("brightnessChanged x1") >= 0, names.join(","));
        // what did not change at the place is not heard, as it would be over the defaults
        for (const name of ["platformChanged", "nativeLineHeightChanged", "nativeTrackingChanged", "visualDensityChanged", "tapTargetSizeChanged", "fontFamilyChanged"])
            verify(!names.some(n => n.startsWith(name + " ")), names.join(","));
    }

    // The same with a window: the pane leaves it, the window's values change, the pane goes
    // back into it
    function test_rowBackIntoAChangedWindowTakesItsNewValues() {
        const window = createTemporaryObject(windowComponent, testCase) as PlaceWindow;
        verify(window);
        const row = window.row;
        const pane = window.pane;
        const content = pane.parent;
        pane.parent = null;
        verify(!row.Window.window);
        window.Theme.textScale = 1.7;
        const spies = spiesOn(row.Theme);

        pane.parent = content;
        verify(row.Window.window);
        compare(row.Theme.textScale, 1.7);
        compare(row.Theme.nativeLineHeight, true);
        compare(row.Theme.dark, true);
        const names = heard(spies);
        verify(names.indexOf("textScaleChanged x1") >= 0, names.join(","));
        for (const name of ["brightnessChanged", "darkChanged", "nativeLineHeightChanged", "nativeTrackingChanged", "visualDensityChanged", "platformChanged"])
            verify(!names.some(n => n.startsWith(name + " ")), names.join(","));
    }

    // Back into the same window whose values stayed: nothing is heard, nothing runs again
    function test_rowBackIntoTheSameWindowHearsNothing() {
        const window = createTemporaryObject(windowComponent, testCase) as PlaceWindow;
        verify(window);
        const row = window.row;
        const pane = window.pane;
        const content = pane.parent;
        pane.parent = null;
        const spies = spiesOn(row.Theme);
        const evaluations = row.evaluations;

        pane.parent = content;
        verify(row.Window.window);
        compare(heard(spies), []);
        compare(row.evaluations, evaluations);
        compare(row.Theme.textScale, 1.3);
    }

    // A value set on the row itself stays when it leaves and when it is placed again
    function test_ownValueStaysOutOfTheTree() {
        const place = createPlace();
        const row = place.row;
        row.Theme.textScale = 0.8;
        row.parent = null;
        compare(row.Theme.textScale, 0.8);
        const other = createTree();
        row.parent = other;
        compare(row.Theme.textScale, 0.8);
        compare(row.Theme.nativeLineHeight, false);
    }

    // Placed again where no item and no window has a Theme: the defaults, from the engine's
    // object, which was its attached parent while it was out of the tree too
    function test_rowPlacedAgainWhereNothingIsSetTakesTheDefaults() {
        const place = createPlace();
        const row = place.row;
        row.parent = null;
        compare(row.Theme.textScale, 1.3);
        const bare = createTree();
        const spies = spiesOn(row.Theme);

        row.parent = bare;
        compare(row.Theme.textScale, 1);
        compare(row.Theme.nativeLineHeight, false);
        compare(row.Theme.brightness, Theme.System);
        verify(heard(spies).indexOf("textScaleChanged x1") >= 0);
        verify(heard(spies).indexOf("textThemeChanged x1") >= 0);

        // and out and in again: it keeps the defaults it has now, nothing more is heard
        const heardBefore = heard(spies);
        const evaluations = row.evaluations;
        row.parent = null;
        row.parent = bare;
        compare(heard(spies), heardBefore);
        compare(row.evaluations, evaluations);
        compare(row.Theme.textScale, 1);
    }

    // Straight from a window with a theme into one that sets none: the defaults, each
    // changed value heard once
    function test_rowMovedIntoABareWindowTakesTheDefaults() {
        const window = createTemporaryObject(windowComponent, testCase) as PlaceWindow;
        const bare = createTemporaryObject(bareWindowComponent, testCase) as Window;
        verify(window && bare);
        const row = window.row;
        compare(row.Theme.textScale, 1.3);
        const spies = spiesOn(row.Theme);

        row.parent = bare.contentItem;
        compare(row.Window.window, bare);
        compare(row.Theme.textScale, 1);
        compare(row.Theme.nativeLineHeight, false);
        compare(row.Theme.brightness, Theme.System);
        const names = heard(spies);
        verify(names.indexOf("textScaleChanged x1") >= 0, names.join(","));
        verify(names.indexOf("nativeLineHeightChanged x1") >= 0, names.join(","));
        verify(names.indexOf("visualDensityChanged x1") >= 0, names.join(","));
        verify(names.every(n => n.endsWith(" x1")), names.join(","));
    }

    // The pane of a window leaves it and goes into a window that sets no theme: the row,
    // whose own parent never changed, gets the defaults once it is in that window
    function test_paneIntoABareWindowGivesItsRowTheDefaults() {
        const window = createTemporaryObject(windowComponent, testCase) as PlaceWindow;
        const bare = createTemporaryObject(bareWindowComponent, testCase) as Window;
        verify(window && bare);
        const row = window.row;
        const pane = window.pane;
        pane.parent = null;
        compare(row.Theme.textScale, 1.3);
        const spies = spiesOn(row.Theme);

        pane.parent = bare.contentItem;
        compare(row.Window.window, bare);
        compare(row.Theme.textScale, 1);
        compare(row.Theme.nativeLineHeight, false);
        compare(row.Theme.brightness, Theme.System);
        const names = heard(spies);
        verify(names.indexOf("textScaleChanged x1") >= 0, names.join(","));
        verify(names.indexOf("nativeTrackingChanged x1") >= 0, names.join(","));
        verify(names.every(n => n.endsWith(" x1")), names.join(","));
    }

    // A popup whose parent is a row follows the row: nothing while the row is out of the
    // tree, the new values once it is placed again
    function test_popupOfADetachedRowFollowsIt() {
        const place = createPlace();
        const row = place.row;
        const popup = createTemporaryObject(popupComponent, testCase, {
            parent: row
        }) as T.Popup;
        verify(popup);
        compare(popup.Theme.textScale, 1.3);
        compare(popup.Theme.platform, Theme.Fuchsia);
        const spies = spiesOn(popup.Theme);

        row.parent = null;
        compare(heard(spies), []);
        compare(popup.Theme.textScale, 1.3);

        const other = createTree();
        other.Theme.textScale = 2;
        row.parent = other;
        compare(popup.Theme.textScale, 2);
        compare(popup.Theme.nativeLineHeight, false);
        const names = heard(spies);
        verify(names.indexOf("textScaleChanged x1") >= 0, names.join(","));
        verify(names.indexOf("platformChanged x1") >= 0, names.join(","));
        verify(names.every(n => n.endsWith(" x1")), names.join(","));
    }

    // An item made out of every tree has the defaults, as before
    function test_itemMadeWithoutParentHasTheDefaults() {
        const row = rowComponent.createObject(null) as ThemedRow;
        verify(row);
        compare(row.Theme.textScale, 1);
        compare(row.Theme.brightness, Theme.System);
        compare(row.Theme.nativeLineHeight, false);
        row.destroy();
    }

    function createTree(): Item {
        return createTemporaryObject(treeComponent, testCase) as Item;
    }

    name: "ThemeDetach"
    when: windowShown
    width: 200
    height: 200
    visible: true

    Component {
        id: placeComponent

        Place {}
    }

    Component {
        id: windowComponent

        PlaceWindow {}
    }

    Component {
        id: bareWindowComponent

        Window {
            width: 200
            height: 200
            visible: true
        }
    }

    Component {
        id: popupComponent

        T.Popup {
            popupType: T.Popup.Item
        }
    }

    Component {
        id: rowComponent

        ThemedRow {}
    }

    Component {
        id: treeComponent

        Item {}
    }

    Component {
        id: spyComponent

        SignalSpy {}
    }
}
