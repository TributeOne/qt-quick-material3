// SPDX-License-Identifier: BSD-3-Clause

HandlesScene {
    id: scene

    selects: true
    parts: ({
            handle_start: surface(start),
            handle_end: surface(end),
            selection: surface(scene.field.selectionItem),
            input: text(scene.field.inputItem)
        })

    DropBounds {
        id: start

        handle: scene.field.startHandleItem
    }

    DropBounds {
        id: end

        handle: scene.field.endHandleItem
    }
}
