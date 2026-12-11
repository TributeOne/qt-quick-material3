// SPDX-License-Identifier: BSD-3-Clause

// Self-test: the pointer target of the scene's own states. "item_hovered"
// opens the menu and names its second item, which is inside a popup;
// "pad_hovered" names the pad, which is not; "open" opens the menu and names
// nothing. A mark is 20 wide while its condition holds and 10 wide otherwise.
// The items enable hovering themselves: by default a control takes it from
// the platform, and the offscreen platform has no hover effects.

import QtQuick
import QtQuick.Templates as T
import Material3Compare

Scene {
    id: scene

    parts: ({
            firstMark: surface(firstMark),
            secondMark: surface(secondMark),
            padMark: surface(padMark),
            second: surface(second)
        })
    pointerTarget: sceneState.startsWith("item_hovered") ? second : sceneState === "pad_hovered" ? pad : null

    Rectangle {
        anchors.fill: parent
        color: "#ffffff"
    }

    Rectangle {
        id: firstMark

        color: "#336699"
        height: 10
        width: first.highlighted ? 20 : 10
    }

    Rectangle {
        id: secondMark

        color: "#336699"
        height: 10
        width: second.highlighted ? 20 : 10
        y: 20
    }

    Rectangle {
        id: padMark

        color: "#336699"
        height: 10
        width: padHover.hovered ? 20 : 10
        y: 40
    }

    Rectangle {
        id: pad

        color: "#cccccc"
        height: 30
        width: 60
        x: 20
        y: 80

        HoverHandler {
            id: padHover
        }
    }

    T.Menu {
        id: menu

        closePolicy: T.Popup.NoAutoClose
        height: 60
        popupType: T.Popup.Item
        visible: scene.sceneState !== "pad_hovered"
        width: 100
        x: 120
        y: 20

        contentItem: ListView {
            model: menu.contentModel
        }

        T.MenuItem {
            id: first

            height: 30
            hoverEnabled: true
            width: 100

            background: Rectangle {
                color: first.highlighted ? "#336699" : "#cccccc"
            }
        }

        T.MenuItem {
            id: second

            height: 30
            hoverEnabled: true
            width: 100

            background: Rectangle {
                color: second.highlighted ? "#336699" : "#cccccc"
            }
        }
    }
}
