// SPDX-License-Identifier: BSD-3-Clause
import QtQuick
import QtQuick.Controls
import QtTest
import Material3

// A tile that stops taking input while it has the focus of the keyboard gives the focus up, as
// the source's does (list_tile.dart:993; ink_well.dart:1397-1398), and a key that is pressed
// then reaches what is around the tile. CheckboxListTile, RadioListTile and SwitchListTile have
// Qt's enabled alone, with which Qt takes the focus away itself.
TestCase {
    id: testCase

    name: "TileFocus"
    when: windowShown

    function test_givesUp_data(): var {
        return [
            {
                "tag": "ListTile, dimmed",
                "tile": listTile,
                "property": "dimmed",
                "off": true
            },
            {
                "tag": "ListTile, interactive",
                "tile": listTile,
                "property": "interactive",
                "off": false
            },
            {
                "tag": "ItemDelegate, interactive",
                "tile": itemDelegate,
                "property": "interactive",
                "off": false
            },
            {
                "tag": "CheckboxListTile, enabled",
                "tile": checkboxTile,
                "property": "enabled",
                "off": false
            },
            {
                "tag": "RadioListTile, enabled",
                "tile": radioTile,
                "property": "enabled",
                "off": false
            },
            {
                "tag": "SwitchListTile, enabled",
                "tile": switchTile,
                "property": "enabled",
                "off": false
            }
        ];
    }

    function test_givesUp(data: var) {
        const tile = data.tile;
        tile.forceActiveFocus(Qt.TabFocusReason);
        verify(tile.activeFocus);
        around.spaces = 0;
        keyClick(Qt.Key_Space);
        compare(around.spaces, 0);
        tile[data.property] = data.off;
        const kept = tile.activeFocus;
        // Tab passes it by; Qt does that for a disabled one by itself
        const inChain = tile.enabled && tile.activeFocusOnTab;
        keyClick(Qt.Key_Space);
        tile[data.property] = !data.off;
        verify(!kept);
        verify(!inChain);
        verify(tile.activeFocusOnTab);
        compare(around.spaces, 1);
    }

    FocusScope {
        id: around

        property int spaces: 0

        parent: testCase.parent
        width: 300
        height: 400
        Keys.onSpacePressed: ++around.spaces

        Column {
            anchors.fill: parent

            ListTile {
                id: listTile

                width: parent.width
                title: "Title"
            }

            ItemDelegate {
                id: itemDelegate

                width: parent.width
                text: "Title"
            }

            CheckboxListTile {
                id: checkboxTile

                width: parent.width
                title: "Title"
            }

            RadioListTile {
                id: radioTile

                width: parent.width
                title: "Title"
            }

            SwitchListTile {
                id: switchTile

                width: parent.width
                title: "Title"
            }
        }
    }
}
