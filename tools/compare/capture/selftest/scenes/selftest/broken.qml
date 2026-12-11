// SPDX-License-Identifier: BSD-3-Clause

// Self-test: a scene that cannot be loaded, because the type does not exist.

import QtQuick
import Material3Compare

Scene {
    id: scene

    NoSuchType {}
}
