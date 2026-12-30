// SPDX-License-Identifier: BSD-3-Clause

// 19:15 with 24 hours: the selector is on the inner ring

import QtQuick

TimePickerScene {
    count: 24
    day: true
    time: ({
            hour: 19,
            minute: 15
        })
}
