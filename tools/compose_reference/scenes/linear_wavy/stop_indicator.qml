// SPDX-License-Identifier: BSD-3-Clause

// From 0.95 to 1 evenly in 400 ms, a flat line: the stop indicator shrinks as the end of the
// line reaches it, seen through a slit at the end, into which the line's end comes before the
// stop indicator is gone.

import QtQuick

MarkedLinear {
    evenMs: 400
    from: 0.95
    lower: "end"
    moves: false
    to: 1
}
