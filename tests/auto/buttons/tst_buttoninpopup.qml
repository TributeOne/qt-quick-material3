// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Templates as T
import QtTest
import Material3

// A TextButton in a popup declared below a light item in a dark window: its label has the
// light scheme's color before the popup opens, in the first frame after, and settled. The
// popup takes its theme from its parent item (decision 0017), so the label's Behavior on
// color has no jump from one scheme to the other to animate.
TestCase {
    id: testCase

    component Scene: ApplicationWindow {
        property alias popup: lightPopup
        property alias button: popupButton

        width: 300
        height: 300
        visible: true
        Theme.brightness: Theme.Dark

        Item {
            anchors.fill: parent
            Theme.brightness: Theme.Light

            T.Popup {
                id: lightPopup

                popupType: T.Popup.Item

                TextButton {
                    id: popupButton

                    text: "Label"
                }
            }
        }
    }

    // the primary color of the light and dark baseline schemes
    property Item lightReference: Item {
        Theme.brightness: Theme.Light
    }
    property Item darkReference: Item {
        Theme.brightness: Theme.Dark
    }

    function verifyLight(scene: Scene, moment: string) {
        const expected = testCase.lightReference.Theme.colorScheme.primary;
        const color = (scene.button.labelItem as Text).color;
        verify(Qt.colorEqual(color, expected), `${moment}: the label is ${color}, expected ${expected}`);
        compare(scene.button.Theme.dark, false, `${moment}: the button's Theme.dark`);
    }

    function test_labelHasTheColorOfWhereThePopupIsDeclared() {
        // a mistake in the test, not in the button: the two schemes must tell apart
        verify(!Qt.colorEqual(testCase.lightReference.Theme.colorScheme.primary, testCase.darkReference.Theme.colorScheme.primary));
        const scene = createTemporaryObject(sceneComponent, testCase) as Scene;
        verify(scene);
        verifyLight(scene, "before open()");
        scene.popup.open();
        verifyLight(scene, "right after open()");
        waitForRendering(scene.popup.contentItem);
        verifyLight(scene, "one frame after open()");
        tryCompare(scene.popup, "opened", true);
        // longer than the label's animation of 200 ms
        wait(250);
        verifyLight(scene, "settled");
        scene.popup.close();
    }

    name: "ButtonInPopup"
    when: windowShown
    width: 200
    height: 200
    visible: true

    Component {
        id: sceneComponent

        Scene {}
    }
}
