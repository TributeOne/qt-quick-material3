// SPDX-License-Identifier: BSD-3-Clause

// The scenes tabs/primary, tabs/primary_chosen and tabs/secondary: a bar of three texts, the
// first one chosen, as wide as the scene: at rest, hovered, focused, pressed, and on the way to
// the tab that was tapped (the states released-). The parts are the bar, its tabs, the lines of
// their texts and, at rest, the indicator.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    // Which of the two bars, and the tab that is hovered, focused and pressed
    property int variant: TabBar.Primary
    property int targetIndex: 2

    readonly property bool settled: !scene.sceneState.startsWith("released-")

    function partsOf(tabs: list<TabButton>): var {
        const all = {
            container: surface(bar)
        };
        for (let i = 0; i < tabs.length; ++i) {
            all["tab_" + i] = surface(tabs[i]);
            all["label_" + i] = text(tabs[i].labelItem);
        }
        if (scene.settled)
            all["indicator"] = surface(bar.indicatorItem);
        return all;
    }

    parts: scene.partsOf([artists, albums, tracks])
    target: bar.itemAt(scene.targetIndex)

    Rectangle {
        anchors.fill: parent
        color: scene.Theme.colorScheme.surface
    }

    TabBar {
        id: bar

        width: scene.width
        variant: scene.variant

        TabButton {
            id: artists

            text: "Artists"
        }

        TabButton {
            id: albums

            text: "Albums"
        }

        TabButton {
            id: tracks

            text: "Tracks"
        }
    }
}
