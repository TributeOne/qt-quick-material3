// SPDX-License-Identifier: BSD-3-Clause

// A sheet that is shown, is dragged down past its half by the track's gesture and let go on
// the way back up, still below the half. The original opens it there and the port closes
// it, on purpose (README.md, "Known differences from the original", BottomSheet).

import QtQuick

MarkedSheet {
    shown: true
}
