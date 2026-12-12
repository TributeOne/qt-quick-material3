// SPDX-License-Identifier: BSD-3-Clause

// A tristate check box that is partially checked (the original's value
// null): enabled and disabled.

import QtQuick

CheckBoxScene {
    tristate: true
    checkState: Qt.PartiallyChecked
}
