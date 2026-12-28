// SPDX-License-Identifier: BSD-3-Clause

pragma Singleton
import QtQuick
import Material3

// What a Menu and its entries make when they first need it, and nothing an app uses: the
// components are here once for all of them, since a menu of Material 3 without groups would
// carry them for nothing (as SpringParts has the springs).
QtObject {
    // The separator between two groups (menugroups.h)
    readonly property Component edge: Component {
        MenuGroupEdge {}
    }

    // The title of the group a menu begins with, with Material 3 Expressive
    readonly property Component title: Component {
        MenuGroupTitle {}
    }

    // The groups' surfaces of a menu with Material 3 Expressive
    readonly property Component surfaces: Component {
        MenuSurfaces {}
    }

    // The scale by which such a menu opens and closes
    readonly property Component scaling: Component {
        Scale {}
    }

    // The background and the contentItem of an entry with that level
    readonly property Component container: Component {
        MenuItemContainer {}
    }
    readonly property Component content: Component {
        MenuItemContent {}
    }
}
