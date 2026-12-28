// SPDX-License-Identifier: BSD-3-Clause

// What the scenes of badge share: the surface behind them and the parts of each badge, its box,
// what it draws, the line of its label and the icon it lies on.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    property list<Badge> badges

    function partsOf(badges: list<Badge>): var {
        const all = {};
        for (let i = 0; i < badges.length; ++i) {
            all["box_" + i] = surface(badges[i]);
            all["container_" + i] = surface(badges[i].background);
            if (badges[i].labelItem !== null)
                all["label_" + i] = text(badges[i].labelItem);
            if (badges[i].contentData.length > 0)
                all["icon_" + i] = icon(badges[i].contentData[0] as Icon);
        }
        return all;
    }

    parts: scene.partsOf(scene.badges)

    Rectangle {
        anchors.fill: parent
        color: scene.Theme.colorScheme.surface
    }
}
