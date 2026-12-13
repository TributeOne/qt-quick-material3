// SPDX-License-Identifier: BSD-3-Clause

// A bar that shows its track, at rest and with a mouse on the thumb.

ScrollbarScene {
    id: scene

    trackVisibility: true
    parts: ({
            thumb: surface(scene.bar.thumbItem),
            track: surface(scene.bar.trackItem)
        })
}
