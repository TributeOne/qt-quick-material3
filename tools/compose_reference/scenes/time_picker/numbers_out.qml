// SPDX-License-Identifier: BSD-3-Clause

// The hours come back to the dial: the 15 fades out where the 3 fades in.

import QtQuick

MarkedPicker {
    dialColor: "#80FFFF"
    hour: 9
    markers: ({
            number: "#00FFFF"
        })
    minute: 45
    minutesFirst: true
    numberColor: "#00FFFF"
    pickerX: -59
    pickerY: -124
    selectorColor: "#80FFFF"
    slitAt: 249
    slitFrom: 248
    slitRows: 24

    onTriggeredChanged: {
        if (triggered)
            picker.hourItem.click();
    }
}
