// SPDX-License-Identifier: BSD-3-Clause

// A range slider of ten steps from 0.3 to 0.6. The press brings the second thumb to 0.5,
// where its value indicator lies on that of the first one.

import QtQuick

RangeSliderScene {
    start: 0.3
    end: 0.6
    steps: 10
}
