// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtTest
import Material3

// The style's Dialog as the source's route of showDialog: modal, dismissed by a tap beside
// it when it is released (flutter: widgets/modal_barrier.dart:438) and by Escape
// (flutter: widgets/routes.dart:981-984), both only while barrierDismissible
// (dialog.dart:1626), nothing of a press beside reaches what lies below, nothing below is
// hovered, a dialog opened from a dialog, and the keys and the focus. While it closes it
// takes no pointer beside it and on its surface (flutter: widgets/routes.dart:1223-1225,
// 2281-2284). Framework lines read at 3.41.7.
//
// The window is the scene of the reference: 360 x 320. The dialog is 280 x 116 at
// (40, 102); (10, 10) is beside it, on what lies below.
TestCase {
    id: testCase

    component PlainDialog: Dialog {
        Theme.platform: Theme.MacOS
        Theme.brightness: Theme.Light
        title: "Title"

        Label {
            text: "Supporting text"
        }
    }

    // What lies below the dialog: a button, a tap handler and a hover-aware area over the
    // whole window, and a field that has the focus before the dialog opens
    component Below: Item {
        property alias button: button
        property alias field: field
        property alias area: area
        property int taps: 0

        anchors.fill: parent

        MouseArea {
            id: area

            property int presses: 0

            anchors.fill: parent
            hoverEnabled: true
            onPressed: ++presses
        }

        TapHandler {
            onTapped: ++parent.taps
        }

        Button {
            id: button

            x: 0
            y: 0
            width: 60
            height: 40
            hoverEnabled: true
        }

        TextInput {
            id: field

            x: 0
            y: 280
            width: 100
            height: 20
            activeFocusOnTab: true
        }
    }

    // A press in a real window is given up when another application becomes active
    // meanwhile: a disturbance of the test, not a wrong result (as in tests/auto/ink).
    // A test that presses calls skipIfActivationLost() after the press, before what it
    // asserts about it. Offscreen the application stays active.
    property bool activationLost: false

    function init() {
        testCase.activationLost = Application.state !== Qt.ApplicationActive;
    }

    function skipIfActivationLost() {
        if (testCase.activationLost)
            skip("The application lost the activation during the press; rerun.");
    }

    function createBelow(): Below {
        const below = createTemporaryObject(belowComponent, testCase.parent) as Below;
        verify(below);
        return below;
    }

    function openDialog(component: Component, properties: var): Dialog {
        const dialog = createTemporaryObject(component, testCase, properties) as Dialog;
        verify(dialog);
        rejectedSpy.target = dialog;
        rejectedSpy.clear();
        dialog.open();
        tryCompare(dialog, "opened", true);
        return dialog;
    }

    function cleanup() {
        // a pointer left over the window hovers the next test's items
        mouseMove(testCase.parent, 359, 319);
    }

    function test_dismissedOnRelease() {
        const dialog = openDialog(dialogComponent, {});
        mousePress(testCase.parent, 10, 10);
        // the press alone does not close it
        verify(dialog.visible);
        verify(dialog.opened);
        mouseRelease(testCase.parent, 10, 10);
        testCase.skipIfActivationLost();
        tryCompare(dialog, "visible", false);
        // closing this way is rejecting
        compare(rejectedSpy.count, 1);
    }

    // A press on the dialog that is released beside it, and a press beside it that is
    // released on it
    function test_pressAndReleaseInDifferentPlaces() {
        const dialog = openDialog(dialogComponent, {});
        mousePress(testCase.parent, 180, 160);
        mouseMove(testCase.parent, 100, 20);
        mouseRelease(testCase.parent, 10, 10);
        testCase.skipIfActivationLost();
        wait(0);
        console.log("press on the dialog, release beside: open " + dialog.visible);
        if (!dialog.visible) {
            dialog.open();
            tryCompare(dialog, "opened", true);
        }
        mousePress(testCase.parent, 10, 10);
        mouseMove(testCase.parent, 100, 120);
        mouseRelease(testCase.parent, 180, 160);
        testCase.skipIfActivationLost();
        wait(0);
        // the release is not beside it
        verify(dialog.visible);
    }

    function test_dismissedByTouch() {
        const dialog = openDialog(dialogComponent, {});
        const touch = touchEvent(testCase.parent);
        touch.press(0, testCase.parent, 10, 10).commit();
        verify(dialog.visible);
        touch.release(0, testCase.parent, 10, 10).commit();
        testCase.skipIfActivationLost();
        tryCompare(dialog, "visible", false);
    }

    function test_escape() {
        const dialog = openDialog(dialogComponent, {});
        verify(dialog.activeFocus);
        keyClick(Qt.Key_Escape);
        tryCompare(dialog, "visible", false);
        compare(rejectedSpy.count, 1);
    }

    // Without barrierDismissible neither a tap beside nor Escape closes it
    function test_notDismissible() {
        const dialog = openDialog(dialogComponent, {
            "barrierDismissible": false
        });
        compare(dialog.closePolicy, Popup.NoAutoClose);
        mouseClick(testCase.parent, 10, 10);
        testCase.skipIfActivationLost();
        keyClick(Qt.Key_Escape);
        const touch = touchEvent(testCase.parent);
        touch.press(0, testCase.parent, 10, 10).commit();
        touch.release(0, testCase.parent, 10, 10).commit();
        testCase.skipIfActivationLost();
        wait(50);
        verify(dialog.visible);
        verify(dialog.opened);
        compare(rejectedSpy.count, 0);
    }

    // Nothing below gets a press or a release beside the dialog, by mouse or by touch,
    // whether it closes the dialog or not
    function test_nothingBelowIsPressed_data(): list<var> {
        return [
            {
                "tag": "dismissible",
                "dismissible": true
            },
            {
                "tag": "not dismissible",
                "dismissible": false
            }
        ];
    }

    function test_nothingBelowIsPressed(data: var) {
        const below = createBelow();
        clickedSpy.target = below.button;
        clickedSpy.clear();
        const dialog = openDialog(dialogComponent, {
            "barrierDismissible": data.dismissible
        });
        mousePress(testCase.parent, 10, 10);
        verify(!below.button.pressed);
        verify(!below.area.pressed);
        mouseRelease(testCase.parent, 10, 10);
        testCase.skipIfActivationLost();
        if (data.dismissible) {
            tryCompare(dialog, "visible", false);
            dialog.open();
            tryCompare(dialog, "opened", true);
        }
        const touch = touchEvent(testCase.parent);
        touch.press(0, testCase.parent, 10, 10).commit();
        verify(!below.button.pressed);
        touch.release(0, testCase.parent, 10, 10).commit();
        testCase.skipIfActivationLost();
        wait(50);
        compare(clickedSpy.count, 0);
        compare(below.taps, 0);
    }

    // While the dialog is open, nothing below is hovered
    function test_nothingBelowIsHovered() {
        const below = createBelow();
        mouseMove(testCase.parent, 300, 300);
        verify(below.area.containsMouse);
        const dialog = openDialog(dialogComponent, {});
        mouseMove(testCase.parent, 20, 20);
        mouseMove(testCase.parent, 10, 10);
        verify(!below.button.hovered);
        verify(!below.area.containsMouse);
        dialog.close();
        tryCompare(dialog, "visible", false);
        mouseMove(testCase.parent, 12, 12);
        tryCompare(below.button, "hovered", true);
    }

    // A click right after the dialog began to close arrives below it: beside the dialog
    // and on its surface away from its controls, after close() and after one of its
    // buttons closed it; what is below is hovered again. The source's route ignores
    // pointers on its barrier and its content while it runs backwards (flutter:
    // widgets/routes.dart:1223-1225, 2281-2284). The dialog takes 150 ms to close; the
    // click comes 50 ms after it began.
    function test_clickRightAfterClosingArrives_data(): list<var> {
        return [
            {
                "tag": "close(), mouse",
                "byButton": false,
                "touch": false
            },
            {
                "tag": "close(), touch",
                "byButton": false,
                "touch": true
            },
            {
                "tag": "button, mouse",
                "byButton": true,
                "touch": false
            },
            {
                "tag": "button, touch",
                "byButton": true,
                "touch": true
            }
        ];
    }

    function test_clickRightAfterClosingArrives(data: var) {
        const below = createBelow();
        clickedSpy.target = below.button;
        clickedSpy.clear();
        const click = (x, y) => {
            if (data.touch) {
                const touch = touchEvent(testCase.parent);
                touch.press(0, testCase.parent, x, y).commit();
                touch.release(0, testCase.parent, x, y).commit();
            } else {
                mouseClick(testCase.parent, x, y);
            }
            testCase.skipIfActivationLost();
        };
        const close = dialog => {
            if (data.byButton) {
                const ok = (dialog.footer as DialogButtonBox).standardButton(Dialog.Ok) as TextButton;
                const center = ok.mapToItem(testCase.parent, ok.width / 2, ok.height / 2);
                click(center.x, center.y);
                compare(acceptedSpy.count, 1);
            } else {
                dialog.close();
            }
            compare(dialog.opened, false);
            wait(50);
            compare(dialog.visible, true);
        };

        // beside the dialog, on the button below
        let dialog = openDialog(dialogComponent, {
            "standardButtons": Dialog.Ok | Dialog.Cancel
        });
        acceptedSpy.target = dialog;
        acceptedSpy.clear();
        close(dialog);
        click(30, 20);
        // still closing when the click came
        verify(dialog.visible);
        compare(clickedSpy.count, 1);
        tryCompare(dialog, "visible", false);
        compare(rejectedSpy.count, 0);

        // on the dialog's surface, away from its title, its text and its buttons
        dialog = openDialog(dialogComponent, {
            "standardButtons": Dialog.Ok | Dialog.Cancel
        });
        acceptedSpy.target = dialog;
        acceptedSpy.clear();
        const presses = below.area.presses;
        close(dialog);
        click(300, 125);
        verify(dialog.visible);
        compare(below.area.presses, presses + 1);
        tryCompare(dialog, "visible", false);

        // what is below is hovered
        dialog = openDialog(dialogComponent, {
            "standardButtons": Dialog.Ok | Dialog.Cancel
        });
        acceptedSpy.target = dialog;
        acceptedSpy.clear();
        mouseMove(testCase.parent, 20, 20);
        mouseMove(testCase.parent, 21, 20);
        verify(!below.button.hovered);
        close(dialog);
        mouseMove(testCase.parent, 22, 20);
        mouseMove(testCase.parent, 23, 20);
        // the hover came while the dialog closed, without waiting for it
        verify(dialog.visible);
        verify(below.button.hovered);
        tryCompare(dialog, "visible", false);
    }

    // The buttons of the dialog's DialogButtonBox take no pointer while the dialog closes:
    // a second click on the button that closed it presses it no second time and reaches
    // what is below, as the source's route ignores pointers on its content while it runs
    // backwards (flutter: widgets/routes.dart:1223-1225). A standard button, and a button
    // of the app's own in the box. The dialog takes 150 ms to close; the second click
    // comes 50 ms after it began.
    function test_secondClickWhileClosing_data(): list<var> {
        return [
            {
                "tag": "standard button, mouse",
                "custom": false,
                "touch": false
            },
            {
                "tag": "standard button, touch",
                "custom": false,
                "touch": true
            },
            {
                "tag": "own button, mouse",
                "custom": true,
                "touch": false
            },
            {
                "tag": "own button, touch",
                "custom": true,
                "touch": true
            }
        ];
    }

    function test_secondClickWhileClosing(data: var) {
        const below = createBelow();
        const click = (x, y) => {
            if (data.touch) {
                const touch = touchEvent(testCase.parent);
                touch.press(0, testCase.parent, x, y).commit();
                touch.release(0, testCase.parent, x, y).commit();
            } else {
                mouseClick(testCase.parent, x, y);
            }
            testCase.skipIfActivationLost();
        };
        const dialog = data.custom ? openDialog(ownButtonComponent, {}) : openDialog(dialogComponent, {
            "standardButtons": Dialog.Ok | Dialog.Cancel
        });
        acceptedSpy.target = dialog;
        acceptedSpy.clear();
        const box = dialog.footer as DialogButtonBox;
        const button = (data.custom ? box.itemAt(0) : box.standardButton(Dialog.Ok)) as TextButton;
        const center = button.mapToItem(testCase.parent, button.width / 2, button.height / 2);
        const presses = below.area.presses;

        click(center.x, center.y);
        compare(data.custom ? dialog.ownClicks : acceptedSpy.count, 1);
        compare(dialog.opened, false);
        wait(50);
        compare(dialog.visible, true);
        click(center.x, center.y);
        // still closing when the click came
        verify(dialog.visible);
        compare(data.custom ? dialog.ownClicks : acceptedSpy.count, 1);
        compare(below.area.presses, presses + 1);
        verify(!button.down);
        tryCompare(dialog, "visible", false);
        compare(data.custom ? dialog.ownClicks : acceptedSpy.count, 1);

        // opened again, the button works
        dialog.open();
        tryCompare(dialog, "opened", true);
        click(center.x, center.y);
        compare(data.custom ? dialog.ownClicks : acceptedSpy.count, 2);
        compare(below.area.presses, presses + 1);
        tryCompare(dialog, "visible", false);
    }

    // Whether the dialog closes is its own state, not that of the style's transitions:
    // with an app's own enter, and with neither enter nor exit, the buttons work and the
    // dialog is modal each time it opens again, and a dialog opened again while it closes
    // takes the pointer again
    function test_buttonsWhateverTheTransitions_data(): list<var> {
        return [
            {
                "tag": "the style's",
                "component": "style"
            },
            {
                "tag": "own enter",
                "component": "ownEnter"
            },
            {
                "tag": "no enter, no exit",
                "component": "none"
            }
        ];
    }

    function test_buttonsWhateverTheTransitions(data: var) {
        const below = createBelow();
        clickedSpy.target = below.button;
        clickedSpy.clear();
        const component = data.component === "ownEnter" ? ownEnterComponent : data.component === "none" ? noTransitionComponent : dialogComponent;
        const dialog = openDialog(component, {
            "standardButtons": Dialog.Ok | Dialog.Cancel
        });
        acceptedSpy.target = dialog;
        acceptedSpy.clear();
        const ok = (dialog.footer as DialogButtonBox).standardButton(Dialog.Ok) as TextButton;
        const center = ok.mapToItem(testCase.parent, ok.width / 2, ok.height / 2);
        for (let round = 1; round <= 3; ++round) {
            if (round > 1) {
                dialog.open();
                tryCompare(dialog, "opened", true);
            }
            // modal: a click beside reaches nothing below (and closes it)
            mouseClick(testCase.parent, 30, 20);
            testCase.skipIfActivationLost();
            compare(clickedSpy.count, 0, "round " + round);
            tryCompare(dialog, "visible", false);
            dialog.open();
            tryCompare(dialog, "opened", true);
            mouseClick(testCase.parent, center.x, center.y);
            testCase.skipIfActivationLost();
            compare(acceptedSpy.count, round, "round " + round);
            tryCompare(dialog, "visible", false);
        }
    }

    // A dialog opened again while it closes takes the pointer again
    function test_reopenedWhileClosing() {
        const below = createBelow();
        clickedSpy.target = below.button;
        clickedSpy.clear();
        const dialog = openDialog(dialogComponent, {
            "standardButtons": Dialog.Ok | Dialog.Cancel
        });
        acceptedSpy.target = dialog;
        acceptedSpy.clear();
        dialog.close();
        wait(50);
        verify(dialog.visible);
        dialog.open();
        tryCompare(dialog, "opened", true);
        mouseClick(testCase.parent, 30, 20);
        testCase.skipIfActivationLost();
        compare(clickedSpy.count, 0);
        tryCompare(dialog, "visible", false);
        dialog.open();
        tryCompare(dialog, "opened", true);
        dialog.close();
        wait(50);
        dialog.open();
        tryCompare(dialog, "opened", true);
        const ok = (dialog.footer as DialogButtonBox).standardButton(Dialog.Ok) as TextButton;
        mouseClick(ok);
        testCase.skipIfActivationLost();
        compare(acceptedSpy.count, 1);
        tryCompare(dialog, "visible", false);
    }

    // Buttons that the box gets while the dialog closes, and those it keeps, take the
    // pointer again when the dialog opens again
    function test_buttonsChangedWhileClosing() {
        const dialog = openDialog(dialogComponent, {
            "standardButtons": Dialog.Ok | Dialog.Cancel
        });
        acceptedSpy.target = dialog;
        acceptedSpy.clear();
        const footer = dialog.footer as DialogButtonBox;
        mouseClick(footer.standardButton(Dialog.Ok) as Item);
        testCase.skipIfActivationLost();
        compare(acceptedSpy.count, 1);
        verify(dialog.visible);
        dialog.standardButtons = Dialog.Ok | Dialog.Cancel | Dialog.Discard;
        verify(dialog.visible);
        tryCompare(dialog, "visible", false);
        dialog.open();
        tryCompare(dialog, "opened", true);
        for (const button of [Dialog.Discard, Dialog.Cancel, Dialog.Ok]) {
            const item = footer.standardButton(button) as Item;
            verify(item, "button " + button);
            compare(item.containmentMask, null, "button " + button);
        }
        mouseClick(footer.standardButton(Dialog.Cancel) as Item);
        testCase.skipIfActivationLost();
        compare(rejectedSpy.count, 1);
        tryCompare(dialog, "visible", false);
        dialog.open();
        tryCompare(dialog, "opened", true);
        mouseClick(footer.standardButton(Dialog.Ok) as Item);
        testCase.skipIfActivationLost();
        compare(acceptedSpy.count, 2);
        tryCompare(dialog, "visible", false);
    }

    // An item of the app's that lies in the dialog's background or in its content and
    // reaches beyond the dialog, over the whole window, gets the presses there: the style
    // orders its footer without taking it out of the popup's item, which made Qt Quick
    // stop looking for items beyond the popup's item's bounds (Qt 6.11.3, found by test).
    // With the style's footer of buttons and with a footer of the app's that has a child.
    function test_backgroundChildBeyondTheDialog_data(): list<var> {
        return [
            {
                "tag": "buttons, in the background, mouse",
                "component": "buttons",
                "inContent": false,
                "touch": false
            },
            {
                "tag": "buttons, in the background, touch",
                "component": "buttons",
                "inContent": false,
                "touch": true
            },
            {
                "tag": "buttons, in the content, mouse",
                "component": "buttons",
                "inContent": true,
                "touch": false
            },
            {
                "tag": "buttons, in the content, touch",
                "component": "buttons",
                "inContent": true,
                "touch": true
            },
            {
                "tag": "own footer, in the background, mouse",
                "component": "own",
                "inContent": false,
                "touch": false
            },
            {
                "tag": "own footer, in the background, touch",
                "component": "own",
                "inContent": false,
                "touch": true
            },
            {
                "tag": "own footer, in the content, mouse",
                "component": "own",
                "inContent": true,
                "touch": false
            },
            {
                "tag": "own footer, in the content, touch",
                "component": "own",
                "inContent": true,
                "touch": true
            }
        ];
    }

    function test_backgroundChildBeyondTheDialog(data: var) {
        // not dismissible, so that the presses beside it do not close it. The app's item
        // is there before the dialog opens, as an app declares it.
        const dialog = createTemporaryObject(data.component === "own" ? itemFooterComponent : dialogComponent, testCase, data.component === "own" ? {
            "barrierDismissible": false
        } : {
            "standardButtons": Dialog.Ok | Dialog.Cancel,
            "barrierDismissible": false
        }) as Dialog;
        verify(dialog);
        const holder = data.inContent ? dialog.contentItem : dialog.background;
        // far over the window on every side, wherever the dialog comes to lie
        const area = createTemporaryObject(wideAreaComponent, holder, {
            "x": -1000,
            "y": -1000,
            "width": 3000,
            "height": 3000
        }) as MouseArea;
        verify(area);
        dialog.open();
        tryCompare(dialog, "opened", true);
        // the corners of the window, beside the dialog, and the dialog's surface
        const points = [Qt.point(2, 2), Qt.point(testCase.width - 2, 2), Qt.point(5, testCase.height - 5), Qt.point(testCase.width - 5, testCase.height - 5), Qt.point(60, 140)];
        for (const point of points) {
            const presses = area.presses;
            if (data.touch) {
                const touch = touchEvent(testCase.parent);
                touch.press(0, testCase.parent, point.x, point.y).commit();
                touch.release(0, testCase.parent, point.x, point.y).commit();
            } else {
                mouseClick(testCase.parent, point.x, point.y);
            }
            testCase.skipIfActivationLost();
            compare(area.presses, presses + 1, "press at " + point.x + ", " + point.y);
        }
        verify(dialog.opened);
    }

    // A dialog opened from a dialog lies above it; a tap beside both and Escape close the
    // upper one only
    function test_dialogFromDialog() {
        const first = openDialog(dialogComponent, {});
        const second = createTemporaryObject(dialogComponent, testCase, {
            "title": "Second"
        }) as Dialog;
        second.open();
        tryCompare(second, "opened", true);
        verify(second.activeFocus);
        mouseClick(testCase.parent, 10, 10);
        testCase.skipIfActivationLost();
        tryCompare(second, "visible", false);
        verify(first.visible);
        verify(first.activeFocus);
        second.open();
        tryCompare(second, "opened", true);
        keyClick(Qt.Key_Escape);
        tryCompare(second, "visible", false);
        verify(first.visible);
        keyClick(Qt.Key_Escape);
        tryCompare(first, "visible", false);
    }

    // The open dialog has the focus (flutter: widgets/routes.dart:1140); Tab stays in it
    // (dialog.dart:1669, closedLoop); the focus goes back when it closes
    function test_focus() {
        const below = createBelow();
        below.field.forceActiveFocus();
        verify(below.field.activeFocus);
        const dialog = openDialog(fieldsComponent, {});
        verify(dialog.activeFocus);
        verify(!below.field.activeFocus);
        const inputs = dialog.contentChildren[0] as Column;
        const one = inputs.children[0] as Item;
        const two = inputs.children[1] as Item;
        keyClick(Qt.Key_Tab);
        verify(one.activeFocus);
        keyClick(Qt.Key_Tab);
        verify(two.activeFocus);
        keyClick(Qt.Key_Tab);
        verify(one.activeFocus, "Tab stays in the dialog");
        keyClick(Qt.Key_Tab, Qt.ShiftModifier);
        verify(two.activeFocus, "Shift+Tab stays in the dialog");
        dialog.close();
        tryCompare(dialog, "visible", false);
        verify(below.field.activeFocus);
    }

    // Tab and Shift+Tab go through the content and then the buttons of the footer, and
    // around: the order of the source's dialog, whose actions come after its content
    // (dialog.dart:936-941), the order of the popup's children that the style sets. Where
    // the platform lets the Tab key reach every control (Qt.TabFocusAllControls, on macOS
    // with full keyboard access), the buttons are in the chain; where it reaches text
    // fields only, the default of macOS, Tab goes between the fields alone. Both are
    // asserted, whichever the platform has.
    function test_tabThroughContentAndButtons() {
        const dialog = openDialog(fieldsComponent, {
            "standardButtons": Dialog.Ok | Dialog.Cancel
        });
        const inputs = dialog.contentChildren[0] as Column;
        const one = inputs.children[0] as Item;
        const two = inputs.children[1] as Item;
        const footer = dialog.footer as DialogButtonBox;
        const cancel = footer.standardButton(Dialog.Cancel) as Item;
        const ok = footer.standardButton(Dialog.Ok) as Item;
        const name = item => item === one ? "one" : item === two ? "two" : item === cancel ? "Cancel" : item === ok ? "OK" : String(item);
        const allControls = Qt.styleHints.tabFocusBehavior === Qt.TabFocusAllControls;
        one.forceActiveFocus(Qt.TabFocusReason);
        const forward = [];
        for (let i = 0; i < 4; ++i) {
            keyClick(Qt.Key_Tab);
            forward.push(name(testCase.Window.activeFocusItem));
        }
        const backward = [];
        for (let i = 0; i < 4; ++i) {
            keyClick(Qt.Key_Tab, Qt.ShiftModifier);
            backward.push(name(testCase.Window.activeFocusItem));
        }
        if (allControls) {
            compare(forward.join(","), "two,Cancel,OK,one", "Tab reaches every control");
            compare(backward.join(","), "OK,Cancel,two,one", "Tab reaches every control");
        } else {
            compare(forward.join(","), "two,one,two,one", "Tab reaches text fields only");
            compare(backward.join(","), "two,one,two,one", "Tab reaches text fields only");
        }
    }

    // Space presses the button that has the focus; Enter presses no default button
    function test_keysOnButtons() {
        const dialog = openDialog(dialogComponent, {
            "standardButtons": Dialog.Ok | Dialog.Cancel
        });
        const footer = dialog.footer as DialogButtonBox;
        const ok = footer.standardButton(Dialog.Ok) as TextButton;
        acceptedSpy.target = dialog;
        acceptedSpy.clear();
        keyClick(Qt.Key_Return);
        keyClick(Qt.Key_Enter);
        wait(0);
        verify(dialog.visible, "Enter presses no default button");
        compare(acceptedSpy.count, 0);
        ok.forceActiveFocus(Qt.TabFocusReason);
        keyClick(Qt.Key_Space);
        compare(acceptedSpy.count, 1);
        tryCompare(dialog, "visible", false);
    }

    // The button of the footer that has the active focus, or null
    function focusedButtonOf(dialog: Dialog): Item {
        const footer = dialog.footer as DialogButtonBox;
        for (let i = 0; i < footer.count; ++i) {
            const button = footer.itemAt(i) as Item;
            if (button.activeFocus)
                return button;
        }
        return null;
    }

    // The opened dialog keeps the focus itself and no button has it: the source's route
    // gives the focus to its own scope (flutter 3.47.9: widgets/routes.dart:1136-1138), and
    // ActivateIntent goes to the primary focus. Space, Return and Enter press nothing.
    function test_openedDialogKeepsTheFocus() {
        const dialog = openDialog(dialogComponent, {
            "standardButtons": Dialog.Ok | Dialog.Cancel
        });
        acceptedSpy.target = dialog;
        acceptedSpy.clear();
        verify(dialog.activeFocus);
        // the popup's own item, the parent of the content, is the primary focus
        compare(testCase.Window.activeFocusItem, dialog.contentItem.parent, "the dialog itself has the focus");
        compare(focusedButtonOf(dialog), null, "no button has the focus");
        for (const key of [Qt.Key_Space, Qt.Key_Return, Qt.Key_Enter]) {
            keyClick(key);
            wait(0);
            verify(dialog.visible, "key " + key);
            compare(focusedButtonOf(dialog), null, "after key " + key);
        }
        compare(acceptedSpy.count, 0);
        compare(rejectedSpy.count, 0);
        // also when the dialog opens again after a button had the focus
        (dialog.footer as DialogButtonBox).standardButton(Dialog.Cancel).forceActiveFocus(Qt.TabFocusReason);
        keyClick(Qt.Key_Escape);
        tryCompare(dialog, "visible", false);
        rejectedSpy.clear();
        dialog.open();
        tryCompare(dialog, "opened", true);
        verify(dialog.activeFocus);
        compare(testCase.Window.activeFocusItem, dialog.contentItem.parent, "opened again: the dialog itself has the focus");
        compare(focusedButtonOf(dialog), null, "opened again");
        keyClick(Qt.Key_Return);
        wait(0);
        verify(dialog.visible);
        compare(rejectedSpy.count, 0);
        compare(acceptedSpy.count, 0);
    }

    // From the opened dialog, Tab reaches the content first and Shift+Tab the end of the
    // chain: the dialog holds the focus itself, not its box of buttons. Where Tab reaches
    // text fields only (macOS without full keyboard access), the end is the last field.
    function test_tabFromTheOpenedDialog() {
        const allControls = Qt.styleHints.tabFocusBehavior === Qt.TabFocusAllControls;
        const dialog = openDialog(fieldsComponent, {
            "standardButtons": Dialog.Ok | Dialog.Cancel
        });
        const inputs = dialog.contentChildren[0] as Column;
        const one = inputs.children[0] as Item;
        const two = inputs.children[1] as Item;
        const ok = (dialog.footer as DialogButtonBox).standardButton(Dialog.Ok) as Item;
        verify(dialog.activeFocus);
        compare(focusedButtonOf(dialog), null);
        keyClick(Qt.Key_Tab);
        verify(one.activeFocus, "Tab reaches the content first");
        dialog.close();
        tryCompare(dialog, "visible", false);
        dialog.open();
        tryCompare(dialog, "opened", true);
        compare(focusedButtonOf(dialog), null);
        keyClick(Qt.Key_Tab, Qt.ShiftModifier);
        verify(allControls ? ok.activeFocus : two.activeFocus, "Shift+Tab reaches the end");
    }

    function test_keysOnTheFocusedButton_data(): list<var> {
        return [
            {
                "tag": "Space",
                "key": Qt.Key_Space
            },
            {
                "tag": "Return",
                "key": Qt.Key_Return
            },
            {
                "tag": "Enter",
                "key": Qt.Key_Enter
            }
        ];
    }

    // A button that the keyboard gave the focus is pressed by Space, Return and Enter. The
    // focus is given as Tab gives it: on macOS without full keyboard access Tab does not
    // reach buttons (Qt.TabFocusAllControls is not set).
    function test_keysOnTheFocusedButton(data: var) {
        const dialog = openDialog(dialogComponent, {
            "standardButtons": Dialog.Ok | Dialog.Cancel
        });
        acceptedSpy.target = dialog;
        acceptedSpy.clear();
        const ok = (dialog.footer as DialogButtonBox).standardButton(Dialog.Ok) as Item;
        ok.forceActiveFocus(Qt.TabFocusReason);
        verify(ok.activeFocus);
        keyClick(data.key);
        compare(acceptedSpy.count, 1);
        tryCompare(dialog, "visible", false);
    }

    // An item of the app's in the content that has focus: true has the focus when the
    // dialog opens, also with buttons in the footer, and again when it opens again
    function test_contentFocusOnOpen() {
        const dialog = openDialog(focusedFieldComponent, {
            "standardButtons": Dialog.Ok | Dialog.Cancel
        });
        const field = dialog.contentChildren[0] as TextField;
        verify(field.activeFocus);
        compare(focusedButtonOf(dialog), null);
        dialog.close();
        tryCompare(dialog, "visible", false);
        dialog.open();
        tryCompare(dialog, "opened", true);
        verify(field.activeFocus, "opened again");
        compare(focusedButtonOf(dialog), null, "opened again");
    }

    width: 360
    height: 320

    SignalSpy {
        id: rejectedSpy

        signalName: "rejected"
    }

    SignalSpy {
        id: acceptedSpy

        signalName: "accepted"
    }

    SignalSpy {
        id: clickedSpy

        signalName: "clicked"
    }

    Component {
        id: belowComponent

        Below {}
    }

    Component {
        id: dialogComponent

        PlainDialog {}
    }

    // a dialog with an app's own opening: a fade of 50 ms
    Component {
        id: ownEnterComponent

        PlainDialog {
            enter: Transition {
                NumberAnimation {
                    property: "opacity"
                    from: 0
                    to: 1
                    duration: 50
                }
            }
        }
    }

    // a dialog without transitions
    Component {
        id: noTransitionComponent

        PlainDialog {
            enter: null
            exit: null
        }
    }

    // an item of the app's in a dialog's background, as large as it is given
    Component {
        id: wideAreaComponent

        MouseArea {
            property int presses: 0

            onPressed: ++presses
        }
    }

    // a dialog with a footer of the app's own that has a child
    Component {
        id: itemFooterComponent

        PlainDialog {
            footer: Item {
                implicitHeight: 40

                Rectangle {
                    width: 60
                    height: 40
                }
            }
        }
    }

    // a dialog with a button of the app's own in its box, which closes it
    Component {
        id: ownButtonComponent

        PlainDialog {
            id: ownDialog

            property int ownClicks: 0

            footer: DialogButtonBox {
                TextButton {
                    text: "Done"
                    onClicked: {
                        ++ownDialog.ownClicks;
                        ownDialog.close();
                    }
                }
            }
        }
    }

    // a dialog with a field of the app's that is to have the focus when it opens
    Component {
        id: focusedFieldComponent

        Dialog {
            Theme.platform: Theme.MacOS
            title: "Title"

            TextField {
                width: 200
                focus: true
            }
        }
    }

    Component {
        id: fieldsComponent

        Dialog {
            Theme.platform: Theme.MacOS
            title: "Title"

            Column {
                TextInput {
                    width: 100
                    height: 20
                    activeFocusOnTab: true
                }

                TextInput {
                    width: 100
                    height: 20
                    activeFocusOnTab: true
                }
            }
        }
    }

    Connections {
        function onStateChanged() {
            if (Application.state !== Qt.ApplicationActive)
                testCase.activationLost = true;
        }

        target: Application
    }
}
