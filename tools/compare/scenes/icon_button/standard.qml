// SPDX-License-Identifier: BSD-3-Clause

// The standard icon button. In the state selected it is a toggle button that
// is on and shows its selected icon. In every other state it is not
// checkable: a plain button, not a toggle button that is off.

IconButtonScene {
    id: scene

    checkable: scene.sceneState === "selected"
    checked: scene.sceneState === "selected"
    selectedIcon: "bookmark"
}
