// SPDX-License-Identifier: BSD-3-Clause

// The selector on its way from 3 to 40 minutes, after a tap on 3

import QtQuick

TimePickerScene {
    angle: 90
    taps: true
    time: ({
            hour: 7,
            minute: 40
        })
}
