// SPDX-License-Identifier: BSD-3-Clause

// What the scenes of carousel share: the surface behind them, the parts of each item that is seen,
// its box and its line, each where the scene holds all of it, and the state "scrolled", in which
// the carousel stands between two items.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    required property CarouselView carousel
    // how far on it is then
    property real scrolled: 0

    // Whether the scene holds all of an item
    function holds(item: Item): bool {
        const box = item.mapToItem(scene, 0, 0, item.width, item.height);
        return box.left >= 0 && box.top >= 0 && box.right <= scene.width && box.bottom <= scene.height;
    }

    function partsOf(carousel: CarouselView): var {
        const all = {};
        for (let i = 0; i < carousel.count; ++i) {
            const tile = carousel.itemAt(i) as CarouselTile;
            if (tile === null || !tile.visible)
                continue;
            if (scene.holds(tile))
                all["item_" + i] = surface(tile);
            if (scene.holds(tile.label))
                all["label_" + i] = text(tile.label);
        }
        return all;
    }

    Rectangle {
        anchors.fill: parent
        color: scene.Theme.colorScheme.surface
    }

    // once the carousel has its size and its first places
    Timer {
        interval: 1
        running: true
        onTriggered: {
            const view = scene.carousel.flickable;
            const on = scene.sceneState === "scrolled" ? scene.scrolled : 0;
            if (scene.carousel.orientation === Qt.Vertical)
                view.contentY += on;
            else
                view.contentX += scene.carousel.LayoutMirroring.enabled ? -on : on;
            scene.parts = scene.partsOf(scene.carousel);
        }
    }
}
