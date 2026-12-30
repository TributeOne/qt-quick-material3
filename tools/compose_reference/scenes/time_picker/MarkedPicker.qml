// SPDX-License-Identifier: BSD-3-Clause

// The series time_picker/*: a TimePicker with Material 3 Expressive, 288 wide as the original's
// vibrant one, of which the scene shows a part: x and y are its place. Followed are, one a scene,
// - selector: the circle, the hand and the dot in the middle of the dial;
// - number: the 5 of the 15 at 3 o'clock, as much of it as a slit shows that goes beside the 3 of
//   the hours. The selector rests at 9 o'clock. The dial and the selector have the number's tint,
//   over which it is found from a low opacity on (README.md of the tool, "Writing a scene"). The
//   slit is 1 further left on the dial than the original's, as the 15 is: the ring's radius is 100
//   here and 101 there (docs/known-differences.md, TimePicker);
// - corner: AM or PM, whose container shows how round it is through a slit at its left edge
//   (shared/CornerSlit.qml).
// The trigger is what a press on the control above the dial does; what is held, sets its down.
//
// Not compared by these scenes: the colors, the sizes, the fields and the ink, which is off as the
// original's ripple is: it would mix the marker with its own color.
// Not covered: a tap on an hour, after which the original waits for the selector and 100 ms more; the
// inner ring of 24 hours; the landscape form.

import QtQuick
import Material3
import Material3Compare
import "../shared"

Scene {
    id: scene

    property int hour: 1
    property int minute: 15
    // The minutes are on the dial at first
    property bool minutesFirst: false
    property real pickerX: 0
    property real pickerY: 0
    property color dialColor: "#ffffff"
    property color numberColor: "#00FF00"
    property color selectorColor: "#ffffff"
    // The slit, in the picker's own coordinates; none when negative
    property real slitAt: -1
    property real slitFrom: 0
    property real slitRows: 0
    property color periodColor: "#ffffff"

    readonly property alias picker: picker

    Rectangle {
        anchors.fill: parent
        color: "#ffffff"
    }

    TimePicker {
        id: picker

        x: scene.pickerX
        y: scene.pickerY
        width: 288
        height: 388
        // the original has no such line in its picker
        helpText: ""
        landscape: false
        locale: Qt.locale("en_US")
        initialTime: ({
                hour: scene.hour,
                minute: scene.minute
            })

        Component.onCompleted: {
            if (scene.minutesFirst)
                picker.minuteItem.click();
        }

        ColumnSlit {
            at: scene.slitAt
            from: scene.slitFrom
            rows: scene.slitRows
            visible: scene.slitAt >= 0
        }
    }

    Binding {
        property: "dialColor"
        target: picker.dialItem
        value: scene.dialColor
    }

    Binding {
        property: "numberColor"
        target: picker.dialItem
        value: scene.numberColor
    }

    Binding {
        property: "selectorColor"
        target: picker.dialItem
        value: scene.selectorColor
    }

    Binding {
        property: "chosenNumberColor"
        target: picker.dialItem
        value: scene.selectorColor
    }

    Binding {
        property: "visible"
        target: picker.amItem.box.pressLayer
        value: false
    }

    Binding {
        property: "visible"
        target: picker.pmItem.box.pressLayer
        value: false
    }

    Binding {
        property: "color"
        target: picker.amItem.box
        value: scene.periodColor
    }

    Binding {
        property: "color"
        target: picker.pmItem.box
        value: scene.periodColor
    }
}
