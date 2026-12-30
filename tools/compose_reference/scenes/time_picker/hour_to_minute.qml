// SPDX-License-Identifier: BSD-3-Clause

// The minute is chosen above the dial: the selector goes from 30 degrees to 150.

import QtQuick

MarkedPicker {
    hour: 1
    markers: ({
            selector: "#FF00FF"
        })
    minute: 25
    pickerX: -36
    pickerY: -124
    selectorColor: "#FF00FF"

    onTriggeredChanged: {
        if (triggered)
            picker.minuteItem.click();
    }
}
