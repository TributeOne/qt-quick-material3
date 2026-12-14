// SPDX-License-Identifier: BSD-3-Clause

// The scenes material_banner/*: a banner over the width of the scene, at its top. A scene sets its
// text, the labels of its actions, the icon and the elevation. The part container is the surface,
// without the room below a banner with an elevation, icon the square of the icon, label the lines
// of the text, action_<i> the painted boxes of the buttons and
// action_label_<i> their texts.

pragma ComponentBehavior: Bound
import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    property string bannerText: "Supporting text"
    property list<string> actions: ["Action"]
    property bool withIcon: false
    property alias elevation: banner.elevation

    parts: {
        const listed = {
            container: surface(banner.background),
            label: text(banner.labelItem)
        };
        if (scene.withIcon)
            listed.icon = icon(cloud);
        for (let i = 0; i < buttons.count; ++i) {
            const button = buttons.itemAt(i) as TextButton;
            listed["action_" + i] = surface(button.background);
            listed["action_label_" + i] = text(button.labelItem);
        }
        return listed;
    }

    Rectangle {
        anchors.fill: parent
        color: scene.Theme.colorScheme.surface
    }

    MaterialBanner {
        id: banner

        leading: scene.withIcon ? cloud : null
        text: scene.bannerText
        width: parent.width

        Repeater {
            id: buttons

            model: scene.actions

            TextButton {
                required property string modelData

                text: modelData
            }
        }
    }

    Icon {
        id: cloud

        name: "cloud_off"
        visible: scene.withIcon
    }
}
