// SPDX-License-Identifier: BSD-3-Clause
import QtQuick
import QtTest
import Material3

// The rules of a DropdownMenu as plain functions: which entries a text leaves, which one is
// highlighted, where the arrow keys go, and how wide an entry and the field are. The cases are the
// source's (dropdown_menu.dart and its test, dropdown_menu_test.dart).
TestCase {
    id: testCase

    readonly property var menu: testCase.entries(["Item 0", "Menu 1", "Item 2", "Item 3", "Item 4", "Item 5"])

    name: "DropdownMenuParts"

    function entries(labels: var): var {
        return labels.map(label => ({
                    label: label,
                    enabled: !label.startsWith("-")
                }));
    }

    function labels(entries: var): var {
        return entries.map(entry => entry.label);
    }

    function test_filter_data(): var {
        return [
            {
                tag: "nothing typed leaves all",
                text: "",
                left: ["Item 0", "Menu 1", "Item 2", "Item 3", "Item 4", "Item 5"]
            },
            {
                tag: "a part of the label",
                text: "Menu 1",
                left: ["Menu 1"]
            },
            {
                tag: "without regard to case",
                text: "mENU",
                left: ["Menu 1"]
            },
            {
                tag: "within the label",
                text: "tem",
                left: ["Item 0", "Item 2", "Item 3", "Item 4", "Item 5"]
            },
            {
                tag: "blanks count",
                text: " ",
                left: ["Item 0", "Menu 1", "Item 2", "Item 3", "Item 4", "Item 5"]
            },
            {
                tag: "nothing matches",
                text: "no such",
                left: []
            }
        ];
    }

    function test_filter(data: var) {
        compare(labels(DropdownMenuParts.filter(testCase.menu, data.text)), data.left);
    }

    function test_search_data(): var {
        return [
            {
                tag: "nothing typed",
                text: "",
                index: -1
            },
            {
                tag: "the first that has it",
                text: "item",
                index: 0
            },
            {
                tag: "a later one",
                text: "MENU",
                index: 1
            },
            {
                tag: "none",
                text: "x",
                index: -1
            }
        ];
    }

    function test_search(data: var) {
        compare(DropdownMenuParts.search(testCase.menu, data.text), data.index);
    }

    // dropdown_menu.dart:958-974
    function test_highlightStays_data(): var {
        return [
            {
                tag: "it still has the text",
                highlight: 3,
                text: "item",
                stays: true
            },
            {
                tag: "it has it no more",
                highlight: 3,
                text: "menu",
                stays: false
            },
            {
                tag: "no text",
                highlight: 3,
                text: "",
                stays: false
            },
            {
                tag: "none is highlighted",
                highlight: -1,
                text: "item",
                stays: false
            },
            {
                tag: "beyond the entries that are left",
                highlight: 6,
                text: "item",
                stays: false
            }
        ];
    }

    function test_highlightStays(data: var) {
        compare(DropdownMenuParts.keepsHighlight(testCase.menu, data.highlight, data.text), data.stays);
    }

    // dropdown_menu.dart:1141-1179
    function test_step_data(): var {
        return [
            {
                tag: "down to the first",
                labels: ["a", "b", "c"],
                from: -1,
                by: 1,
                to: 0
            },
            {
                tag: "up to the last",
                labels: ["a", "b", "c"],
                from: -1,
                by: -1,
                to: 2
            },
            {
                tag: "down round the end",
                labels: ["a", "b", "c"],
                from: 2,
                by: 1,
                to: 0
            },
            {
                tag: "up round the start",
                labels: ["a", "b", "c"],
                from: 0,
                by: -1,
                to: 2
            },
            {
                tag: "down over disabled ones",
                labels: ["a", "-b", "-c", "d"],
                from: 0,
                by: 1,
                to: 3
            },
            {
                tag: "up over disabled ones, round",
                labels: ["-a", "b", "-c"],
                from: 1,
                by: -1,
                to: 1
            },
            {
                tag: "all disabled",
                labels: ["-a", "-b"],
                from: -1,
                by: 1,
                to: -1
            },
            {
                tag: "no entries",
                labels: [],
                from: -1,
                by: 1,
                to: -1
            }
        ];
    }

    function test_step(data: var) {
        compare(DropdownMenuParts.step(entries(data.labels), data.from, data.by), data.to);
    }

    function test_entryWidth_data(): var {
        // padding 12, gap 4 before the label, the spacing beside an icon 12
        // (dropdown_menu.dart:65-67, 1013-1015, 1123-1131)
        return [
            {
                tag: "a label",
                leading: false,
                trailing: false,
                width: 100 + 12 + 4 + 12
            },
            {
                tag: "an icon before it",
                leading: true,
                trailing: false,
                width: 100 + 12 + 24 + 12 + 4 + 12
            },
            {
                tag: "icons on both sides",
                leading: true,
                trailing: true,
                width: 100 + 12 + 24 + 12 + 4 + 12 + 24 + 12
            }
        ];
    }

    function test_entryWidth(data: var) {
        compare(DropdownMenuParts.entryWidth(100, data.leading, data.trailing, 24 + 12, 12 + 4, 12), data.width);
    }

    // The entries as they were, whatever becomes of them
    function test_measuresOf() {
        const entry = {
            label: "One",
            leadingIcon: "",
            trailingIcon: "edit"
        };
        const measures = DropdownMenuParts.measuresOf([entry]);
        entry.label = "Another";
        compare(measures, [
            {
                label: "One",
                leadingIcon: "",
                trailingIcon: "edit"
            }
        ]);
    }

    function test_indexOf() {
        compare(DropdownMenuParts.indexOf(1, 2), 1);
        for (const other of [2, -1, 0.5, null, undefined, "1"])
            compare(DropdownMenuParts.indexOf(other, 2), -1);
    }

    // dropdown_menu.dart:1720-1744
    function test_fieldWidth_data(): var {
        return [
            {
                // dropdown_menu_test.dart:763-792
                tag: "the widest entry",
                entries: 100 + 28,
                label: 0,
                button: 56,
                icon: 0,
                width: 100 + 28 + 56 + 16
            },
            {
                // dropdown_menu_test.dart:794-823
                tag: "a label that is wider",
                entries: 100,
                label: 120,
                button: 56,
                icon: 0,
                width: 120 + 8 + 56 + 16
            },
            {
                tag: "an icon at the start",
                entries: 128,
                label: 0,
                button: 48,
                icon: 24,
                width: 128 + 48 + 40
            },
            {
                tag: "no button",
                entries: 128,
                label: 0,
                button: 0,
                icon: 0,
                width: 128 + 16
            },
            {
                tag: "at least 112",
                entries: 0,
                label: 0,
                button: 56,
                icon: 0,
                width: 112
            }
        ];
    }

    function test_fieldWidth(data: var) {
        compare(DropdownMenuParts.fieldWidth(data.entries, data.label, data.button, data.icon), data.width);
    }
}
