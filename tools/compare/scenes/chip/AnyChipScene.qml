// SPDX-License-Identifier: BSD-3-Clause

// What the scenes of the chips share (chip/*, action_chip/*, choice_chip/*,
// input_chip/* and, by its ChipScene, filter_chip/*): the background, and the
// parts of the one chip in it. The part container is the chip's background,
// label the line of its label, avatar the square of the avatar's icon,
// checkmark the square the check mark is drawn in and delete_icon the square
// of the delete icon, each only where the chip has it, and tap_target the
// chip itself, 48 high where the theme pads tap targets.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    required property RawChip chip

    // The parts the chip has at the moment
    function chipParts(avatar: Item, checkmark: Item, deleteIcon: Item): var {
        const parts = {
            container: scene.surface(scene.chip.background),
            label: scene.text(scene.chip.labelItem),
            tap_target: scene.surface(scene.chip)
        };
        if (avatar !== null)
            parts.avatar = scene.icon(avatar);
        if (checkmark !== null)
            parts.checkmark = scene.surface(checkmark);
        if (deleteIcon !== null)
            parts.delete_icon = scene.icon(deleteIcon);
        return parts;
    }

    parts: scene.chipParts(scene.chip.avatarItem, scene.chip.checkmarkItem, scene.chip.deleteIconItem)
    target: scene.chip

    Rectangle {
        anchors.fill: parent
        color: scene.Theme.colorScheme.surface
    }
}
