// SPDX-License-Identifier: BSD-3-Clause

// The filled tonal icon button of Material 3 Expressive as a toggle button that
// is selected and shows its selected icon: hovered, and pressed, on its way
// from the rounded rectangle of 12 to that of 8.

import Material3

IconButtonScene {
    Theme.styleVariant: Theme.Material3Expressive
    checkable: true
    checked: true
    selectedIcon: "bookmark"
    variant: IconButton.FilledTonal
}
