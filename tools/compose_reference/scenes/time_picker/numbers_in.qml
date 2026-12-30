// SPDX-License-Identifier: BSD-3-Clause

// The minutes come to the dial: the 15 fades in where the 3 fades out.

import QtQuick

MarkedPicker {
    dialColor: "#80FFFF"
    hour: 9
    markers: ({
            number: "#00FFFF"
        })
    minute: 45
    numberColor: "#00FFFF"
    pickerX: -59
    pickerY: -124
    selectorColor: "#80FFFF"
    slitAt: 249
    slitFrom: 248
    slitRows: 24

    onTriggeredChanged: {
        if (triggered)
            picker.minuteItem.click();
    }
}
