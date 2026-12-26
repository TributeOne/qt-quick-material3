// SPDX-License-Identifier: BSD-3-Clause

// The series switch/*: the style's Switch in the middle of a white box, whose value changes
// with the trigger. Its thumb and its track have their marker colors in both values, as the
// original's side gives them to its Switch, so that the pictures show where each is and how
// large. The colors are set on the parts of the indicator, which the style has for its
// tests: a theme has no color scheme of single colors, and a marker is no color of a scheme.
// The outline of a switch that is off, the outer two pixels of the track, is not shown: the
// track is its whole box in one color.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    readonly property SwitchIndicator indicator: control.indicator as SwitchIndicator
    // The value the switch begins with
    property bool on: false

    markers: ({
            thumb: "#FF00FF",
            track: "#00FFFF"
        })

    Rectangle {
        anchors.fill: parent
        color: "#ffffff"
    }

    Switch {
        id: control

        anchors.alignWhenCentered: false
        anchors.centerIn: parent
        checked: scene.on !== scene.triggered
    }

    Binding {
        property: "color"
        target: scene.indicator.thumbItem
        value: scene.markers.thumb
    }

    Binding {
        property: "color"
        target: scene.indicator.trackItem
        value: scene.markers.track
    }

    Binding {
        property: "visible"
        target: scene.indicator.outlineItem
        value: false
    }
}
