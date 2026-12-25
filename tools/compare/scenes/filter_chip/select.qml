// SPDX-License-Identifier: BSD-3-Clause

// A filter chip on its way, at time points: selecting-0060 and selecting-0120
// after it was selected, deselecting-0030 after it was deselected. It is first
// shown as it is, and the change begins with the first picture of the scene.
// The check mark is a part at all three: it is drawn until the selection is
// over.

import QtQuick

ChipScene {
    id: scene

    readonly property bool selects: scene.sceneState.startsWith("selecting")

    checked: !scene.selects

    Component.onCompleted: {
        // what is shown before the change, and then the change, without a frame in between
        scene.target.ensurePolished();
        scene.checked = scene.selects;
    }
}
