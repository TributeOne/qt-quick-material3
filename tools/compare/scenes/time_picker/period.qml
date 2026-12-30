// SPDX-License-Identifier: BSD-3-Clause

// The mouse, the focus and the press on PM, in the middle of its box

import QtQuick

TimePickerScene {
    id: scene

    pressPoint: Qt.point(26, 20)
    target: scene.picker.pmItem
}
