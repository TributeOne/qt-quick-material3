// SPDX-License-Identifier: BSD-3-Clause

// The filled tonal icon button of Material 3 Expressive as a toggle button that
// is not selected, disabled.

import Material3

IconButtonScene {
    Theme.styleVariant: Theme.Material3Expressive
    checkable: true
    checked: false
    selectedIcon: "bookmark"
    variant: IconButton.FilledTonal
}
