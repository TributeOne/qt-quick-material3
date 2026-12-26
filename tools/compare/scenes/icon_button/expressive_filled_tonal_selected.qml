// SPDX-License-Identifier: BSD-3-Clause

// The filled tonal icon button of Material 3 Expressive as a toggle button:
// enabled is the toggle button that is not selected, selected the one that is,
// which shows its selected icon, and disabled the selected one disabled.

import Material3

IconButtonScene {
    id: scene

    Theme.styleVariant: Theme.Material3Expressive
    checkable: true
    checked: scene.sceneState !== "enabled"
    selectedIcon: "bookmark"
    variant: IconButton.FilledTonal
}
