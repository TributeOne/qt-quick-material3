// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Templates as T
import QtTest
import Material3

// A popup takes its theme from its parent item (Popup.parent), before and after it opens,
// and not from the window Qt hangs it into once it is open (decision 0017). What is drawn
// in it has the colors of the place it was declared from the first frame on, and a
// Behavior on color has no jump to animate. With the parent null or the window's overlay
// the popup follows the window.
//
// The system's color mode cannot be set offscreen, so every case sets the brightness it
// expects and the opposite one on the window.
TestCase {
    id: testCase

    // What a popup's content draws: a surface whose color changes are animated over
    // 200 ms, as the controls of the style animate theirs, and a Label, whose color is the
    // theme's onSurface
    component Content: Item {
        property alias swatch: swatchItem
        property alias label: labelItem

        implicitWidth: 120
        implicitHeight: 80

        Rectangle {
            id: swatchItem

            width: 40
            height: 40
            color: swatchItem.Theme.colorScheme.surface

            Behavior on color {
                ColorAnimation {
                    duration: 200
                }
            }
        }

        Label {
            id: labelItem

            y: 40
            text: "Label"
        }
    }

    component Scene: ApplicationWindow {
        property alias lightItem: lightPlace
        property alias seedItem: seedPlace
        property alias popup: lightPopup
        property alias content: lightContent
        property alias windowPopup: windowLevelPopup
        property alias windowContent: windowLevelContent
        property alias overlayPopup: overlayLevelPopup
        property alias overlayContent: overlayLevelContent
        property alias ownPopup: ownThemePopup
        property alias ownContent: ownThemeContent
        property alias separatePopup: separateWindowPopup
        readonly property Item overlayItem: T.Overlay.overlay

        width: 300
        height: 300
        visible: true
        Theme.brightness: Theme.Dark

        // a popup declared in the window itself: its parent is the window's content item
        T.Popup {
            id: windowLevelPopup

            popupType: T.Popup.Item

            Content {
                id: windowLevelContent
            }
        }

        Item {
            id: lightPlace

            width: 150
            height: 300
            Theme.brightness: Theme.Light

            T.Popup {
                id: lightPopup

                popupType: T.Popup.Item

                Content {
                    id: lightContent
                }
            }

            T.Popup {
                id: overlayLevelPopup

                parent: T.Overlay.overlay
                popupType: T.Popup.Item

                Content {
                    id: overlayLevelContent
                }
            }

            T.Popup {
                id: ownThemePopup

                popupType: T.Popup.Item
                Theme.brightness: Theme.Dark

                Content {
                    id: ownThemeContent
                }
            }

            T.Popup {
                id: separateWindowPopup

                popupType: T.Popup.Window

                Content {}
            }
        }

        Item {
            id: seedPlace

            x: 150
            width: 150
            height: 300
            Theme.colorSchemeSeed: "#336699"
        }
    }

    // A popup whose parent is an item in its own content, in a light item of a dark
    // window. Nothing reads a Theme before the test does.
    component SelfParentScene: ApplicationWindow {
        property alias popup: selfPopup
        property alias inner: selfInner

        width: 200
        height: 200
        visible: true
        Theme.brightness: Theme.Dark

        Item {
            anchors.fill: parent
            Theme.brightness: Theme.Light

            T.Popup {
                id: selfPopup

                parent: selfInner
                popupType: T.Popup.Item

                Item {
                    id: selfInner

                    implicitWidth: 40
                    implicitHeight: 40
                }
            }
        }
    }

    // Two popups whose parents are items in each other's content
    component CrossParentScene: ApplicationWindow {
        property alias first: firstPopup
        property alias second: secondPopup
        property alias firstInner: firstInnerItem
        property alias secondInner: secondInnerItem

        width: 200
        height: 200
        visible: true
        Theme.brightness: Theme.Dark

        Item {
            anchors.fill: parent
            Theme.brightness: Theme.Light

            T.Popup {
                id: firstPopup

                parent: secondInnerItem
                popupType: T.Popup.Item

                Item {
                    id: firstInnerItem

                    implicitWidth: 40
                    implicitHeight: 40
                }
            }

            T.Popup {
                id: secondPopup

                parent: firstInnerItem
                popupType: T.Popup.Item

                Item {
                    id: secondInnerItem

                    implicitWidth: 40
                    implicitHeight: 40
                }
            }
        }
    }

    // An Android item with a popup that is macOS
    component DensityScene: ApplicationWindow {
        property alias place: densityPlace
        property alias popup: densityPopup

        width: 200
        height: 200
        visible: true

        Item {
            id: densityPlace

            anchors.fill: parent
            Theme.platform: Theme.Android

            T.Popup {
                id: densityPopup

                popupType: T.Popup.Item
                Theme.platform: Theme.MacOS

                Item {
                    implicitWidth: 40
                    implicitHeight: 40
                }
            }
        }
    }

    // the light and dark baseline schemes, from objects that set the brightness themselves
    property Item lightReference: Item {
        Theme.brightness: Theme.Light
    }
    property Item darkReference: Item {
        Theme.brightness: Theme.Dark
    }

    function createScene(): Scene {
        const scene = createTemporaryObject(sceneComponent, testCase) as Scene;
        verify(scene);
        // a mistake in the test, not in the theme: the two schemes must tell apart
        verify(!Qt.colorEqual(testCase.lightReference.Theme.colorScheme.surface, testCase.darkReference.Theme.colorScheme.surface));
        verify(!Qt.colorEqual(testCase.lightReference.Theme.colorScheme.onSurface, testCase.darkReference.Theme.colorScheme.onSurface));
        return scene;
    }

    // What the content of a popup draws, against the scheme it must have
    function swatchIs(content: Content, color: color): bool {
        return Qt.colorEqual(content.swatch.color, color);
    }

    // Waits until a color animation of the swatch has reached the color, on the condition
    // and not on the clock, so that a loaded machine does not fail the test
    function waitForSurface(content: Content, color: color) {
        tryVerify(() => testCase.swatchIs(content, color), 5000, `the swatch reaches ${color}`);
    }

    function verifyContent(content: Content, dark: bool, moment: string) {
        const scheme = dark ? testCase.darkReference.Theme.colorScheme : testCase.lightReference.Theme.colorScheme;
        verify(Qt.colorEqual(content.swatch.color, scheme.surface), `${moment}: the swatch is ${content.swatch.color}, expected ${scheme.surface}`);
        verify(Qt.colorEqual(content.label.color, scheme.onSurface), `${moment}: the label is ${content.label.color}, expected ${scheme.onSurface}`);
        compare(content.label.Theme.dark, dark, `${moment}: the label's Theme.dark`);
    }

    // Opens a popup and checks its content at once, after one frame and settled
    function openAndVerify(popup: T.Popup, content: Content, dark: bool) {
        popup.open();
        verifyContent(content, dark, "right after open()");
        waitForRendering(popup.contentItem);
        verifyContent(content, dark, "one frame after open()");
        tryCompare(popup, "opened", true);
        // longer than the animation of the swatch
        wait(250);
        verifyContent(content, dark, "settled");
    }

    // Also the guard of the weakness of decision 0017: the popup is recognized by the class
    // names of Qt Quick Controls. Were they renamed, the popup would follow the dark
    // window again and this case would fail.
    function test_popupFollowsTheItemThatDeclaresIt() {
        const scene = createScene();
        compare(scene.popup.Theme.dark, false, "the popup is recognized and follows its parent item");
        verifyContent(scene.content, false, "before open()");
        openAndVerify(scene.popup, scene.content, false);
        compare(scene.popup.Theme.brightness, Theme.Light);

        // and it follows later changes of the item
        scene.lightItem.Theme.brightness = Theme.Dark;
        compare(scene.popup.Theme.dark, true);
        verify(Qt.colorEqual(scene.content.label.color, testCase.darkReference.Theme.colorScheme.onSurface));
        scene.lightItem.Theme.brightness = Theme.Light;
        compare(scene.popup.Theme.dark, false);
        // a change of the window does not reach it
        scene.Theme.brightness = Theme.Light;
        scene.Theme.brightness = Theme.Dark;
        compare(scene.popup.Theme.dark, false);
        scene.popup.close();
        tryCompare(scene.popup, "visible", false);
        compare(scene.popup.Theme.dark, false, "after close()");
    }

    function test_popupInTheWindowFollowsTheWindow() {
        const scene = createScene();
        verifyContent(scene.windowContent, true, "before open()");
        openAndVerify(scene.windowPopup, scene.windowContent, true);
        // a change of the theme itself is animated
        scene.Theme.brightness = Theme.Light;
        compare(scene.windowContent.label.Theme.dark, false);
        wait(250);
        verifyContent(scene.windowContent, false, "after the window turned light");
        scene.windowPopup.close();
    }

    function test_popupFollowsAChangeOfItsParent() {
        const scene = createScene();
        // before opening
        scene.popup.parent = scene.seedItem;
        compare(scene.popup.Theme.dark, true);
        verify(Qt.colorEqual(scene.popup.Theme.colorSchemeSeed, "#336699"));
        verify(Qt.colorEqual(scene.content.label.Theme.colorScheme.onSurface, scene.seedItem.Theme.colorScheme.onSurface));
        scene.popup.open();
        tryCompare(scene.popup, "opened", true);
        verify(Qt.colorEqual(scene.popup.Theme.colorSchemeSeed, "#336699"));
        compare(scene.popup.Theme.dark, true);

        // after opening
        scene.popup.parent = scene.lightItem;
        compare(scene.popup.Theme.dark, false);
        verify(!scene.popup.Theme.colorSchemeSeed.valid);
        // the old parent is no longer followed
        scene.seedItem.Theme.colorSchemeSeed = "#993366";
        verify(!scene.popup.Theme.colorSchemeSeed.valid);
        scene.popup.close();
    }

    function test_popupInTheOverlayFollowsTheWindow() {
        const scene = createScene();
        compare(scene.overlayPopup.parent, scene.overlayItem);
        verifyContent(scene.overlayContent, true, "before open()");
        openAndVerify(scene.overlayPopup, scene.overlayContent, true);
        scene.Theme.brightness = Theme.Light;
        compare(scene.overlayPopup.Theme.dark, false);
        scene.overlayPopup.close();
    }

    function test_popupWithoutParentFollowsTheWindow() {
        const scene = createScene();
        scene.popup.parent = null;
        compare(scene.popup.parent, null);
        // Qt finds no window for a popup without parent; the popup follows the window of
        // the item that declares it, not that item, which is light, nor the system
        compare(scene.popup.Theme.dark, true, "with parent null the popup follows the window");
        // the change above is animated
        wait(250);
        verifyContent(scene.content, true, "with parent null");
        // and follows a change of the window
        scene.Theme.brightness = Theme.Light;
        compare(scene.popup.Theme.dark, false, "with parent null, after the window turned light");
        scene.lightItem.Theme.brightness = Theme.Dark;
        compare(scene.popup.Theme.dark, false, "with parent null, a change of the declaring item does not reach it");
        scene.lightItem.Theme.brightness = Theme.Light;
        scene.Theme.brightness = Theme.Dark;
        compare(scene.popup.Theme.dark, true);

        // a parent in the window again: the window, through the parent
        scene.popup.parent = scene.contentItem;
        compare(scene.popup.Theme.dark, true);
        wait(250);
        verifyContent(scene.content, true, "before open()");
        openAndVerify(scene.popup, scene.content, true);
        scene.popup.close();
    }

    // A parent inside the popup itself leads back to the popup: it has no theme of its own
    // to follow, and the popup follows the window as without a parent. Its theme is made
    // while the parent's is, which once recursed until the stack overflowed.
    function test_parentInsideThePopupFollowsTheWindow() {
        const scene = createTemporaryObject(selfParentComponent, testCase) as SelfParentScene;
        verify(scene);
        compare(scene.popup.parent, scene.inner);
        compare(scene.popup.Theme.dark, true, "the popup follows the window");
        compare(scene.inner.Theme.dark, true, "what is in it follows the popup");
        scene.Theme.brightness = Theme.Light;
        compare(scene.popup.Theme.dark, false, "after the window turned light");
        scene.Theme.brightness = Theme.Dark;
        compare(scene.popup.Theme.dark, true);
        // set later, after the theme exists
        scene.popup.parent = null;
        scene.popup.parent = scene.inner;
        compare(scene.popup.Theme.dark, true);
        scene.Theme.brightness = Theme.Light;
        compare(scene.popup.Theme.dark, false, "set later, after the window turned light");
    }

    // Two popups whose parents lie in each other
    function test_parentsInsideEachOtherFollowTheWindow() {
        const scene = createTemporaryObject(crossParentComponent, testCase) as CrossParentScene;
        verify(scene);
        compare(scene.first.parent, scene.secondInner);
        compare(scene.second.parent, scene.firstInner);
        compare(scene.first.Theme.dark, true, "the first popup follows the window");
        compare(scene.second.Theme.dark, true, "the second popup follows the window");
        scene.Theme.brightness = Theme.Light;
        compare(scene.first.Theme.dark, false, "the first, after the window turned light");
        compare(scene.second.Theme.dark, false, "the second, after the window turned light");
    }

    function test_popupKeepsItsOwnValues() {
        const scene = createScene();
        verifyContent(scene.ownContent, true, "before open()");
        openAndVerify(scene.ownPopup, scene.ownContent, true);
        scene.lightItem.Theme.brightness = Theme.Dark;
        scene.lightItem.Theme.brightness = Theme.Light;
        compare(scene.ownPopup.Theme.dark, true);
        // reset: it follows its parent item again
        scene.ownPopup.Theme.brightness = undefined;
        compare(scene.ownPopup.Theme.dark, false);
        // A real change of the theme: the swatch's color animation runs to its end, which
        // takes 200 ms of animation time and longer on a loaded machine.
        testCase.waitForSurface(scene.ownContent, testCase.lightReference.Theme.colorScheme.surface);
        verifyContent(scene.ownContent, false, "after the reset");
        scene.ownPopup.close();
    }

    // A popup in a window of its own also follows its parent item. Offscreen Qt may show
    // it as an item instead; the rule does not depend on that.
    function test_popupInAWindowOfItsOwnFollowsItsParent() {
        const scene = createScene();
        compare(scene.separatePopup.Theme.dark, false);
        scene.separatePopup.open();
        tryCompare(scene.separatePopup, "opened", true);
        compare(scene.separatePopup.Theme.dark, false);
        scene.separatePopup.close();
    }

    // A change reaches a popup once: from its source, and where the source is also the
    // attached parent Qt found (the window, for a popup in the overlay), not twice.
    function test_changeIsReportedOnce() {
        const scene = createScene();
        scene.overlayPopup.open();
        tryCompare(scene.overlayPopup, "opened", true);
        darkSpy.target = scene.overlayPopup.Theme;
        darkSpy.clear();
        scene.Theme.brightness = Theme.Light;
        compare(darkSpy.count, 1);
        scene.overlayPopup.close();

        darkSpy.target = scene.popup.Theme;
        darkSpy.clear();
        scene.lightItem.Theme.brightness = Theme.Dark;
        compare(darkSpy.count, 1);
        darkSpy.target = null;
    }

    // An input set on the popup's parent item reaches the popup also when what the parent
    // resolves stays the same: a density and a tap target size equal to the parent's
    // platform's change nothing there, but hold in the popup, whose own platform has others
    function test_inputThatChangesNothingAtTheSourceReachesThePopup() {
        const scene = createTemporaryObject(densityComponent, testCase) as DensityScene;
        verify(scene);
        compare(scene.popup.Theme.visualDensity.vertical, -2, "the popup's platform, macOS: compact");
        compare(scene.popup.Theme.tapTargetSize, Theme.ShrinkWrap);
        scene.popup.open();
        tryCompare(scene.popup, "opened", true);

        // Android's own: standard and padded (theme_data.dart:481-493, :3409-3414)
        scene.place.Theme.visualDensity = "standard";
        scene.place.Theme.tapTargetSize = Theme.Padded;
        compare(scene.place.Theme.visualDensity.vertical, 0);
        compare(scene.popup.Theme.visualDensity.vertical, 0, "the density set on the parent item");
        compare(scene.popup.Theme.visualDensity.horizontal, 0);
        compare(scene.popup.Theme.tapTargetSize, Theme.Padded, "the tap target size set on the parent item");

        // reset there: the popup's platform decides again
        scene.place.Theme.visualDensity = undefined;
        scene.place.Theme.tapTargetSize = undefined;
        compare(scene.popup.Theme.visualDensity.vertical, -2);
        compare(scene.popup.Theme.tapTargetSize, Theme.ShrinkWrap);
        scene.popup.close();
    }

    function test_destroyedParentLeavesThePopupWorking() {
        const scene = createScene();
        const place = createTemporaryObject(placeComponent, scene.contentItem) as Item;
        verify(place);
        scene.popup.parent = place;
        compare(scene.popup.Theme.platform, Theme.Fuchsia);
        place.destroy();
        // destroy() takes effect later
        tryVerify(() => scene.popup.parent !== place);
        // no crash, and a later parent is followed
        scene.popup.parent = scene.lightItem;
        compare(scene.popup.Theme.dark, false);
        verify(scene.popup.Theme.platform !== Theme.Fuchsia);
    }

    name: "PopupTheme"
    when: windowShown
    width: 200
    height: 200
    visible: true

    Component {
        id: sceneComponent

        Scene {}
    }

    Component {
        id: selfParentComponent

        SelfParentScene {}
    }

    Component {
        id: crossParentComponent

        CrossParentScene {}
    }

    Component {
        id: densityComponent

        DensityScene {}
    }

    SignalSpy {
        id: darkSpy

        signalName: "darkChanged"
    }

    Component {
        id: placeComponent

        Item {
            Theme.platform: Theme.Fuchsia
        }
    }
}
