// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import QtQuick.Templates as T
import QtTest
import Material3

// A tooltip leaves what is around its target as it is: what watches the pointers for it is
// no child of an item that does something with each of its children, a layout that gives it
// a cell, a container that counts it as an entry, a pane that is as large as its only child.
// Neither while the target is enabled, nor while it is disabled and the finger is watched
// in an ancestor.
Item {
    id: root

    width: 600
    height: 500

    // with the tooltip at hand
    component Told: OutlinedButton {
        readonly property Tooltip tip: ownTip

        text: "Later"
        enabled: false

        Tooltip {
            id: ownTip

            message: "Not now"
        }
    }

    Component {
        id: toldInLayout

        RowLayout {
            spacing: 20

            Told {}
            OutlinedButton {
                text: "Now"
            }
        }
    }

    Component {
        id: toldInPane

        T.Pane {
            implicitWidth: contentWidth
            implicitHeight: contentHeight

            Told {}
        }
    }

    Component {
        id: toldInContainer

        T.Container {
            id: toldContainer

            implicitWidth: 300
            implicitHeight: 60
            contentItem: ListView {
                spacing: 20
                orientation: ListView.Horizontal
                model: toldContainer.contentModel
            }

            Told {}
            OutlinedButton {
                text: "Now"
            }
        }
    }

    component Button: IconButton {
        icon.name: "add"
        text: "Add"
        tooltip: "Add"
    }


    Component {
        id: rowLayout

        RowLayout {
            spacing: 10

            Button {}
            Button {}
        }
    }

    // an app's own type made of one
    component ButtonBar: RowLayout {
        property bool marked: false

        spacing: 10
    }

    Component {
        id: ownRowLayout

        ButtonBar {
            Button {}
            Button {}
        }
    }

    Component {
        id: columnLayout

        ColumnLayout {
            spacing: 10

            Button {}
            Button {}
        }
    }

    Component {
        id: gridLayout

        GridLayout {
            columns: 2

            Button {}
            Button {}
        }
    }

    Component {
        id: stackLayout

        StackLayout {
            Button {}
            Button {}
        }
    }

    Component {
        id: nestedLayouts

        RowLayout {
            spacing: 10

            ColumnLayout {
                spacing: 10

                Button {}
                Button {}
            }
            Button {}
        }
    }

    Component {
        id: row

        Row {
            spacing: 10

            Button {}
            Button {}
        }
    }

    Component {
        id: column

        Column {
            spacing: 10

            Button {}
            Button {}
        }
    }

    Component {
        id: grid

        Grid {
            columns: 2
            spacing: 10

            Button {}
            Button {}
        }
    }

    Component {
        id: flow

        Flow {
            width: 300
            spacing: 10

            Button {}
            Button {}
        }
    }

    Component {
        id: childrenRectItem

        Item {
            implicitWidth: childrenRect.width
            implicitHeight: childrenRect.height

            Button {}
            Button {
                x: 60
            }
        }
    }

    // as large as its only child
    Component {
        id: pane

        T.Pane {
            implicitWidth: contentWidth
            implicitHeight: contentHeight

            Button {}
        }
    }

    Component {
        id: rowContainer

        T.Container {
            id: container

            implicitWidth: contentItem.implicitWidth
            implicitHeight: contentItem.implicitHeight
            contentItem: Row {
                spacing: 10

                Repeater {
                    model: container.contentModel
                }
            }

            Button {}
            Button {}
        }
    }

    Component {
        id: listContainer

        T.Container {
            id: container

            implicitWidth: 300
            implicitHeight: 60
            contentItem: ListView {
                spacing: 10
                orientation: ListView.Horizontal
                model: container.contentModel
            }

            Button {}
            Button {}
        }
    }

    Component {
        id: flickableContainer

        T.Container {
            id: container

            implicitWidth: 300
            implicitHeight: 60
            contentItem: Flickable {
                Repeater {
                    model: container.contentModel
                }
            }

            Button {}
            Button {}
        }
    }

    Component {
        id: list

        ListView {
            implicitWidth: 300
            implicitHeight: 200
            spacing: 10
            model: 2
            delegate: Button {}
        }
    }

    Component {
        id: flickable

        Flickable {
            implicitWidth: 300
            implicitHeight: 200
            contentWidth: 300
            contentHeight: 400

            Button {}
            Button {
                x: 60
            }
        }
    }

    Component {
        id: menu

        Menu {
            Button {}
            Button {}
        }
    }

    Component {
        id: ownArrangement

        Item {
            readonly property Item button: manualButton

            OutlinedButton {
                id: manualButton

                text: "Later"

                Tooltip {
                    message: "Not now"
                    triggerMode: Tooltip.Manual
                }
            }
        }
    }

    Component {
        id: targetLayout

        RowLayout {
            id: target

            spacing: 10

            Rectangle {
                implicitWidth: 40
                implicitHeight: 40
            }
            Rectangle {
                implicitWidth: 40
                implicitHeight: 40
            }
            Tooltip {
                objectName: "tip"
                target: target
            }
        }
    }

    Component {
        id: targetPane

        T.Pane {
            id: targetOfPane

            implicitWidth: contentWidth
            implicitHeight: contentHeight

            Rectangle {
                implicitWidth: 40
                implicitHeight: 40

                Tooltip {
                    objectName: "tip"
                    target: targetOfPane.contentItem
                }
            }
        }
    }

    TestCase {
        id: testCase

        name: "TooltipNeighbours"
        when: windowShown

        function buttonsIn(item: Item): list<var> {
            const buttons = [];
            for (const child of item.children) {
                if (child instanceof IconButton)
                    buttons.push(child);
                else
                    buttons.push(...buttonsIn(child));
            }
            return buttons;
        }

        // What somebody would see or count
        function look(parent: var, item: Item): string {
            return JSON.stringify({
                "width": parent.width,
                "height": parent.height,
                "implicitWidth": parent.implicitWidth,
                "implicitHeight": parent.implicitHeight,
                "count": parent.count ?? -1,
                "content": [parent.contentWidth ?? -1, parent.contentHeight ?? -1],
                "buttons": buttonsIn(item).map(button => {
                    const place = button.mapToItem(item, 0, 0);
                    return [place.x, place.y, button.width, button.height];
                })
            });
        }

        function test_neighbours_data(): list<var> {
            return [
                {
                    "tag": "RowLayout",
                    "parent": rowLayout
                },
                {
                    "tag": "type made of a RowLayout",
                    "parent": ownRowLayout
                },
                {
                    "tag": "ColumnLayout",
                    "parent": columnLayout
                },
                {
                    "tag": "GridLayout",
                    "parent": gridLayout
                },
                {
                    "tag": "StackLayout",
                    "parent": stackLayout
                },
                {
                    "tag": "layout in a layout",
                    "parent": nestedLayouts
                },
                {
                    "tag": "Row",
                    "parent": row
                },
                {
                    "tag": "Column",
                    "parent": column
                },
                {
                    "tag": "Grid",
                    "parent": grid
                },
                {
                    "tag": "Flow",
                    "parent": flow
                },
                {
                    "tag": "childrenRect",
                    "parent": childrenRectItem
                },
                {
                    "tag": "Pane",
                    "parent": pane
                },
                {
                    "tag": "Container with a Row",
                    "parent": rowContainer
                },
                {
                    "tag": "Container with a ListView",
                    "parent": listContainer
                },
                {
                    "tag": "Container with a Flickable",
                    "parent": flickableContainer
                },
                {
                    "tag": "ListView",
                    "parent": list
                },
                {
                    "tag": "Flickable",
                    "parent": flickable
                }
            ];
        }

        function test_neighbours(data: var) {
            const parent = createTemporaryObject(data.parent, root) as Item;
            verify(parent);
            wait(50);
            const buttons = buttonsIn(parent);
            verify(buttons.length > 0);
            const before = look(parent, parent);
            for (let i = 0; i < 2; ++i) {
                buttons[0].enabled = false;
                wait(30);
                compare(look(parent, parent), before, "disabled");
                buttons[0].enabled = true;
                wait(30);
                compare(look(parent, parent), before, "enabled again");
            }
            // the parent, and the buttons with it
            parent.enabled = false;
            wait(30);
            compare(look(parent, parent), before, "parent disabled");
            parent.enabled = true;
            wait(30);
            compare(look(parent, parent), before, "parent enabled again");
        }

        // A finger on the disabled button still shows its tooltip, one beside it does not
        function test_fingerOnADisabledButton_data(): list<var> {
            return [
                {
                    "tag": "layout",
                    "parent": toldInLayout
                },
                {
                    "tag": "pane",
                    "parent": toldInPane
                },
                {
                    "tag": "container",
                    "parent": toldInContainer
                }
            ];
        }

        function toldIn(item: Item): Told {
            for (const child of item.children) {
                const told = child as Told ?? toldIn(child);
                if (told)
                    return told;
            }
            return null;
        }

        function test_fingerOnADisabledButton(data: var) {
            const parent = createTemporaryObject(data.parent, root, {
                "x": 100,
                "y": 100
            }) as Item;
            verify(parent);
            wait(50);
            const button = toldIn(parent);
            verify(button);
            const place = button.mapToItem(root, 0, 0);
            const touch = touchEvent(root);
            touch.press(0, root, place.x + button.width + 8, place.y + 10).commit();
            wait(700);
            verify(!button.tip.visible, "beside it");
            touch.release(0, root, place.x + button.width + 8, place.y + 10).commit();
            touch.press(0, root, place.x + 10, place.y + 10).commit();
            tryCompare(button.tip, "opened", true, 1500);
            touch.release(0, root, place.x + 10, place.y + 10).commit();
            button.tip.close();
            tryCompare(button.tip, "visible", false);
        }

        function test_menu() {
            const popup = createTemporaryObject(menu, root) as Menu;
            verify(popup);
            popup.open();
            tryCompare(popup, "opened", true);
            const content = popup.contentItem;
            const buttons = buttonsIn(content);
            compare(buttons.length, 2);
            const before = look(popup, content);
            compare(popup.count, 2);
            buttons[0].enabled = false;
            wait(30);
            compare(look(popup, content), before, "disabled");
            buttons[0].enabled = true;
            wait(30);
            compare(look(popup, content), before, "enabled again");
            popup.close();
            tryCompare(popup, "visible", false);
        }

        // A layout an app wrote itself is not known. A tooltip that no finger opens puts
        // nothing into it.
        function test_ownArrangement() {
            const parent = createTemporaryObject(ownArrangement, root) as Item;
            verify(parent);
            const before = parent.children.length;
            parent.button.enabled = false;
            wait(30);
            compare(parent.children.length, before);
        }

        // The target itself does something with its children
        function test_target_data(): list<var> {
            return [
                {
                    "tag": "layout",
                    "target": targetLayout,
                    "width": 90
                },
                {
                    "tag": "content of a pane",
                    "target": targetPane,
                    "width": 40
                }
            ];
        }

        function test_target(data: var) {
            const target = createTemporaryObject(data.target, root) as Item;
            verify(target);
            wait(30);
            compare(target.implicitWidth, data.width, "without a message");
            const tooltip = findChild(target, "tip") as Tooltip;
            verify(tooltip);
            tooltip.message = "Hint";
            wait(30);
            compare(target.implicitWidth, data.width, "with one");
            compare(target.implicitHeight, 40);
            target.enabled = false;
            wait(30);
            compare(target.implicitWidth, data.width, "disabled");
        }
    }
}
