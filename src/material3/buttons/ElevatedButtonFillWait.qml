// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T
import Material3

// The way of the fill of an ElevatedButton that is disabled. An opaque fill that becomes a
// translucent one as the elevation goes to 0 changes once the elevation is there
// (button_style_button.dart:535-561), after the same time. What is shown of the elevation
// tells the moment the button is disabled from a time when the shadow is gone. Another fill
// on the way is shown at once: the elevation does not change with it (:539-541). One of the
// same moment still waits. Not for apps: a helper of ElevatedButton, on the color of its
// ButtonContainer. A file of its own because of the id: with one in the button's background,
// Qt Quick Controls would make the container also where an app replaces it.
Behavior {
    id: root

    required property T.Button button

    enabled: {
        // the new fill first: it is set before the way is chosen, and the condition is then
        // looked at anew, whether the button heard of enabled before this or not
        if (root.targetValue === undefined || root.targetValue.a === 1 || root.button.enabled || (wait.running && wait.underWay))
            return false;
        const container = root.targetProperty.object as ButtonContainer;
        return container !== null && container.animatedElevation > 0 && container.color.a === 1;
    }

    // 200 ms in all (constants.dart:39)
    SequentialAnimation {
        id: wait

        // Whether time has passed since the button was disabled
        property bool underWay: false

        PropertyAction {
            target: wait
            property: "underWay"
            value: false
        }

        PauseAnimation {
            duration: 1
        }

        PropertyAction {
            target: wait
            property: "underWay"
            value: true
        }

        PauseAnimation {
            duration: 199
        }

        PropertyAction {}
    }
}
