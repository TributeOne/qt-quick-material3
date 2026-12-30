// SPDX-License-Identifier: BSD-3-Clause

// PM is chosen: the container of AM goes from a radius of 12 to a circle.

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
    slitFrom: 0
    slitRows: 56

    onTriggeredChanged: {
        if (triggered)
            picker.pmItem.click();
    }
}
