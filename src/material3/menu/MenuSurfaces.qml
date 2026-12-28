// SPDX-License-Identifier: BSD-3-Clause

pragma ComponentBehavior: Bound
import QtQuick
import Material3

// The surfaces of the groups of a Menu with Theme.Material3Expressive, behind its entries, and
// nothing an app uses: it may change with Menu.qml at any time. It lies in the menu's
// background from the first opening with that level on.
//
// A menu that scrolls takes its groups along: of a group that is partly out of the menu the part
// that is in it is drawn, as a surface with the corners of the group. The origin's popup does
// not scroll (compose material3: Menu.kt:1875-1911).
Item {
    id: root

    required property MenuEntries entries
    // What shows the entries: that list, or the app's own contentItem
    required property Item list
    // One surface behind all of the menu: where the app has a contentItem of its own, which may
    // have its entries anywhere, and where no entry is shown
    readonly property bool whole: root.entries.plain || root.entries.groupTops.length === 0
    property bool vibrant: false
    // The menu is not opaque: the surfaces and their shadows fade as one picture
    property bool fading: false

    readonly property int count: groups.count
    readonly property real scrolled: root.entries.contentY - root.entries.originY
    // The place of the mouse among the entries, above all of them where there is none. While the
    // menu closes it is where it was: a closing menu watches no pointer, and the group an entry
    // was chosen in is none that the mouse has left.
    readonly property real mouseNow: sensor.hovered ? sensor.point.position.y + root.scrolled : -1e6
    property real mouseY: -1e6

    function itemAt(index: int): Item {
        return groups.itemAt(index);
    }

    // The menu opens: no mouse was on a group yet
    function forgetHover(): void {
        root.mouseY = root.mouseNow;
        for (let i = 0; i < groups.count; ++i)
            (groups.itemAt(i) as MenuGroupSurface).wasHovered = false;
    }

    onMouseNowChanged: {
        if (!root.entries.closing)
            root.mouseY = root.mouseNow;
    }

    HoverSensor {
        id: sensor

        target: root.list
        enabled: root.visible && !root.entries.closing
    }

    // Larger than the surfaces by room for their shadows, as in Menu.qml, and of whole pixels:
    // Qt draws a layer in the size of its item rounded up to them, which would stretch the
    // picture of a menu whose width is that of its longest text
    Item {
        x: -8
        y: -8
        width: Math.ceil(root.width) + 16
        height: Math.ceil(root.height) + 16
        layer.enabled: root.fading

        Repeater {
            id: groups

            model: root.whole ? 1 : root.entries.groupTops.length

            MenuGroupSurface {
                id: surface

                required property int index
                // where the group is among the entries, and what of it is in the menu
                readonly property real groupTop: root.whole ? -1e5 : (root.entries.groupTops[surface.index] ?? 0) - (surface.index === 0 ? root.entries.titleRoom : 0)
                readonly property real groupBottom: root.whole ? 1e5 : root.entries.groupBottoms[surface.index] ?? 0
                readonly property real shownTop: root.whole ? 0 : Math.max(0, surface.groupTop - root.scrolled)
                readonly property real shownBottom: root.whole ? root.height : Math.min(root.height, surface.groupBottom - root.scrolled)

                x: 8
                y: 8 + surface.shownTop
                width: root.width
                height: Math.max(0, surface.shownBottom - surface.shownTop)
                visible: surface.height > 0
                first: surface.index === 0
                last: surface.index === groups.count - 1
                vibrant: root.vibrant
                hovered: root.mouseY >= surface.groupTop && root.mouseY < surface.groupBottom
            }
        }
    }
}
