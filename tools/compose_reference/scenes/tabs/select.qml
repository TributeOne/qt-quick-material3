// SPDX-License-Identifier: BSD-3-Clause

// The series tabs/select: the style's TabBar of three primary tabs, as wide as the scene
// and at its top, as the original's side builds its row. The choice goes from the first tab
// to the last with the trigger: the indicator moves its place and, since it is as wide as
// the label above it, its width. The first label is so short that its indicator has the
// least width, 24; the last is longer. The indicator has its marker color, set on the bar's
// indicatorItem, which the style has for measuring: a bar has no color properties of its
// own. The divider is not shown, as the original's side has none: the line would lie under
// the indicator's lower edge in another color. The labels take their room and are not
// drawn, as on the original's side: the edges of their letters, a mix of the label's color
// and the background's, are close enough to the marker to be taken for the indicator. Their
// color is set on each tab's labelItem.
//
// Not compared by this scene: the colors of the labels, which change with the choice. Not
// covered either: a bar that scrolls, secondary tabs, whose indicator is as wide as the
// tab, a choice that changes on the way, and the pages of a TabBarView.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    markers: ({
            indicator: "#FF00FF"
        })

    Rectangle {
        anchors.fill: parent
        color: "#ffffff"
    }

    TabBar {
        id: bar

        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        currentIndex: scene.triggered ? 2 : 0

        TabButton {
            id: first

            text: "A"
        }

        TabButton {
            id: second

            text: "B"
        }

        TabButton {
            id: third

            text: "Wider"
        }
    }

    Binding {
        property: "color"
        target: first.labelItem
        value: "#00000000"
    }

    Binding {
        property: "color"
        target: second.labelItem
        value: "#00000000"
    }

    Binding {
        property: "color"
        target: third.labelItem
        value: "#00000000"
    }

    Binding {
        property: "color"
        target: bar.indicatorItem
        value: scene.markers.indicator
        when: bar.indicatorItem !== null
    }

    Binding {
        property: "visible"
        target: bar.dividerItem
        value: false
    }
}
