// SPDX-License-Identifier: BSD-3-Clause

// The scenes icon_button/expressive_*_sizes: an icon button of Material 3
// Expressive of one variant in its five sizes, one row below the other with 8
// between them, each row with the three widths, narrow, standard and wide,
// beside each other with 8 between them; the rows are centered. The parts of
// each button are container_<size>_<width>, the button's background,
// icon_<size>_<width>, the square of the icon, and tap_target_<size>_<width>,
// the button itself, for the sizes xsmall, small, medium, large and xlarge.

pragma ComponentBehavior: Bound
import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    property int variant: IconButton.Standard

    Theme.styleVariant: Theme.Material3Expressive
    parts: {
        const sizes = ["xsmall", "small", "medium", "large", "xlarge"];
        const widths = ["narrow", "standard", "wide"];
        const found = {};
        for (let i = 0; i < rows.count; ++i) {
            const row = rows.itemAt(i) as Row;
            for (let j = 0; j < 3; ++j) {
                const button = row.children[j] as IconButton;
                const name = sizes[i] + "_" + widths[j];
                found["container_" + name] = scene.surface(button.background);
                found["icon_" + name] = scene.icon(button.iconItem);
                found["tap_target_" + name] = scene.surface(button);
            }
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
            id: rows

            model: [ButtonSizeVariant.XSmall, ButtonSizeVariant.Small, ButtonSizeVariant.Medium, ButtonSizeVariant.Large, ButtonSizeVariant.XLarge]

            Row {
                id: row

                required property int modelData

                anchors.alignWhenCentered: false
                anchors.horizontalCenter: parent.horizontalCenter
                spacing: 8

                IconButton {
                    icon.name: "bookmark_border"
                    iconButtonWidth: IconButtonWidthVariant.Narrow
                    sizeVariant: row.modelData
                    variant: scene.variant
                }

                IconButton {
                    icon.name: "bookmark_border"
                    iconButtonWidth: IconButtonWidthVariant.Standard
                    sizeVariant: row.modelData
                    variant: scene.variant
                }

                IconButton {
                    icon.name: "bookmark_border"
                    iconButtonWidth: IconButtonWidthVariant.Wide
                    sizeVariant: row.modelData
                    variant: scene.variant
                }
            }
        }
    }
}
