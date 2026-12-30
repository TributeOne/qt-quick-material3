// SPDX-License-Identifier: BSD-3-Clause

// From 330 to 60 degrees, the shorter way over 12 o'clock.

import QtQuick

MarkedPicker {
    hour: 11
    markers: ({
            selector: "#FF00FF"
        })
    minute: 10
    pickerX: -36
    pickerY: -124
    selectorColor: "#FF00FF"

    onTriggeredChanged: {
        if (triggered)
            picker.minuteItem.click();
    }
}
