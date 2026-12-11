// SPDX-License-Identifier: BSD-3-Clause

// The state layer of InkSurface with the press away from the center: 24 from
// the left and 16 from the top of the surface.

import QtQuick

InkSurface {
    pressPoint: Qt.point(24, 16)
}
