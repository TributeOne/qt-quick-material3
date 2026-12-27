// SPDX-License-Identifier: BSD-3-Clause

// The wave is set off under a flat line, and 248 ms later the progress jumps to 0.5 and the
// wave appears: where the style's wave stood, a quarter of its length behind the original's
// (README.md of the tool, "Open").

import QtQuick

MarkedLinear {
    from: 0.05
    lateMs: 248
    whole: false
}
