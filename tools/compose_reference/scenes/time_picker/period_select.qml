// SPDX-License-Identifier: BSD-3-Clause

// PM is chosen: its container goes from a circle to a radius of 12.

import QtQuick

MarkedPicker {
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

    onTriggeredChanged: {
        if (triggered)
            picker.pmItem.click();
    }
}
