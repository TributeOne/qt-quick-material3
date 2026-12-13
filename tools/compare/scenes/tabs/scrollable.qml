// SPDX-License-Identifier: BSD-3-Clause

// A bar that scrolls, its fourth tab chosen: at its own widths, the chosen one 52 beyond the
// middle, as the original has it.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    // null until the Repeater has made it
    readonly property TabButton chosen: bar.count > 3 ? bar.itemAt(3) as TabButton : null

    parts: {
        const all = {
            container: surface(bar),
            tab_3: surface(scene.chosen),
            indicator: surface(bar.indicatorItem)
        };
        // those that are wholly seen
        for (let i = 1; i < Math.min(5, bar.count); ++i)
            all["label_" + i] = text((bar.itemAt(i) as TabButton).labelItem);
        return all;
    }

    Rectangle {
        anchors.fill: parent
        color: scene.Theme.colorScheme.surface
    }

    TabBar {
        id: bar

        width: scene.width
        scrollable: true
        currentIndex: 3

        Repeater {
            model: ["Jazz", "Ambient", "Folk", "Electronic", "Pop", "Classical", "Film music", "Soul"]

            delegate: TabButton {
                required property string modelData

                text: modelData
            }
        }
    }
}
