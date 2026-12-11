// SPDX-License-Identifier: BSD-3-Clause

// The scenes color_roles/*: the roles of the color scheme in effect as
// swatches, four in a row, one part per role. A role is named as the property
// of Theme.colorScheme; its part has the same name in snake case.

pragma ComponentBehavior: Bound
import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    property list<string> roles

    function partName(role: string): string {
        return role.replace(/[A-Z]/g, letter => "_" + letter.toLowerCase());
    }

    parts: {
        const swatches = {};
        for (let i = 0; i < repeater.count; ++i)
            swatches[scene.partName(scene.roles[i])] = scene.surface(repeater.itemAt(i));
        return swatches;
    }

    Rectangle {
        anchors.fill: parent
        color: scene.Theme.colorScheme.surface
    }

    Flow {
        anchors.alignWhenCentered: false
        anchors.centerIn: parent
        spacing: 8
        width: 4 * 48 + 3 * spacing

        Repeater {
            id: repeater

            model: scene.roles

            Rectangle {
                required property string modelData

                color: scene.Theme.colorScheme[modelData]
                height: 32
                width: 48
            }
        }
    }
}
