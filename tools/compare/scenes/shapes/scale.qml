// SPDX-License-Identifier: BSD-3-Clause

// The shape scale as filled boxes, four in a row, one part per corner size.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    component Box: Rectangle {
        color: Theme.colorScheme.primaryContainer
        height: 72
        width: 80
    }

    parts: ({
            none: surface(none),
            extra_small: surface(extraSmall),
            small: surface(small),
            medium: surface(medium),
            large: surface(large),
            extra_large: surface(extraLarge),
            full: surface(full)
        })

    Rectangle {
        anchors.fill: parent
        color: scene.Theme.colorScheme.surface
    }

    Flow {
        anchors.alignWhenCentered: false
        anchors.centerIn: parent
        spacing: 8
        width: 4 * 80 + 3 * spacing

        Box {
            id: none

            radius: Shapes.none
        }

        Box {
            id: extraSmall

            radius: Shapes.extraSmall
        }

        Box {
            id: small

            radius: Shapes.small
        }

        Box {
            id: medium

            radius: Shapes.medium
        }

        Box {
            id: large

            radius: Shapes.large
        }

        Box {
            id: extraLarge

            radius: Shapes.extraLarge
        }

        Box {
            id: full

            radius: Shapes.full
        }
    }
}
