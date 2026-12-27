// SPDX-License-Identifier: BSD-3-Clause

// The leading button of a large split button, 96 high, is pressed and held: its inner
// corners go from 8 to 20.

import QtQuick
import Material3

MarkedSplitButton {
    followTrailing: false
    held: true
    sizeVariant: ButtonSizeVariant.Large
}
