// SPDX-License-Identifier: BSD-3-Clause

// The scenes filter_chip/*: one filter chip "Albums", centered: enabled,
// hovered, focused, pressed and disabled. The parts are those of every chip's
// scenes (../chip/AnyChipScene.qml).

import QtQuick
import Material3
import "../chip"

AnyChipScene {
    id: scene

    property alias checked: albums.checked
    property alias avatar: albums.avatar
    property alias elevated: albums.elevated
    property alias deletable: albums.deletable
    property alias deleteButtonTooltipMessage: albums.deleteButtonTooltipMessage
    // The delete button of a chip that can be deleted
    readonly property Item deleteButtonItem: albums.deleteButtonItem

    chip: albums

    FilterChip {
        id: albums

        anchors.alignWhenCentered: false
        anchors.centerIn: parent
        enabled: scene.sceneState !== "disabled"
        text: "Albums"
    }
}
