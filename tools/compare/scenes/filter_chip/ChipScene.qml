// SPDX-License-Identifier: BSD-3-Clause

// The scenes filter_chip/*: one filter chip "Albums", centered: enabled,
// hovered, focused, pressed and disabled. The part container is the chip's
// background, label the line of its label, avatar the square of the avatar's
// icon, checkmark the square the check mark is drawn in and delete_icon the
// square of the delete icon, each only where the chip has it, and tap_target
// the chip itself, 48 high where the theme pads tap targets.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    property alias checked: chip.checked
    property alias avatar: chip.avatar
    property alias deletable: chip.deletable
    property alias deleteButtonTooltipMessage: chip.deleteButtonTooltipMessage
    // The delete button of a chip that can be deleted
    readonly property Item deleteButtonItem: chip.deleteButtonItem

    // The parts the chip has at the moment
    function chipParts(avatar: Item, checkmark: Item, deleteIcon: Item): var {
        const parts = {
            container: scene.surface(chip.background),
            label: scene.text(chip.labelItem),
            tap_target: scene.surface(chip)
        };
        if (avatar !== null)
            parts.avatar = scene.icon(avatar);
        if (checkmark !== null)
            parts.checkmark = scene.surface(checkmark);
        if (deleteIcon !== null)
            parts.delete_icon = scene.icon(deleteIcon);
        return parts;
    }

    parts: scene.chipParts(chip.avatarItem, chip.checkmarkItem, chip.deleteIconItem)
    target: chip

    Rectangle {
        anchors.fill: parent
        color: scene.Theme.colorScheme.surface
    }

    FilterChip {
        id: chip

        anchors.alignWhenCentered: false
        anchors.centerIn: parent
        enabled: scene.sceneState !== "disabled"
        text: "Albums"
    }
}
