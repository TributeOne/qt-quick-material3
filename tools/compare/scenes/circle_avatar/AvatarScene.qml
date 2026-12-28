// SPDX-License-Identifier: BSD-3-Clause

// What the scenes of circle_avatar share: the surface behind them, two pictures and the parts of
// each avatar, the whole of it, the line of its text and an icon in it.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    property list<CircleAvatar> avatars

    // The same bytes as in tools/golden/lib/scenes/circle_avatar.dart: 48 x 32, four fields and 8
    // at the left and the right end, and 32 x 48, a diamond and 8 at the top and the bottom
    readonly property url wide: "data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAADAAAAAgCAIAAADbtmxLAAAAR0lEQVR42u3OMREAIAwEwUiLDpRQIgphSMAAKdJR7MxV3/zGivWsmMvOjlb1LxAQEBAQEBDQJ6DMVnNEKyAgICAgICCgT0AXHRL2TOG/SmQAAAAASUVORK5CYII="
    readonly property url high: "data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAACAAAAAwCAIAAAD/zu84AAAAhUlEQVR42u3XywmAMBCE4SnMs0V4tpAUYGEpS8GbkLjZzY4IA3v+P/CxURSU1IEAAT8A1v1IHQECHlO35Zos4K6PGnDUhwz46nYD7rrRQKRuMRCsvxqI1/sGptQ7BmbVW8YXQPolYtxkxmPKeNEYq4Kx7BjrmnHgMI5MfbYIaAH6hRIgoJw/sPq76YVwQwAAAABJRU5ErkJggg=="

    function partsOf(avatars: list<CircleAvatar>): var {
        const all = {};
        for (let i = 0; i < avatars.length; ++i) {
            all["container_" + i] = surface(avatars[i]);
            if (avatars[i].labelItem !== null)
                all["label_" + i] = text(avatars[i].labelItem);
            if (avatars[i].child !== null)
                all["icon_" + i] = icon(avatars[i].child);
        }
        return all;
    }

    parts: scene.partsOf(scene.avatars)

    Rectangle {
        anchors.fill: parent
        color: scene.Theme.colorScheme.surface
    }
}
