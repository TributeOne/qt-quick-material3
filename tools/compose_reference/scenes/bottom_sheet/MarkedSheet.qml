// SPDX-License-Identifier: BSD-3-Clause

// The series bottom_sheet/*: the style's modal BottomSheet with its drag handle and a
// content 200 high, over a white box, shown or hidden by the trigger, or shown and dragged
// by the gesture of its track, which the capture program plays. The sheet's surface
// has its marker color, as the original's side gives one to its sheet; the drag handle and
// the scrim are the style's own. The sheet is as high as its content and its handle
// (isScrollControlled), as the original's is: without it the style's sheet ends at 9/16 of
// the box, which is the rule of the library it is ported from and not the original's here.
//
// No scene: a sheet that is dragged below its half and let go on the way back up. The
// original opens it and the style closes it, on purpose, by the close rule of the library
// it is ported from (material_ui 1.14.0: bottom_sheet.dart:330-338; docs/components.md,
// "BottomSheet": "whether the sheet closes is still the original's rule (700 px/s
// downwards, or below its half)", and docs/known-differences.md, "Known differences from the
// original", BottomSheet).
// That is another end and not another course to the same end, so nothing of it can be
// compared.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    // Whether the sheet is shown at the start
    property bool shown: false

    markers: ({
            sheet: "#FF00FF"
        })

    Rectangle {
        anchors.fill: parent
        color: "#ffffff"
    }

    BottomSheet {
        backgroundColor: scene.markers.sheet
        isScrollControlled: true
        showDragHandle: true
        visible: scene.shown !== scene.triggered

        Item {
            implicitHeight: 200
        }
    }
}
