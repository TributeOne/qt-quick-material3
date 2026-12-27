// SPDX-License-Identifier: BSD-3-Clause

// The checked trailing button is unchecked by its state: its inner corners go back from full
// ones to 4 and its icon from the middle to its optical offset.

import QtQuick

MarkedSplitButton {
    id: scene

    checkable: true
    checked: !scene.triggered
}
