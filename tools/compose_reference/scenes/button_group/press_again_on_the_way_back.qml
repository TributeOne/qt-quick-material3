// SPDX-License-Identifier: BSD-3-Clause

// The first of three buttons is held by the track's gesture until its growth rests, let go,
// and pressed again on its way back, by the scene, when it is narrower than 65.2: it grows
// again.

import QtQuick

MarkedGroup {
    pressAgainBelow: 65.2
}
