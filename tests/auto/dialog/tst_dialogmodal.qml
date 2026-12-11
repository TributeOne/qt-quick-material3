// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtTest
import Material3

// The style's Dialog as the source's route of showDialog: modal, dismissed by a tap beside
// it when it is released (flutter: widgets/modal_barrier.dart:438) and by Escape
// (flutter: widgets/routes.dart:981-984), both only while barrierDismissible
// (dialog.dart:1612), nothing of a press beside reaches what lies below, nothing below is
// hovered, a dialog opened from a dialog, and the keys and the focus. Framework lines
// read at 3.41.7.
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

            anchors.fill: parent
            hoverEnabled: true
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
    // (dialog.dart:1655, closedLoop); the focus goes back when it closes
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
