// SPDX-License-Identifier: BSD-3-Clause

// A filled tonal button of Material 3 Expressive with an icon before its
// label in its five sizes, one below the other with 8 between them, centered.
// The parts of each are container_<size>, the button's background,
// label_<size>, the line of the label, icon_<size>, the square of the icon,
// and tap_target_<size>, the button itself, for the sizes xsmall, small,
// medium, large and xlarge.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    Theme.styleVariant: Theme.Material3Expressive
    parts: {
        const names = ["xsmall", "small", "medium", "large", "xlarge"];
        const found = {};
        for (let i = 0; i < repeater.count; ++i) {
            const button = repeater.itemAt(i) as FilledButton;
            found["container_" + names[i]] = scene.surface(button.background);
            found["label_" + names[i]] = scene.text(button.labelItem);
            found["icon_" + names[i]] = scene.icon(button.iconItem);
            found["tap_target_" + names[i]] = scene.surface(button);
        }
        return found;
    }

    Rectangle {
        anchors.fill: parent
        color: scene.Theme.colorScheme.surface
    }

    Column {
        anchors.alignWhenCentered: false
        anchors.centerIn: parent
        spacing: 8

        Repeater {
            id: repeater

            model: [ButtonSizeVariant.XSmall, ButtonSizeVariant.Small, ButtonSizeVariant.Medium, ButtonSizeVariant.Large, ButtonSizeVariant.XLarge]

            FilledButton {
                required property int modelData

                anchors.alignWhenCentered: false
                anchors.horizontalCenter: parent.horizontalCenter
                sizeVariant: modelData
                icon.name: "add"
                tonal: true
                text: "Label"
            }
        }
    }
}
