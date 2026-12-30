// SPDX-License-Identifier: BSD-3-Clause

// 7:23 with the minute being chosen: the selector is between two numbers and has its small dot

import QtQuick

TimePickerScene {
    minutes: true
    time: ({
            hour: 7,
            minute: 23
        })
}
