// SPDX-License-Identifier: BSD-3-Clause

// The scenes dropdown_menu/*: a DropdownMenu with the label "Label". A scene gives it its entries and
// says how many of them its menu shows.
//
// container is the box of the field and indicator its outline, label and input its lines, prefix_icon
// and arrow its icons, supporting the error text and cursor the painted cursor. menu is the background
// of the menu, item_<i> an entry, label_<i> its line and icon_<i> its icon.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    default property alias entries: dropdown.dropdownMenuEntries
    property alias menu: dropdown
    // The number of entries that the menu shows, 0 while it is closed
    property int shown: 0
    property bool showsInput: false
    property bool showsArrow: true
    property bool showsCursor: false

    // The menu's entries are made when it opens, and entryAt() tells nobody of that; count does
    function entry(index: int): DropdownMenuItem {
        return index < dropdown.menu.count ? dropdown.entryAt(index) as DropdownMenuItem : null;
    }

    parts: {
        const field = dropdown.fieldItem;
        const listed = {
            container: surface(field.background),
            indicator: surface(field.indicatorItem),
            label: text(field.labelItem)
        };
        if (scene.showsInput)
            listed.input = text(field.inputItem);
        if (scene.showsArrow)
            listed.arrow = icon(dropdown.buttonItem.iconItem);
        if (dropdown.leadingIcon !== "")
            listed.prefix_icon = icon(field.prefixIconItem);
        if (dropdown.errorText !== "")
            listed.supporting = text(field.supportingItem);
        if (scene.showsCursor)
            listed.cursor = cursor(field);
        if (scene.shown > 0)
            listed.menu = surface(dropdown.menu.background);
        for (let i = 0; i < scene.shown; ++i) {
            const item = scene.entry(i);
            listed[`item_${i}`] = surface(item);
            listed[`label_${i}`] = text(item?.labelItem ?? null);
            if (item?.iconItem || item?.trailingIconItem)
                listed[`icon_${i}`] = icon(item.iconItem ?? item.trailingIconItem);
        }
        return listed;
    }
    target: dropdown.fieldItem

    Rectangle {
        anchors.fill: parent
        color: scene.Theme.colorScheme.surface
    }

    DropdownMenu {
        id: dropdown

        x: 16
        y: 16
        labelText: "Label"
    }
}
