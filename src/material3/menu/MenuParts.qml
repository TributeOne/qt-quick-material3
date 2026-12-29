// SPDX-License-Identifier: BSD-3-Clause

pragma Singleton
import QtQuick
import Material3

// What a Menu and its entries make when they first need it, and nothing an app uses: the
// components are here once for all of them, since a menu of Material 3 without groups would
// carry them for nothing (as SpringParts has the springs).
//
// The look of an entry may outlive the entry's context, so it calls no function of the entry:
// what it asks is here (ButtonParts.qml says why).
QtObject {
    id: root

    // The icon of the selected entry: the app's, else the one it has, else a check
    function iconWhenSelected(entry: MenuItem): string {
        if (entry.selectedIcon !== "")
            return entry.selectedIcon;
        return !entry.checkable ? "" : entry.icon.name !== "" ? entry.icon.name : "check";
    }

    // The width of what is in the row of an entry with Material 3 Expressive (MenuItemContent.qml),
    // with iconShare of the width of an icon that only a selected entry has
    function rowWidth(entry: MenuItem, iconShare: real): real {
        let width = Math.max(MenuMotion.textWidth(entry.text, entry.font), entry.supportingText !== "" ? MenuMotion.textWidth(entry.supportingText, entry.Theme.textTheme.bodyMedium.font) : 0);
        if (entry.icon.name !== "")
            width += 28;
        else if (root.iconWhenSelected(entry) !== "")
            width += 20 * iconShare + 8;
        const text = entry.trailingText !== "" ? MenuMotion.textWidth(entry.trailingText, entry.Theme.textTheme.labelLarge.font) : 0;
        const trailing = text + (text > 0 && entry.trailingIcon !== "" ? 8 : 0) + (entry.trailingIcon !== "" ? 20 : 0);
        return width + (trailing > 0 ? 8 + Math.max(20, trailing) : 0);
    }

    // The height of the container: 12 above and below the content, and at least 44
    function containerHeight(entry: MenuItem): real {
        const content = entry.contentItem === null ? (entry.supportingText !== "" ? 40 : 20) : entry.implicitContentHeight;
        return Math.max(44, content + 2 * 12 + entry.topPadding + entry.bottomPadding);
    }

    // What is above and below the container in the entry: 2 with a second line, and without one
    // what the container lacks of the 48 that can be pressed
    function containerGap(entry: MenuItem): real {
        return entry.supportingText !== "" ? 2 : Math.max(0, (48 - root.containerHeight(entry)) / 2);
    }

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
