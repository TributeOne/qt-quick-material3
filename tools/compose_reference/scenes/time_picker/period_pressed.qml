// SPDX-License-Identifier: BSD-3-Clause

// PM is pressed and held: its container goes from a circle to a radius of 12.

import QtQuick

MarkedPicker {
    id: scene

    hour: 7
    markers: ({
            corner: "#FF00FF"
        })
    periodColor: "#FF00FF"
    pickerX: -60
    pickerY: 8
    slitAt: 232
    slitFrom: 64
    slitRows: 56

    Binding {
        property: "down"
        target: scene.picker.pmItem
        value: true
        when: scene.triggered
    }
}
