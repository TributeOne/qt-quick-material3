// SPDX-License-Identifier: BSD-3-Clause

// The selector on its way from the inner 3 to 55 minutes, after a tap on 15

import QtQuick

TimePickerScene {
    angle: 90
    distance: 72
    taps: true
    day: true
    time: ({
            hour: 1,
            minute: 55
        })
}
