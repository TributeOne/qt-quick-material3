// SPDX-License-Identifier: BSD-3-Clause

// The progress jumps from 0.2 to 0.6 under a wave that stands: where the line ends and where
// the track begins, before and after.

import QtQuick

MarkedLinear {
    from: 0.2
    lower: ""
    moves: false
    to: 0.6
}
