// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtTest
import QtQuick.Templates as T
import Material3

// A touch on the action or the close icon of the SnackBar leaves no hover behind: hover is
// for the mouse only (stage 1 interfaces, requirement 4). The bar implements no hover of
// its own; it is that of TextButton and IconButton, whose state layer follows the shared
// HoverSensor.
TestCase {
    id: testCase

    name: "SnackBarTouch"
    when: windowShown
    width: 360
    height: 176

    // A press in a real window is given up when another application becomes active
    // meanwhile (as in tests/auto/ink/tst_hoversensor.qml); offscreen it stays active
    property bool activationLost: false

    function init() {
        testCase.activationLost = Application.state !== Qt.ApplicationActive;
    }

    function skipIfActivationLost() {
        if (testCase.activationLost)
            skip("The application lost the activation during the press; rerun.");
    }

    component Stage: Item {
        width: 360
        height: 160
    }

    function createBar(): SnackBar {
        const stage = createTemporaryObject(stageComponent, testCase.parent) as Stage;
        // Qt Quick hovers what lies where it last saw a pointer: park it away from the bar
        mouseMove(stage, 10, 10);
        const bar = createTemporaryObject(barComponent, stage) as SnackBar;
        bar.parent = stage;
        bar.Theme.platform = Theme.MacOS;
        bar.open();
        tryCompare(bar, "opened", true);
        return bar;
    }

    // The state layer of a button: what shows the hover
    function stateLayerOf(container: Item): StateLayer {
        for (let i = 0; i < container.children.length; ++i) {
            if (container.children[i] instanceof StateLayer)
                return container.children[i] as StateLayer;
        }
        fail("no state layer");
        return null;
    }

    // The button a part belongs to
    function buttonOf(part: Item): T.AbstractButton {
        let item = part;
        while (item && !(item instanceof T.AbstractButton))
            item = item.parent;
        return item as T.AbstractButton;
    }

    function test_touch_data(): list<var> {
        return [
            {
                "tag": "action",
                "part": "actionItem"
            },
            {
                "tag": "close icon",
                "part": "closeIconItem"
            }
        ];
    }

    function test_touch(data: var) {
        const bar = createBar();
        const container = data.part === "actionItem" ? bar.actionItem : buttonOf(bar.closeIconItem).background;
        const button = container.parent as T.AbstractButton;
        const layer = stateLayerOf(container);
        const touch = touchEvent(button);
        touch.press(0, button, button.width / 2, button.height / 2).commit();
        testCase.skipIfActivationLost();
        verify(button.down);
        verify(!layer.hovered, "hover under the finger");
        touch.move(0, button, button.width / 2 + 2, button.height / 2).commit();
        verify(!layer.hovered, "hover under the moving finger");
        touch.release(0, button, button.width / 2 + 2, button.height / 2).commit();
        testCase.skipIfActivationLost();
        verify(!layer.hovered, "hover after the release");
        wait(50);
        verify(!layer.hovered, "hover a frame after the release");
        // a mouse that is moved over the button hovers again
        bar.open();
        tryCompare(bar, "opened", true);
        mouseMove(button, button.width / 2, button.height / 2);
        verify(layer.hovered, "a mouse hovers");
    }

    Component {
        id: stageComponent

        Stage {}
    }

    Component {
        id: barComponent

        SnackBar {
            content: "Supporting text"
            actionLabel: "Action"
            showCloseIcon: true
        }
    }
}
