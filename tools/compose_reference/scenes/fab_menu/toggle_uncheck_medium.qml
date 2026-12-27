// SPDX-License-Identifier: BSD-3-Clause

// The checked toggle button of the size medium is unchecked: its container goes from 56
// with corners of 28 and an icon of 20 back to 80 with corners of 20 and an icon of 28.

import QtQuick
import Material3

MarkedToggle {
    check: false
    sizeVariant: ToggleFloatingActionButton.Medium
}
