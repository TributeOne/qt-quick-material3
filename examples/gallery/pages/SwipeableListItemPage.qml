// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Material3

// SwipeableListItem, from Material's Android library (docs/decisions/0025): rows of a list,
// as in the original's catalog sample (catalog/java/io/material/catalog/listitem/ of
// material-components-android 1.14.0). A swipe to the right reveals one filled "delete"
// button, Direct: a full swipe is its action at once. A swipe to the left reveals a tonal
// "add" and a filled "star", the primary one, Indirect: the row stops at the buttons first.
// The buttons are 64 wide, as high as the row, with 2 at each side, the catalog's values
// (cat_list_item_swipeable_viewholder.xml:81-112). After a full swipe the row closes again
// after 500 ms, as the catalog does on its end side (SwipeableListDemoFragment.java:216-218);
// the catalog removes the row on its start side, which a gallery page does not. A tap on a
// button closes the row. The original has no counterpart in the counter gallery.
Item {
    id: root

    // The catalog's button: 64 wide, as high as the row, 2 at each side
    component RevealButton: IconButton {
        implicitWidth: 64
        height: parent ? parent.height : 0
        Layout.leftMargin: 2
        Layout.rightMargin: 2
    }

    ListView {
        anchors.fill: parent
        clip: true
        model: 12

        delegate: SwipeableListItem {
            id: row

            required property int index

            // Closes the row 500 ms after a full swipe, on the clock of Qt Quick's animations
            function closeLater() {
                closing.restart();
            }

            width: ListView.view.width
            onSwipeStateChanged: {
                if (row.swipeState === SwipeableListItem.SwipePrimaryAction)
                    row.closeLater();
            }

            swipeableItem: ListTile {
                title: qsTr("Item %1").arg(row.index + 1)
                subtitle: qsTr("Swipe to either side")

                leading: Icon {
                    name: "music_note"
                }
            }
            startRevealLayout: ListItemRevealLayout {
                primaryActionSwipeMode: ListItemRevealLayout.Direct

                RevealButton {
                    variant: IconButton.Filled
                    icon.name: "delete"
                    Accessible.name: qsTr("Delete")
                    onClicked: row.setSwipeState(SwipeableListItem.Closed, null, true)
                }
            }
            endRevealLayout: ListItemRevealLayout {
                primaryActionSwipeMode: ListItemRevealLayout.Indirect

                RevealButton {
                    variant: IconButton.FilledTonal
                    icon.name: "add"
                    Accessible.name: qsTr("Add")
                    onClicked: row.setSwipeState(SwipeableListItem.Closed, null, true)
                }

                RevealButton {
                    variant: IconButton.Filled
                    icon.name: "star"
                    Accessible.name: qsTr("Star")
                    onClicked: row.setSwipeState(SwipeableListItem.Closed, null, true)
                }
            }

            SequentialAnimation {
                id: closing

                PauseAnimation {
                    duration: 500
                }
                ScriptAction {
                    script: row.setSwipeState(SwipeableListItem.Closed, null, true)
                }
            }
        }
    }
}
