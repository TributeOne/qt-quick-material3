// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the filter, the search, the steps of the arrow keys and
// the width of its DropdownMenu (dropdown_menu.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

pragma Singleton
import QtQuick

// What a DropdownMenu decides, as functions of what they are given. The inside of DropdownMenu.qml
// and not an interface for apps. An entry is anything with a label and enabled; no entry is -1,
// where the source has null.
QtObject {
    id: root

    // The entries as an array of its own
    function listOf(entries: var): var {
        return Array.from(entries);
    }

    // What the width follows of them, as they are now
    function measuresOf(entries: var): var {
        return Array.from(entries, entry => ({
                    label: entry.label,
                    leadingIcon: entry.leadingIcon,
                    trailingIcon: entry.trailingIcon
                }));
    }

    // What an app's search has found among so many, -1 for anything else than one of them
    function indexOf(found: var, count: int): int {
        return Number.isInteger(found) && found >= 0 && found < count ? found : -1;
    }

    // A label as the text of a menu's entry, in which an ampersand marks a letter
    // (MenuPanel.plain())
    function escaped(label: string): string {
        return label.replace(/&/g, "&&");
    }

    function has(entry: var, text: string): bool {
        return entry.label.toLowerCase().includes(text.toLowerCase());
    }

    // The entries that have the text in their label (dropdown_menu.dart:948-956)
    function filter(entries: var, text: string): var {
        return entries.filter(entry => root.has(entry, text));
    }

    // The first of them (dropdown_menu.dart:976-987)
    function search(entries: var, text: string): int {
        return text === "" ? -1 : entries.findIndex(entry => root.has(entry, text));
    }

    // Whether the highlight stays where it is, whatever the search would find
    // (dropdown_menu.dart:958-974)
    function keepsHighlight(entries: var, highlight: int, text: string): bool {
        return text !== "" && highlight >= 0 && highlight < entries.length && root.has(entries[highlight], text);
    }

    // The enabled entry after, or before, an index, round the ends (dropdown_menu.dart:1141-1179)
    function step(entries: var, from: int, by: int): int {
        const count = entries.length;
        let at = from >= 0 ? from : by > 0 ? -1 : 0;
        for (let i = 0; i < count; ++i) {
            at = (at + by + count) % count;
            if (entries[at].enabled)
                return at;
        }
        return -1;
    }

    // The width an entry asks for with a label that is so wide: icon is that of an icon with the
    // spacing beside it, start all that is before the label but its icon, end the padding behind it
    function entryWidth(label: real, leading: bool, trailing: bool, icon: real, start: real, end: real): real {
        return start + (leading ? icon : 0) + label + (trailing ? icon : 0) + end;
    }

    // The width the field asks for (dropdown_menu.dart:1720-1744): its widest entry, or its label
    // with 4 on both sides (:1436-1442), and beside that the button at its end with its padding and
    // the icon at its start in one of 8 (:1443-1450); at least 112 (:63)
    function fieldWidth(entries: real, label: real, button: real, icon: real): real {
        return Math.max(entries, label > 0 ? label + 2 * 4 : 0, 112 - button - icon - 2 * 8) + button + icon + 2 * 8;
    }
}
