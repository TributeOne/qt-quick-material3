// SPDX-License-Identifier: BSD-3-Clause

HandlesScene {
    id: scene

    parts: ({
            handle: surface(drop),
            input: text(scene.field.inputItem)
        })

    DropBounds {
        id: drop

        handle: scene.field.startHandleItem
        collapsed: true
    }
}
