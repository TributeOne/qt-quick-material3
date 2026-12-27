// SPDX-License-Identifier: BSD-3-Clause

// No jump: a run from 0 to 1, evenly in 200 ms, in which the progress passes 95 percent while
// the amplitude still grows. The style flattens the wave when the growth has ended; the
// original's stays at the full amplitude (README.md of the tool, "Open").

import QtQuick

MarkedLinear {
    evenMs: 200
    from: 0
    to: 1
}
