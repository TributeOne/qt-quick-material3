// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtTest
import Material3

// A finger on a button of a dialog leaves no hover behind: hover is for the mouse only
// (the buttons' own rule, through HoverSensor of the part ink). A later mouse move still
// hovers. The dialog itself does nothing for hover; this checks that its buttons get
// what the buttons have.
TestCase {
    id: testCase

    // A press in a real window is given up when another application becomes active
    // meanwhile: a disturbance of the test, not a wrong result (as in tests/auto/ink).
    // Offscreen the application stays active.
    property bool activationLost: false

    function init() {
        testCase.activationLost = Application.state !== Qt.ApplicationActive;
    }

    function skipIfActivationLost() {
        if (testCase.activationLost)
            skip("The application lost the activation during the press; rerun.");
    }

    // The state layer of a button, below its background
    function stateLayerOf(item: Item): StateLayer {
        for (let i = 0; i < item.children.length; ++i) {
            const child = item.children[i];
            const layer = child as StateLayer;
            if (layer)
                return layer;
            const below = stateLayerOf(child);
            if (below)
                return below;
        }
        return null;
    }

    function test_touchLeavesNoHover() {
        mouseMove(testCase.parent, 359, 319);
        const dialog = createTemporaryObject(dialogComponent, testCase) as Dialog;
        verify(dialog);
        dialog.open();
        tryCompare(dialog, "opened", true);
        const footer = dialog.footer as DialogButtonBox;
        const cancel = footer.itemAt(0) as TextButton;
        const ok = footer.itemAt(1) as TextButton;
        const middle = cancel.mapToItem(testCase.parent, cancel.width / 2, cancel.height / 2);
        const touch = touchEvent(testCase.parent);
        touch.press(0, testCase.parent, middle.x, middle.y).commit();
        touch.move(0, testCase.parent, middle.x + 2, middle.y).commit();
        touch.release(0, testCase.parent, middle.x + 2, middle.y).commit();
        testCase.skipIfActivationLost();
        wait(50);
        verify(!cancel.pressed);
        // nothing left behind: the state layer shows no hover
        const layer = stateLayerOf(cancel.background);
        verify(layer);
        verify(!layer.hovered, "hover left by a finger");
        // The tap rejected the dialog, and its buttons take no pointer while it closes
        // (DialogButtonBox.qml), the hover of a mouse neither: the later mouse move goes
        // to the dialog opened again
        tryCompare(dialog, "visible", false);
        dialog.open();
        tryCompare(dialog, "opened", true);
        const okMiddle = ok.mapToItem(testCase.parent, ok.width / 2, ok.height / 2);
        mouseMove(testCase.parent, okMiddle.x, okMiddle.y);
        tryVerify(() => stateLayerOf(ok.background).hovered);
    }

    width: 360
    height: 320

    Component {
        id: dialogComponent

        Dialog {
            Theme.platform: Theme.MacOS
            title: "Title"
            standardButtons: Dialog.Ok | Dialog.Cancel
            barrierDismissible: false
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
